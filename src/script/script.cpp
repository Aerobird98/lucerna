#include "script.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>

#include "../core/utf8.hpp"
#include "../font/tiles.hpp"
#include "args.hpp"
#include "library.hpp"
#include "nox.h"
#include "recorder.hpp"
#include "rl.hpp"
#include "tape.hpp"

namespace lucerna {

bool Script::readFile(const std::filesystem::path &path, std::string &out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::ostringstream text;
    text << file.rdbuf();
    out = text.str();
    return true;
}

// The VM's callbacks, which reach the Script through the config's userData.
struct VMHooks {
    static void reportError(NoxVM *vm, NoxErrorType type, const char *chunk, int line, const char *message) {
        Script::of(vm).tell(type, chunk, line, message);
    }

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

    // `import a.b;` reads a/b.nox beside the main script.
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

void Script::tell(int type, const char *chunk, int line, const char *message) {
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
        default:
            break;
    }
    // A mistake in a module is told once, however many scripts use it.
    if (found_ != nullptr && !found_->insert(text.str()).second) return;
    // Told, not kept (see aside_): the game goes on, or its first
    // error stands.
    if (!aside_) {
        error_ += text.str();
        error_ += '\n';
    }
    if (errorHook_) {
        errorHook_(type, chunk, line, message);
    } else if (echo_ && printer_) {
        printer_((text.str() + "\n").c_str());  // Beside what it prints (an editor's console).
    } else if (echo_) {
        std::cerr << text.str() << '\n';
    }
}

Script::Script(Grid &grid) : grid_(grid) {
    std::random_device device;
    setEntropySeed((static_cast<std::uint64_t>(device()) << 32) ^ device() ^
                   static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
}

bool Script::read(const std::filesystem::path &path, std::string &out) const {
    return reader_ ? reader_(path, out) : readFile(path, out);
}

Script::~Script() { close(); }

Script &Script::of(NoxVM *vm) { return *static_cast<Script *>(nox_get_userdata(vm)); }

// The text on top of the stack, taken off it.
static std::string popText(NoxVM *vm) {
    std::string taken(textAt(vm, -1));
    nox_pop(vm, 1);
    return taken;
}

void Script::close() {
    if (vm_ == nullptr) return;
    releaseCallbacks();
    if (!coverage_.empty() && nox_profile_coverage(vm_, VMHooks::fileOf, nullptr)) {
        std::ofstream out(coverage_, coverageWritten_ ? std::ios::app | std::ios::binary : std::ios::binary);
        out << popText(vm_);
        if (!out) std::cerr << "Cannot write " << coverage_.string() << '\n';
        coverageWritten_ = true;
    }
    // The time of each line, for an editor to show beside the lines (Nox's
    // VS Code extension reads it): the last run's.
    if (profile_ && nox_profile_lines(vm_, VMHooks::fileOf, nullptr)) {
        std::ofstream out("nox-profile.json", std::ios::binary);
        out << popText(vm_);
        if (!out) std::cerr << "Cannot write nox-profile.json\n";
    }
    if (nox_profile_stop(vm_, 0)) {
        std::string report = popText(vm_);
        if (profile_) std::cerr << '\n' << report;
    }
    Recorder::scripts(nullptr);
    nox_free(vm_);
    vm_ = nullptr;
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
    openVoxel();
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
    if (vm_ == nullptr || callbacks_[kClose] == nullptr) return "";
    // A script that failed is asked too, so that a game saves what led to
    // its error and plays it again (a saved game turned into a test, or
    // the game going on once the fix is loaded). Its first error stands.
    bool failedBefore = failed();
    aside_ = failedBefore;
    nox_push_ref(vm_, callbacks_[kClose]);
    bool closed = call(0, true);
    aside_ = false;
    if (!closed) return "";
    std::string text;
    if (nox_type(vm_, -1) != NOX_TYPE_NIL) {
        nox_get_module(vm_, "json");
        nox_get_field(vm_, -1, "encode");
        nox_push_value(vm_, -3);
        if (nox_call(vm_, 1) == NOX_OK) text = textAt(vm_, -1);
        nox_pop(vm_, 2);  // The text (or the error's nil) and the module.
    }
    nox_pop(vm_, 1);
    return text;
}

bool Script::call(int argc, bool keep) {
    if (nox_call(vm_, argc) != NOX_OK) {
        if (error_.empty()) error_ = "The script failed\n";
        return false;
    }
    if (!keep) nox_pop(vm_, 1);
    return true;
}

bool Script::tell(Callback which, std::initializer_list<Told> told) {
    if (failed() || callbacks_[which] == nullptr) return true;
    nox_push_ref(vm_, callbacks_[which]);
    for (const Told &one : told) {
        if (const double *number = std::get_if<double>(&one)) {
            nox_push_number(vm_, *number);
        } else if (const std::string_view *text = std::get_if<std::string_view>(&one)) {
            nox_push_lstring(vm_, text->data(), text->size());
        } else {
            nox_push_nil(vm_);
        }
    }
    return call(static_cast<int>(told.size()));
}

bool Script::key(std::string_view name) { return tell(kKey, {name}); }

bool Script::back() {
    if (failed() || callbacks_[kBack] == nullptr) return false;
    nox_push_ref(vm_, callbacks_[kBack]);
    if (!call(0, true)) return false;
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
    nox_push_ref(vm_, callbacks_[kMonkey]);
    if (!call(0, true)) return found;
    bool wrong = !nox_is_list(vm_, -1);
    for (int i = 0, count = wrong ? 0 : nox_len(vm_, -1); i < count && !wrong; i++) {
        pushItem(vm_, i);
        if (const char *name = nox_to_string(vm_, -1, nullptr); name != nullptr) {
            found.push_back({tape::key(name)});
        } else if (nox_is_list(vm_, -1) && nox_len(vm_, -1) == 2) {
            pushItem(vm_, 0);  // The cell, x...
            nox_push_value(vm_, -2);
            pushItem(vm_, 1);  // ...and y, over a copy of the cell.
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
    time_ += seconds;
    return tell(kUpdate, {seconds});
}

// The mouse or a finger: cells are numbers, a button its name.
bool Script::click(int x, int y, std::string_view button) { return tell(kClick, {1.0 * x, 1.0 * y, button}); }
bool Script::hover(int x, int y) { return tell(kHover, {1.0 * x, 1.0 * y}); }
// The pointer is over no cell: hover(nil, nil).
bool Script::leave() { return tell(kHover, {std::monostate{}, std::monostate{}}); }
bool Script::hold(int x, int y) { return tell(kHold, {1.0 * x, 1.0 * y}); }
bool Script::drag(int fromX, int fromY, int x, int y) { return tell(kDrag, {1.0 * fromX, 1.0 * fromY, 1.0 * x, 1.0 * y}); }
bool Script::slide(double x, double y) { return tell(kSlide, {x, y}); }

bool Script::setDisplay(const Display &display) {
    if (display == display_) return true;
    display_ = display;
    return tell(kResize);
}

void Script::releaseCallbacks() {
    for (NoxHandle *&handle : callbacks_) {
        if (handle != nullptr) nox_unref(vm_, handle);
        handle = nullptr;
    }
}

bool Script::draw() {
    if (failed() || callbacks_[kDraw] == nullptr) return true;
    overdraw_.begin(grid_.cols(), grid_.rows());
    return tell(kDraw);
}

}  // namespace lucerna
