// The Lucerna program: an SDL3 window that runs a game written in Nox.
//
//   lucerna [game] [--frames N] [--store DIR]
//   lucerna pack FOLDER [FILE.lucerna]
//   lucerna fuse FILE.lucerna PROGRAM
//
// The game is a folder with main.nox in it, that main.nox itself, or a
// package (pack.hpp); with none named, the package fused to the program
// if it has one, else main.nox where the program is started.
//
// F5 loads the game's scripts again; when a script fails, its error is
// shown in the window until then.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../core/grid.hpp"
#include "../core/pad.hpp"
#include "../core/pointer.hpp"
#include "../core/utf8.hpp"
#include "../pack/pack.hpp"
#include "../script/library.hpp"
#include "../script/script.hpp"
#include "audio.hpp"
#include "files.hpp"
#include "fonts.hpp"
#include "icon.hpp"
#include "view.hpp"

#ifdef LUCERNA_DAP
extern "C" {
#include "dap.h"
#include "test.h"
}
#endif

namespace {

using namespace lucerna;

// About a second of script work in one callback before it is stopped.
constexpr long kStepLimit = 100'000'000;

struct Options {
    std::filesystem::path main = "main.nox";
    bool named = false;              // Whether a game was named at all.
    long frames = -1;                // Quit after this many frames; -1: never.
    bool profile = false;            // Tell where the scripts' time went.
    bool debug = false;              // Run the scripts in the debugger.
    std::filesystem::path coverage;  // Write the lines that ran there; empty: don't.
    const NoxDebugIO *debugIO = nullptr;          // An editor's debugger (--dap); none: debug's.
    std::function<void(const char *)> print;      // Where the scripts print; none: standard output.
    std::filesystem::path store;     // Where the game keeps its files; empty: the user's.
    std::string fontPicture;         // Write the built-in font there and quit.
};

bool parseArgs(int argc, char **argv, Options &options) {
    bool haveMain = false;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--frames" && i + 1 < argc) {
            options.frames = std::strtol(argv[++i], nullptr, 10);
        } else if (arg == "--profile") {
            options.profile = true;
        } else if (arg == "--coverage" && i + 1 < argc) {
            options.coverage = argv[++i];
        } else if (arg == "--debug") {
            options.debug = true;
        } else if (arg == "--store" && i + 1 < argc) {
            options.store = argv[++i];
        } else if (arg == "--font-picture" && i + 1 < argc) {
            options.fontPicture = argv[++i];
        } else if (!arg.empty() && arg[0] != '-' && !haveMain) {
            options.main = arg;
            options.named = true;
            haveMain = true;
        } else {
            return false;
        }
    }
    return true;
}

bool isModifier(SDL_Keycode key) {
    switch (key) {
        case SDLK_LSHIFT:
        case SDLK_RSHIFT:
        case SDLK_LCTRL:
        case SDLK_RCTRL:
        case SDLK_LALT:
        case SDLK_RALT:
        case SDLK_LGUI:
        case SDLK_RGUI:
        case SDLK_CAPSLOCK:
        case SDLK_MODE:
            return true;
        default:
            return false;
    }
}

// The name a script gets for a key: SDL's name in lower case with spaces
// as underscores ("a", "up", "keypad_8", "f1"), "enter" for Return, and
// "ctrl+", "alt+" and "shift+" in front while those are held.
std::string keyName(const SDL_KeyboardEvent &event) {
    std::string name = SDL_GetKeyName(event.key);
    for (char &c : name) {
        c = c == ' ' ? '_' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (name == "return") name = "enter";
    // Android's back button goes back, as escape does.
    if (event.key == SDLK_AC_BACK) name = "escape";
    std::string prefix;
    if (event.mod & SDL_KMOD_CTRL) prefix += "ctrl+";
    if (event.mod & SDL_KMOD_ALT) prefix += "alt+";
    if (event.mod & SDL_KMOD_SHIFT) prefix += "shift+";
    return prefix + name;
}

// Fills the grid with the script's error, a line of it per row.
void showError(Grid &grid, const std::string &error) {
    Color red = Color::fromHex(0xff6060);
    Color text = Color::fromHex(0xe0e0e0);
    grid.clear(Color::fromHex(0x200808));
    grid.print(1, 1, decodeUtf8("The script failed. F5: load it again, Escape: quit."), red);
    int row = 3;
    std::size_t start = 0;
    while (start < error.size() && row < grid.rows()) {
        std::size_t end = error.find('\n', start);
        if (end == std::string::npos) end = error.size();
        std::u32string line = decodeUtf8(std::string_view(error).substr(start, end - start));
        // Wrap what does not fit.
        std::size_t width = static_cast<std::size_t>(std::max(grid.cols() - 2, 1));
        for (std::size_t at = 0; at < line.size() || at == 0; at += width) {
            if (row >= grid.rows()) break;
            grid.print(1, row++, std::u32string_view(line).substr(at, width), text);
            if (line.empty()) break;
        }
        start = end + 1;
    }
}

// SDL's buttons and axes of a controller as Pad's, those it has.
std::optional<Pad::Button> padButton(Uint8 button) {
    switch (button) {
        case SDL_GAMEPAD_BUTTON_SOUTH:
            return Pad::Button::A;
        case SDL_GAMEPAD_BUTTON_EAST:
            return Pad::Button::B;
        case SDL_GAMEPAD_BUTTON_WEST:
            return Pad::Button::X;
        case SDL_GAMEPAD_BUTTON_NORTH:
            return Pad::Button::Y;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
            return Pad::Button::Lb;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
            return Pad::Button::Rb;
        case SDL_GAMEPAD_BUTTON_START:
            return Pad::Button::Start;
        case SDL_GAMEPAD_BUTTON_BACK:
            return Pad::Button::View;
        case SDL_GAMEPAD_BUTTON_LEFT_STICK:
            return Pad::Button::Ls;
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
            return Pad::Button::Rs;
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
            return Pad::Button::Up;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
            return Pad::Button::Down;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            return Pad::Button::Left;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            return Pad::Button::Right;
        default:
            return std::nullopt;
    }
}

// What a controller's buttons are marked with, for a game that shows them:
// the key a controller presses when it is another kind than the last.
const char *padKind(SDL_JoystickID which) {
    switch (SDL_GetGamepadTypeForID(which)) {
        case SDL_GAMEPAD_TYPE_PS3:
        case SDL_GAMEPAD_TYPE_PS4:
        case SDL_GAMEPAD_TYPE_PS5:
            return "pad_kind_playstation";
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
            return "pad_kind_nintendo";
        default:
            return "pad_kind_xbox";
    }
}

std::optional<Pad::Axis> padAxis(Uint8 axis) {
    switch (axis) {
        case SDL_GAMEPAD_AXIS_LEFTX:
            return Pad::Axis::LeftX;
        case SDL_GAMEPAD_AXIS_LEFTY:
            return Pad::Axis::LeftY;
        case SDL_GAMEPAD_AXIS_RIGHTX:
            return Pad::Axis::RightX;
        case SDL_GAMEPAD_AXIS_RIGHTY:
            return Pad::Axis::RightY;
        case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:
            return Pad::Axis::Lt;
        case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER:
            return Pad::Axis::Rt;
        default:
            return std::nullopt;
    }
}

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

}  // namespace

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

constexpr const char *kUsage =
    "usage: lucerna [game] [--frames N] [--store DIR] [--profile] [--coverage FILE] [--debug]\n"
    "       lucerna --dap\n"
    "       lucerna --test FILE[:NAME]...\n"
    "       lucerna pack FOLDER [FILE.lucerna]\n"
    "       lucerna fuse FILE.lucerna PROGRAM\n"
    "       lucerna check GAME\n"
    "       lucerna --font-picture FILE.png\n"
    "A game is a folder with main.nox in it, or a package of one.\n";

// lucerna pack FOLDER [FILE]: the game of a folder as one file.
int pack(int argc, char **argv) {
    if (argc < 3 || argc > 4) {
        std::cerr << kUsage;
        return 2;
    }
    std::filesystem::path folder = argv[2];
    std::filesystem::path out;
    if (argc == 4) {
        out = argv[3];
    } else {
        out = std::filesystem::absolute(folder / "").parent_path().filename();
        out += kPackageExtension;
    }
    std::string bytes;
    std::string error;
    if (!packFolder(folder, LUCERNA_VERSION, bytes, error)) {
        std::cerr << "lucerna pack: " << error << "\n";
        return 1;
    }
    if (!writeWhole(out, bytes)) {
        std::cerr << "lucerna pack: cannot write " << out.string() << "\n";
        return 1;
    }
    std::cout << out.string() << ": " << bytes.size() << " bytes\n";
    return 0;
}

// lucerna fuse FILE PROGRAM: a copy of this program that is the game.
int fuse(int argc, char **argv) {
    if (argc != 4) {
        std::cerr << kUsage;
        return 2;
    }
    std::string package;
    std::string error;
    if (!readWhole(argv[2], package) || !Package::open(package, error)) {
        std::cerr << "lucerna fuse: " << argv[2] << ": " << (error.empty() ? "cannot read it" : error) << "\n";
        return 1;
    }
    std::string program;
    std::filesystem::path own = ownProgram();
    if (own.empty() || !readWhole(own, program)) {
        std::cerr << "lucerna fuse: cannot read the program itself\n";
        return 1;
    }
    std::filesystem::path out = argv[3];
    if (!writeWhole(out, fused(program, package))) {
        std::cerr << "lucerna fuse: cannot write " << out.string() << "\n";
        return 1;
    }
    // As the program itself may be run, so may its copy.
    std::error_code failed;
    std::filesystem::permissions(out, std::filesystem::status(own, failed).permissions(), failed);
    std::cout << out.string() << "\n";
    return 0;
}

// What the game is read from, once the arguments are known: its reader,
// its main script as the reader names it, and the name of the game (the
// folder its own files are kept in is called after it).
struct Source {
    Reader read;
    std::filesystem::path main;
    std::string name;
    bool launcher = false;         // The engine's own screen of games.
    std::string refusal;           // Why the game is not run, if it is not.
    std::filesystem::path folder;  // A game read from a folder: watched for changes.
};

// The source's reader as the script reads: by paths.
Script::FileReader scriptReader(Reader read) {
    return [read](const std::filesystem::path &path, std::string &out) {
        std::u8string name = path.generic_u8string();
        return read(std::string(reinterpret_cast<const char *>(name.c_str())), out);
    };
}

// When a script of the game in [folder] (or a folder in it) last changed.
std::filesystem::file_time_type newestScript(const std::filesystem::path &folder) {
    std::filesystem::file_time_type newest{};
    std::error_code failed;
    for (std::filesystem::recursive_directory_iterator it(folder, failed), end; !failed && it != end; it.increment(failed)) {
        if (it->path().extension() != ".nox") continue;
        std::filesystem::file_time_type time = it->last_write_time(failed);
        if (!failed && time > newest) newest = time;
    }
    return newest;
}

// A package as a source; false and an error if the bytes are none.
bool fromPackage(std::string bytes, const std::string &name, Source &source, std::string &error) {
    std::optional<Package> package = Package::open(std::move(bytes), error);
    if (!package) return false;
    source.read = [package = *package](const std::string &file, std::string &out) { return package.read(file, out); };
    source.main = "main.nox";
    const PackageInfo &info = package->info();
    source.name = info.name.empty() ? name : info.name;
    // A package of a later engine may ask for what this one has not got.
    if (laterVersion(info.engine, LUCERNA_VERSION)) {
        source.refusal = "This game was made for Lucerna " + info.engine + ", and this is Lucerna " LUCERNA_VERSION ". Get the newer Lucerna to play it.";
    }
    return true;
}

// A package of the disk as a source.
bool fromFile(const std::filesystem::path &file, Source &source, std::string &error) {
    // (Through SDL, which finds a file of an Android package too.)
    std::string bytes;
    std::u8string name = file.generic_u8string();
    if (!diskReader()(std::string(reinterpret_cast<const char *>(name.data()), name.size()), bytes)) {
        error = "cannot read " + file.string();
        return false;
    }
    if (!fromPackage(std::move(bytes), file.stem().string(), source, error)) {
        error = file.string() + ": " + error;
        return false;
    }
    return true;
}

// The engine's own first screen (lib/launcher.nox), which offers the
// games there are.
Source launcher() {
    Source source;
    source.read = [](const std::string &file, std::string &out) {
        if (file != "main.nox") return false;
        for (const LibraryModule *module = kLibrary; module->name != nullptr; module++) {
            if (std::string(module->name) == "launcher") {
                out = module->source;
                return true;
            }
        }
        return false;
    };
    source.main = "main.nox";
    source.name = "launcher";
    source.launcher = true;
    return source;
}

// Where a user puts games for the launcher. Empty if there is none.
std::filesystem::path gamesFolder() { return userFolder("games"); }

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

void askForGame(SDL_Window *window) {
    static const SDL_DialogFileFilter filters[] = {{"Lucerna games", "lucerna"}, {"All files", "*"}};
    SDL_ShowOpenFileDialog(addChosen, nullptr, window, filters, 2, nullptr, true);
}

// What a package of the disk is called: its title, else its name, else its
// file's. Read once for a file as it is (its size and time), since the
// list is asked for again and again.
std::string titleOf(const std::filesystem::path &file) {
    struct Known {
        std::uintmax_t size;
        std::filesystem::file_time_type time;
        std::string title;
    };
    static std::map<std::filesystem::path, Known> known;
    std::error_code failed;
    std::uintmax_t size = std::filesystem::file_size(file, failed);
    std::filesystem::file_time_type time = std::filesystem::last_write_time(file, failed);
    auto found = known.find(file);
    if (found != known.end() && found->second.size == size && found->second.time == time) return found->second.title;
    std::u8string stem = file.stem().u8string();
    std::string title(reinterpret_cast<const char *>(stem.data()), stem.size());
    std::string bytes;
    std::string error;
    if (readWhole(file, bytes)) {
        if (std::optional<Package> package = Package::open(std::move(bytes), error)) {
            const PackageInfo &info = package->info();
            if (!info.title.empty()) {
                title = info.title;
            } else if (!info.name.empty()) {
                title = info.name;
            }
        }
    }
    known[file] = {size, time, title};
    return title;
}

// The packages there are: beside the program, where it was started, and
// in the user's folder of games. Of two files of one name, the first found.
std::vector<Script::GameFile> gamesThere() {
    std::vector<std::filesystem::path> folders;
    std::error_code failed;
    if (std::filesystem::path own = ownProgram(); !own.empty()) folders.push_back(own.parent_path());
    folders.push_back(std::filesystem::current_path(failed));
    folders.push_back(gamesFolder());
    folders.push_back(sharedFolder());
    std::vector<Script::GameFile> games;
    std::vector<std::filesystem::path> stems;
    for (const std::filesystem::path &folder : folders) {
        if (folder.empty()) continue;
        for (std::filesystem::directory_iterator it(folder, failed), end; !failed && it != end; it.increment(failed)) {
            if (it->path().extension() != kPackageExtension || !it->is_regular_file(failed)) continue;
            if (std::find(stems.begin(), stems.end(), it->path().stem()) != stems.end()) continue;
            stems.push_back(it->path().stem());
            std::filesystem::path file = std::filesystem::absolute(it->path(), failed);
            std::u8string whole = file.u8string();
            games.push_back({titleOf(file), std::string(reinterpret_cast<const char *>(whole.data()), whole.size())});
        }
    }
    std::sort(games.begin(), games.end(),
              [](const Script::GameFile &a, const Script::GameFile &b) { return a.name < b.name; });
    return games;
}

bool findSource(const Options &options, bool named, Source &source, std::string &error) {
    std::error_code failed;
    if (!named) {
        // The game fused to the program is the program.
        std::filesystem::path own = ownProgram();
        if (!own.empty()) {
            if (std::optional<std::string> bytes = fusedPackage(own)) {
                return fromPackage(std::move(*bytes), own.stem().string(), source, error);
            }
        }
    }
    std::filesystem::path main = options.main;
    if (std::filesystem::is_directory(main, failed)) main /= "main.nox";
    if (main.extension() == kPackageExtension) return fromFile(main, source, error);
    // No game named and none here: the games there are, to choose from.
    if (!named && !std::filesystem::exists(main, failed)) {
        source = launcher();
        return true;
    }
    source.read = diskReader();
    source.main = main;
    source.name = std::filesystem::absolute(main).parent_path().filename().string();
    source.folder = std::filesystem::absolute(main).parent_path();
    return true;
}

// lucerna check GAME: the mistakes of a game's scripts that can be found
// without running them, with the engine's modules there as when it runs.
int check(int argc, char **argv) {
    if (argc != 3) {
        std::cerr << kUsage;
        return 2;
    }
    Options options;
    options.main = argv[2];
    Source source;
    std::string error;
    if (!findSource(options, true, source, error)) {
        std::cerr << "lucerna check: " << error << "\n";
        return 1;
    }
    Grid grid;
    Script script(grid);
    script.setReader(scriptReader(source.read));
    // What it finds is written as it is found.
    return script.check(source.main) ? 0 : 1;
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
    SDL_SetRenderVSync(renderer, 1);
    setIcon(window);

    Grid grid;
    int status = 0;
    // One game after another: the launcher runs the game chosen in it, and
    // a game it ran comes back to it when it quits.
    bool launched = false;  // Whether the game running was chosen in the launcher.
    bool more = true;
    long frame = 0;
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
        script.setProfile(options.profile);
        script.setCoverage(options.coverage);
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
        if (!options.store.empty()) {
            script.setStoreDir(options.store);
        } else if (!source.launcher) {
            if (std::filesystem::path folder = userFolder(source.name); !folder.empty()) script.setStoreDir(folder);
        }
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
        script.setDisplay(shownOn());
        if (source.refusal.empty()) {
            script.load(source.main);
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
                        script.hover(e.x, e.y);
                        break;
                    case PointerEvent::Kind::Leave:
                        script.leave();
                        break;
                    case PointerEvent::Kind::Click:
                        script.click(e.x, e.y, e.button);
                        break;
                    case PointerEvent::Kind::Hold:
                        script.hold(e.x, e.y);
                        break;
                    case PointerEvent::Kind::Drag:
                        script.drag(e.fromX, e.fromY, e.x, e.y);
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
            for (const std::string &name : keys) script.key(name);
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
            script.reload();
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
        for (; running && frame != options.frames; frame++) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    running = false;
                    closed = true;
                } else if (event.type == SDL_EVENT_KEY_DOWN) {
                    if (event.key.key == SDLK_F5) {
                        reload();
                    } else if (script.failed()) {
                        if (event.key.key == SDLK_ESCAPE || event.key.key == SDLK_AC_BACK) running = false;
                    } else if (!isModifier(event.key.key)) {
                        script.key(keyName(event.key));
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
                    if (button != nullptr && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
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
            send(pointer.tick(seconds));
            press(pad.tick(seconds));
            view.measure();
            script.setDisplay(shownOn());
#ifdef LUCERNA_DAP
            // The editor's console; the game ends when the editor goes.
            if (options.debugIO != nullptr && !script.console(runConsole)) {
                running = false;
                closed = true;
            }
#endif
            script.update(seconds);
            script.draw();
            audio.update();
            if (script.quitRequested() || !script.runRequested().empty()) running = false;

            if (script.config() != shown) {
                shown = script.config();
                apply(shown);
            }
            if (script.failed()) showError(grid, script.error());
            if (!view.draw(grid, script.animations(), static_cast<double>(SDL_GetTicksNS() - start) / 1e9)) {
                std::cerr << view.error() << "\n";
                status = 1;
                running = false;
                closed = true;
            }
        }
        // The game is left: it saves what it must not lose. (A test run
        // leaves nothing behind.)
        if (options.frames < 0) script.closing();
        // A test run (--frames) fails when the script does.
        if (options.frames >= 0 && script.failed()) status = 1;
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

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}

#ifdef LUCERNA_DAP
// The editor's debugger (Nox's debug adapter, cli/dap.c): the game it
// launches is played as ever, its scripts in the debugger, what they print
// in the editor's console. Standard output is the editor's.
int runForEditor(const char *program, char **, int, const NoxDebugIO *io, DapPrintFn print, void *printData,
                 void *) {
    Options options;
    options.main = program;
    options.named = true;
    options.debugIO = io;
    options.print = [print, printData](const char *text) { print(text, printData); };
    return play(options);
}

// The tests of an editor or a terminal (Nox's test runner, cli/test.c):
// each file's VM is made as a game's is, so the engine's modules are there.
struct Tested {
    Grid grid;
    Script script{grid};
};

NoxVM *openForTest(const char *file, NoxWriteFn write, NoxErrorFn error, void *data) {
    auto &tested = *static_cast<std::unique_ptr<Tested> *>(data);
    tested = std::make_unique<Tested>();
    NoxVM *vm = tested->script.prepare(std::filesystem::path(std::u8string(file, file + std::strlen(file))));
    tested->script.setErrorHook([vm, error](int type, const char *chunk, int line, const char *message) {
        error(vm, static_cast<NoxErrorType>(type), chunk, line, message);
    });
    if (write != nullptr) tested->script.setPrinter([vm, write](const char *text) { write(vm, text); });
    return vm;
}

void closeForTest(NoxVM *, void *data) { static_cast<std::unique_ptr<Tested> *>(data)->reset(); }

std::unique_ptr<Tested> tested;
const TestRunner testRunner{openForTest, closeForTest, &tested};
#endif

int main(int argc, char **argv) {
    if (argc > 1 && std::string(argv[1]) == "check") return check(argc, argv);
    if (argc > 1 && std::string(argv[1]) == "pack") return pack(argc, argv);
    if (argc > 1 && std::string(argv[1]) == "fuse") return fuse(argc, argv);
#ifdef LUCERNA_DAP
    if (argc == 2 && std::string(argv[1]) == "--dap") {
        // Tests are debugged in VMs made as for --test; the game runs what
        // is typed in the editor's console between its frames, and goes
        // back a step there for Step Back.
        DapRunner runner{runForEditor, nullptr, &testRunner, true, backForEditor};
        return runDebugAdapter(&runner);
    }
    if (argc > 2 && std::string(argv[1]) == "--test") {
        return runTests(&testRunner, nullptr, argv + 2, argc - 2);
    }
#endif
    Options options;
    if (!parseArgs(argc, argv, options)) {
        std::cerr << kUsage;
        return 2;
    }
    return play(options);
}
