// The game in its window (modes.hpp): the loop of frames, with the tape
// that records it, the proofs it leaves and the screen of an error.
#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "../core/grid.hpp"
#include "../core/pad.hpp"
#include "../core/pointer.hpp"
#include "../pack/pack.hpp"
#include "../script/script.hpp"
#include "../script/tape.hpp"
#include "audio.hpp"
#include "fault.hpp"
#include "files.hpp"
#include "fonts.hpp"
#include "icon.hpp"
#include "input.hpp"
#include "modes.hpp"
#include "options.hpp"
#include "source.hpp"
#include "view.hpp"

#ifdef LUCERNA_DAP
extern "C" {
#include "dap.h"
}
#endif

namespace lucerna {

// Makes the window fit the grid the script asked for. Where it cannot
// have that size (a phone's screen), View scales the grid by whole steps
// to fill as much of it as it can.
void applyConfig(SDL_Window *window, const ScreenConfig &config, int unit) {
    SDL_SetWindowTitle(window, config.title.c_str());
    SDL_SetWindowMinimumSize(window, config.leastCols * unit, config.leastRows * unit);
    // A script that lays its grid out by the window leaves the window be.
    if (!config.window) return;
    int cell = unit * config.scale;
    SDL_SetWindowSize(window, config.cols * cell, config.rows * cell);
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}

// Gives the window the lamp of Lucerna for its icon (icon.hpp), enlarged
// by whole pixels so that nothing smooths it.
static void setIcon(SDL_Window *window) {
    SDL_Surface *small = SDL_CreateSurfaceFrom(ICON_SIZE, ICON_SIZE, SDL_PIXELFORMAT_RGBA32,
                                               const_cast<unsigned char *>(ICON_PIXELS), ICON_SIZE * 4);
    if (small == nullptr) {
        return;
    }
    SDL_Surface *icon = SDL_ScaleSurface(small, ICON_SIZE * 4, ICON_SIZE * 4, SDL_SCALEMODE_NEAREST);
    if (icon != nullptr) {
        SDL_SetWindowIcon(window, icon);
        SDL_DestroySurface(icon);
    }
    SDL_DestroySurface(small);
}

// A package the user chose in the system's file dialog joins the games:
// it is copied into the user's folder of them, under its own name (or
// its file's, if it tells none). SDL may call this on a thread of its own;
// it touches nothing but files.
void addChosen(void *, const char *const *files, int) {
    if (files == nullptr) {
        std::cerr << "lucerna: " << SDL_GetError() << "\n";
        return;
    }
    for (; *files != nullptr; files++) {
        std::string bytes;
        std::string error;
        if (!diskReader()(*files, bytes)) continue;
        std::optional<Package> package = Package::open(bytes, error);
        if (!package) {
            std::cerr << "lucerna: " << *files << ": " << error << "\n";
            continue;
        }
        std::string name = package->info().name;
        if (name.empty()) name = parseInfo("name: " + std::filesystem::path(*files).stem().string()).name;
        if (name.empty()) name = "game";
        std::filesystem::path folder = gamesFolder();
        if (!folder.empty()) writeWhole(folder / (name + kPackageExtension), bytes);
    }
}

// Where the black box and the proofs are, in a game's store: names a
// game cannot give its own files (they begin with a dot).
const std::filesystem::path kBox = ".box";
const std::filesystem::path kProofs = ".proofs";
constexpr std::size_t kProofsKept = 10;

// A proof the user chose a place for in the system's dialog is written
// there (on Android, a place of the storage framework: SDL_IOFromFile
// reads its content URI). SDL may call this on a thread of its own; it
// touches nothing but the proof it was given.
void saveChosen(void *bytes, const char *const *files, int) {
    std::unique_ptr<std::string> proof(static_cast<std::string *>(bytes));
    if (files == nullptr || *files == nullptr) return;  // Not chosen.
    SDL_IOStream *out = SDL_IOFromFile(*files, "wb");
    if (out == nullptr || SDL_WriteIO(out, proof->data(), proof->size()) != proof->size()) {
        std::cerr << "lucerna: cannot save the proof: " << SDL_GetError() << "\n";
    }
    if (out != nullptr) SDL_CloseIO(out);
}

void askWhereToSave(SDL_Window *window, const std::filesystem::path &proof) {
    std::string bytes;
    if (!readWhole(proof, bytes)) return;
    static const SDL_DialogFileFilter filters[] = {{"Lucerna proofs", "proof"}};
    std::string name = proof.filename().string();
    SDL_ShowSaveFileDialog(saveChosen, new std::string(std::move(bytes)), window, filters, 1, name.c_str());
}

// The black box of a run that failed, as a proof among the store's,
// named for the game and the time; the oldest go past kProofsKept.
// Empty if it could not be written.
std::filesystem::path keepProof(Recorder &box, const std::filesystem::path &store, const std::string &game,
                                const std::string &error, const std::string &report) {
    SDL_Time now = 0;
    SDL_DateTime at{};
    char stamp[32] = "";
    if (SDL_GetCurrentTime(&now) && SDL_TimeToDateTime(now, &at, true)) {
        std::snprintf(stamp, sizeof stamp, "%04d%02d%02d-%02d%02d%02d", at.year, at.month, at.day, at.hour, at.minute,
                      at.second);
    }
    std::filesystem::path file = store / kProofs / (game + "-" + stamp + ".proof");
    if (!box.proof(error, report, file)) return {};
    std::error_code failed;
    std::vector<std::filesystem::path> kept;
    for (const auto &entry : std::filesystem::directory_iterator(store / kProofs, failed)) {
        if (entry.path().extension() == ".proof" && entry.path().stem().string().rfind(game + "-2", 0) == 0) {
            kept.push_back(entry.path());
        }
    }
    std::sort(kept.begin(), kept.end());
    for (std::size_t i = 0; i + kProofsKept < kept.size(); i++) std::filesystem::remove(kept[i], failed);
    return file;
}

void askForGame(SDL_Window *window) {
    static const SDL_DialogFileFilter filters[] = {{"Lucerna games", "lucerna"}, {"All files", "*"}};
    SDL_ShowOpenFileDialog(addChosen, nullptr, window, filters, 2, nullptr, true);
}

// Runs the game [options] name, and the games it runs after it, until the
// window is closed; gives the code the program ends with.
#ifdef LUCERNA_DAP
// The game the editor debugs, for its Step Back: asked between frames
// (runConsole, from Script::console), while it is there.
Script *debugged = nullptr;

bool backForEditor(void *) { return debugged != nullptr && debugged->back(); }
#endif

int play(const Options &options) {
    Source source;
    {
        std::string error;
        if (!findSource(options, options.named, source, error)) {
            std::cerr << "lucerna: " << error << "\n";
            return 1;
        }
    }
    // The built-in font as a picture, to draw a font or a sheet from.
    if (!options.fontPicture.empty()) {
        std::string error;
        if (!SDL_Init(SDL_INIT_VIDEO) || !saveBuiltinFont(options.fontPicture, error)) {
            std::cerr << (error.empty() ? SDL_GetError() : error) << "\n";
            return 1;
        }
        SDL_Quit();
        return 0;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init: " << SDL_GetError() << "\n";
        return 1;
    }
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Lucerna", 60 * 20, 34 * 20,
                                     SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &window, &renderer)) {
        std::cerr << "SDL_CreateWindowAndRenderer: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }
    // A proof's frames carry their own times, and so do a monkey's, so
    // they run as fast as they can.
    SDL_SetRenderVSync(renderer, options.proofOnly || options.monkey ? 0 : 1);
    setIcon(window);

    // A proof to play again: its store, as the run began, in a folder of
    // its own (the user's saves stay as they are).
    std::optional<Proof> proof;
    std::filesystem::path replayStore;
    if (!options.replay.empty()) {
        std::string text;
        std::string why = "cannot read it";
        if (readWhole(options.replay, text)) proof = Proof::read(text, why);
        if (!proof) {
            std::cerr << "lucerna: " << options.replay.string() << ": " << why << "\n";
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
        if (proof->version != LUCERNA_VERSION) {
            std::cerr << "lucerna: the proof is of " << proof->version << ", this is " << LUCERNA_VERSION
                      << ": it may not go the same way\n";
        }
        replayStore = std::filesystem::temp_directory_path() / ("lucerna-replay-" + std::to_string(SDL_GetTicksNS()));
        std::error_code failed;
        std::filesystem::create_directories(replayStore, failed);
        for (const auto &[name, bytes] : proof->files) writeWhole(replayStore / name, bytes);
    }

    Grid grid;
    int status = 0;
    // One game after another: the launcher runs the game chosen in it, and
    // a game it ran comes back to it when it quits.
    bool launched = false;  // Whether the game running was chosen in the launcher.
    bool more = true;
    long frame = 0;
    // What every frame showed, carried on from one to the next (Grid::hash):
    // a test run says it at its end, so that runs on two systems that
    // should be the same can be compared.
    std::uint64_t screens = 14695981039346656037ULL;
    bool tested = false;
    // --screens: that number after every frame, and the screen's text
    // whenever it changed, to find where two such runs parted.
    std::ofstream screensFile;
    std::uint64_t lastShown = 0;  // The last screen written whole.
    if (!options.screens.empty()) screensFile.open(options.screens, std::ios::binary);
    while (more) {
        more = false;
        std::string error;
        std::optional<Font> builtin = builtinFont(error);
        if (!builtin) {
            std::cerr << error << "\n";
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
        View view(renderer, *builtin);
        Script script(grid);
        script.setStepLimit(kStepLimit);
        // A run that checks the game fails on drawing that is likely a mistake.
        script.setStrict(options.frames >= 0 || options.proofOnly || options.monkey.has_value());
        script.setProfile(options.profile);
        if (!options.coverage.empty()) {
            script.setCoverage(options.coverage);
        } else if (const char *all = std::getenv("LUCERNA_COVERAGE")) {
            script.setCoverage(all, true);
        }
        script.setDebug(options.debug);
        if (options.debugIO != nullptr) script.setDebugIO(options.debugIO);
#ifdef LUCERNA_DAP
        if (options.debugIO != nullptr) debugged = &script;
#endif
        if (options.print) script.setPrinter(options.print);
        script.setGamesAdder([window] { askForGame(window); });
        script.setGames(gamesThere, [] {
            std::u8string folder = gamesFolder().u8string();
            return std::string(reinterpret_cast<const char *>(folder.data()), folder.size());
        }());
        // Everything the game is made of comes through one reader.
        Reader read = source.read;
        script.setReader(scriptReader(read));
        Audio audio(read);
        script.setSoundPlayer([&audio](const std::string &file, double volume) { audio.play(file, volume); });
        script.setSoundLooper(
            [&audio](const std::string &file, double volume, double fade) { audio.loop(file, volume, fade); });
        // The game's files go into the user's folder for it, named after
        // the game (games/avernus or avernus.lucerna: .../Lucerna/avernus).
        std::filesystem::path store = proof ? replayStore : options.store;
        if (store.empty() && !source.launcher) store = userFolder(source.name);
        if (!store.empty()) script.setStoreDir(store);
        // The black box of this run; a proof played again is not recorded.
        // What the run before left is kept, however it ended: a crash of
        // the program leaves its box.
        // A run for a test: it leaves nothing behind and fails when the script does.
        const bool testRun = options.frames >= 0 || options.proofOnly || options.monkey.has_value();
        Recorder box;
        if (proof) {
            script.setEntropySeed(proof->entropy);
        } else if (options.monkey) {
            script.setEntropySeed(*options.monkey);  // The same seed, the same run.
        } else if (options.frames >= 0) {
            // A run counted in frames is a check: chance falls the same
            // way every time, so what it shows and runs can be held to.
            script.setEntropySeed(0);
        }
        // The box of a run that ended without quitting: a proof. If the
        // program crashed, the box says so, and the game shows it first
        // (see below), so that its proof can be saved from a phone too.
        std::filesystem::path crashed;
        std::string crash;
        if (!proof && !store.empty() && !source.launcher) {
            std::error_code failed;
            if (std::filesystem::exists(store / kBox, failed)) {
                std::filesystem::path before = store / kProofs / (source.name + "-before.proof");
                std::filesystem::create_directories(store / kProofs, failed);
                std::filesystem::rename(store / kBox, before, failed);
                std::string bytes, why;
                std::optional<Proof> left = readWhole(before, bytes) ? Proof::read(bytes, why) : std::nullopt;
                if (left && !left->error.empty()) {
                    crashed = before;
                    crash = left->error;
                }
            }
            if (box.begin(store / kBox, LUCERNA_VERSION, source.name, script.entropySeed(), store)) box.catchCrashes();
        }
        // Everything the script is given goes through here: recorded, then fed.
        auto give = [&](const std::string &line) {
            box.give(line);
            tape::feed(script, line);
        };
        std::size_t taped = 0;  // The proof's next line.
        std::optional<Monkey> monkey;
        if (options.monkey) monkey.emplace(*options.monkey);
        // Shows the font, the tiles and the size of grid the script asked
        // for; the built-in font if its own cannot be read, and no tiles if
        // they cannot.
        bool fontFailed = false;
        auto apply = [&](const ScreenConfig &config) {
            std::optional<Font> font;
            std::string failure;
            if (!config.font.empty()) {
                font = loadFont(read, config.font, failure);
                if (!font) script.fail(failure);
            }
            std::optional<Tileset> tiles;
            if (!config.tiles.empty()) {
                const Font &shown = font ? *font : *builtin;
                tiles = loadTiles(read, config.tiles, config.tileSize > 0 ? config.tileSize : shown.unit(), failure);
                if (!tiles) {
                    script.fail(failure);
                } else if (!Atlas::fits(shown, *tiles)) {
                    script.fail("Cannot use the tiles " + config.tiles + ": tiles of " +
                                std::to_string(tiles->size()) + " pixels do not fit a font of " +
                                std::to_string(shown.unit()) + " (one must be a whole multiple of the other)");
                    tiles.reset();
                }
            }
            bool sheetFailed = false;
            if (!config.sheet.empty()) {
                std::optional<Sheet> sheet = loadSheet(read, config.sheet, failure);
                if (!sheet) {
                    script.fail(failure);
                    sheetFailed = true;
                } else {
                    font = std::move(sheet->font);
                    tiles = std::move(sheet->tiles);
                }
            }
            fontFailed = (!config.font.empty() && !font) || (!config.tiles.empty() && !tiles) || sheetFailed;
            view.setFont(font ? std::move(*font) : *builtin);
            view.setTiles(std::move(tiles));
            applyConfig(window, config, view.unit());
        };
        // Where the grid is shown: the script may ask as it loads.
        Display display;
        display.platform = SDL_GetPlatform();
        for (char &c : display.platform) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        int touches = 0;
        if (SDL_TouchID *devices = SDL_GetTouchDevices(&touches)) SDL_free(devices);
        display.touch = touches > 0;
        auto shownOn = [&]() -> const Display & {
            display.width = view.width();
            display.height = view.height();
            float density = SDL_GetWindowDisplayScale(window);
            display.density = density > 0 ? density : 1;
            return display;
        };
        view.measure();
        Display given = shownOn();
        if (proof && !proof->tape.empty() && proof->tape[0].rfind("display ", 0) == 0) {
            tape::feed(script, proof->tape[taped++]);
        } else {
            give(tape::display(given));
        }
        // A proof has the keyboard it was made on, on its tape.
        Keys laid = proof ? Keys{} : keysLaidOut();
        if (!laid.empty()) give(tape::keys(laid));
        if (source.refusal.empty()) {
            script.load(source.main);
            if (!crashed.empty()) script.fail("The last time the game ran, it ended so:\n" + crash);
        } else {
            grid.resize(60, 34);
            script.fail(source.refusal);
        }
        ScreenConfig shown = script.config();
        apply(shown);

        Pointer pointer;
        auto send = [&](const std::vector<PointerEvent> &events) {
            for (const PointerEvent &e : events) {
                switch (e.kind) {
                    case PointerEvent::Kind::Hover:
                        give(tape::hover(e.x, e.y));
                        break;
                    case PointerEvent::Kind::Leave:
                        give(tape::leave());
                        break;
                    case PointerEvent::Kind::Click:
                        give(tape::click(e.x, e.y, e.button));
                        break;
                    case PointerEvent::Kind::Hold:
                        give(tape::hold(e.x, e.y));
                        break;
                    case PointerEvent::Kind::Drag:
                        give(tape::drag(e.fromX, e.fromY, e.x, e.y));
                        break;
                }
            }
        };
        // Controllers: all that are plugged in play as one. A game is played
        // without one too, so having none of that is no error.
        SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        Pad pad;
        auto press = [&](const std::vector<std::string> &keys) {
            if (script.failed()) return;
            for (const std::string &name : keys) give(tape::key(name));
        };
        // The kind of the controller that pressed last, told before its keys.
        std::string kind;
        auto pressFrom = [&](SDL_JoystickID which, const std::vector<std::string> &keys) {
            if (keys.empty()) return;
            if (const char *now = padKind(which); kind != now) {
                kind = now;
                press({kind});
            }
            press(keys);
        };
        // F5, or a script of the game changed: the scripts again, going on
        // from what the game kept (Script::reload).
        auto reload = [&]() {
            give(tape::reload());
            // Try the font and tiles again, which may have been fixed too.
            if (fontFailed) apply(script.config());
        };
        Uint64 last = SDL_GetTicksNS();
        Uint64 start = last;
        // A game of a folder is loaded again when one of its scripts
        // changes, as with F5: looked at twice a second.
        std::filesystem::file_time_type loaded = source.folder.empty() ? std::filesystem::file_time_type{} : newestScript(source.folder);
        Uint64 looked = last;
        bool running = true;
        bool closed = false;  // The window was closed: no game follows.
        std::vector<ErrorButton> buttons;  // Of the error screen, while it shows.
        std::filesystem::path proved = crashed;  // The proof of the failure shown, if it was kept.
        bool failedBefore = !crashed.empty();     // (The crash's proof is kept already.)
        int failedCell = 0;  // The side of a cell of the error screen, in pixels: 0 with no error shown.
        // What the error screen's buttons and keys do.
        auto act = [&](const std::string &action) {
            if (action == "reload") {
                reload();
            } else if (action == "save" && !proved.empty()) {
                askWhereToSave(window, proved);
            } else if (action == "quit") {
                running = false;
            }
        };
        for (; running && frame != options.frames; frame++) {
            // A proof plays its tape; the user's input waits until it ends.
            bool replaying = proof && taped < proof->tape.size();
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    running = false;
                    closed = true;
                } else if (event.type == SDL_EVENT_DID_ENTER_FOREGROUND) {
                    last = SDL_GetTicksNS();  // The time it was away is no frame's.
                } else if (replaying) {
                    continue;
                } else if (event.type == SDL_EVENT_WILL_ENTER_BACKGROUND || event.type == SDL_EVENT_TERMINATING) {
                    // A phone may end a program it put away without a word:
                    // the game keeps what it must now.
                    if (!script.failed()) give(tape::away());
                } else if (event.type == SDL_EVENT_KEY_DOWN) {
                    if (event.key.key == SDLK_F5) {
                        reload();
                    } else if (script.failed()) {
                        if (event.key.key == SDLK_ESCAPE || event.key.key == SDLK_AC_BACK) act("quit");
                        if (event.key.key == SDLK_S) act("save");
                    } else if (!isModifier(event.key.key)) {
                        give(tape::key(keyName(event.key)));
                    }
                } else if (event.type == SDL_EVENT_KEYMAP_CHANGED) {
                    if (Keys now = keysLaidOut(); now != laid) {
                        laid = now;
                        give(tape::keys(laid));
                    }
                } else if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
                    SDL_OpenGamepad(event.gdevice.which);
                } else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
                    if (SDL_Gamepad *gone = SDL_GetGamepadFromID(event.gdevice.which)) SDL_CloseGamepad(gone);
                } else if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
                    if (auto button = padButton(event.gbutton.button)) pressFrom(event.gbutton.which, pad.button(*button, event.gbutton.down));
                } else if (event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
                    if (auto axis = padAxis(event.gaxis.axis)) pressFrom(event.gaxis.which, pad.axis(*axis, event.gaxis.value / 32767.0));
                } else if (event.type == SDL_EVENT_MOUSE_MOTION) {
                    SDL_ConvertEventToRenderCoordinates(renderer, &event);
                    send(pointer.move(view.cellAt(event.motion.x, event.motion.y)));
                } else if (event.type == SDL_EVENT_WINDOW_MOUSE_LEAVE) {
                    send(pointer.move(std::nullopt));
                } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                    SDL_ConvertEventToRenderCoordinates(renderer, &event);
                    auto cell = view.cellAt(event.button.x, event.button.y);
                    const char *button = event.button.button == SDL_BUTTON_LEFT     ? "left"
                                         : event.button.button == SDL_BUTTON_RIGHT  ? "right"
                                         : event.button.button == SDL_BUTTON_MIDDLE ? "middle"
                                                                                    : nullptr;
                    // A finger is a left button that is gone once it is up.
                    bool finger = event.button.which == SDL_TOUCH_MOUSEID;
                    if (finger) display.touch = true;
                    if (script.failed()) {
                        // The error screen's buttons, on letting go.
                        if (cell && event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                            for (const ErrorButton &b : buttons) {
                                bool on = cell->first >= b.from && cell->first < b.to && cell->second >= b.top && cell->second < b.bottom;
                                if (on) {
                                    act(b.action);
                                    break;
                                }
                            }
                        }
                    } else if (button != nullptr && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                        send(pointer.down(cell, button));
                    } else if (button != nullptr) {
                        send(pointer.up(cell, button, finger));
                    }
                }
            }

            Uint64 now = SDL_GetTicksNS();
            if (!source.folder.empty() && options.frames < 0 && now - looked > 500'000'000) {
                looked = now;
                if (std::filesystem::file_time_type newest = newestScript(source.folder); newest > loaded) {
                    loaded = newest;
                    reload();
                }
            }
            double seconds = static_cast<double>(now - last) / 1e9;
            last = now;
            view.measure();
            if (replaying) {
                // The proof's lines up to its next frame, which updates and draws.
                while (taped < proof->tape.size()) {
                    const std::string &line = proof->tape[taped++];
                    tape::feed(script, line);
                    if (line.rfind("frame ", 0) == 0) break;
                }
                // A game that quit under the monkey began again at the end
                // of that frame.
                if (taped < proof->tape.size() && proof->tape[taped] == tape::restart()) tape::feed(script, proof->tape[taped++]);
                if (taped >= proof->tape.size() && options.proofOnly) running = false;
            } else {
                send(pointer.tick(seconds));
                press(pad.tick(seconds));
                if (Display now = shownOn(); !(now == given)) {
                    given = now;
                    give(tape::display(now));
                }
#ifdef LUCERNA_DAP
                // The editor's console; the game ends when the editor goes.
                if (options.debugIO != nullptr && !script.console(runConsole)) {
                    running = false;
                    closed = true;
                }
#endif
                if (monkey && !script.failed()) {
                    for (const std::string &line : monkey->frame(grid.cols(), grid.rows(), script.offers() ? Monkey::Offers([&script] { return script.offered(); }) : nullptr)) give(line);
                    seconds = 1.0 / 60;  // Its frames take no time of their own.
                }
                give(tape::frame(seconds));
            }
            audio.update();
            // A game a monkey plays never ends: it is started again, as if
            // the program were opened anew.
            if (monkey && script.quitRequested() && !script.failed()) give(tape::restart());
            if (script.quitRequested() || !script.runRequested().empty()) running = false;

            if (script.config() != shown) {
                shown = script.config();
                apply(shown);
            }
            if (script.failed() && !failedBefore && box.recording()) {
                proved = keepProof(box, store, source.name, script.error(), script.report());
                if (testRun && !proved.empty()) std::cerr << "lucerna: proof kept in " << proved.string() << "\n";
            }
            // A monkey's run ends where it fails.
            if (monkey && script.failed()) running = false;
            if (!script.failed()) proved.clear();
            failedBefore = script.failed();
            if (script.failed()) {
                std::string note = proved.empty() ? "" : "Its proof is kept: " + (kProofs / proved.filename()).string();
                // The script lays the grid out no more: it takes the room
                // there is, with cells as large as they were, so that the
                // screen is whole however the window is turned or sized.
                view.measure();
                // (Once it has been drawn: before, there is no size to keep.)
                if (failedCell == 0) failedCell = view.cellSize();
                if (failedCell > 0) {
                    int cols = std::max(view.width() / failedCell, 20);
                    int rows = std::max(view.height() / failedCell, 8);
                    if (cols != grid.cols() || rows != grid.rows()) grid.resize(cols, rows);
                }
                buttons = showError(grid, script.error(), note, display.touch);
            } else {
                failedCell = 0;
            }
            screens = grid.hash(screens);
            if (screensFile) {
                char hex[17];
                std::snprintf(hex, sizeof hex, "%016llx", static_cast<unsigned long long>(screens));
                screensFile << frame << " " << hex << "\n";
                std::uint64_t shown = grid.hash(14695981039346656037ULL);
                if (shown != lastShown) {
                    lastShown = shown;
                    // Each row's text, then its colours: runs of cells of the
                    // same, as COUNT:FOREGROUND/BACKGROUND.
                    std::istringstream rows(grid.text());
                    int y = 0;
                    for (std::string row; std::getline(rows, row) && y < grid.rows(); y++) {
                        screensFile << "| " << row << "\n~";
                        for (int x = 0; x < grid.cols();) {
                            const Cell &cell = grid.at(x, y);
                            int run = 1;
                            while (x + run < grid.cols() && grid.at(x + run, y).fg == cell.fg && grid.at(x + run, y).bg == cell.bg) run++;
                            char colors[32];
                            std::snprintf(colors, sizeof colors, " %d:%02x%02x%02x/%02x%02x%02x", run, cell.fg.r, cell.fg.g, cell.fg.b,
                                          cell.bg.r, cell.bg.g, cell.bg.b);
                            screensFile << colors;
                            x += run;
                        }
                        screensFile << "\n";
                    }
                }
            }
            if (!view.draw(grid, script.animations(), script.letters(), static_cast<double>(SDL_GetTicksNS() - start) / 1e9)) {
                std::cerr << view.error() << "\n";
                status = 1;
                running = false;
                closed = true;
            }
        }
        // The game is left: it saves what it must not lose. (A test run
        // leaves nothing behind.)
        if (!testRun) script.closing();
        box.end();
        // A test run fails when the script does.
        if (testRun && script.failed()) status = 1;
        tested = tested || testRun;
        if (options.proofOnly) {
            if (taped < proof->tape.size()) {
                std::cerr << "lucerna: the proof stopped at line " << taped << " of its tape\n";
                status = 1;
            }
            break;
        }
        proof.reset();  // Played: what comes after it is the user's.
        if (closed || frame == options.frames) break;
        if (!script.runRequested().empty()) {
            // The game chosen; one that cannot be read leaves the launcher up.
            std::string failure;
            Source chosen;
            std::string file = script.runRequested();
            if (fromFile(std::filesystem::path(std::u8string(file.begin(), file.end())), chosen, failure)) {
                launched = source.launcher;
                source = std::move(chosen);
            } else {
                std::cerr << "lucerna: " << failure << "\n";
            }
            more = true;
        } else if (launched) {
            launched = false;
            source = launcher();
            more = true;
        }
    }

    if (!replayStore.empty()) {
        std::error_code failed;
        std::filesystem::remove_all(replayStore, failed);
    }
    if (tested) {
        char hex[17];
        std::snprintf(hex, sizeof hex, "%016llx", static_cast<unsigned long long>(screens));
        std::cout << "lucerna: " << frame << " frames, screens " << hex << "\n";
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}

}  // namespace lucerna
