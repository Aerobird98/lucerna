// The Lucerna program: an SDL3 window that runs a game written in Nox.
// Built with LUCERNA_TEXT_ONLY it has no SDL in it and opens no window:
// it plays a game in words (--text), and checks, tests and packs one.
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
#if !defined(LUCERNA_TEXT_ONLY)
    #include <SDL3/SDL.h>
    #include <SDL3/SDL_main.h>
#endif

#include <iostream>
#include <streambuf>
#include <string>

#include "modes.hpp"
#include "options.hpp"

using namespace lucerna;

#ifdef LUCERNA_APK
// An Android app shows no standard output or error: what the program writes there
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
#ifdef LUCERNA_APK
    static LogBuffer log;
    std::cout.rdbuf(&log);
    std::cerr.rdbuf(&log);
#endif
    if (argc > 1 && std::string(argv[1]) == "check") return check(argc, argv);
    if (argc > 1 && std::string(argv[1]) == "pack") return pack(argc, argv);
    if (argc > 1 && std::string(argv[1]) == "fuse") return fuse(argc, argv);
#ifdef LUCERNA_DAP
    if (argc == 2 && std::string(argv[1]) == "--dap") return debugForEditor();
    if (argc > 2 && std::string(argv[1]) == "--test") return test(argv + 2, argc - 2);
#endif
    Options options;
    if (!parseArgs(argc, argv, options)) {
        std::cerr << kUsage;
        return 2;
    }
    return options.text ? text(options) : play(options);
}