// Where a game's black box and its proofs are kept (script/recorder.hpp),
// for every mode that plays a game: the window and the words.
#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "../script/script.hpp"
#include "../script/proof.hpp"
#include "../script/recorder.hpp"
#include "options.hpp"

namespace lucerna {

// In a game's store, under names a game cannot give its own files (they
// begin with a dot).
extern const std::filesystem::path kBox;
extern const std::filesystem::path kProofs;

// What every mode sets of a script the same way: the most steps a call
// may take, and where the lines that ran are counted (--coverage, or
// LUCERNA_COVERAGE for many runs into one file).
void configure(Script &script, const Options &options);

// The proof to play again (--replay, --proof), if there is one. Its store,
// as the run began, is in a folder of its own (the user's saves stay as
// they are), which goes when this does.
class Replay {
   public:
    Replay() = default;
    ~Replay();
    Replay(const Replay &) = delete;
    Replay &operator=(const Replay &) = delete;

    // Reads the proof the options name, if any; false with a word to
    // standard error if it cannot be read.
    bool open(const Options &options);

    std::optional<Proof> proof;
    std::filesystem::path store;
};

// The box the run before left in [store], if it ended without quitting,
// kept as a proof; gives that proof and what the program crashed with in
// [crash], or nothing if it did not crash.
std::filesystem::path boxLeft(const std::filesystem::path &store, const std::string &game, std::string &crash);

// The black box of a run that failed, as a proof among the store's,
// named for the game and the time; the oldest go past ten. Empty if it
// could not be written.
std::filesystem::path keepProof(Recorder &box, const std::filesystem::path &store, const std::string &game,
                                const std::string &error, const std::string &report);

}  // namespace lucerna
