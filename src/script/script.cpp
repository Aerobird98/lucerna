#include "script.hpp"
#include "tape.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>

#include "../core/rl.hpp"
#include "../core/utf8.hpp"
#include "../font/tiles.hpp"
#include "library.hpp"
#include "nox.h"
#include "rl.hpp"

namespace lucerna {

namespace {

bool readFile(const std::filesystem::path &path, std::string &out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::ostringstream text;
    text << file.rdbuf();
    out = text.str();
    return true;
}

// A colour argument: nil or left out (nothing), "#rrggbb", "#rgb" or a
// number 0xRRGGBB. Reports an error and gives nothing for anything else.
std::optional<Color> colorArg(NoxVM *vm, int arg, int argc) {
    if (arg > argc || nox_is_nil(vm, arg)) return std::nullopt;
    if (nox_is_number(vm, arg)) {
        double value = nox_to_number(vm, arg);
        if (value >= 0 && value <= 0xffffff && value == std::floor(value)) {
            return Color::fromHex(static_cast<std::uint32_t>(value));
        }
    } else if (nox_is_string(vm, arg)) {
        size_t length = 0;
        const char *text = nox_to_string(vm, arg, &length);
        if (auto color = Color::parse(std::string_view(text, length))) return color;
    }
    nox_error_kind(vm, "argument", "argument %d is not a colour: give \"#rrggbb\", \"#rgb\" or a number 0xrrggbb",
                   arg);
    return std::nullopt;
}

// A glyph argument: a string of one character, or its code point.
char32_t glyphArg(NoxVM *vm, int arg) {
    if (nox_is_number(vm, arg)) {
        double value = nox_to_number(vm, arg);
        if (value >= 0 && value <= 0x10ffff && value == std::floor(value)) return static_cast<char32_t>(value);
    } else if (nox_is_string(vm, arg)) {
        size_t length = 0;
        const char *text = nox_to_string(vm, arg, &length);
        std::u32string glyphs = decodeUtf8(std::string_view(text, length));
        if (glyphs.size() == 1) return glyphs[0];
    }
    nox_error_kind(vm, "argument", "argument %d is not one character", arg);
    return U' ';
}

// An integer field of the options map at [index], or [fallback].
int intField(NoxVM *vm, int index, const char *name, int fallback, int min, int max) {
    NoxType type = nox_get_field(vm, index, name);
    int value = fallback;
    if (type == NOX_TYPE_NUMBER) {
        double number = nox_to_number(vm, -1);
        if (number >= min && number <= max && number == std::floor(number)) {
            value = static_cast<int>(number);
        } else {
            nox_error_kind(vm, "argument", "%s must be a whole number from %d to %d", name, min, max);
        }
    } else if (type != NOX_TYPE_NIL) {
        nox_error_kind(vm, "argument", "%s must be a number", name);
    }
    nox_pop(vm, 1);
    return value;
}

}  // namespace

// The VM's callbacks, which reach the Script through the config's userData.
struct VMHooks {
    static void reportError(NoxVM *vm, NoxErrorType type, const char *chunk, int line, const char *message) {
        Script &script = Script::of(vm);
        std::string &out = script.error_;
        std::ostringstream text;
        switch (type) {
            case NOX_ERROR_SYNTAX:
            case NOX_ERROR_WARNING:
                text << chunk << ":" << line << ": " << message;
                break;
            case NOX_ERROR_RUNTIME:
                text << "Error";
                if (chunk != nullptr && std::string_view(chunk) != "error") text << " (" << chunk << ")";
                text << ": " << message;
                break;
            case NOX_ERROR_TRACE:
                if (line < 0) {
                    text << "  " << message;
                } else if (line == 0) {
                    text << "  in " << chunk;
                } else if (std::string_view(chunk) == message) {
                    text << "  " << message << ":" << line;
                } else {
                    text << "  " << message << ":" << line << " in " << chunk;
                }
                break;
        }
        // Told, not kept (see aside_): the game goes on, or its first
        // error stands.
        if (!script.aside_) {
            out += text.str();
            out += '\n';
        }
        if (script.errorHook_) {
            script.errorHook_(type, chunk, line, message);
        } else if (script.echo_ && script.printer_) {
            script.printer_((text.str() + "\n").c_str());  // Beside what it prints (an editor's console).
        } else if (script.echo_) {
            std::cerr << text.str() << '\n';
        }
    }

    // `import a.b;` reads a/b.nox beside the main script.
    // The debugger's commands, typed into the terminal after a prompt.
    static bool readDebugCommand(NoxVM *, char *line, size_t size, void *) {
        std::cout << "(debug) " << std::flush;
        return std::fgets(line, static_cast<int>(size), stdin) != nullptr;
    }

    // The file a module was read from, for the coverage.
    static const char *fileOf(NoxVM *vm, const char *module, void *) {
        const auto &files = Script::of(vm).files_;
        auto found = files.find(module);
        return found == files.end() ? nullptr : found->second.c_str();
    }

    static void write(NoxVM *vm, const char *text) {
        Script &script = Script::of(vm);
        if (script.printer_) {
            script.printer_(text);
        } else {
            std::fputs(text, stdout);
        }
    }

    static bool loadModule(NoxVM *vm, const char *name) {
        Script &script = Script::of(vm);
        std::string relative = name;
        for (char &c : relative) {
            if (c == '.') c = '/';
        }
        std::string source;
        std::filesystem::path path = script.root_ / (relative + ".nox");
        if (script.read(path, source)) {
            script.files_[name] = path.string();
            nox_push_lstring(vm, source.data(), source.size());
            return true;
        }
        // Then the engine's own modules, named by where they are in its
        // sources.
        for (const LibraryModule *module = kLibrary; module->name != nullptr; module++) {
            if (relative == module->name) {
                script.files_[name] = "lib/" + relative + ".nox";
                nox_push_string(vm, module->source);
                return true;
            }
        }
        return false;
    }
};

Script::Script(Grid &grid) : grid_(grid) {
    std::random_device device;
    setEntropySeed((static_cast<std::uint64_t>(device()) << 32) ^ device() ^
                   static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
}

std::uint64_t Script::entropy() {
    // SplitMix64: every number of the stream from the one before.
    std::uint64_t z = (entropyNext_ += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

bool Script::read(const std::filesystem::path &path, std::string &out) const {
    return reader_ ? reader_(path, out) : readFile(path, out);
}

Script::~Script() { close(); }

Script &Script::of(NoxVM *vm) { return *static_cast<Script *>(nox_get_userdata(vm)); }

void Script::close() {
    if (vm_ == nullptr) return;
    releaseCallbacks();
    if (!coverage_.empty() && nox_profile_coverage(vm_, VMHooks::fileOf, nullptr)) {
        writeCoverage();
    }
    // The time of each line, for an editor to show beside the lines (Nox's
    // VS Code extension reads it): the last run's.
    if (profile_ && nox_profile_lines(vm_, VMHooks::fileOf, nullptr)) {
        size_t length = 0;
        const char *lines = nox_to_string(vm_, -1, &length);
        std::ofstream out("nox-profile.json", std::ios::binary);
        out.write(lines, static_cast<std::streamsize>(length));
        if (!out) std::cerr << "Cannot write nox-profile.json\n";
        nox_pop(vm_, 1);
    }
    if (nox_profile_stop(vm_, 0)) {
        size_t length = 0;
        const char *report = nox_to_string(vm_, -1, &length);
        if (profile_) {
            std::cerr << '\n';
            std::cerr.write(report, static_cast<std::streamsize>(length));
        }
        nox_pop(vm_, 1);
    }
    Recorder::scripts(nullptr);
    nox_free(vm_);
    vm_ = nullptr;
}

// Writes the coverage on top of the stack to coverage_, and pops it.
void Script::writeCoverage() {
    size_t length = 0;
    const char *lines = nox_to_string(vm_, -1, &length);
    std::ofstream out(coverage_, coverageWritten_ ? std::ios::app | std::ios::binary : std::ios::binary);
    out.write(lines, static_cast<std::streamsize>(length));
    if (!out) std::cerr << "Cannot write " << coverage_.string() << '\n';
    coverageWritten_ = true;
    nox_pop(vm_, 1);
}

void Script::setStepLimit(long steps) {
    stepLimit_ = steps;
    if (vm_ != nullptr) nox_set_step_limit(vm_, steps);
}

std::string Script::report() const {
    const char *report = vm_ != nullptr ? nox_error_report(vm_) : nullptr;
    return report != nullptr ? report : "";
}

void Script::fail(const std::string &message) {
    if (failed()) return;
    error_ = message + "\n";
    if (echo_) std::cerr << message << '\n';
}

bool Script::open(const std::filesystem::path &main, std::string &source) {
    close();
    main_ = main;
    root_ = main.parent_path();
    error_.clear();
    quit_ = false;
    run_.clear();
    config_ = ScreenConfig{};
    animations_.clear();
    letters_.clear();
    grid_.resize(config_.cols, config_.rows);

    if (!read(main, source)) {
        error_ = "Cannot read " + main.string() + "\n";
        return false;
    }

    NoxConfig config;
    nox_init_config(&config);
    config.error = VMHooks::reportError;
    config.load = VMHooks::loadModule;
    config.write = VMHooks::write;
    config.userData = this;
    vm_ = nox_new(&config);
    if (vm_ == nullptr) {
        error_ = "Out of memory\n";
        return false;
    }
    nox_open_libs(vm_);
    openScreen();
    openStore();
    openTerminal();
    openGames();
    openSound();
    openRl(vm_);
    nox_set_step_limit(vm_, stepLimit_);
    nox_set_report(vm_, true);  // For a proof: the variables an error saw.
    Recorder::scripts(vm_);
    files_.clear();
    files_[main.filename().string()] = main.string();  // The chunk name run() gives it.
    if (profile_ || !coverage_.empty()) nox_profile_start(vm_);
    if (debugIO_ != nullptr) nox_debug_attach(vm_, debugIO_);
    return true;
}

void Script::setDebug(bool on) {
    // The terminal's: commands from standard input; what it says is printed.
    static const NoxDebugIO terminal{VMHooks::readDebugCommand, nullptr, nullptr, nullptr};
    debugIO_ = on ? &terminal : nullptr;
}

bool Script::load(const std::filesystem::path &main) { return run(main, ""); }

bool Script::console(bool (*run)(NoxVM *)) {
    if (vm_ == nullptr) return true;
    aside_ = true;
    bool more = run(vm_);
    aside_ = false;
    return more;
}

NoxVM *Script::prepare(const std::filesystem::path &main) {
    std::string source;
    if (!open(main, source)) return nullptr;
    // A test in a game's folder `tests` is of that game: what it imports
    // and reads is found from where the game's main.nox is.
    std::filesystem::path above = root_.parent_path();
    std::error_code failed;
    if (root_.filename() == "tests" && std::filesystem::exists(above / "main.nox", failed)) root_ = above;
    return vm_;
}

bool Script::reload() {
    std::filesystem::path main = main_;
    return run(main, closing());
}

bool Script::restart() {
    std::filesystem::path main = main_;
    closing();
    return run(main, "");
}

bool Script::run(const std::filesystem::path &main, std::string kept) {
    std::string source;
    if (!open(main, source)) return false;
    kept_ = std::move(kept);
    std::string chunk = main.filename().string();
    if (nox_eval(vm_, chunk.c_str(), source.c_str()) != NOX_OK && error_.empty()) {
        error_ = "The script failed\n";
    }
    kept_.clear();  // Read while the main script ran, or never.
    return !failed();
}

std::string Script::closing() {
    if (vm_ == nullptr || callbacks_.close == nullptr) return "";
    // A script that failed is asked too, so that a game saves what led to
    // its error and plays it again (a saved game turned into a test, or
    // the game going on once the fix is loaded). Its first error stands.
    bool failedBefore = failed();
    aside_ = failedBefore;
    nox_push_ref(vm_, callbacks_.close);
    NoxResult result = nox_call(vm_, 0);
    aside_ = false;
    if (result != NOX_OK) {
        if (error_.empty()) error_ = "The script failed\n";
        return "";
    }
    std::string text;
    if (nox_type(vm_, -1) != NOX_TYPE_NIL) {
        nox_get_module(vm_, "json");
        nox_get_field(vm_, -1, "encode");
        nox_push_value(vm_, -3);
        if (nox_call(vm_, 1) == NOX_OK) {
            size_t length = 0;
            if (const char *chars = nox_to_string(vm_, -1, &length)) text.assign(chars, length);
        }
        nox_pop(vm_, 2);  // The text (or the error's nil) and the module.
    }
    nox_pop(vm_, 1);
    return text;
}

namespace {

using Place = std::pair<std::string, int>;  // A chunk, and a byte in it.

// What a check learns of the names of the scripts it compiled, to tell
// what a module exports that no script uses.
struct Uses {
    std::map<Place, NoxName> exports;           // The keys of the maps modules return.
    std::set<Place> used;                       // The declarations names stand for.
    std::set<Place> fields;                     // Where a field of a module is named.
    std::map<Place, std::string> imports;       // Each import's declaration, and its module.
    std::vector<std::pair<Place, Place>> bare;  // Where a variable's name ends, and its declaration.
    std::set<std::string> tests;                // Their walks over a module are no uses of it all.
    std::set<std::string> declaring;            // Chunks that declare a variable: not a bare table.

    static void tell(NoxVM *, const NoxName *name, void *data) {
        Uses &uses = *static_cast<Uses *>(data);
        bool declares = name->declChunk != nullptr && std::string_view(name->chunk) == name->declChunk &&
                        name->offset == name->declOffset;
        if (name->kind == NOX_NAME_VARIABLE && declares) {
            uses.declaring.insert(name->chunk);
            if (name->module != nullptr) uses.imports.emplace(Place{name->chunk, name->offset}, name->module);
        }
        if (name->kind == NOX_NAME_FIELD) {
            if (declares) {
                uses.exports.emplace(Place{name->chunk, name->offset}, *name);
                return;
            }
            uses.fields.insert({name->chunk, name->offset});
            if (name->declChunk != nullptr) uses.used.insert({name->declChunk, name->declOffset});
        } else if (name->kind == NOX_NAME_VARIABLE && name->declChunk != nullptr && !declares &&
                   uses.tests.count(name->chunk) == 0) {
            // Of an import, a field named right after it (`items.KINDS`)
            // is all of the module that is used; else the module itself
            // goes somewhere, and any of its fields may be read there.
            uses.bare.push_back({{name->chunk, name->offset + name->length + 1}, {name->declChunk, name->declOffset}});
        }
    }
};

}  // namespace

bool Script::check(const std::filesystem::path &main, const std::vector<std::filesystem::path> &tests,
                   const std::vector<std::filesystem::path> &tools) {
    std::string source;
    if (!open(main, source)) return false;
    std::string chunk = main.filename().string();
    // A check reports what it finds through the error callback, so a
    // clean check leaves error_ empty.
    Uses uses;
    bool clean = nox_check_names(vm_, chunk.c_str(), source.c_str(), Uses::tell, &uses);
    for (const std::filesystem::path &test : tests) {
        std::string text;
        std::string name = test.filename().string();
        if (!read(test, text)) {
            error_ += "Cannot read " + test.string() + "\n";
            clean = false;
            continue;
        }
        uses.tests.insert(name);
        clean = nox_check_names(vm_, name.c_str(), text.c_str(), Uses::tell, &uses) && clean;
    }
    for (const std::filesystem::path &tool : tools) {
        std::string text;
        std::string name = tool.filename().string();
        if (!read(tool, text)) continue;
        uses.tests.insert(name);
        bool echo = echo_;
        echo_ = false;
        aside_ = true;
        nox_check_names(vm_, name.c_str(), text.c_str(), Uses::tell, &uses);
        aside_ = false;
        echo_ = echo;
    }
    std::set<std::string> escaped;
    for (const auto &[end, declared] : uses.bare) {
        auto module = uses.imports.find(declared);
        if (module != uses.imports.end() && uses.fields.count(end) == 0) escaped.insert(module->second);
    }
    // Only the game's own modules: the engine's serve every game. A module
    // that is no more than the table it returns (palette.nox: no variable,
    // no function) is read as a whole, like a file of data.
    for (const auto &[place, name] : uses.exports) {
        auto file = files_.find(place.first);
        if (file == files_.end() || file->second.rfind("lib/", 0) == 0 || place.first == chunk) continue;
        if (uses.declaring.count(place.first) == 0) continue;
        if (escaped.count(place.first) != 0 || uses.used.count(place) != 0) continue;
        std::string text;
        if (!read(file->second, text)) continue;
        std::string message = "Module '" + place.first + "' exports '" + text.substr(name.offset, name.length) +
                              "', which no script uses.";
        VMHooks::reportError(vm_, NOX_ERROR_WARNING, place.first.c_str(), name.line, message.c_str());
    }
    return clean && !failed();
}

bool Script::call(int argc) {
    if (nox_call(vm_, argc) != NOX_OK) {
        if (error_.empty()) error_ = "The script failed\n";
        return false;
    }
    nox_pop(vm_, 1);
    return true;
}

bool Script::key(std::string_view name) {
    if (failed() || callbacks_.key == nullptr) return true;
    nox_push_ref(vm_, callbacks_.key);
    nox_push_lstring(vm_, name.data(), name.size());
    return call(1);
}

bool Script::back() {
    if (failed() || callbacks_.back == nullptr) return false;
    nox_push_ref(vm_, callbacks_.back);
    if (nox_call(vm_, 0) != NOX_OK) {
        if (error_.empty()) error_ = "The script failed\n";
        return false;
    }
    bool went = nox_to_bool(vm_, -1);
    nox_pop(vm_, 1);
    return went;
}

// Pushes list[i] of the list at the top.
static void pushItem(NoxVM *vm, int i) {
    nox_push_number(vm, i);
    nox_get_index(vm, -2);
}

std::vector<std::vector<std::string>> Script::offered() {
    std::vector<std::vector<std::string>> found;
    if (!offers()) return found;
    nox_push_ref(vm_, callbacks_.monkey);
    if (nox_call(vm_, 0) != NOX_OK) {
        if (error_.empty()) error_ = "The script failed\n";
        return found;
    }
    bool wrong = !nox_is_list(vm_, -1);
    for (int i = 0, count = wrong ? 0 : nox_len(vm_, -1); i < count && !wrong; i++) {
        pushItem(vm_, i);
        if (const char *name = nox_to_string(vm_, -1, nullptr); name != nullptr) {
            found.push_back({tape::key(name)});
        } else if (nox_is_list(vm_, -1) && nox_len(vm_, -1) == 2) {
            pushItem(vm_, 0);           // The cell, x...
            nox_push_value(vm_, -2);
            pushItem(vm_, 1);           // ...and y, over a copy of the cell.
            if (nox_is_number(vm_, -3) && nox_is_number(vm_, -1)) {
                int x = static_cast<int>(nox_to_number(vm_, -3));
                int y = static_cast<int>(nox_to_number(vm_, -1));
                found.push_back({tape::hover(x, y), tape::click(x, y, "left")});
            } else {
                wrong = true;
            }
            nox_pop(vm_, 3);
        } else {
            wrong = true;
        }
        nox_pop(vm_, 1);
    }
    nox_pop(vm_, 1);
    if (wrong) {
        error_ = "Error: monkey must give a list of key names and [x, y] cells\n";
        found.clear();
    }
    return found;
}

bool Script::update(double seconds) {
    if (failed() || callbacks_.update == nullptr) return true;
    nox_push_ref(vm_, callbacks_.update);
    nox_push_number(vm_, seconds);
    return call(1);
}

bool Script::click(int x, int y, std::string_view button) {
    if (failed() || callbacks_.click == nullptr) return true;
    nox_push_ref(vm_, callbacks_.click);
    nox_push_number(vm_, x);
    nox_push_number(vm_, y);
    nox_push_lstring(vm_, button.data(), button.size());
    return call(3);
}

bool Script::hover(int x, int y) {
    if (failed() || callbacks_.hover == nullptr) return true;
    nox_push_ref(vm_, callbacks_.hover);
    nox_push_number(vm_, x);
    nox_push_number(vm_, y);
    return call(2);
}

// The pointer is over no cell: hover(nil, nil).
bool Script::leave() {
    if (failed() || callbacks_.hover == nullptr) return true;
    nox_push_ref(vm_, callbacks_.hover);
    nox_push_nil(vm_);
    nox_push_nil(vm_);
    return call(2);
}

bool Script::hold(int x, int y) {
    if (failed() || callbacks_.hold == nullptr) return true;
    nox_push_ref(vm_, callbacks_.hold);
    nox_push_number(vm_, x);
    nox_push_number(vm_, y);
    return call(2);
}

bool Script::drag(int fromX, int fromY, int x, int y) {
    if (failed() || callbacks_.drag == nullptr) return true;
    nox_push_ref(vm_, callbacks_.drag);
    nox_push_number(vm_, fromX);
    nox_push_number(vm_, fromY);
    nox_push_number(vm_, x);
    nox_push_number(vm_, y);
    return call(4);
}

bool Script::setDisplay(const Display &display) {
    if (display == display_) return true;
    display_ = display;
    if (failed() || callbacks_.resize == nullptr) return true;
    nox_push_ref(vm_, callbacks_.resize);
    return call(0);
}

void Script::releaseCallbacks() {
    for (NoxHandle *handle : {callbacks_.key, callbacks_.update, callbacks_.draw, callbacks_.click, callbacks_.hover,
                              callbacks_.hold, callbacks_.drag, callbacks_.resize, callbacks_.close,
                              callbacks_.back, callbacks_.monkey}) {
        if (handle != nullptr) nox_unref(vm_, handle);
    }
    callbacks_ = {};
}

bool Script::draw() {
    if (failed() || callbacks_.draw == nullptr) return true;
    overdraw_.begin(grid_.cols(), grid_.rows());
    nox_push_ref(vm_, callbacks_.draw);
    return call(0);
}

// The screen module.

void Script::openScreen() {
    static const NoxFunction functions[] = {
        {"open", screenOpen, 0, 1},
        {"run", screenRun, 1, 1},
        {"quit", screenQuit, 0, 0},
        {"cols", screenCols, 0, 0},
        {"rows", screenRows, 0, 0},
        {"clear", screenClear, 0, 1},
        {"put", screenPut, 3, 5},
        {"print", screenPrint, 3, 5},
        {"fill", screenFill, 5, 7},
        {"get", screenGet, 2, 2},
        {"shade", screenShade, 7, 9},
        {"tile", screenTile, 1, 1},
        {"display", screenDisplay, 0, 0},
        {"keyAt", screenKeyAt, 1, 1},
        {"placeOf", screenPlaceOf, 1, 1},
        {"kept", screenKept, 0, 0},
        {"animate", screenAnimate, 3, 4},
        {"letter", screenLetter, 2, 2},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "screen", functions);
    nox_register_module(vm_, "screen");
}

// screen.open([cols = 60, rows = 34, scale = 2, font = "font.png",
// tiles = "tiles.png", tile = 16, sheet = "sheet.png", title = "Lucerna"]):
// the size of the grid in cells, the points a pixel of the font takes, a
// PNG pixel font beside the main script (SDL's built-in one if left out),
// a PNG picture of tiles and their side in pixels (the font's if left
// out), or one picture of both instead (a sheet), and the title of the
// window. Clears the grid.
int Script::screenOpen(NoxVM *vm, int argc) {
    Script &script = of(vm);
    ScreenConfig config;
    if (argc >= 1 && !nox_is_nil(vm, 1)) {
        if (!nox_is_map(vm, 1)) return nox_error_kind(vm, "argument", "screen.open takes a map of options");
        config.cols = intField(vm, 1, "cols", config.cols, 1, 1000);
        config.rows = intField(vm, 1, "rows", config.rows, 1, 1000);
        config.scale = intField(vm, 1, "scale", config.scale, 1, 16);
        // Whether the window follows the grid, and the fewest cells it may
        // be made to hold: [cols, rows].
        NoxType follows = nox_get_field(vm, 1, "window");
        if (follows == NOX_TYPE_BOOL) {
            config.window = nox_to_bool(vm, -1);
        } else if (follows != NOX_TYPE_NIL) {
            nox_error_kind(vm, "argument", "window must be true or false");
        }
        nox_pop(vm, 1);
        if (nox_has_error(vm)) return 0;
        NoxType least = nox_get_field(vm, 1, "least");
        if (least == NOX_TYPE_LIST && nox_len(vm, -1) == 2) {
            for (int i = 0; i < 2; i++) {
                nox_push_number(vm, i);
                nox_get_index(vm, -2);
                double number = nox_is_number(vm, -1) ? nox_to_number(vm, -1) : -1;
                nox_pop(vm, 1);
                if (number < 1 || number > 1000 || number != std::floor(number)) {
                    nox_error_kind(vm, "argument", "least must be two whole numbers from 1 to 1000");
                    break;
                }
                (i == 0 ? config.leastCols : config.leastRows) = static_cast<int>(number);
            }
        } else if (least != NOX_TYPE_NIL) {
            nox_error_kind(vm, "argument", "least must be a list of two numbers: [cols, rows]");
        }
        nox_pop(vm, 1);
        if (nox_has_error(vm)) return 0;
        // A PNG file beside the main script.
        auto picture = [&](const char *option, std::string &out) {
            NoxType type = nox_get_field(vm, 1, option);
            if (type == NOX_TYPE_STRING) {
                size_t length = 0;
                const char *name = nox_to_string(vm, -1, &length);
                std::filesystem::path path = script.root_ / std::string(name, length);
                std::string bytes;
                if (path.extension() != ".png") {
                    nox_error_kind(vm, "argument", "%s must be a .png file", option);
                } else if (!script.read(path, bytes)) {
                    nox_error_kind(vm, "argument", "no %s file %s", option, path.string().c_str());
                } else {
                    // UTF-8, as SDL takes names (path.string() is not on
                    // Windows).
                    std::u8string name = path.generic_u8string();
                    out.assign(reinterpret_cast<const char *>(name.data()), name.size());
                }
            } else if (type != NOX_TYPE_NIL) {
                nox_error_kind(vm, "argument", "%s must be a string", option);
            }
            nox_pop(vm, 1);
        };
        picture("font", config.font);
        if (nox_has_error(vm)) return 0;
        picture("tiles", config.tiles);
        if (nox_has_error(vm)) return 0;
        config.tileSize = intField(vm, 1, "tile", 0, 1, 256);
        if (nox_has_error(vm)) return 0;
        picture("sheet", config.sheet);
        if (nox_has_error(vm)) return 0;
        if (!config.sheet.empty() && (!config.font.empty() || !config.tiles.empty())) {
            return nox_error_kind(vm, "argument", "a sheet has the font and the tiles: give no font or tiles with it");
        }
        NoxType type = NOX_TYPE_NIL;
        type = nox_get_field(vm, 1, "title");
        if (type == NOX_TYPE_STRING) {
            size_t length = 0;
            const char *title = nox_to_string(vm, -1, &length);
            config.title.assign(title, length);
        } else if (type != NOX_TYPE_NIL) {
            nox_error_kind(vm, "argument", "title must be a string");
        }
        nox_pop(vm, 1);
        if (nox_has_error(vm)) return 0;
    }
    script.config_ = config;
    script.grid_.resize(config.cols, config.rows);
    return 0;
}

// screen.run([key = ..., update = ..., draw = ..., click = ..., hover = ...,
// hold = ..., drag = ..., resize = ..., close = ..., back = ...,
// monkey = ...]): the
// functions the engine calls.
// Any of them may be left out.
int Script::screenRun(NoxVM *vm, int) {
    Script &script = of(vm);
    if (!nox_is_map(vm, 1)) return nox_error_kind(vm, "argument", "screen.run takes a map of functions");

    constexpr int kCount = 11;
    NoxHandle *handles[kCount] = {};
    const char *names[kCount] = {"key", "update", "draw", "click", "hover", "hold", "drag", "resize", "close", "back", "monkey"};
    for (int i = 0; i < kCount; i++) {
        NoxType type = nox_get_field(vm, 1, names[i]);
        if (type == NOX_TYPE_FUNCTION) {
            handles[i] = nox_ref(vm, -1);
        } else if (type != NOX_TYPE_NIL) {
            nox_error_kind(vm, "argument", "%s must be a function", names[i]);
        }
        nox_pop(vm, 1);
    }
    if (nox_has_error(vm)) {
        for (NoxHandle *handle : handles) {
            if (handle != nullptr) nox_unref(vm, handle);
        }
        return 0;
    }

    script.releaseCallbacks();
    script.callbacks_ = {handles[0], handles[1], handles[2], handles[3],
                         handles[4], handles[5], handles[6], handles[7], handles[8], handles[9], handles[10]};
    return 0;
}

// screen.display(): [width, height, density, touch, platform], where the
// grid is shown: the room for it in pixels, how many pixels a point is (1
// is about 160 an inch, so width / density / 160 is inches), whether there
// is a touch screen, and the name of the system.
int Script::screenDisplay(NoxVM *vm, int) {
    const Display &display = of(vm).display_;
    nox_new_map(vm);
    nox_push_number(vm, display.width);
    nox_set_field(vm, -2, "width");
    nox_push_number(vm, display.height);
    nox_set_field(vm, -2, "height");
    nox_push_number(vm, display.density);
    nox_set_field(vm, -2, "density");
    nox_push_bool(vm, display.touch);
    nox_set_field(vm, -2, "touch");
    nox_push_string(vm, display.platform.c_str());
    nox_set_field(vm, -2, "platform");
    return 1;
}

namespace {

// A key's name without what is held with it ("ctrl+", "alt+", "shift+"),
// which is given back as the prefix.
std::string_view bareKey(std::string_view name, std::string_view &prefix) {
    std::size_t at = 0;
    for (std::string_view held : {"ctrl+", "alt+", "shift+"}) {
        if (name.substr(at).rfind(held, 0) == 0) at += held.size();
    }
    prefix = name.substr(0, at);
    return name.substr(at);
}

}  // namespace

// screen.keyAt(place): the name of the key that is where a US keyboard has
// the key `place`, on the keyboard of the player ("z" for "y" on a German
// one). What is held with it stays in front ("shift+y" gives "shift+z").
int Script::screenKeyAt(NoxVM *vm, int) {
    if (!nox_is_string(vm, 1)) return nox_error_kind(vm, "argument", "screen.keyAt takes the name of a key");
    std::string_view prefix;
    std::string_view place = bareKey(nox_to_string(vm, 1, nullptr), prefix);
    const Keys &keys = of(vm).keys_;
    auto found = keys.find(std::string(place));
    std::string name = std::string(prefix) + (found == keys.end() ? std::string(place) : found->second);
    nox_push_lstring(vm, name.data(), name.size());
    return 1;
}

// screen.placeOf(name): where the key `name` is, as the name of the key a
// US keyboard has there: the other way of screen.keyAt.
int Script::screenPlaceOf(NoxVM *vm, int) {
    if (!nox_is_string(vm, 1)) return nox_error_kind(vm, "argument", "screen.placeOf takes the name of a key");
    std::string_view prefix;
    std::string_view name = bareKey(nox_to_string(vm, 1, nullptr), prefix);
    std::string place(name);
    for (const auto &[at, key] : of(vm).keys_) {
        if (key == name) {
            place = at;
            break;
        }
    }
    place.insert(0, prefix);
    nox_push_lstring(vm, place.data(), place.size());
    return 1;
}

// screen.kept(): what the close callback of the script before returned,
// when F5 loaded the scripts again; nil otherwise, and once the main
// script has run.
int Script::screenKept(NoxVM *vm, int) {
    Script &script = of(vm);
    if (script.kept_.empty()) return 0;
    nox_get_module(vm, "json");
    nox_get_field(vm, -1, "decode");
    nox_push_lstring(vm, script.kept_.data(), script.kept_.size());
    if (nox_call(vm, 1) != NOX_OK) return 0;
    return 1;
}

// screen.quit(): close the window once this frame is over.
int Script::screenQuit(NoxVM *vm, int) {
    of(vm).quit_ = true;
    return 0;
}

int Script::screenCols(NoxVM *vm, int) {
    nox_push_number(vm, of(vm).grid_.cols());
    return 1;
}

int Script::screenRows(NoxVM *vm, int) {
    nox_push_number(vm, of(vm).grid_.rows());
    return 1;
}

// screen.clear(bg?): every cell a space on [bg], black if left out.
int Script::screenClear(NoxVM *vm, int argc) {
    std::optional<Color> bg = colorArg(vm, 1, argc);
    if (nox_has_error(vm)) return 0;
    of(vm).grid_.clear(bg.value_or(kBlack));
    of(vm).overdraw_.clear();
    return 0;
}

Overdraw &Script::drawn() {
    // (A grid opened anew since the picture began is a new picture.)
    if (!overdraw_.fits(grid_.cols(), grid_.rows())) overdraw_.begin(grid_.cols(), grid_.rows());
    return overdraw_;
}

bool Script::drawnWrong(NoxVM *vm, const std::string &fault) {
    if (fault.empty()) return false;
    nox_error_kind(vm, "screen", "%s", fault.c_str());
    return true;
}

// screen.put(x, y, glyph, fg?, bg?): a colour left out keeps the cell's.
int Script::screenPut(NoxVM *vm, int argc) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    // A nil glyph keeps the cell's own, as a nil colour does.
    bool keep = nox_is_nil(vm, 3);
    char32_t glyph = keep ? U' ' : glyphArg(vm, 3);
    std::optional<Color> fg = colorArg(vm, 4, argc);
    std::optional<Color> bg = colorArg(vm, 5, argc);
    if (nox_has_error(vm)) return 0;
    Script &script = of(vm);
    Grid &grid = script.grid_;
    if (script.strict_ && drawnWrong(vm, script.drawn().put(x, y))) return 0;
    if (keep) {
        if (x < 0 || y < 0 || x >= grid.cols() || y >= grid.rows()) return 0;
        glyph = grid.at(x, y).glyph;
    }
    grid.put(x, y, glyph, fg, bg);
    return 0;
}

// screen.print(x, y, text, fg?, bg?): gives the number of cells written.
int Script::screenPrint(NoxVM *vm, int argc) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    size_t length = 0;
    const char *text = nox_check_string(vm, 3, &length);
    std::optional<Color> fg = colorArg(vm, 4, argc);
    std::optional<Color> bg = colorArg(vm, 5, argc);
    if (nox_has_error(vm)) return 0;
    Script &script = of(vm);
    std::u32string decoded = decodeUtf8(std::string_view(text, length));
    if (script.strict_ && drawnWrong(vm, script.drawn().print(x, y, decoded, bg.has_value()))) return 0;
    int written = script.grid_.print(x, y, decoded, fg, bg);
    nox_push_number(vm, written);
    return 1;
}

// screen.fill(x, y, width, height, glyph, fg?, bg?)
int Script::screenFill(NoxVM *vm, int argc) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    int width = nox_check_integer(vm, 3);
    int height = nox_check_integer(vm, 4);
    char32_t glyph = glyphArg(vm, 5);
    std::optional<Color> fg = colorArg(vm, 6, argc);
    std::optional<Color> bg = colorArg(vm, 7, argc);
    if (nox_has_error(vm)) return 0;
    Script &script = of(vm);
    if (script.strict_ && drawnWrong(vm, script.drawn().fill(x, y, width, height))) return 0;
    script.grid_.fill(x, y, width, height, glyph, fg, bg);
    return 0;
}

// screen.get(x, y): the glyph of a cell as a string, nil outside the grid.
int Script::screenGet(NoxVM *vm, int) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    if (nox_has_error(vm)) return 0;
    const Grid &grid = of(vm).grid_;
    if (!grid.inside(x, y)) return 0;
    std::string glyph;
    appendUtf8(glyph, grid.at(x, y).glyph);
    nox_push_lstring(vm, glyph.data(), glyph.size());
    return 1;
}

// screen.shade(x, y, width, height, light, lx, ly, mask?, least?): tints
// the colours of a rectangle of cells by a light that rl.light gave, its
// cell lx, ly falling on x, y: each of red, green and blue times the
// light's, but never less than least times (0 if left out). With a mask,
// only where the mask is not 0.
int Script::screenShade(NoxVM *vm, int argc) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    int width = nox_check_integer(vm, 3);
    int height = nox_check_integer(vm, 4);
    int lx = nox_check_integer(vm, 6);
    int ly = nox_check_integer(vm, 7);
    double least = nox_opt_number(vm, 9, 0);
    if (nox_has_error(vm)) return 0;
    Field *channels[3] = {nullptr, nullptr, nullptr};
    const char *names[3] = {"red", "green", "blue"};
    if (nox_is_map(vm, 5)) {
        for (int i = 0; i < 3; i++) {
            nox_get_field(vm, 5, names[i]);
            channels[i] = toField(vm, -1);
            nox_pop(vm, 1);
        }
    }
    if (channels[0] == nullptr || channels[1] == nullptr || channels[2] == nullptr) {
        return nox_error_kind(vm, "argument", "argument 5 is not a light that rl.light gave");
    }
    Field *mask = nullptr;
    if (argc >= 8 && !nox_is_nil(vm, 8)) {
        mask = toField(vm, 8);
        if (mask == nullptr) return nox_error_kind(vm, "argument", "argument 8 is not a field");
    }
    Grid &grid = of(vm).grid_;
    auto tint = [](Color color, const double light[3]) {
        auto channel = [](std::uint8_t value, double by) {
            return static_cast<std::uint8_t>(std::clamp(std::lround(value * by), 0L, 255L));
        };
        return Color{channel(color.r, light[0]), channel(color.g, light[1]), channel(color.b, light[2])};
    };
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            int cx = x + col;
            int cy = y + row;
            int fx = lx + col;
            int fy = ly + row;
            if (!grid.inside(cx, cy) || !channels[0]->inside(fx, fy)) continue;
            if (mask != nullptr && (!mask->inside(fx, fy) || mask->at(fx, fy) == 0)) continue;
            double light[3] = {std::max(least, channels[0]->at(fx, fy)), std::max(least, channels[1]->at(fx, fy)),
                               std::max(least, channels[2]->at(fx, fy))};
            const Cell &cell = grid.at(cx, cy);
            grid.put(cx, cy, cell.glyph, tint(cell.fg, light), tint(cell.bg, light));
        }
    }
    return 0;
}

// screen.tile(n): the character that stands for tile n (from 0) of the
// tiles that screen.open asked for.
int Script::screenTile(NoxVM *vm, int) {
    int index = nox_check_integer(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (index < 0 || index >= kMaxTiles) return nox_error_kind(vm, "argument", "no tile %d", index);
    nox_push_number(vm, static_cast<double>(kFirstTile + static_cast<char32_t>(index)));
    return 1;
}

// screen.animate(glyph, frames, seconds, scatter?): a cell with [glyph]
// shows it and the frames - 1 characters after it in turn, each for
// [seconds]; with scatter, not all cells in step. frames 1 makes it still.
int Script::screenAnimate(NoxVM *vm, int argc) {
    char32_t glyph = glyphArg(vm, 1);
    int frames = nox_check_integer(vm, 2);
    double seconds = nox_check_number(vm, 3);
    bool scatter = argc >= 4 && nox_to_bool(vm, 4);
    if (nox_has_error(vm)) return 0;
    if (frames < 1 || frames > 256) return nox_error_kind(vm, "argument", "an animation has 1 to 256 frames, not %d", frames);
    if (!(seconds > 0)) return nox_error_kind(vm, "argument", "a frame lasts more than 0 seconds");
    of(vm).animations_.set(glyph, {frames, seconds, scatter});
    return 0;
}

// screen.letter(character, drawn): a cell with [character] is drawn with
// the glyph of [drawn] from now on, for a letter the font keeps in the
// cell of another character. The grid holds the letter itself.
int Script::screenLetter(NoxVM *vm, int) {
    char32_t character = glyphArg(vm, 1);
    char32_t drawn = glyphArg(vm, 2);
    if (nox_has_error(vm)) return 0;
    of(vm).letters_[character] = drawn;
    return 0;
}

// The store module: a few files of the game's own, such as a saved game,
// in a folder of the user's that the engine picks. A name is letters,
// digits, '_', '-' and '.', so it stays in that folder.

namespace {

std::optional<std::filesystem::path> storePath(NoxVM *vm, const std::filesystem::path &dir) {
    size_t length = 0;
    const char *text = nox_check_string(vm, 1, &length);
    if (nox_has_error(vm)) return std::nullopt;
    std::string name(text, length);
    bool ok = !name.empty() && name.size() <= 64 && name[0] != '.';
    for (char c : name) {
        ok = ok && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.');
    }
    if (!ok) {
        nox_error_kind(vm, "argument", "a stored file's name is letters, digits, '_', '-' and '.', not \"%s\"",
                       name.c_str());
        return std::nullopt;
    }
    if (dir.empty()) {
        nox_error_kind(vm, "io", "this game has no place to store files");
        return std::nullopt;
    }
    return dir / name;
}

}  // namespace

// store.write(name, text): true if it was written.
int Script::storeWrite(NoxVM *vm, int) {
    std::optional<std::filesystem::path> path = storePath(vm, of(vm).storeDir_);
    size_t length = 0;
    const char *text = nox_check_string(vm, 2, &length);
    if (!path || nox_has_error(vm)) return 0;
    std::error_code error;
    std::filesystem::create_directories(path->parent_path(), error);
    // Written beside it first, so that a crash never leaves half a file.
    std::filesystem::path temporary = *path;
    temporary += ".new";
    bool ok = false;
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        ok = static_cast<bool>(file.write(text, static_cast<std::streamsize>(length)));
    }
    if (ok) {
        std::filesystem::rename(temporary, *path, error);
        ok = !error;
    }
    nox_push_bool(vm, ok);
    return 1;
}

// store.read(name): the text, or nil if there is no such file.
int Script::storeRead(NoxVM *vm, int) {
    std::optional<std::filesystem::path> path = storePath(vm, of(vm).storeDir_);
    if (!path) return 0;
    std::string text;
    if (!readFile(*path, text)) return 0;
    nox_push_lstring(vm, text.data(), text.size());
    return 1;
}

// store.remove(name): true if there was such a file.
int Script::storeRemove(NoxVM *vm, int) {
    std::optional<std::filesystem::path> path = storePath(vm, of(vm).storeDir_);
    if (!path) return 0;
    std::error_code error;
    nox_push_bool(vm, std::filesystem::remove(*path, error));
    return 1;
}

void Script::openStore() {
    static const NoxFunction functions[] = {
        {"write", storeWrite, 2, 2},
        {"read", storeRead, 1, 1},
        {"remove", storeRemove, 1, 1},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "store", functions);
    nox_register_module(vm_, "store");
}

// The styles a line may be said in, each by the code a terminal takes for
// it (the colours the terminal has: it is the reader's choice of them).
static const char *styleCode(const std::string &style) {
    static const std::pair<const char *, const char *> codes[] = {
        {"bold", "1"}, {"dim", "90"}, {"red", "31"}, {"green", "32"}, {"yellow", "33"}, {"cyan", "36"},
    };
    for (const auto &[name, code] : codes) {
        if (style == name) return code;
    }
    return nullptr;
}

// terminal.say(text[, style]): prints a line, in that style where it is
// shown to a person ("bold", "dim", "red", "green", "yellow", "cyan"; any
// other, or none, is plain).
int Script::terminalSay(NoxVM *vm, int argc) {
    size_t length = 0;
    const char *text = nox_check_string(vm, 1, &length);
    if (nox_has_error(vm)) return 0;
    std::string line(text, length);
    const char *code = nullptr;
    if (argc >= 2 && !nox_is_nil(vm, 2)) {
        size_t named = 0;
        const char *style = nox_check_string(vm, 2, &named);
        if (nox_has_error(vm)) return 0;
        code = styleCode(std::string(style, named));
    }
    Script &script = of(vm);
    if (script.styled_ && code != nullptr) line = std::string("\x1b[") + code + "m" + line + "\x1b[0m";
    line += "\n";
    if (script.printer_) {
        script.printer_(line.c_str());
    } else {
        std::fputs(line.c_str(), stdout);
    }
    return 0;
}

// terminal.hear([prompt]): the next line typed, without its line break,
// or nil when there are no more. The prompt is shown before it where a
// person types the lines.
int Script::terminalHear(NoxVM *vm, int argc) {
    Script &script = of(vm);
    std::string prompt;
    if (argc >= 1 && !nox_is_nil(vm, 1)) {
        size_t length = 0;
        const char *given = nox_check_string(vm, 1, &length);
        if (nox_has_error(vm)) return 0;
        prompt.assign(given, length);
    }
    std::vector<std::string> words;
    if (argc >= 2 && !nox_is_nil(vm, 2)) {
        // What is no list of words completes nothing.
        int count = nox_is_list(vm, 2) ? nox_len(vm, 2) : 0;
        for (int i = 0; i < count; i++) {
            nox_push_number(vm, i);
            nox_get_index(vm, 2);
            size_t length = 0;
            const char *word = nox_is_string(vm, -1) ? nox_to_string(vm, -1, &length) : nullptr;
            if (word != nullptr) words.emplace_back(word, length);
            nox_pop(vm, 1);
        }
    }
    // Every line heard is a new go for the script: it has its steps anew,
    // as a frame of the window has (setStepLimit).
    if (script.stepLimit_ > 0) nox_set_step_limit(vm, script.stepLimit_);
    std::string line;
    bool more = true;
    if (!script.source_ || !script.source_(line, more)) {
        if (script.typed_ && script.editor_) {
            // Where a person types, the host's editor takes the line, if it has one.
            more = script.editor_(prompt, words, line);
        } else {
            if (script.typed_ && !prompt.empty()) {
                std::fputs(prompt.c_str(), stdout);
                std::fflush(stdout);
            }
            more = static_cast<bool>(std::getline(std::cin, line));
            if (more && !line.empty() && line.back() == '\r') line.pop_back();
        }
        if (script.tap_) script.tap_(more ? &line : nullptr);
    }
    if (!more) return 0;
    nox_push_lstring(vm, line.data(), line.size());
    return 1;
}

void Script::openTerminal() {
    static const NoxFunction functions[] = {
        {"say", terminalSay, 1, 2},
        {"hear", terminalHear, 0, 2},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "terminal", functions);
    nox_register_module(vm_, "terminal");
}

// The games module: the games there are beside this one, for a script
// that offers them (the engine's own launcher does). The host finds them
// and runs the one asked for.

// games.list(): a list of [name, file], a name to show and what to give
// games.run.
int Script::gamesList(NoxVM *vm, int) {
    Script &script = of(vm);
    nox_new_list(vm);
    if (!script.lister_) return 1;
    for (const GameFile &game : script.lister_()) {
        nox_new_map(vm);
        nox_push_lstring(vm, game.name.data(), game.name.size());
        nox_set_field(vm, -2, "name");
        nox_push_lstring(vm, game.file.data(), game.file.size());
        nox_set_field(vm, -2, "file");
        nox_append(vm, -2);
    }
    return 1;
}

// games.run(file): this game ends once the frame is over, and that one
// begins.
int Script::gamesRun(NoxVM *vm, int) {
    size_t length = 0;
    const char *text = nox_check_string(vm, 1, &length);
    if (nox_has_error(vm)) return 0;
    of(vm).run_.assign(text, length);
    return 0;
}

// games.folder(): where a user puts games for the list, or nil.
int Script::gamesFolder(NoxVM *vm, int) {
    const std::string &folder = of(vm).gamesFolder_;
    if (folder.empty()) {
        nox_push_nil(vm);
    } else {
        nox_push_lstring(vm, folder.data(), folder.size());
    }
    return 1;
}

// games.add(): asks the user for a package to add to the games (a file
// dialog of the system); it is in games.list() once chosen. True if there
// is such a way to ask.
int Script::gamesAdd(NoxVM *vm, int) {
    Script &script = of(vm);
    if (script.adder_) script.adder_();
    nox_push_bool(vm, static_cast<bool>(script.adder_));
    return 1;
}

void Script::openGames() {
    static const NoxFunction functions[] = {
        {"list", gamesList, 0, 0},
        {"run", gamesRun, 1, 1},
        {"folder", gamesFolder, 0, 0},
        {"add", gamesAdd, 0, 0},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "games", functions);
    nox_register_module(vm_, "games");
}

// The sound module: short sounds, WAV files beside the main script. The
// host plays them (see setSoundPlayer); here a name is checked once.

// sound.play(name, volume?): plays the file, as loud as volume (0 to 1,
// 1 if left out) of the volume of all.
// The file an argument names, checked to be there; false with an error.
bool Script::soundFile(NoxVM *vm, int at, std::string &name) {
    size_t length = 0;
    const char *text = nox_check_string(vm, at, &length);
    if (nox_has_error(vm)) return false;
    std::filesystem::path path = root_ / std::string(text, length);
    std::u8string wide = path.generic_u8string();
    name.assign(reinterpret_cast<const char *>(wide.data()), wide.size());
    if (!sounds_.contains(name)) {
        std::string bytes;
        if (path.extension() != ".wav") {
            nox_error_kind(vm, "argument", "a sound must be a .wav file");
            return false;
        }
        if (!read(path, bytes)) {
            nox_error_kind(vm, "argument", "no sound file %s", name.c_str());
            return false;
        }
        sounds_.insert(name);
    }
    return true;
}

int Script::soundPlay(NoxVM *vm, int) {
    Script &script = of(vm);
    std::string name;
    if (!script.soundFile(vm, 1, name)) return 0;
    double volume = nox_opt_number(vm, 2, 1);
    if (nox_has_error(vm)) return 0;
    volume = std::clamp(volume, 0.0, 1.0) * script.volume_;
    if (script.player_ && volume > 0) script.player_(name, volume);
    return 0;
}

// sound.volume(volume?): sets how loud all sounds are from now on (0 to
// 1, 0 is silence), if given; the volume as it is.
int Script::soundVolume(NoxVM *vm, int argc) {
    Script &script = of(vm);
    if (argc >= 1 && !nox_is_nil(vm, 1)) {
        double volume = nox_check_number(vm, 1);
        if (nox_has_error(vm)) return 0;
        script.volume_ = std::clamp(volume, 0.0, 1.0);
        // The loops that play are as loud as all else from now on.
        if (script.looper_) {
            for (auto &[name, asked] : script.loops_) script.looper_(name, asked * script.volume_, 0);
        }
    }
    nox_push_number(vm, script.volume_);
    return 1;
}

// sound.loop(name, volume?, fade?): plays the file again and again, as
// loud as volume, getting there in fade seconds (1 if left out); for one
// that plays already, only how loud it is changes.
int Script::soundLoop(NoxVM *vm, int) {
    Script &script = of(vm);
    std::string name;
    if (!script.soundFile(vm, 1, name)) return 0;
    double volume = nox_opt_number(vm, 2, 1);
    double fade = nox_opt_number(vm, 3, 1);
    if (nox_has_error(vm)) return 0;
    volume = std::clamp(volume, 0.0, 1.0);
    if (volume > 0) {
        script.loops_[name] = volume;
    } else {
        script.loops_.erase(name);
    }
    if (script.looper_) script.looper_(name, volume * script.volume_, std::max(fade, 0.0));
    return 0;
}

// sound.stop(name?, fade?): ends the loop of that file, fading for fade
// seconds (1 if left out); every loop with no name (or nil).
int Script::soundStop(NoxVM *vm, int argc) {
    Script &script = of(vm);
    std::string name;
    if (argc >= 1 && !nox_is_nil(vm, 1) && !script.soundFile(vm, 1, name)) return 0;
    double fade = nox_opt_number(vm, 2, 1);
    if (nox_has_error(vm)) return 0;
    if (name.empty()) {
        script.loops_.clear();
    } else {
        script.loops_.erase(name);
    }
    if (script.looper_) script.looper_(name, 0, std::max(fade, 0.0));
    return 0;
}

void Script::openSound() {
    static const NoxFunction functions[] = {
        {"play", soundPlay, 1, 2},
        {"volume", soundVolume, 0, 1},
        {"loop", soundLoop, 1, 3},
        {"stop", soundStop, 0, 2},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "sound", functions);
    nox_register_module(vm_, "sound");
}

}  // namespace lucerna
