// A game kept as it was played, and played again: the tape, the recorder and the proof.
#include <csignal>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#ifndef _WIN32
    #include <sys/wait.h>
    #include <unistd.h>
#endif

#include "core/grid.hpp"
#include "script/proof.hpp"
#include "script/recorder.hpp"
#include "script/script.hpp"
#include "script/tape.hpp"
#include "test.hpp"

using namespace lucerna;
namespace fs = std::filesystem;

TEST(Tape) {
    for (const std::string &bytes : std::vector<std::string>{"", "a", "ab", "abc", "abcd", std::string("\0\xff\x10 x", 5)}) {
        CHECK(fromBase64(toBase64(bytes)) == bytes);
    }
    CHECK(toBase64("Man") == "TWFu");
    CHECK(!fromBase64("abc"));
    CHECK(!fromBase64("ab!d"));
    CHECK(tape::frame(1.0 / 60) == "frame 0.0167");

    Proof proof;
    proof.version = "1.2.3";
    proof.game = "avernus";
    proof.entropy = 18446744073709551615ULL;
    proof.files = {{"avernus.save", "{\"a\":1}\n"}, {"empty", ""}};
    proof.error = "Error: x\n  in y\\z";
    proof.report = "{\"frames\": [{\"locals\": {\"a\": \"b\\nc\"}}]}";
    proof.tape = {tape::display(Display{}), tape::frame(0.5), tape::key("a"), tape::click(1, 2, "left"), tape::frame(0.25)};
    std::string why;
    std::optional<Proof> back = Proof::read(proof.write(), why);
    CHECK(back.has_value());
    if (back) {
        CHECK(back->version == "1.2.3" && back->game == "avernus" && back->entropy == proof.entropy);
        CHECK(back->files == proof.files);
        CHECK(back->error == proof.error);
        CHECK(back->report == proof.report);
        CHECK(back->tape == proof.tape);
        CHECK(back->frames() == 2);
    }
    CHECK(!Proof::read("hello\n", why) && why.find("not a proof") == 0);
    // Found by the fuzzer (tests/fuzz): what is read is written back the
    // same, and a run of frames too long for memory is refused.
    {
        std::optional<Proof> odd = Proof::read(
            "lucerna proof 1\ntape\nkey a\r\r\nframe 0.1 x167 x1\nframe 1 x3abc\n"
            "frame 1 x\nframe 1 x\nframe 0.5 x2\nframe 7\r x1\n",
            why);
        CHECK(odd && odd->tape == std::vector<std::string>({"key a", "frame 0.1 x167 x1", "frame 1 x3abc", "frame 1 x",
                                                            "frame 1 x", "frame 0.5", "frame 0.5", "frame 7"}));
        std::optional<Proof> again = odd ? Proof::read(odd->write(), why) : std::nullopt;
        CHECK(again && odd && again->tape == odd->tape);
        CHECK(!Proof::read("lucerna proof 1\ntape\nframe 0.1 x999999999\n", why) && why.find("longer") != std::string::npos);
        // So is a run short enough in lines of a frame written long.
        CHECK(!Proof::read("lucerna proof 1\ntape\nframe 0." + std::string(4000, '1') + " x2000000\n", why) &&
              why.find("longer") != std::string::npos);
        CHECK(Proof::read("lucerna proof 1\ntape\nframe 0.0167 x2000000\n", why));
    }
    CHECK(!Proof::read("lucerna proof 1\nwhat 1\n", why) && why.find("line 2") == 0);

    // The black box: the store as it was, the lines, runs of frames as one.
    {
        fs::path store = fs::temp_directory_path() / "lucerna-test-box";
        fs::remove_all(store);
        fs::create_directories(store);
        std::ofstream(store / "game.save") << "saved";
        std::ofstream(store / ".hidden") << "not the game's";
        Recorder box;
        CHECK(box.begin(store / ".box", "1.0.0", "game", 7, store));
        for (int i = 0; i < 3; i++) box.give(tape::frame(1.0 / 60));
        box.give(tape::key("a"));
        box.give(tape::frame(0.5));
        CHECK(box.proof("Error: no", "{\"kind\": \"error\"}", store / ".proofs" / "one.proof"));
        std::string text;
        {
            // (Closed before the folder goes: Windows keeps an open file.)
            std::ifstream in(store / ".proofs" / "one.proof");
            std::getline(in, text, '\0');
        }
        CHECK(text.find("frame 0.0167 x3\nkey a\nframe 0.5000\nerror Error: no\nreport {\"kind\": \"error\"}\n") !=
              std::string::npos);
        std::optional<Proof> kept = Proof::read(text, why);
        CHECK(kept && kept->files.size() == 1 && kept->files[0].first == "game.save" && kept->files[0].second == "saved");
        CHECK(kept && kept->tape.size() == 5 && kept->frames() == 4 && kept->error == "Error: no" && kept->entropy == 7);
        CHECK(kept && kept->report == "{\"kind\": \"error\"}");
        box.end();
        CHECK(!fs::exists(store / ".box"));
        fs::remove_all(store);
    }

    // A run fed its tape twice from the same entropy is the same run: the
    // chance nobody can guess comes from the Script's seed.
    fs::path dir = fs::temp_directory_path() / "lucerna-test-tape";
    fs::create_directories(dir);
    {
        std::ofstream(dir / "main.nox") << "import screen;\nimport rl;\nvar dice = rl.rng();\nvar n = 0;\n"
                                           "screen.run([key = fun(k) { n += dice->int(1, 1000); }, "
                                           "draw = fun() { screen.print(0, 0, \"%(n)\"); }]);\n";
    }
    std::string texts[2];
    for (std::string &text : texts) {
        Grid grid;
        Script script(grid);
        script.setEcho(false);
        script.setEntropySeed(42);
        script.load(dir / "main.nox");
        for (std::string_view line : {"key a", "frame 0.1", "key b", "frame 0.1"}) CHECK(tape::feed(script, line));
        CHECK(!tape::feed(script, "jump 3"));
        CHECK(!script.failed());
        text = grid.text();
    }
    CHECK(texts[0] == texts[1]);

    // The keyboard is on the tape: a key is found by its place, and a place
    // is shown as its key, on the keyboard the run was made on.
    {
        std::ofstream(dir / "main.nox") << "import screen;\nvar said = \"\";\n"
                                           "screen.run([key = fun(k) { said = said .. screen.placeOf(k) .. \" \"; }, "
                                           "draw = fun() { screen.print(0, 0, said .. screen.keyAt(\"shift+y\")); }]);\n";
    }
    {
        Grid grid;
        Script script(grid);
        script.setEcho(false);
        script.load(dir / "main.nox");
        CHECK(tape::keys({{"y", "z"}, {"z", "y"}}) == "keys y z z y");
        for (std::string_view line : {"key z", "keys y z z y", "key z", "key ctrl+shift+y", "key up", "frame 0.1"}) {
            CHECK(tape::feed(script, line));
        }
        CHECK(!tape::feed(script, "keys y"));
        CHECK(!script.failed());
        CHECK(grid.text() == "z y ctrl+shift+z up shift+z\n");
        CHECK(tape::feed(script, "keys"));
        script.draw();
        CHECK(grid.text() == "z y ctrl+shift+z up shift+y\n");
    }

    // Put away, the program asks the game to keep what it must (close), and
    // the game goes on.
    {
        std::ofstream(dir / "main.nox") << "import screen;\nvar closed = 0;\n"
                                           "screen.run([close = fun() { closed += 1; return [=]; }, "
                                           "draw = fun() { screen.print(0, 0, \"%(closed)\"); }]);\n";
    }
    {
        Grid grid;
        Script script(grid);
        script.setEcho(false);
        script.load(dir / "main.nox");
        for (std::string_view line : {"frame 0.1", "away", "frame 0.1"}) CHECK(tape::feed(script, line));
        CHECK(!script.failed());
        CHECK(grid.text() == "1\n");
    }

    // A script that fails has Nox's report of it, with its variables.
    {
        std::ofstream(dir / "main.nox") << "fun heal(hp) {\n  return hp + nil;\n}\nheal(7);\n";
    }
    {
        Grid grid;
        Script script(grid);
        script.setEcho(false);
        script.load(dir / "main.nox");
        CHECK(script.failed());
        CHECK(script.report().find("\"function\": \"heal\", \"module\": \"main.nox\", \"line\": 2, "
                                   "\"locals\": {\"hp\": \"7\"}") != std::string::npos);
    }

#ifndef _WIN32
    // A crash ends the box with an error naming it and the scripts' lines.
    {
        std::ofstream(dir / "main.nox") << "import screen;\n"
                                           "fun crash() {\n  print(\"x\");\n}\n"
                                           "screen.run([key = fun(k) { crash(); }]);\n";
    }
    fs::path store = dir / "store";
    fs::create_directories(store);
    pid_t child = fork();
    if (child == 0) {
        Grid grid;
        Script script(grid);
        script.setEcho(false);
        // What the script prints goes to C++ that crashes, as a bug would.
        script.setPrinter([](const char *) { std::raise(SIGSEGV); });
        Recorder box;
        box.begin(store / ".box", "1.0.0", "game", 7, store);
        box.catchCrashes();
        script.load(dir / "main.nox");
        box.give(tape::frame(0.5));
        box.give(tape::frame(0.5));
        box.give(tape::key("a"));
        tape::feed(script, "key a");
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    CHECK(WIFSIGNALED(status) && WTERMSIG(status) == SIGSEGV);
    std::string text;
    {
        std::ifstream in(store / ".box");
        std::getline(in, text, '\0');
    }
    std::optional<Proof> crashed = Proof::read(text, why);
    CHECK(crashed && crashed->frames() == 2 && crashed->tape.size() == 3);
    CHECK(crashed && crashed->error ==
                         "The program crashed (SIGSEGV, a bad memory access) while the scripts ran:\n"
                         "crash (main.nox:3), line 3\nanonymous (main.nox:5), line 5\n");
#endif
    fs::remove_all(dir);
}
