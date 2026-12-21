// The Lucerna program: an SDL3 window that runs a game written in Nox.
//
//   lucerna [game] [--frames N] [--store DIR] [--replay PROOF | --proof PROOF | --monkey SEED] [--screens FILE]
//   lucerna pack FOLDER [FILE.lucerna]
//   lucerna fuse FILE.lucerna PROGRAM
//
// The game is a folder with main.nox in it, that main.nox itself, or a
// package (pack.hpp); with none named, the package fused to the program
// if it has one, else main.nox where the program is started.
//
// F5 loads the game's scripts again; when a script fails, its error is
// shown in the window until then.
//
// Every run of a game is recorded (script/tape.hpp): a black box in the
// game's store holds what it began from and everything the game was
// given. When a script fails, that becomes a proof beside it, and the
// error screen offers to save it elsewhere. --replay plays a proof again
// and goes on from where it ends; --proof plays it to its end and quits,
// failing if the script fails (a test that holds until the bug is fixed).
// --monkey plays the game by chance (tape.hpp's Monkey) until it fails.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <random>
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
#include "../script/tape.hpp"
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
    std::filesystem::path replay;    // A proof to play again (tape.hpp).
    bool proofOnly = false;          // And quit at its end (--proof).
    std::optional<std::uint64_t> monkey;  // Played by chance from this seed (--monkey).
    std::filesystem::path screens;   // Write what each frame showed there (--screens); empty: don't.
    bool text = false;               // Play the game in words on the console (--text).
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
        } else if ((arg == "--replay" || arg == "--proof") && i + 1 < argc) {
            options.replay = argv[++i];
            options.proofOnly = arg == "--proof";
        } else if (arg == "--monkey" && i + 1 < argc) {
            options.monkey = std::strtoull(argv[++i], nullptr, 10);
        } else if (arg == "--text") {
            options.text = true;
        } else if (arg == "--screens" && i + 1 < argc) {
            options.screens = argv[++i];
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
std::string keyName(std::string name) {
    for (char &c : name) {
        c = c == ' ' ? '_' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return name == "return" ? "enter" : name;
}

std::string keyName(const SDL_KeyboardEvent &event) {
    std::string name = keyName(SDL_GetKeyName(event.key));
    // Android's back button goes back, as escape does.
    if (event.key == SDLK_AC_BACK) name = "escape";
    std::string prefix;
    if (event.mod & SDL_KMOD_CTRL) prefix += "ctrl+";
    if (event.mod & SDL_KMOD_ALT) prefix += "alt+";
    if (event.mod & SDL_KMOD_SHIFT) prefix += "shift+";
    return prefix + name;
}

// The keys of this keyboard that are not where a US keyboard has them
// (Keys): of those that write a letter, a digit or a mark, as the others
// are in one place on every keyboard.
Keys keysLaidOut() {
    Keys keys;
    auto look = [&](int from, int to) {
        for (int code = from; code <= to; code++) {
            auto scancode = static_cast<SDL_Scancode>(code);
            std::string place = keyName(SDL_GetScancodeName(scancode));
            std::string name = keyName(SDL_GetKeyName(SDL_GetKeyFromScancode(scancode, SDL_KMOD_NONE, false)));
            if (!place.empty() && !name.empty() && name != place) keys[place] = name;
        }
    };
    look(SDL_SCANCODE_A, SDL_SCANCODE_0);
    look(SDL_SCANCODE_MINUS, SDL_SCANCODE_SLASH);
    look(SDL_SCANCODE_NONUSBACKSLASH, SDL_SCANCODE_NONUSBACKSLASH);
    return keys;
}

// A button of the error screen: the cells it takes (columns from `from`
// up to `to`, rows from `top` up to `bottom`), and what it does
// ("reload", "save", "quit").
struct ErrorButton {
    int from, to, top, bottom;
    std::string action;
};

// Fills the grid with the script's error, under the buttons of what can
// be done and a note on where its proof is; gives the buttons. Whatever
// the grid is, nothing is cut: a button that has no room beside the last
// goes under it, and a line longer than the grid goes on in the next row.
// For a finger a button is three rows high, as a game's are.
std::vector<ErrorButton> showError(Grid &grid, const std::string &error, const std::string &note, bool touch) {
    Color red = Color::fromHex(0xff6060);
    Color text = Color::fromHex(0xe0e0e0);
    Color button = Color::fromHex(0x402020);
    grid.clear(Color::fromHex(0x200808));
    int row = 0;
    // A text from the row on, a line of it a row, wrapped to the grid.
    auto write = [&](const std::string &words, Color color) {
        std::size_t width = static_cast<std::size_t>(std::max(grid.cols() - 2, 1));
        std::size_t start = 0;
        while (start <= words.size() && row < grid.rows()) {
            std::size_t end = words.find('\n', start);
            if (end == std::string::npos) end = words.size();
            std::u32string line = decodeUtf8(std::string_view(words).substr(start, end - start));
            for (std::size_t at = 0; at < line.size() || at == 0; at += width) {
                if (row >= grid.rows()) break;
                grid.print(1, row++, std::u32string_view(line).substr(at, width), color);
                if (line.empty()) break;
            }
            start = end + 1;
        }
    };
    write("The script failed.", red);
    row++;
    std::vector<ErrorButton> buttons;
    int high = touch ? 3 : 1;
    int x = 1;
    for (auto [label, action] : {std::pair{" Load again (F5) ", "reload"}, std::pair{" Save the proof (S) ", "save"},
                                 std::pair{" Quit (Esc) ", "quit"}}) {
        std::u32string shown = decodeUtf8(label);
        int width = static_cast<int>(shown.size());
        if (x > 1 && x + width > grid.cols() - 1) {
            x = 1;
            row += high + 1;
        }
        for (int y = row; y < row + high; y++) grid.print(x, y, std::u32string(shown.size(), U' '), red, button);
        grid.print(x, row + high / 2, shown, red, button);
        buttons.push_back({x, x + width, row, row + high, action});
        x += width + 2;
    }
    row += high + 1;
    if (!note.empty()) {
        write(note, red);
        row++;
    }
    write(error, text);
    return buttons;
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
    "usage: lucerna [game] [--frames N] [--store DIR] [--replay PROOF | --proof PROOF | --monkey SEED] [--screens FILE] [--profile] [--coverage FILE] [--debug]\n"
    "       lucerna [game] --text [--store DIR]\n"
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
    // A game in a folder has its tests beside its main script.
    std::vector<std::filesystem::path> tests;
    std::vector<std::filesystem::path> tools;
    std::error_code failed;
    if (!source.folder.empty()) {
        for (std::filesystem::directory_iterator it(source.folder, failed), end; !failed && it != end; it.increment(failed)) {
            std::string leaf = it->path().filename().string();
            if (leaf.size() > 9 && leaf.compare(leaf.size() - 9, 9, "_test.nox") == 0) tests.push_back(it->path());
        }
        std::sort(tests.begin(), tests.end());
        // And what it runs as a text view (--text), if it has one.
        if (std::filesystem::exists(source.folder / "text.nox", failed)) tests.push_back(source.folder / "text.nox");
        for (std::filesystem::directory_iterator it(source.folder / "tools", failed), end; !failed && it != end; it.increment(failed)) {
            if (it->path().extension() == ".nox") tools.push_back(it->path());
        }
        std::sort(tools.begin(), tools.end());
    }
    // What it finds is written as it is found.
    return script.check(source.main, tests, tools) ? 0 : 1;
}

// lucerna [game] --text: the game in words. No window is opened: the
// game's text.nox runs in place of its main.nox, reads the lines typed
// (`read`) and prints what it has to say, until the script ends. What a
// line means is the game's own.
int text(const Options &options) {
    Source source;
    std::string error;
    if (!findSource(options, options.named, source, error)) {
        std::cerr << "lucerna: " << error << "\n";
        return 1;
    }
    if (source.launcher) {
        std::cerr << "lucerna: --text plays a game: name one\n";
        return 2;
    }
    consoleInUtf8();
    Grid grid;
    Script script(grid);
    script.setReader(scriptReader(source.read));
    // A line is seen as soon as it is said, also by a program that reads them.
    script.setPrinter([](const char *said) {
        std::fputs(said, stdout);
        std::fflush(stdout);
    });
    std::filesystem::path store = options.store.empty() ? userFolder(source.name) : options.store;
    if (!store.empty()) script.setStoreDir(store);
    if (!options.coverage.empty()) {
        script.setCoverage(options.coverage);
    } else if (const char *all = std::getenv("LUCERNA_COVERAGE")) {
        script.setCoverage(all, true);
    }
    std::filesystem::path main = source.main;
    main.replace_filename("text.nox");
    if (!script.load(main)) {
        std::cerr << script.error() << "\n";
        return 1;
    }
    return 0;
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
    return options.text ? text(options) : play(options);
}

// The tests of an editor or a terminal (Nox's test runner, cli/test.c):
// each file's VM is made as a game's is, so the engine's modules are there.
struct Tested {
    Grid grid;
    Script script{grid};
    // A store of the file's own: empty when its tests begin, gone after.
    std::filesystem::path store;
    ~Tested() {
        std::error_code failed;
        if (!store.empty()) std::filesystem::remove_all(store, failed);
    }
};

// A folder of the system's temporary ones that is not there yet, made.
std::filesystem::path storeForTest() {
    std::error_code failed;
    std::filesystem::path base = std::filesystem::temp_directory_path(failed);
    if (failed) return {};
    std::random_device random;
    for (int i = 0; i < 16; ++i) {
        std::filesystem::path dir = base / ("lucerna-test-" + std::to_string(random()));
        if (std::filesystem::create_directory(dir, failed) && !failed) return dir;
    }
    return {};
}

NoxVM *openForTest(const char *file, NoxWriteFn write, NoxErrorFn error, void *data) {
    auto &tested = *static_cast<std::unique_ptr<Tested> *>(data);
    tested = std::make_unique<Tested>();
    if (const char *all = std::getenv("LUCERNA_COVERAGE")) tested->script.setCoverage(all, true);
    // A test that draws has the grid looked at as it is drawn on.
    tested->script.setStrict(true);
    tested->store = storeForTest();
    tested->script.setStoreDir(tested->store);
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

#ifdef SDL_PLATFORM_ANDROID
// Android shows no standard output or error: what the program writes there
// (the scripts' errors, a test run's last line) goes to the system's log,
// a line at a time (adb logcat).
class LogBuffer : public std::streambuf {
   protected:
    int overflow(int c) override {
        if (c == traits_type::eof() || c == '\n') {
            if (!line_.empty()) SDL_Log("%s", line_.c_str());
            line_.clear();
        } else {
            line_ += static_cast<char>(c);
        }
        return c == traits_type::eof() ? 0 : c;
    }

   private:
    std::string line_;
};
#endif

int main(int argc, char **argv) {
#ifdef SDL_PLATFORM_ANDROID
    static LogBuffer log;
    std::cout.rdbuf(&log);
    std::cerr.rdbuf(&log);
#endif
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
    return options.text ? text(options) : play(options);
}
