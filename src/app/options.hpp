// What the program was asked to do: its arguments, read.
#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>

struct NoxDebugIO;

namespace lucerna {

// About a second of script work in one callback before it is stopped.
constexpr long kStepLimit = 100'000'000;

struct Options {
    std::filesystem::path main = "main.nox";
    bool named = false;                       // Whether a game was named at all.
    long frames = -1;                         // Quit after this many frames; -1: never.
    bool profile = false;                     // Tell where the scripts' time went.
    bool debug = false;                       // Run the scripts in the debugger.
    std::filesystem::path coverage;           // Write the lines that ran there; empty: don't.
    const NoxDebugIO *debugIO = nullptr;      // An editor's debugger (--dap); none: debug's.
    std::function<void(const char *)> print;  // Where the scripts print; none: standard output.
    std::filesystem::path store;              // Where the game keeps its files; empty: the user's.
    std::string fontPicture;                  // Write the built-in font there and quit.
    std::filesystem::path replay;             // A proof to play again (script/proof.hpp).
    bool proofOnly = false;                   // And quit at its end (--proof).
    std::optional<std::uint64_t> monkey;      // Played by chance from this seed (--monkey).
    std::filesystem::path screens;            // Write what each frame showed there (--screens); empty: don't.
    std::filesystem::path picture;            // Write the last frame there as a PNG, or every one (--picture); empty: don't.
    bool text = false;                        // Play the game in words on the console (--text).
    bool plain = false;                       // And leave its lines to the terminal: no line editor (--plain).
};

// The arguments read into [options]; false if they are not understood.
bool parseArgs(int argc, char **argv, Options &options);

inline constexpr const char *kUsage =
    "usage: lucerna [game] [--frames N] [--store DIR] [--replay PROOF | --proof PROOF | --monkey SEED] [--screens FILE] [--picture FILE.png] [--profile] [--coverage FILE] [--debug]\n"
    "       lucerna [game] --text [--plain] [--store DIR] [--replay PROOF | --proof PROOF]\n"
    "       lucerna --dap\n"
    "       lucerna --test FILE[:NAME]...\n"
    "       lucerna pack FOLDER [FILE.lucerna]\n"
    "       lucerna fuse FILE.lucerna PROGRAM\n"
    "       lucerna check GAME\n"
    "       lucerna --font-picture FILE.png\n"
    "A game is a folder with main.nox in it, or a package of one.\n";

}  // namespace lucerna
