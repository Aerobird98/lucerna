// The game in its window (modes.hpp): the loop of frames, with the tape
// that records it, the proofs it leaves and the screen of an error.
#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cmath>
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
#include "../script/monkey.hpp"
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
#include "proofs.hpp"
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

void askForGame(SDL_Window *window) {
    static const SDL_DialogFileFilter filters[] = {{"Lucerna games", "lucerna"}, {"All files", "*"}};
    SDL_ShowOpenFileDialog(addChosen, nullptr, window, filters, 2, nullptr, true);
}

#ifdef LUCERNA_DAP
// The game the editor debugs, for its Step Back: asked between frames
// (runConsole, from Script::console), while it is there.
Script *debugged = nullptr;

bool backForEditor(void *) { return debugged != nullptr && debugged->back(); }
#endif

namespace {

constexpr std::uint64_t kNoScreens = 14695981039346656037ULL;  // Where Grid::hash begins.

// The window and what draws in it: SDL's, gone with this.
struct Window {
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;

    bool open() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            std::cerr << "SDL_Init: " << SDL_GetError() << "\n";
            return false;
        }
        if (!SDL_CreateWindowAndRenderer("Lucerna", 60 * 20, 34 * 20, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                         &window, &renderer)) {
            std::cerr << "SDL_CreateWindowAndRenderer: " << SDL_GetError() << "\n";
            return false;
        }
        setIcon(window);
        return true;
    }
    ~Window() {
        if (renderer != nullptr) SDL_DestroyRenderer(renderer);
        if (window != nullptr) SDL_DestroyWindow(window);
        SDL_Quit();
    }
};

// What every frame showed, carried on from one to the next (Grid::hash): a
// test run says it at its end, so that runs on two systems that should be
// the same can be compared. --screens: that number after every frame, and
// the screen's text whenever it changed, to find where two such runs parted.
class Screens {
   public:
    explicit Screens(const std::filesystem::path &file) {
        if (!file.empty()) file_.open(file, std::ios::binary);
    }
    std::string all() const { return hex(all_); }
    void frame(long frame, const Grid &grid) {
        all_ = grid.hash(all_);
        if (!file_) return;
        file_ << frame << " " << hex(all_) << "\n";
        std::uint64_t shown = grid.hash(kNoScreens);
        if (shown == last_) return;
        last_ = shown;
        // Each row's text, then its colours: runs of cells of the same, as
        // COUNT:FOREGROUND/BACKGROUND.
        std::istringstream rows(grid.text());
        int y = 0;
        for (std::string row; std::getline(rows, row) && y < grid.rows(); y++) {
            file_ << "| " << row << "\n~";
            for (int x = 0; x < grid.cols();) {
                const Cell &cell = grid.at(x, y);
                int run = 1;
                while (x + run < grid.cols() && grid.at(x + run, y).fg == cell.fg && grid.at(x + run, y).bg == cell.bg) run++;
                char colors[32];
                std::snprintf(colors, sizeof colors, " %d:%02x%02x%02x/%02x%02x%02x", run, cell.fg.r, cell.fg.g, cell.fg.b,
                              cell.bg.r, cell.bg.g, cell.bg.b);
                file_ << colors;
                x += run;
            }
            file_ << "\n";
        }
    }

   private:
    static std::string hex(std::uint64_t number) {
        char text[17];
        std::snprintf(text, sizeof text, "%016llx", static_cast<unsigned long long>(number));
        return text;
    }
    std::uint64_t all_ = kNoScreens;
    std::uint64_t last_ = 0;  // The last screen written whole.
    std::ofstream file_;
};

// One game in the window, from its scripts' load to its end: what it is
// given each frame comes from the user (and a monkey, if one plays) or
// from the tape of a proof, and all of it goes through give(), recorded
// in the run's black box.
class Run {
   public:
    Run(const Options &options, Window &window, Grid &grid, const Source &source, const Font &builtin,
        Replay &replay)
        : options_(options),
          window_(window),
          grid_(grid),
          source_(source),
          builtin_(builtin),
          proof_(replay.proof),
          view_(window.renderer, builtin),
          script_(grid),
          read_(source.read),
          audio_(read_),
          testRun_(options.frames >= 0 || options.proofOnly || options.monkey.has_value()) {
        configure(script_, options);
        // A run for a test fails on drawing that is likely a mistake.
        script_.setStrict(testRun_);
        script_.setProfile(options.profile);
        script_.setDebug(options.debug);
        if (options.debugIO != nullptr) script_.setDebugIO(options.debugIO);
#ifdef LUCERNA_DAP
        if (options.debugIO != nullptr) debugged = &script_;
#endif
        if (options.print) script_.setPrinter(options.print);
        script_.setGamesAdder([this] { askForGame(window_.window); });
        script_.setGames(gamesThere, [] {
            std::u8string folder = gamesFolder().u8string();
            return std::string(reinterpret_cast<const char *>(folder.data()), folder.size());
        }());
        // Everything the game is made of comes through one reader.
        script_.setReader(scriptReader(read_));
        script_.setSoundPlayer([this](const std::string &file, double volume) { audio_.play(file, volume); });
        script_.setSoundLooper(
            [this](const std::string &file, double volume, double fade) { audio_.loop(file, volume, fade); });
        // The game's files go into the user's folder for it, named after
        // the game (games/avernus or avernus.lucerna: .../Lucerna/avernus).
        store_ = proof_ ? replay.store : options.store;
        if (store_.empty() && !source.launcher) store_ = userFolder(source.name);
        if (!store_.empty()) script_.setStoreDir(store_);
        if (proof_) {
            script_.setEntropySeed(proof_->entropy);
        } else if (options.monkey) {
            script_.setEntropySeed(*options.monkey);  // The same seed, the same run.
            monkey_.emplace(*options.monkey);
        } else if (options.frames >= 0) {
            // A run counted in frames is a check: chance falls the same
            // way every time, so what it shows and runs can be held to.
            script_.setEntropySeed(0);
        }
        // The black box of this run; a proof played again is not recorded.
        // If the program crashed the last time, the game shows that first,
        // so that its proof can be saved from a phone too.
        if (!proof_ && !store_.empty() && !source.launcher) box_.begin(store_, source.name, script_);
        failedBefore_ = !box_.crash().empty();  // (The crash's proof is kept already.)
        // Where the grid is shown: the script may ask as it loads.
        display_.platform = SDL_GetPlatform();
        for (char &c : display_.platform) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        int touches = 0;
        if (SDL_TouchID *devices = SDL_GetTouchDevices(&touches)) SDL_free(devices);
        display_.touch = touches > 0;
        view_.measure();
        given_ = shownOn();
        if (proof_ && !proof_->tape.empty() && proof_->tape[0].rfind("display ", 0) == 0) {
            tape::feed(script_, proof_->tape[taped_++]);
        } else {
            give(tape::display(given_));
        }
        // A proof has the keyboard it was made on, on its tape.
        laid_ = proof_ ? Keys{} : keysLaidOut();
        if (!laid_.empty()) give(tape::keys(laid_));
        if (source.refusal.empty()) {
            script_.load(source.main);
            if (!box_.crash().empty()) script_.fail("The last time the game ran, it ended so:\n" + box_.crash());
        } else {
            grid.resize(60, 34);
            script_.fail(source.refusal);
        }
        shown_ = script_.config();
        apply(shown_);
        // Controllers: all that are plugged in play as one. A game is played
        // without one too, so having none of that is no error.
        SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        last_ = start_ = looked_ = SDL_GetTicksNS();
        // A game of a folder is loaded again when one of its scripts
        // changes, as with F5: looked at twice a second.
        if (!source.folder.empty()) loaded_ = newestScript(source.folder);
    }

    // Plays frames until the game ends, the window is closed or [frame]
    // comes to the last one asked for.
    void play(long &frame, Screens &screens) {
        for (; running_ && frame != options_.frames; frame++) {
            // A proof plays its tape; the user's input waits until it ends.
            bool replaying = proof_ && taped_ < proof_->tape.size();
            events(replaying);
            Uint64 now = SDL_GetTicksNS();
            if (!source_.folder.empty() && options_.frames < 0 && now - looked_ > 500'000'000) {
                looked_ = now;
                if (std::filesystem::file_time_type newest = newestScript(source_.folder); newest > loaded_) {
                    loaded_ = newest;
                    reload();
                }
            }
            double seconds = static_cast<double>(now - last_) / 1e9;
            last_ = now;
            view_.measure();
            if (replaying) {
                taped();
            } else {
                live(seconds);
            }
            audio_.update();
            // A game a monkey plays never ends: it is started again, as if
            // the program were opened anew.
            if (monkey_ && script_.quitRequested() && !script_.failed()) give(tape::restart());
            if (script_.quitRequested() || !script_.runRequested().empty()) running_ = false;
            if (script_.config() != shown_) {
                shown_ = script_.config();
                apply(shown_);
            }
            failure();
            screens.frame(frame, grid_);
            if (!options_.picture.empty() && (frame + 1 == options_.frames || !running_)) view_.keepNext(options_.picture.string());
            if (!view_.draw(grid_, script_.animations(), script_.letters(), script_.scene(), static_cast<double>(SDL_GetTicksNS() - start_) / 1e9)) {
                std::cerr << view_.error() << "\n";
                status_ = 1;
                running_ = false;
                closed_ = true;
            }
        }
        // The game is left: it saves what it must not lose. (A test run
        // leaves nothing behind.)
        if (!testRun_) script_.closing();
        box_.end();
        // A test run fails when the script does.
        if (testRun_ && script_.failed()) status_ = 1;
    }

    bool closed() const { return closed_; }
    int status() const { return status_; }
    bool testRun() const { return testRun_; }
    // The game asked for with games.run, if any.
    const std::string &runRequested() const { return script_.runRequested(); }
    // Whether a proof's tape was played to its end, and where it stands.
    std::size_t tapedTo() const { return taped_; }

   private:
    // Everything the script is given goes through here: recorded, then fed.
    void give(const std::string &line) {
        box_.give(line);
        tape::feed(script_, line);
    }
    void send(const std::vector<PointerEvent> &events) {
        for (const PointerEvent &event : events) give(tape::pointer(event));
    }
    void press(const std::vector<std::string> &keys) {
        if (script_.failed()) return;
        for (const std::string &name : keys) give(tape::key(name));
    }
    // The kind of the controller that pressed last is told before its keys.
    void pressFrom(SDL_JoystickID which, const std::vector<std::string> &keys) {
        if (keys.empty()) return;
        if (const char *now = padKind(which); kind_ != now) {
            kind_ = now;
            press({kind_});
        }
        press(keys);
    }
    // F5, or a script of the game changed: the scripts again, going on
    // from what the game kept (Script::reload).
    void reload() {
        give(tape::reload());
        // Try the font and tiles again, which may have been fixed too.
        if (fontFailed_) apply(script_.config());
    }
    // What the error screen's buttons and keys do.
    void act(const std::string &action) {
        if (action == "reload") {
            reload();
        } else if (action == "save" && !box_.proof().empty()) {
            askWhereToSave(window_.window, box_.proof());
        } else if (action == "quit") {
            running_ = false;
        }
    }
    const Display &shownOn() {
        display_.width = view_.width();
        display_.height = view_.height();
        float density = SDL_GetWindowDisplayScale(window_.window);
        display_.density = density > 0 ? density : 1;
        return display_;
    }

    // Shows the font, the tiles and the size of grid the script asked
    // for; the built-in font if its own cannot be read, and no tiles if
    // they cannot.
    void apply(const ScreenConfig &config) {
        std::string failure;
        Sheet looks = loadLooks(read_, config, builtin_, failure);
        fontFailed_ = !failure.empty();
        if (fontFailed_) script_.fail(failure);
        view_.setFont(std::move(looks.font));
        view_.setTiles(std::move(looks.tiles));
        applyConfig(window_.window, config, view_.unit());
    }

    // What the system tells of since the last frame: of it, the game is
    // given what a player did; while a proof plays, that waits.
    void events(bool replaying) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running_ = false;
                    closed_ = true;
                    break;
                case SDL_EVENT_DID_ENTER_FOREGROUND:
                    last_ = SDL_GetTicksNS();  // The time it was away is no frame's.
                    break;
                default:
                    if (!replaying) played(event);
            }
        }
    }
    void played(SDL_Event &event) {
        switch (event.type) {
            case SDL_EVENT_WILL_ENTER_BACKGROUND:
            case SDL_EVENT_TERMINATING:
                // A phone may end a program it put away without a word:
                // the game keeps what it must now.
                if (!script_.failed()) give(tape::away());
                break;
            case SDL_EVENT_KEY_DOWN:
                keyDown(event.key);
                break;
            case SDL_EVENT_KEYMAP_CHANGED:
                if (Keys now = keysLaidOut(); now != laid_) {
                    laid_ = now;
                    give(tape::keys(laid_));
                }
                break;
            case SDL_EVENT_GAMEPAD_ADDED:
                SDL_OpenGamepad(event.gdevice.which);
                break;
            case SDL_EVENT_GAMEPAD_REMOVED:
                if (SDL_Gamepad *gone = SDL_GetGamepadFromID(event.gdevice.which)) SDL_CloseGamepad(gone);
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
                if (auto button = padButton(event.gbutton.button)) pressFrom(event.gbutton.which, pad_.button(*button, event.gbutton.down));
                break;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                if (auto axis = padAxis(event.gaxis.axis)) pressFrom(event.gaxis.which, pad_.axis(*axis, event.gaxis.value / 32767.0));
                break;
            case SDL_EVENT_MOUSE_MOTION:
                SDL_ConvertEventToRenderCoordinates(window_.renderer, &event);
                mouseMotion(event.motion);
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                wheel_ += event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event.wheel.y : event.wheel.y;
                turned(static_cast<int>(std::exchange(wheel_, wheel_ - std::trunc(wheel_))));
                break;
            case SDL_EVENT_FINGER_DOWN:
            case SDL_EVENT_FINGER_MOTION:
            case SDL_EVENT_FINGER_UP:
            case SDL_EVENT_FINGER_CANCELED:
                SDL_ConvertEventToRenderCoordinates(window_.renderer, &event);
                finger(event.tfinger);
                break;
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                send(pointer_.move(std::nullopt));
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                SDL_ConvertEventToRenderCoordinates(window_.renderer, &event);
                mouseButton(event.button);
                break;
            default:
                break;
        }
    }
    void keyDown(const SDL_KeyboardEvent &key) {
        if (key.key == SDLK_F5) {
            reload();
        } else if (script_.failed()) {
            if (key.key == SDLK_ESCAPE || key.key == SDLK_AC_BACK) act("quit");
            if (key.key == SDLK_S) act("save");
        } else if (!isModifier(key.key)) {
            give(tape::key(keyName(key)));
        }
    }
    // The wheel turned up so many times, or down below 0: a key each time.
    void turned(int times) {
        if (script_.failed()) return;
        for (int i = 0; i < std::abs(times); i++) give(tape::key(times > 0 ? "mouse_wheel_up" : "mouse_wheel_down"));
    }
    void slid(double x, double y) {
        if ((x != 0 || y != 0) && !script_.failed()) give(tape::slide(x, y));
    }
    void mouseMotion(const SDL_MouseMotionEvent &mouse) {
        // (SDL makes a mouse of the first finger.)
        bool touch = mouse.which == SDL_TOUCH_MOUSEID;
        if (touch && fingers_.two()) return;
        send(pointer_.move(view_.cellAt(mouse.x, mouse.y)));
        // What a mouse drags moves with it, where the script has it so; a
        // finger's drag is a swipe, and it takes two to slide.
        auto [x, y] = view_.placeAt(mouse.x, mouse.y);
        if (!touch && pointer_.dragging() && script_.slides()) slid(x - slideX_, y - slideY_);
        if (pointer_.dragging() || (mouse.state & SDL_BUTTON_LMASK) == 0) {
            slideX_ = x;
            slideY_ = y;
        }
    }
    void finger(const SDL_TouchFingerEvent &touch) {
        auto [x, y] = view_.placeAt(touch.x, touch.y);
        if (touch.type == SDL_EVENT_FINGER_DOWN) {
            fingers_.down(touch.fingerID, x, y);
            if (fingers_.two()) pointer_.drop();
        } else if (touch.type == SDL_EVENT_FINGER_MOTION) {
            Fingers::Done done = fingers_.move(touch.fingerID, x, y);
            slid(done.x, done.y);
            turned(done.nearer);
        } else {
            fingers_.up(touch.fingerID);
        }
    }
    void mouseButton(const SDL_MouseButtonEvent &mouse) {
        auto cell = view_.cellAt(mouse.x, mouse.y);
        // A finger is a left button that is gone once it is up.
        bool finger = mouse.which == SDL_TOUCH_MOUSEID;
        if (finger) display_.touch = true;
        if (script_.failed()) {
            if (cell && !mouse.down) letGoOnError(cell->first, cell->second);
            return;
        }
        const char *button = mouse.button == SDL_BUTTON_LEFT     ? "left"
                             : mouse.button == SDL_BUTTON_RIGHT  ? "right"
                             : mouse.button == SDL_BUTTON_MIDDLE ? "middle"
                                                                 : nullptr;
        if (button == nullptr) return;
        if (!finger && pointer_.dragging() && script_.slides()) pointer_.drop();
        if (finger && fingers_.two() && mouse.down) return;
        send(mouse.down ? pointer_.down(cell, button) : pointer_.up(cell, button, finger));
    }
    // The error screen's buttons answer on letting go.
    void letGoOnError(int x, int y) {
        for (const ErrorButton &b : buttons_) {
            if (x >= b.from && x < b.to && y >= b.top && y < b.bottom) {
                act(b.action);
                return;
            }
        }
    }

    // A frame of a proof: the lines of its tape up to its next frame,
    // which updates and draws.
    void taped() {
        while (taped_ < proof_->tape.size()) {
            const std::string &line = proof_->tape[taped_++];
            tape::feed(script_, line);
            if (line.rfind("frame ", 0) == 0) break;
        }
        // A game that quit under the monkey began again at the end of that frame.
        if (taped_ < proof_->tape.size() && proof_->tape[taped_] == tape::restart()) tape::feed(script_, proof_->tape[taped_++]);
        if (taped_ >= proof_->tape.size() && options_.proofOnly) running_ = false;
    }

    // A frame of the player's, or of a monkey: what the pointer and the
    // controllers did in its time, then the frame itself.
    void live(double seconds) {
        send(pointer_.tick(seconds));
        press(pad_.tick(seconds));
        if (Display now = shownOn(); !(now == given_)) {
            given_ = now;
            give(tape::display(now));
        }
#ifdef LUCERNA_DAP
        // The editor's console; the game ends when the editor goes.
        if (options_.debugIO != nullptr && !script_.console(runConsole)) {
            running_ = false;
            closed_ = true;
        }
#endif
        if (monkey_ && !script_.failed()) {
            Monkey::Offers offers = script_.offers() ? Monkey::Offers([this] { return script_.offered(); }) : nullptr;
            for (const std::string &line : monkey_->frame(grid_.cols(), grid_.rows(), offers)) give(line);
            seconds = 1.0 / 60;  // Its frames take no time of their own.
        }
        give(tape::frame(seconds));
    }

    // A script that failed: its proof is kept, and its error shown in
    // place of the game until the scripts are loaded again.
    void failure() {
        const std::filesystem::path &proved = box_.proof();
        if (script_.failed() && !failedBefore_) {
            box_.failed(script_);
            if (testRun_ && !proved.empty()) std::cerr << "lucerna: proof kept in " << proved.string() << "\n";
        }
        // A monkey's run ends where it fails.
        if (monkey_ && script_.failed()) running_ = false;
        failedBefore_ = script_.failed();
        if (!script_.failed()) {
            failedCell_ = 0;
            return;
        }
        std::string note = proved.empty() ? "" : "Its proof is kept: " + proved.lexically_relative(store_).string();
        // The script lays the grid out no more: it takes the room there
        // is, with cells as large as they were, so that the screen is
        // whole however the window is turned or sized.
        view_.measure();
        // (Once it has been drawn: before, there is no size to keep.)
        if (failedCell_ == 0) failedCell_ = view_.cellSize();
        if (failedCell_ > 0) {
            int cols = std::max(view_.width() / failedCell_, 20);
            int rows = std::max(view_.height() / failedCell_, 8);
            if (cols != grid_.cols() || rows != grid_.rows()) grid_.resize(cols, rows);
        }
        buttons_ = showError(grid_, script_.error(), note, display_.touch);
    }

    const Options &options_;
    Window &window_;
    Grid &grid_;
    const Source &source_;
    const Font &builtin_;
    std::optional<Proof> &proof_;
    View view_;
    Script script_;
    Reader read_;
    Audio audio_;
    const bool testRun_;
    std::filesystem::path store_;
    BlackBox box_;
    std::size_t taped_ = 0;  // The proof's next line.
    std::optional<Monkey> monkey_;
    bool fontFailed_ = false;
    Display display_;
    Display given_;
    Keys laid_;
    ScreenConfig shown_;
    Pointer pointer_;
    Fingers fingers_;
    double slideX_ = 0, slideY_ = 0;  // Where the mouse last was, or went down.
    float wheel_ = 0;                 // How far the wheel turned, short of a whole turn.
    Pad pad_;
    std::string kind_;  // The kind of the controller that pressed last.
    Uint64 last_ = 0;
    Uint64 start_ = 0;
    Uint64 looked_ = 0;
    std::filesystem::file_time_type loaded_{};
    bool running_ = true;
    bool closed_ = false;  // The window was closed: no game follows.
    int status_ = 0;
    std::vector<ErrorButton> buttons_;  // Of the error screen, while it shows.
    bool failedBefore_ = false;
    int failedCell_ = 0;  // The side of a cell of the error screen, in pixels: 0 with no error shown.
};

}  // namespace

// Runs the game [options] name, and the games it runs after it, until the
// window is closed; gives the code the program ends with.
int play(const Options &options) {
    Source source;
    if (!findSource(options, options.named, source)) return 1;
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

    Window window;
    if (!window.open()) return 1;
    // A proof's frames carry their own times, and so do a monkey's, so
    // they run as fast as they can.
    SDL_SetRenderVSync(window.renderer, options.proofOnly || options.monkey ? 0 : 1);

    Replay replay;
    if (!replay.open(options)) return 1;

    Grid grid;
    int status = 0;
    long frame = 0;
    Screens screens(options.screens);
    bool tested = false;
    // One game after another: the launcher runs the game chosen in it, and
    // a game it ran comes back to it when it quits.
    bool launched = false;  // Whether the game running was chosen in the launcher.
    for (bool more = true; more;) {
        more = false;
        std::string error;
        std::optional<Font> builtin = builtinFont(error);
        if (!builtin) {
            std::cerr << error << "\n";
            return 1;
        }
        std::string asked;
        bool closed = false;
        {
            Run run(options, window, grid, source, *builtin, replay);
            run.play(frame, screens);
            status = std::max(status, run.status());
            tested = tested || run.testRun();
            if (options.proofOnly && run.tapedTo() < replay.proof->tape.size()) {
                std::cerr << "lucerna: the proof stopped at line " << run.tapedTo() << " of its tape\n";
                status = 1;
            }
            asked = run.runRequested();
            closed = run.closed();
        }
        if (options.proofOnly) break;
        replay.proof.reset();  // Played: what comes after it is the user's.
        if (closed || frame == options.frames) break;
        if (!asked.empty()) {
            // The game chosen; one that cannot be read leaves the launcher up.
            std::string failure;
            Source chosen;
            if (fromFile(std::filesystem::path(std::u8string(asked.begin(), asked.end())), chosen, failure)) {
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

    if (tested) std::cout << "lucerna: " << frame << " frames, screens " << screens.all() << "\n";
    return status;
}

}  // namespace lucerna
