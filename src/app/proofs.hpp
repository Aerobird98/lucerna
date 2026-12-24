// A game's black box, the proofs it leaves and the proof that is played
// again, for every mode that plays a game: the window and the words.
#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "../script/script.hpp"
#include "../script/proof.hpp"
#include "../script/recorder.hpp"
#include "options.hpp"

namespace lucerna {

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

// The black box of a run (script/recorder.hpp) in the store of its game,
// and the proofs that come of it. With no store there is none: begin() is
// not called then, and the rest does nothing.
class BlackBox {
   public:
    // Begins the box of the run [script] is about to begin. The box of a
    // run that ended without quitting is kept as a proof; if the program
    // crashed, crash() is what with, and proof() that proof.
    void begin(const std::filesystem::path &store, const std::string &game, const Script &script);
    void give(const std::string &line) { recorder_.give(line); }
    void flush() { recorder_.flush(); }
    // The script failed: the box as a proof, named for the game and the
    // time. The oldest go past ten.
    void failed(const Script &script);
    void end() { recorder_.end(); }

    const std::string &crash() const { return crash_; }
    // The last proof kept; empty if there is none or it could not be written.
    const std::filesystem::path &proof() const { return proof_; }

   private:
    Recorder recorder_;
    std::filesystem::path store_;
    std::string game_;
    std::string crash_;
    std::filesystem::path proof_;
};

}  // namespace lucerna
