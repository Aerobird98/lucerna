// The game's Nox side: one VM running the game's scripts, and the `screen`
// module they draw with.
//
// The host owns the grid and the frame loop. It loads the main script,
// which calls screen.open and screen.run, and then, every frame, hands the
// script the keys pressed, calls update and draw, and shows the grid.
#pragma once

#include <array>
#include <cstdint>

#include <filesystem>
#include <functional>
#include <initializer_list>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "../core/animation.hpp"
#include "../core/grid.hpp"
#include "../core/overdraw.hpp"
#include "../core/splitmix.hpp"
#include "../voxel/scene.hpp"

struct NoxVM;
struct NoxHandle;
struct NoxDebugIO;

namespace lucerna {

// What screen.open asked for.
struct ScreenConfig {
    int cols = 60;
    int rows = 34;
    int scale = 2;      // Points a pixel of the font, before HiDPI scaling.
    std::string font;   // A PNG pixel font; empty for SDL's built-in one.
    std::string tiles;  // A PNG picture of tiles; empty for none.
    int tileSize = 0;   // Their side in pixels; 0 for the font's unit.
    std::string sheet;  // A PNG picture of both, instead of the two.
    std::string title = "Lucerna";
    bool window = true;  // The window takes the size of the grid; if not, it is left as it is.
    int leastCols = 0;   // The fewest cells the window may be made to hold
    int leastRows = 0;   // (at one pixel a pixel of the font); 0 for any.

    friend bool operator==(const ScreenConfig &, const ScreenConfig &) = default;
};

// What the script may know of where it is shown (screen.display()).
struct Display {
    int width = 0;  // The room for the grid, in pixels.
    int height = 0;
    double density = 1;    // Pixels a point: 1 is about 160 an inch.
    bool touch = false;    // Whether there is a touch screen.
    std::string platform;  // "windows", "linux", "android", "macos"...

    friend bool operator==(const Display &, const Display &) = default;
};

// The keys of the keyboard that are not where a US keyboard has them: the
// place of each (the name of the key a US keyboard has there) and the name
// of the key that is there (screen.keyAt, screen.placeOf).
using Keys = std::map<std::string, std::string>;

// A colour argument of a function of the modules: nil or left out (nothing),
// "#rrggbb", "#rgb" or a number 0xRRGGBB. Reports an error and gives nothing
// for anything else.
std::optional<Color> colorArg(NoxVM *vm, int arg, int argc);

class Script {
   public:
    explicit Script(Grid &grid);
    ~Script();
    Script(const Script &) = delete;
    Script &operator=(const Script &) = delete;

    // Runs the main script in a fresh VM, dropping the one before and all
    // its state. Modules are looked for beside it: `import ui.menu;` reads
    // ui/menu.nox. False if it failed; error() says why.
    bool load(const std::filesystem::path &main);
    // Loads the same main script again, for a script that changed on disk.
    // What the close callback of the one before kept, the new one finds
    // in screen.kept().
    bool reload();
    // The game left and started again, as when the program is quit and
    // opened anew: its close callback saves, and the main script starts
    // with nothing kept (what a monkey does when the game quits).
    bool restart();
    // The game is about to be dropped (the window closes, the game quits
    // or is loaded again): calls its close callback, which saves what it
    // must not lose, a failed script's too (its first error stands).
    // Gives what that returned as JSON text, for screen.kept() of the next
    // load; empty for nil, or no callback.
    std::string closing();

    // Looks for mistakes in the main script, the [tests] beside it and
    // every module they import, running none of them, with the engine's
    // modules there as when it runs (nox_check); and for what a module of
    // the game exports that no script uses. The [tools] are pieces of
    // scripts that use the game's modules too: what they use counts, their mistakes are not told. True
    // if there was nothing to report; error() has what there was.
    bool check(const std::filesystem::path &main, const std::vector<std::filesystem::path> &tests = {},
               const std::vector<std::filesystem::path> &tools = {});

    // The callbacks given to screen.run. Each does nothing once the script
    // has failed, and returns false when this call made it fail.
    bool key(std::string_view name);
    bool update(double seconds);
    // The seconds of all the frames so far: what moves by itself goes by them.
    double time() const { return time_; }
    // The editor's Step Back (back of screen.run): true if the game went
    // back a step, and will call debug.break() where it arrives.
    bool back();
    // Whether the game tells a monkey what it may do (monkey of screen.run).
    bool offers() const { return callbacks_[kMonkey] != nullptr && !failed(); }
    // What it may do now, each as tape lines: a key for a name, the
    // pointer onto a cell and a click there for [x, y]. Empty with nothing
    // offered (the game is busy), or when the call failed (the script has
    // failed then).
    std::vector<std::vector<std::string>> offered();
    bool draw();
    // The mouse or a finger (see core/pointer.hpp): a click with a button
    // ("left", "right", "middle") on a cell, the pointer moving onto
    // another cell or off the grid (leave), a long press, and a drag from
    // a cell to another.
    bool click(int x, int y, std::string_view button);
    bool hover(int x, int y);
    bool leave();
    bool hold(int x, int y);
    bool drag(int fromX, int fromY, int x, int y);
    // What is under the pointer is moved by so many cells: two fingers do
    // that, and a mouse where the script takes it (slides).
    bool slide(double x, double y);
    bool slides() const { return callbacks_[kSlide] != nullptr; }
    // Where the grid is shown; a change calls the script's resize.
    bool setDisplay(const Display &display);
    // The pixels a cell of the grid is wide and high in the font it is drawn
    // in, for screen.display().
    void setUnit(int unit) { unit_ = unit; }
    // How the keyboard is laid out.
    void setKeys(const Keys &keys) { keys_ = keys; }

    const ScreenConfig &config() const { return config_; }
    // The animated tiles, as screen.animate set them.
    const Animations &animations() const { return animations_; }
    // What the voxel module put under the grid, where the grid is open.
    const Scene &scene() const { return scene_; }
    // The characters drawn with the glyph of another, as screen.letter set
    // them.
    const std::unordered_map<char32_t, char32_t> &letters() const { return letters_; }
    // The script called screen.quit().
    bool quitRequested() const { return quit_; }
    // The script failed, to load or in a callback; it stays failed until it
    // is loaded again.
    bool failed() const { return !error_.empty(); }
    const std::string &error() const { return error_; }
    // Nox's report of the error that ended the script (nox_set_report):
    // where it was raised, with the variables of every function running.
    std::string report() const;
    // Makes the script fail with [message], as an error of its own would,
    // for what goes wrong outside it (a font that cannot be read).
    void fail(const std::string &message);

    // Where the chance nobody can guess comes from (rl.rng() with no
    // seed): numbers drawn one after another from a seed, which is new for
    // every Script unless set, so that a recorded run is played again the
    // same (see tape.hpp).
    std::uint64_t entropy() { return entropy_.next(); }
    // The Script whose VM that is (the engine's modules find theirs).
    static Script &of(NoxVM *vm);
    std::uint64_t entropySeed() const { return entropySeed_; }
    void setEntropySeed(std::uint64_t seed) {
        entropySeed_ = seed;
        entropy_ = {seed};
    }

    // Drawing that is likely a mistake (off the grid, text over text: see
    // core/overdraw.hpp) is an error of the script, for runs that check a
    // game (tests, proofs, the monkey); a player's game draws on.
    void setStrict(bool strict) { strict_ = strict; }

    // Most loop turns and calls a callback may take before it is stopped,
    // so that a script stuck in a loop cannot freeze the window. 0: none.
    void setStepLimit(long steps);

    // Measures where the time of the scripts goes (nox_profile_start), from
    // the next load on: when the VM is dropped (a reload, quitting), the
    // report of what it ran is written to standard error.
    void setProfile(bool on) { profile_ = on; }

    // Counts how often each line of the scripts runs, from the next load
    // on: when the VM is dropped, the lines are written to [file] in the
    // tracefile format of LCOV (nox_profile_coverage), each script named by
    // the file it was read from. The first VM's lines replace what the file
    // held, a later one's (after a reload) are added; with [adding], the
    // first one's too (many runs into one file). Empty: none.
    void setCoverage(std::filesystem::path file, bool adding = false) {
        coverage_ = std::move(file);
        coverageWritten_ = adding;
    }

    // Runs the scripts in Nox's debugger (nox_debug_attach), from the next
    // load on: it stops at the first line, at breakpoints and at
    // debug.break(), and takes its commands from standard input. The window
    // waits while it is stopped.
    void setDebug(bool on);

    // Runs the scripts in Nox's debugger talking through [io] instead of
    // the terminal (an editor's, see editor.cpp), from the next load on;
    // [io] must outlive the Script. Null: no debugger.
    void setDebugIO(const NoxDebugIO *io) { debugIO_ = io; }

    // Where the errors of the scripts go (a NoxErrorType, the chunk, the
    // line and the message, as Nox reports them), instead of standard
    // error; error() still has them. None: standard error.
    using ErrorHook = std::function<void(int, const char *, int, const char *)>;
    void setErrorHook(ErrorHook hook) { errorHook_ = std::move(hook); }

    // A VM for the script [main], made as load() makes it (the engine's
    // modules, imports beside it, or beside the game's main.nox for a
    // script in its folder `tests`) but with nothing run yet: for a test
    // runner (editor.cpp), which runs the script and its tests in it.
    // The Script owns it until the next load or its end. Null if it
    // cannot be made; error() says why.
    NoxVM *prepare(const std::filesystem::path &main);

    // Runs [run] on the VM between two frames: what is typed in an
    // editor's console (editor.cpp, Nox's runConsole). Its errors are
    // told as the scripts' are, but do not make the game fail. Gives what
    // [run] gives: false when the editor has gone.
    bool console(bool (*run)(NoxVM *));

    // Where what the scripts print goes; by default standard output.
    void setPrinter(std::function<void(const char *)> printer) { printer_ = std::move(printer); }
    // How the lines of the `terminal` module are met: `typed` where a
    // person types them at a terminal (a line asked for shows its prompt),
    // `styled` where that terminal shows what is said in its style.
    void setTerminal(bool typed, bool styled) {
        typed_ = typed;
        styled_ = typed && styled;
    }
    // How a line is typed at that terminal, where the host has an editor
    // for it: given the prompt and the words a Tab may complete, it puts
    // the line typed in `line`, or says false at the end of the input.
    // With none, a line is read as it comes.
    using LineEditor = std::function<bool(const std::string &prompt, const std::vector<std::string> &words, std::string &line)>;
    void setLineEditor(LineEditor editor) { editor_ = std::move(editor); }
    // The lines of a run played again (a proof's tape), heard in place of
    // those typed: true if it had this one, with `line` and whether there
    // was a line at all (`more`: false is the end of the input); false
    // once it has no more to say, and lines are typed again.
    using LineSource = std::function<bool(std::string &line, bool &more)>;
    void setLineSource(LineSource source) { source_ = std::move(source); }
    // Who is told every line that was typed (null at the end of the
    // input), so that the run can be recorded.
    using LineTap = std::function<void(const std::string *line)>;
    void setLineTap(LineTap tap) { tap_ = std::move(tap); }

    // The folder the store module keeps the game's files in (its saved
    // games); none: the module fails.
    void setStoreDir(std::filesystem::path dir) { storeDir_ = std::move(dir); }

    // How the game's own files are read: the main script, the modules it
    // imports and the check that a picture it names is there. By default
    // straight from the disk; the app reads them through SDL, which also
    // finds them in an Android package. True and the bytes, or false.
    using FileReader = std::function<bool(const std::filesystem::path &, std::string &)>;
    void setReader(FileReader reader) { reader_ = std::move(reader); }

    // How the sound module plays a sound: the file (a WAV beside the main
    // script, already known to be there), how loud, 0 to 1, and how many
    // times as high as it is. With none set, as in tests, sounds are not
    // played.
    using SoundPlayer = std::function<void(const std::string &, double, double)>;
    void setSoundPlayer(SoundPlayer player) { player_ = std::move(player); }
    // And how it plays one again and again: the file, how loud (0 ends
    // it), in how many seconds it gets that loud, and how high. An empty
    // name is every loop.
    using SoundLooper = std::function<void(const std::string &, double, double, double)>;
    void setSoundLooper(SoundLooper looper) { looper_ = std::move(looper); }

    // What the games module tells of and asks for: the games there are to
    // run, each a name to show and a file to run it by, the folder a user
    // puts games in, and the file the script asked to run (games.run), if
    // any. With no lister set, as in tests, there are none.
    struct GameFile {
        std::string name;
        std::string file;
    };
    using GamesLister = std::function<std::vector<GameFile>()>;
    void setGames(GamesLister lister, std::string folder) {
        lister_ = std::move(lister);
        gamesFolder_ = std::move(folder);
    }
    const std::string &runRequested() const { return run_; }
    // How games.add asks the user for a package to add to the games; with
    // none set it does nothing.
    using GamesAdder = std::function<void()>;
    void setGamesAdder(GamesAdder adder) { adder_ = std::move(adder); }

    // Whether errors are also written to stderr as they happen (default).
    void setEcho(bool echo) { echo_ = echo; }

   private:
    // The callbacks given to screen.run, each by its place in the names of
    // them (kCallbacks): the one list there is of them.
    enum Callback { kKey, kUpdate, kDraw, kClick, kHover, kHold, kDrag, kSlide, kResize, kClose, kBack, kMonkey, kCallbackCount };
    static constexpr const char *kCallbacks[kCallbackCount] = {"key",    "update", "draw",  "click", "hover", "hold",
                                                               "drag",   "slide",  "resize", "close", "back", "monkey"};
    // What a callback is told: numbers, texts, and nothing (nil).
    using Told = std::variant<std::monostate, double, std::string_view>;
    // Calls a callback with what it is told. It does nothing once the
    // script has failed or where the script gave none, and returns false
    // when this call made the script fail.
    bool tell(Callback which, std::initializer_list<Told> told = {});
    // Calls the function at the top with its [argc] arguments under it;
    // false, with the error kept, if it failed. Its result is dropped, or
    // with [keep] left at the top.
    bool call(int argc, bool keep = false);

    void close();
    // A fresh VM with the engine's modules, for the main script [main],
    // whose source it reads.
    bool open(const std::filesystem::path &main, std::string &source);
    // Runs the main script in a fresh VM, [kept] there for screen.kept().
    bool run(const std::filesystem::path &main, std::string kept);
    // A file of the disk, whole: false if it cannot be read.
    static bool readFile(const std::filesystem::path &path, std::string &out);
    bool read(const std::filesystem::path &path, std::string &out) const;
    void releaseCallbacks();
    void openScreen();

    // The functions of the modules, each module in a file of its name
    // (screen.cpp, store.cpp, terminal.cpp, games.cpp, sound.cpp,
    // voxel.cpp).
    static int screenOpen(NoxVM *vm, int argc);
    static int screenRun(NoxVM *vm, int argc);
    static int screenQuit(NoxVM *vm, int argc);
    static int screenCols(NoxVM *vm, int argc);
    static int screenRows(NoxVM *vm, int argc);
    static int screenClear(NoxVM *vm, int argc);
    static int screenPut(NoxVM *vm, int argc);
    static int screenPrint(NoxVM *vm, int argc);
    static int screenFill(NoxVM *vm, int argc);
    static int screenGet(NoxVM *vm, int argc);
    static int screenShade(NoxVM *vm, int argc);
    static int screenTile(NoxVM *vm, int argc);
    static int screenDisplay(NoxVM *vm, int argc);
    static int screenKeyAt(NoxVM *vm, int argc);
    static int screenPlaceOf(NoxVM *vm, int argc);
    static int screenKept(NoxVM *vm, int argc);
    static int storeWrite(NoxVM *vm, int argc);
    static int storeRead(NoxVM *vm, int argc);
    static int storeRemove(NoxVM *vm, int argc);
    void openStore();
    static int terminalSay(NoxVM *vm, int argc);
    static int terminalHear(NoxVM *vm, int argc);
    void openTerminal();
    static int voxelModel(NoxVM *vm, int argc);
    static int voxelTicks(NoxVM *vm, int argc);
    static int voxelClear(NoxVM *vm, int argc);
    static int voxelCount(NoxVM *vm, int argc);
    static int voxelPut(NoxVM *vm, int argc);
    static int voxelStain(NoxVM *vm, int argc);
    static int voxelMark(NoxVM *vm, int argc);
    static int voxelLight(NoxVM *vm, int argc);
    static int voxelShow(NoxVM *vm, int argc);
    static int voxelShown(NoxVM *vm, int argc);
    static int voxelUnder(NoxVM *vm, int argc);
    static int voxelCells(NoxVM *vm, int argc);
    void openVoxel();
    static int gamesList(NoxVM *vm, int argc);
    static int gamesRun(NoxVM *vm, int argc);
    static int gamesFolder(NoxVM *vm, int argc);
    static int gamesAdd(NoxVM *vm, int argc);
    void openGames();
    static int soundPlay(NoxVM *vm, int argc);
    static int soundVolume(NoxVM *vm, int argc);
    static int soundLoop(NoxVM *vm, int argc);
    static int soundStop(NoxVM *vm, int argc);
    bool soundFile(NoxVM *vm, int at, std::string &name);
    void openSound();
    static int screenAnimate(NoxVM *vm, int argc);
    static int screenLetter(NoxVM *vm, int argc);

    // The VM's error and module callbacks, in script.cpp.
    friend struct VMHooks;
    // Tells of an error or a warning, as Nox reports it.
    void tell(int type, const char *chunk, int line, const char *message);

    Grid &grid_;
    NoxVM *vm_ = nullptr;
    std::array<NoxHandle *, kCallbackCount> callbacks_{};
    ScreenConfig config_;
    Display display_;
    double time_ = 0;
    int unit_ = 8;
    Keys keys_;
    Animations animations_;
    std::unordered_map<char32_t, char32_t> letters_;
    std::filesystem::path storeDir_;
    std::filesystem::path main_;
    std::filesystem::path root_;  // The folder of the game: where its modules and files are found.
    FileReader reader_;
    SoundPlayer player_;
    SoundLooper looper_;
    GamesLister lister_;
    GamesAdder adder_;
    std::string gamesFolder_;
    std::string run_;                      // The game games.run asked for.
    std::string kept_;                     // What the script before kept over a reload, as JSON.
    struct Looped {
        double volume = 1;
        double pitch = 1;
    };
    std::map<std::string, Looped> loops_;  // The loops playing, and how loud and high each was asked to be.
    std::set<std::string> sounds_;         // The sound files known to be there.
    double volume_ = 1;                    // How loud every sound is, 0 to 1.
    std::string error_;
    long stepLimit_ = 0;
    bool strict_ = false;
    Overdraw overdraw_;  // What the picture being drawn holds, when strict.
    // The overdraw of the grid as it is now; a mistake found is an error.
    static bool drawnWrong(NoxVM *vm, const std::string &fault);
    Overdraw &drawn();
    std::uint64_t entropySeed_ = 0;  // See entropy(); set in the constructor.
    SplitMix entropy_;
    std::filesystem::path coverage_;            // Where the lines that ran go; empty: nowhere.
    bool coverageWritten_ = false;              // Whether this run wrote coverage_ already.
    std::map<std::string, std::string> files_;  // The file each module was read from, by its name.
    bool profile_ = false;
    const NoxDebugIO *debugIO_ = nullptr;  // The debugger's, from the next load on; null: none.
    std::set<std::string> *found_ = nullptr;  // While check() runs: what it has told.
    std::function<void(const char *)> printer_;
    LineEditor editor_;  // How a line is typed at a terminal: see setLineEditor.
    Scene scene_;                        // What the voxel view shows,
    std::map<std::string, int> models_;  // and the numbers of its models by their files.
    LineSource source_;  // The lines of a run played again: see setLineSource.
    LineTap tap_;        // Who is told the lines typed: see setLineTap.
    ErrorHook errorHook_;
    // Errors are told but not kept: the editor's console runs (see
    // console), or a failed script closes (see closing).
    bool aside_ = false;
    bool quit_ = false;
    bool echo_ = true;
    // How the terminal module's lines are met (see setTerminal).
    bool typed_ = false;
    bool styled_ = false;
};

}  // namespace lucerna
