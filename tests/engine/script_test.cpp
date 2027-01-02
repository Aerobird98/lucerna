// What the program does with the scripts of a game, beside what a script test can hold.
#include "script/script.hpp"

#include <filesystem>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "core/color.hpp"
#include "core/grid.hpp"
#include "script/library.hpp"
#include "script/monkey.hpp"
#include "script/tape.hpp"
#include "test.hpp"

using namespace lucerna;

// A script of files by their names, main.nox run, and the grid it draws on.
struct Played {
    explicit Played(std::string main) : Played(std::map<std::string, std::string>{{"main.nox", std::move(main)}}) {}
    explicit Played(std::map<std::string, std::string> given) : files(std::move(given)) {
        script.setEcho(false);
        script.setReader([this](const std::filesystem::path &path, std::string &out) {
            auto found = files.find(path.generic_string());
            if (found == files.end()) return false;
            out = found->second;
            return true;
        });
        script.load("main.nox");
    }

    std::map<std::string, std::string> files;
    Grid grid;
    Script script{grid};
};

// The engine's own screen of games: it lists what the host finds, and asks
// for the one chosen.
TEST(Launcher) {
    Grid grid;
    Script script(grid);
    script.setEcho(false);
    script.setReader([](const std::filesystem::path &path, std::string &out) {
        if (path != "main.nox") return false;
        for (const LibraryModule *module = kLibrary; module->name != nullptr; module++) {
            if (std::string(module->name) == "launcher") out = module->source;
        }
        return !out.empty();
    });
    script.setGames([] { return std::vector<Script::GameFile>{{"avernus", "/games/avernus.lucerna"}, {"lantern", "/games/lantern.lucerna"}}; },
                    "/home/someone/games");
    Display display;
    display.width = 640;
    display.height = 400;
    script.setDisplay(display);
    script.load("main.nox");
    script.update(1.0 / 60);
    script.draw();
    CHECK(!script.failed());
    CHECK(grid.cols() == 40 && grid.rows() == 25);
    CHECK(grid.at(2, 4).glyph == U'a' && grid.at(2, 5).glyph == U'l');
    CHECK(script.runRequested().empty());
    script.key("down");
    script.key("enter");
    CHECK(script.runRequested() == "/games/lantern.lucerna");
    // A finger on a line is the same; no games is said, and nothing under the
    // line that adds one.
    script.load("main.nox");
    script.click(3, 4, "left");
    CHECK(script.runRequested() == "/games/avernus.lucerna");
    script.setGames([] { return std::vector<Script::GameFile>{}; }, "/home/someone/games");
    script.load("main.nox");
    script.draw();
    CHECK(!script.failed());
    CHECK(grid.at(2, 2).glyph == U'N' && grid.at(2, 4).glyph == U'+' && grid.at(2, 6).glyph == U' ' &&
          grid.at(2, 7).glyph == U' ');
    int asked = 0;
    script.setGamesAdder([&asked] { asked++; });
    script.key("enter");
    CHECK(script.runRequested().empty() && asked == 1);
}

// F5 keeps what the close callback returns for the scripts loaded anew;
// a check finds mistakes with the engine's modules there.
TEST(ReloadAndCheck) {
    std::map<std::string, std::string> files = {
        {"main.nox",
         "import screen;\n"
         "var kept = screen.kept();\n"
         "var count = if kept == nil { 0 } else { kept.count };\n"
         "screen.run([key = fun(name) { count += 1; }, close = fun() { return [count = count]; },\n"
         "            draw = fun() { screen.print(0, 0, str(count)); }]);\n"},
        {"bad.nox", "import screen;\nimport parts;\nscreen.opne();\nfun f() { var spare = 1; }\nprint(f, parts.y);\n"},
        {"parts.nox", "return [x = 1];\n"},
        {"use.nox", "import kit;\nimport table;\nprint(kit.a, table.x);\n"},
        {"kit.nox", "fun a() {}\nfun b() {}\nfun c() {}\nreturn [a = a, b = b, c = c];\n"},
        {"kit_test.nox", "import kit;\nfun testB() { kit.b(); }\n"},
        {"table.nox", "return [x = 1, y = 2];\n"},
        {"loose.nox", "import kit;\nprint(kit);\n"},
        {"typo.nox", "import screen;\nfun f() { screen.opne(); }\nreturn [f = f];\n"},
        {"typed.nox", "import typo;\ntypo.f();\n"},
    };
    Played played(files);
    const Grid &grid = played.grid;
    Script &script = played.script;
    script.key("a");
    script.key("b");
    script.draw();
    CHECK(grid.at(0, 0).glyph == U'2');
    CHECK(script.reload());
    script.draw();
    CHECK(grid.at(0, 0).glyph == U'2');
    CHECK(script.closing().find("2") != std::string::npos);  // As JSON.
    // A load of its own starts afresh.
    script.load("main.nox");
    script.draw();
    CHECK(grid.at(0, 0).glyph == U'0');

    CHECK(script.check("main.nox"));
    CHECK(!script.check("bad.nox"));
    CHECK(script.error().find("bad.nox:3: Module 'screen' has no 'opne'.") != std::string::npos);
    CHECK(script.error().find("bad.nox:4: 'spare' is never used.") != std::string::npos);
    CHECK(script.error().find("bad.nox:5: Module 'parts' has no 'y'.") != std::string::npos);
    // What a module exports and no script uses, a test's uses counted; a
    // module that is only a table is read whole, and one that goes
    // somewhere as a value may be read anyhow.
    CHECK(!script.check("use.nox", {"kit_test.nox"}));
    CHECK(script.error() == "kit:4: Module 'kit' exports 'c', which no script uses.\n");
    CHECK(script.check("use.nox", {}, {}, [](const std::string &file) { return file != "kit.nox"; }));
    CHECK(script.check("loose.nox"));
    // A mistake in a module is told once, however many scripts import it.
    CHECK(!script.check("typed.nox", {"typed.nox", "typed.nox"}));
    CHECK(script.error() == "typo:2: Module 'screen' has no 'opne'.\n");
}

// A field laid over the grid by the looks of its numbers, each cell whole.
TEST(Lay) {
    Played played(
        "import rl;\nimport screen;\n"
        "screen.open([cols = 4, rows = 3]);\n"
        "var field = rl.field(4, 4, 1);\nfield->set(1, 1, 2);\nfield->set(2, 1, 3);\n"
        "var mask = rl.field(4, 4);\nmask->set(2, 1, 1);\n"
        "var looks = [(1) = [\".\", \"#808080\"], (2) = [35, 0xffffff, \"#400000\"]];\n"
        "screen.fill(0, 0, 4, 3, \"z\", \"#ffffff\", \"#445566\");\n"
        "screen.lay(1, 1, 9, 9, field, 1, 1, nil, looks, \"#000010\");\n"
        "screen.run([key = fun(name) { screen.lay(1, 1, 9, 9, field, 1, 1, mask, [(1) = [\"x\", 0], (3) = [\"3\", 0x123456, nil]]); }]);\n"
        "for wrong in [nil, [1], [(1) = \".\"], [(1) = [\".\"]], [(1) = [\"..\", 0]], [(1) = [\".\", \"grey\"]], [(1) = [\".\", 0, \"grey\"]], [one = [\".\", 0]]] {\n"
        "  try { screen.lay(0, 0, 4, 3, field, 0, 0, nil, wrong); assert(false); } else e { assert(e.kind == \"argument\"); }\n"
        "}\n");
    const Grid &grid = played.grid;
    const Cell bare{U'z', kWhite, Color::fromHex(0x445566)};
    const Cell floor{U'.', Color::fromHex(0x808080), Color::fromHex(0x000010)};
    CHECK(!played.script.failed());
    CHECK(grid.at(1, 1) == (Cell{U'#', kWhite, Color::fromHex(0x400000)}));
    CHECK(grid.at(2, 1) == bare && grid.at(3, 1) == floor && grid.at(1, 2) == floor && grid.at(0, 1) == bare && grid.at(1, 0) == bare);
    played.script.key("a");
    CHECK(grid.at(2, 1) == (Cell{U'3', Color::fromHex(0x123456), kBlack}) && grid.at(3, 1) == floor);
}

// A letter the font keeps in the cell of another character: the grid
// holds the letter, and the script says what draws it.
TEST(Letters) {
    std::map<std::string, std::string> files = {
        {"main.nox",
         "import screen;\n"
         "screen.letter(\"\xc5\x91\", \"n\");\n"
         "screen.run([draw = fun() { screen.print(0, 0, \"\xc5\x91\"); }]);\n"},
        {"bad.nox", "import screen;\nscreen.letter(\"ab\", \"n\");\n"},
    };
    Played played(files);
    Script &script = played.script;
    script.draw();
    CHECK(played.grid.at(0, 0).glyph == U'\u0151');
    CHECK(script.letters().size() == 1 && script.letters().at(U'\u0151') == U'n');
    // A load of its own starts afresh, and only one character is a letter.
    script.load("bad.nox");
    CHECK(script.failed());
    CHECK(script.letters().empty());
}

// A script that asks which keys are held is told from then on, and one that takes the pointer
// has it until it gives it back or another is loaded.
TEST(Held) {
    Played played(
        "import screen;\n"
        "screen.run([key = fun(name) {\n"
        "  if name == \"m\" { screen.take(true); } else if name == \"n\" { screen.take(false); }\n"
        "  screen.print(0, 0, (for key in [\"w\", \"left_shift\", \"mouse_left\"] { if screen.down(key) { \"+\" } else { \"-\" } })->join(\"\"));\n"
        "}]);\n");
    Script &script = played.script;
    auto held = [&] {
        script.key("x");
        return std::u32string{played.grid.at(0, 0).glyph, played.grid.at(1, 0).glyph, played.grid.at(2, 0).glyph};
    };
    CHECK(!script.asksDown() && !script.takes());
    CHECK(held() == U"---" && script.asksDown());
    CHECK(tape::feed(script, tape::down("w")) && held() == U"+--");
    CHECK(tape::feed(script, tape::down("left_shift")) && tape::feed(script, tape::down("mouse_left")) && held() == U"+++");
    CHECK(tape::feed(script, tape::down("w")) && tape::feed(script, tape::up("w")) && held() == U"-++");
    CHECK(tape::feed(script, tape::up("q")) && !tape::feed(script, "down") && !tape::feed(script, "up") && held() == U"-++");
    script.key("m");
    CHECK(script.takes());
    script.key("n");
    CHECK(!script.takes());
    script.key("m");
    script.load("main.nox");
    CHECK(!script.takes() && !script.failed());
}

// A script that fails is still asked to close, as a game saves what led
// to its error; the first error stands, the close's is told only.
TEST(FailedCloses) {
    std::string main =
        "import screen;\nvar times = 0;\n"
        "screen.run([key = fun(name) { error(\"first\"); },\n"
        "            close = fun() { times += 1; if times > 1 { error(\"second\"); } return [times = times]; }]);\n";
    Played played(main);
    Script &script = played.script;
    script.key("a");
    CHECK(script.failed());
    CHECK(script.closing().find("1") != std::string::npos);
    CHECK(script.closing().empty());
    CHECK(script.error().find("first") != std::string::npos);
    CHECK(script.error().find("second") == std::string::npos);
}

// A game tells its monkey what a player could do: keys, and cells to
// click; the monkey does one of those half the time.
TEST(MonkeyOffers) {
    std::string main =
        "import screen;\nvar wrong = false;\n"
        "screen.run([monkey = fun() { return if wrong { [true] } else { [\"a\", [3, 4]] }; },\n"
        "            key = fun(name) { wrong = true; }]);\n";
    Played played(main);
    Script &script = played.script;
    CHECK(script.offers());
    std::vector<std::vector<std::string>> offers = script.offered();
    CHECK(offers.size() == 2);
    CHECK(offers.size() == 2 && offers[0] == std::vector<std::string>{tape::key("a")});
    CHECK(offers.size() == 2 && offers[1] == (std::vector<std::string>{tape::hover(3, 4), tape::click(3, 4, "left")}));
    Monkey monkey(1);
    int offered = 0;
    for (int i = 0; i < 400; i++) {
        std::vector<std::string> lines = monkey.frame(10, 10, [&] { return offers; });
        if (lines == offers[0] || lines == offers[1]) offered++;
    }
    CHECK(offered > 30 && offered < 70);  // Half of about a hundred.
    script.key("b");
    CHECK(script.offered().empty());
    CHECK(script.failed());
    CHECK(script.error().find("monkey must give") != std::string::npos);
}

// The terminal module: a line is said in its style only where a person
// reads it at a terminal, and plain anywhere else.
TEST(Terminal) {
    for (bool styled : {false, true}) {
        Grid grid;
        Script script(grid);
        script.setEcho(false);
        script.setReader([](const std::filesystem::path &path, std::string &out) {
            if (path != "main.nox") return false;
            out =
                "import terminal;\nterminal.say(\"a\");\nterminal.say(\"b\", \"red\");\n"
                "terminal.say(\"c\", \"none such\");\nterminal.say(\"d\", nil);\n";
            return true;
        });
        static std::string said;
        said.clear();
        script.setPrinter([](const char *text) { said += text; });
        script.setTerminal(styled, styled);
        CHECK(script.load("main.nox"));
        CHECK(said == (styled ? "a\n\x1b[31mb\x1b[0m\nc\nd\n" : "a\nb\nc\nd\n"));
    }
    // Styles are for a terminal a person types at: none without one.
    Grid grid;
    Script script(grid);
    script.setTerminal(false, true);
    script.setEcho(false);
    script.setReader([](const std::filesystem::path &path, std::string &out) {
        if (path != "main.nox") return false;
        out = "import terminal;\nterminal.say(\"b\", \"bold\");\n";
        return true;
    });
    static std::string plain;
    plain.clear();
    script.setPrinter([](const char *text) { plain += text; });
    CHECK(script.load("main.nox"));
    CHECK(plain == "b\n");
}
