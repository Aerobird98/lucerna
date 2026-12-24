// A tape: everything a script was given, line by line, so that a run can
// be played again exactly (the game itself is deterministic from it), and
// a proof: a tape with what the run began from and how it failed.
#pragma once

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../core/splitmix.hpp"

struct NoxVM;

namespace lucerna {

class Script;
struct Display;
struct PointerEvent;

// A line of a tape is one call of the script:
//
//   key NAME                 a key (bare NAME too, as tests/engine/scripts/*.keys)
//   click X Y BUTTON         the mouse or a finger (core/pointer.hpp)
//   hover X Y | leave | hold X Y | drag FROMX FROMY X Y
//   display W H DENSITY TOUCH PLATFORM   where the grid is shown
//   keys [PLACE NAME]...     the keys that are not where a US keyboard has
//                            them (Keys); none of it on a tape is none
//   frame SECONDS            a frame: update(SECONDS), then draw(); the
//                            seconds to 1/10000, live too (see frame())
//   reload                   the scripts loaded again (F5)
//   restart                  the game quit and started anew (Script::restart)
//   line TEXT                a line typed at a terminal (terminal.hear)
//   end                      and the end of what was typed
//   away                     the program put away (another app, on a phone:
//                            it may never come back): the script's close
//                            is called, and the game goes on
namespace tape {

std::string key(std::string_view name);
std::string click(int x, int y, std::string_view button);
std::string hover(int x, int y);
std::string leave();
std::string hold(int x, int y);
std::string drag(int fromX, int fromY, int x, int y);
// What the pointer did (core/pointer.hpp), as the line of it.
std::string pointer(const PointerEvent &event);
std::string display(const Display &display);
std::string keys(const std::map<std::string, std::string> &keys);  // Keys.
// A frame's line. The seconds are rounded to what the line can say, and a
// run feeds the script the line, not the seconds, so that the script gets
// the same number whether it runs or is played again.
std::string frame(double seconds);
std::string reload();
std::string restart();
std::string away();
// A line typed at a terminal (the game in words), and the end of what
// was typed. These a script asks for itself (terminal.hear), so feed()
// gives none of them: heard() reads them back.
std::string line(std::string_view text);
std::string end();
// The text of a `line` of a tape; nullopt for any other line.
std::optional<std::string> heard(std::string_view line);

// Gives the script one line of a tape. False for a line that is none.
bool feed(Script &script, std::string_view line);

}  // namespace tape

// A proof is a text file of lines too: a header (`lucerna proof 1`), then
// `version`, `game`, `entropy` (Script::entropySeed), `file NAME BASE64`
// for each file the game's store held when the run began, `error TEXT`
// (what the script failed with, if it did: \n for a new line, \\ for \),
// `report JSON` (Nox's report of that error: the variables of every
// function running when it was raised, see nox_set_report), and `tape`
// followed by the lines of the tape. A box ends with its `error` and
// `report` after the tape, as does one of a program that crashed. Kept text, so that a proof
// can be read and diffed. Frames in a row of the same length are one line
// there, `frame SECONDS xCOUNT`.
struct Proof {
    std::string version;   // Of the engine that recorded it.
    std::string game;      // Its name, as the store is named.
    std::uint64_t entropy = 0;
    std::vector<std::pair<std::string, std::string>> files;  // The store as the run began: name, bytes.
    std::string error;     // What the script failed with; empty if it did not.
    std::string report;    // Nox's report of the error (JSON); empty without one.
    std::vector<std::string> tape;

    std::string write() const;
    // The proof in a text; nullopt and why if it is not one.
    static std::optional<Proof> read(std::string_view text, std::string &why);
    // How many frames the tape holds.
    long frames() const;
};

// The black box: a proof written as a run goes, to the file `path`, so
// that what led to an error, or to a crash of the program, is there when
// it is wanted. begin() writes the header and the store as it is; give()
// adds a line. The file is made whole (flushed) at most every second and
// when asked (see flush), and removed by end() when the run ends well.
class Recorder {
   public:
    // Begins the box: the store's files as they are now (not those whose
    // names begin with '.', which a game cannot write).
    bool begin(const std::filesystem::path &path, const std::string &version, const std::string &game,
               std::uint64_t entropy, const std::filesystem::path &store);
    void give(const std::string &line);
    void flush();
    // The box with the error and Nox's report of it, as a proof, written
    // to `to`.
    bool proof(const std::string &error, const std::string &report, const std::filesystem::path &to);
    // A crash of the program (a signal: a bug in C++ or in C) ends this
    // box with an error that names it and the lines the scripts of `vm`
    // were at (see scripts), as a run that failed does, and the program
    // then ends as the crash would have. Until end() or another box.
    void catchCrashes();
    // The scripts whose lines a crash names: the VM that runs, or nullptr.
    static void scripts(NoxVM *vm);
    // The run ended well: no box is left.
    void end();
    bool recording() const { return file_ != nullptr; }
    ~Recorder();

   private:
    static void crashed(int signal);
    void put(const std::string &line);
    void flushFrames();
    std::filesystem::path path_;
    std::FILE *file_ = nullptr;
    std::string frame_;  // The frame line held back, and how many in a row.
    long frames_ = 0;
    long since_ = 0;     // Frames since the last flush.
};

// A monkey: input by chance, for a game to be played by nothing that
// knows it (lucerna --monkey SEED). Each frame it may press a key (of
// those games commonly read: letters, digits, arrows, the keypad, enter,
// escape, ...), use the pointer on a cell of the grid, or now and then
// show the grid on a display of another size or kind or put the program
// away; the lines are
// tape lines, so its run is recorded, and a failure leaves a proof like any
// other. The same seed gives the same lines. A game that knows better
// says what a player could do (monkey of screen.run), and half the time
// the monkey does one of those: it gets past the menus and into the game.
// While the game offers nothing, it mostly waits.
class Monkey {
   public:
    explicit Monkey(std::uint64_t seed) : random_{seed} {}
    // What a game offers its monkey: each thing a player could do now, as
    // tape lines.
    using Offers = std::function<std::vector<std::vector<std::string>>()>;
    // What it does in a frame of a grid of cols x rows; often nothing.
    // Given [offered], half of what it does is one of those; while nothing
    // is offered it does a quarter as much.
    std::vector<std::string> frame(int cols, int rows, const Offers &offered = nullptr);

   private:
    int below(int n) { return static_cast<int>(random_.next() % static_cast<std::uint64_t>(n)); }
    SplitMix random_;
};

// Base64, for the bytes of a file on one line.
std::string toBase64(std::string_view bytes);
std::optional<std::string> fromBase64(std::string_view text);

}  // namespace lucerna
