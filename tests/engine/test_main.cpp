// The tests: the core in C++, then the scripts in tests/engine/scripts and the
// steps of the tutorial in tests/tutorial.
#include <algorithm>
#include <array>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#ifndef _WIN32
    #include <sys/wait.h>
    #include <unistd.h>
#endif

#include "core/animation.hpp"
#include "core/color.hpp"
#include "core/crew.hpp"
#include "core/disk.hpp"
#include "core/dungeon.hpp"
#include "core/grid.hpp"
#include "core/number.hpp"
#include "core/overdraw.hpp"
#include "core/pace.hpp"
#include "core/pad.hpp"
#include "core/pointer.hpp"
#include "core/rng.hpp"
#include "core/sight.hpp"
#include "core/utf8.hpp"
#include "core/ways.hpp"
#include "font/atlas.hpp"
#include "font/font.hpp"
#include "font/sheet.hpp"
#include "font/tiles.hpp"
#include "pack/pack.hpp"
#include "script/library.hpp"
#include "script/monkey.hpp"
#include "script/proof.hpp"
#include "script/recorder.hpp"
#include "script/script.hpp"
#include "script/tape.hpp"
#include "voxel/model.hpp"
#include "voxel/painter.hpp"
#include "voxel/scene.hpp"

using namespace lucerna;
namespace fs = std::filesystem;

static int failures = 0;

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": failed: " #condition "\n"; \
            failures++;                                                               \
        }                                                                             \
    } while (0)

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

static void testPack() {
    std::string error;
    std::string bytes;
    std::string big(5000, 'x');
    CHECK(packFiles({{"main.nox", "print(1);"}, {"art/sheet.png", big}}, bytes, error));
    CHECK(bytes.size() < big.size());
    std::string again;
    CHECK(packFiles({{"main.nox", "print(1);"}, {"art/sheet.png", big}}, again, error) && again == bytes);
    std::optional<Package> package = Package::open(bytes, error);
    CHECK(package.has_value());
    if (package) {
        std::string out;
        CHECK(package->read("main.nox", out) && out == "print(1);");
        CHECK(package->read("./art/sheet.png", out) && out == big);
        CHECK(package->read("art\\sheet.png", out) && out == big);
        CHECK(!package->read("none.nox", out));
        CHECK(!package->read("art", out));
        CHECK(package->names() == std::vector<std::string>({"main.nox", "art/sheet.png"}));
    }
    // Found by the fuzzer: a file that says it is far longer than its packed
    // bytes can make (here 4 GB) is not read, and its room not asked for.
    {
        std::string bomb = bytes;
        std::size_t entry = bomb.rfind("PK\x01\x02");  // The central record of art/sheet.png.
        CHECK(entry != std::string::npos);
        for (int i = 0; i < 4; i++) bomb[entry + 24 + static_cast<std::size_t>(i)] = '\xff';
        std::optional<Package> broken = Package::open(bomb, error);
        std::string out;
        CHECK(broken && broken->read("main.nox", out) && !broken->read("art/sheet.png", out));
    }
    // A folder packed: its tools, its tests and its art stay out.
    {
        std::filesystem::path folder = std::filesystem::temp_directory_path() / "lucerna_pack_test";
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder / "tools");
        std::filesystem::create_directories(folder / "tests");
        std::filesystem::create_directories(folder / "art");
        for (const char *name : {"main.nox", "rules.nox", "rules_test.nox", "tools/measure.nox", "tests/screens.txt", "art/tiles.py"}) {
            std::ofstream(folder / name) << "print(1);";
        }
        std::string packed;
        CHECK(packFolder(folder, "0", packed, error));
        std::optional<Package> fromFolder = Package::open(packed, error);
        CHECK(fromFolder.has_value());
        if (fromFolder) {
            std::vector<std::string> names = fromFolder->names();
            std::sort(names.begin(), names.end());
            CHECK(names == std::vector<std::string>({"main.nox", "package.txt", "rules.nox"}));
        }
        std::filesystem::remove_all(folder);
    }
    // What a package says of itself.
    PackageInfo info = parseInfo("name: avernus\r\ntitle:  Lucerna: Avernus \nengine: 0.99.40\nother: x\n");
    CHECK(info.name == "avernus" && info.title == "Lucerna: Avernus" && info.engine == "0.99.40");
    CHECK(parseInfo("name: ../up").name.empty() && parseInfo("no colon").name.empty());
    CHECK(parseInfo(infoText(info)).title == info.title);
    CHECK(laterVersion("1.0.0", "0.99.40") && laterVersion("0.99.41", "0.99.40") && laterVersion("0.100", "0.99.40"));
    CHECK(!laterVersion("0.99.40", "0.99.40") && !laterVersion("0.99", "0.99.0") && !laterVersion("", "0.1"));
    std::string told;
    CHECK(packFiles({{"package.txt", infoText(info)}, {"main.nox", ""}}, told, error));
    std::optional<Package> telling = Package::open(told, error);
    CHECK(telling && telling->info().name == "avernus" && telling->info().engine == "0.99.40");
    CHECK(package && package->info().name.empty());
    // No archive, and an archive that is no game.
    CHECK(!Package::open("not a zip", error));
    std::string other;
    CHECK(packFiles({{"readme.txt", "hello"}}, other, error));
    CHECK(!Package::open(other, error) && error.find("main.nox") != std::string::npos);
    // A program with a package after it, and with another in its place.
    std::string program = "the program";
    std::string one = fused(program, bytes);
    CHECK(one.size() == program.size() + bytes.size() + 16);
    std::string two = fused(one, other);
    CHECK(two.size() == program.size() + other.size() + 16);
    std::filesystem::path file = std::filesystem::temp_directory_path() / "lucerna_test_fused";
    CHECK(writeWhole(file, one));
    std::optional<std::string> found = fusedPackage(file);
    CHECK(found && *found == bytes);
    CHECK(writeWhole(file, program));
    CHECK(!fusedPackage(file));
    std::filesystem::remove(file);
}

// A file whose name is not in ASCII, written and read whole.
static void testDisk() {
    std::filesystem::path file = std::filesystem::temp_directory_path() / pathOf("lucerna_test_kő.txt");
    CHECK(textOf(file.filename().u8string()) == "lucerna_test_kő.txt");
    std::string bytes("a\r\n\0b", 5);
    std::string read;
    CHECK(writeWhole(file, bytes) && readWhole(file, read) && read == bytes);
    std::filesystem::remove(file);
    CHECK(!readWhole(file, read) && !writeWhole(file / "in it", bytes));

    // A folder of one's own, which goes with all in it; and what files it has.
    std::filesystem::path gone;
    {
        TempFolder folder("lucerna_test");
        gone = folder.path();
        CHECK(std::filesystem::is_directory(gone) && filesIn(gone).empty());
        std::filesystem::create_directory(gone / "deeper");
        CHECK(writeWhole(gone / "b", "") && writeWhole(gone / "a", "") && writeWhole(gone / "deeper" / "c", ""));
        CHECK((filesIn(gone) == std::vector<std::filesystem::path>{gone / "a", gone / "b"}));
        TempFolder other;
        CHECK(other.path().empty());
        other = std::move(folder);
        CHECK(other.path() == gone);
    }
    CHECK(!std::filesystem::exists(gone) && filesIn(gone).empty());
}

// The engine's own screen of games: it lists what the host finds, and asks
// for the one chosen.
static void testLauncher() {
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
static void testReloadAndCheck() {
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
    CHECK(script.check("loose.nox"));
    // A mistake in a module is told once, however many scripts import it.
    CHECK(!script.check("typed.nox", {"typed.nox", "typed.nox"}));
    CHECK(script.error() == "typo:2: Module 'screen' has no 'opne'.\n");
}

// A field laid over the grid by the looks of its numbers, each cell whole.
static void testLay() {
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
static void testLetters() {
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

// A script that fails is still asked to close, as a game saves what led
// to its error; the first error stands, the close's is told only.
static void testFailedCloses() {
    std::string main = "import screen;\nvar times = 0;\n"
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
static void testMonkeyOffers() {
    std::string main = "import screen;\nvar wrong = false;\n"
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

static void testNumberIn() {
    CHECK(numberIn<int>("12") == 12 && numberIn<int>("-12") == -12 && numberIn<std::uint32_t>("ff", 16) == 255u);
    for (const char *none : {"", "x", "12x", " 12", "-1", "4294967296"}) CHECK(!numberIn<std::uint32_t>(none));
}

static void testColor() {
    CHECK(Color::parse("#ff8000") == Color::fromHex(0xff8000));
    CHECK(Color::parse("#F80") == Color::fromHex(0xff8800));
    CHECK(!Color::parse("ff8000"));
    CHECK(!Color::parse("#ff80"));
    CHECK(!Color::parse("#gg0000") && !Color::parse("#00000g") && !Color::parse("#-12345") && !Color::parse("#+12"));
}

static void testUtf8() {
    std::string text = "a\xc3\xa9\xe2\x94\x80\xf0\x9f\x99\x82";  // a é ─ 🙂
    std::u32string decoded = decodeUtf8(text);
    CHECK(decoded == U"aé─\U0001F642");
    std::string encoded;
    for (char32_t c : decoded) appendUtf8(encoded, c);
    CHECK(encoded == text);
    // A lone continuation byte, a cut sequence and an overlong '/'.
    CHECK(decodeUtf8("\x80") == U"�");
    CHECK(decodeUtf8("\xe2\x94") == U"��");
    CHECK(decodeUtf8("\xc0\xaf") == U"��");
}

static void testGrid() {
    Grid grid(5, 3);
    CHECK(grid.text().empty());

    grid.put(1, 1, U'@', Color::fromHex(0xffff00));
    CHECK(grid.at(1, 1).glyph == U'@');
    CHECK(grid.at(1, 1).fg == Color::fromHex(0xffff00));
    CHECK(grid.at(1, 1).bg == kBlack);
    grid.put(9, 9, U'x');  // Outside: nothing.

    // A colour left out keeps the cell's.
    grid.put(1, 1, U'#', std::nullopt, Color::fromHex(0x0000ff));
    CHECK(grid.at(1, 1).fg == Color::fromHex(0xffff00));
    CHECK(grid.at(1, 1).bg == Color::fromHex(0x0000ff));

    // Cut at both edges.
    CHECK(grid.print(-2, 0, U"abcdefg") == 5);
    CHECK(grid.text() == "cdefg\n #\n");
    CHECK(grid.print(3, 2, U"xyz") == 2);
    CHECK(grid.print(0, 3, U"no") == 0);

    grid.fill(-1, -1, 3, 3, U'.');
    CHECK(grid.text() == "..efg\n..\n   xy\n");

    grid.clear(Color::fromHex(0x102030));
    CHECK(grid.text().empty());
    CHECK(grid.at(4, 2).bg == Color::fromHex(0x102030));
}

// A picture of 16 by 16 glyphs, each [w] by [h] pixels: 'A' is a solid
// glyph, '?' its top row only, the rest empty. Opaque black and white, or
// with transparency.
static std::vector<std::uint8_t> picture(int w, int h, bool transparent) {
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(16 * w) * 16 * h * 4, 0);
    for (std::size_t i = 0; i < rgba.size(); i += 4) rgba[i + 3] = transparent ? 0 : 255;
    auto ink = [&](int index, int x, int y) {
        std::size_t at = (static_cast<std::size_t>(index / 16 * h + y) * 16 * w + index % 16 * w + x) * 4;
        rgba[at] = rgba[at + 1] = rgba[at + 2] = rgba[at + 3] = 255;
    };
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) ink('A', x, y);
    }
    for (int x = 0; x < w; x++) ink('?', x, 0);
    return rgba;
}

// Whether every open cell of a level is reached from its first room, by
// the four directions.
static bool inOnePiece(const Dungeon &level) {
    const Field &tiles = level.tiles;
    int open = 0;
    for (int y = 0; y < tiles.height(); y++) {
        for (int x = 0; x < tiles.width(); x++) open += tiles.at(x, y) != 0 ? 1 : 0;
    }
    Cells<int> reached(tiles.width(), tiles.height(), 0);
    const Dungeon::Room &first = level.rooms.at(0);
    std::vector<Point> found{{first.x + first.width / 2, first.y + first.height / 2}};
    reached.at(found[0]) = 1;
    for (std::size_t head = 0; head < found.size(); head++) {
        for (Point d : {Point{1, 0}, Point{-1, 0}, Point{0, 1}, Point{0, -1}}) {
            Point next{found[head].x + d.x, found[head].y + d.y};
            if (tiles.at(next.x, next.y) == 0 || reached.at(next) != 0) continue;
            reached.at(next) = 1;
            found.push_back(next);
        }
    }
    return static_cast<int>(found.size()) == open;
}

// Every dungeon is one piece, walled in, with rooms and no dead ends.
static void testDungeon() {
    for (int seed = 1; seed <= 20; seed++) {
        Rng rng(static_cast<std::uint64_t>(seed));
        int width = seed % 2 == 0 ? 60 : 59;
        int height = 31;
        Dungeon level = dungeon(width, height, rng, {});
        const Field &tiles = level.tiles;
        bool walled = true;
        for (int x = 0; x < width; x++) walled = walled && tiles.at(x, 0) == 0 && tiles.at(x, height - 1) == 0;
        for (int y = 0; y < height; y++) walled = walled && tiles.at(0, y) == 0 && tiles.at(width - 1, y) == 0;
        CHECK(walled);
        CHECK(level.rooms.size() >= 5);

        bool noDeadEnds = true;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (tiles.at(x, y) == 0) continue;
                int exits = (tiles.at(x + 1, y) != 0) + (tiles.at(x - 1, y) != 0) + (tiles.at(x, y + 1) != 0) +
                            (tiles.at(x, y - 1) != 0);
                noDeadEnds = noDeadEnds && exits >= 2;
            }
        }
        CHECK(noDeadEnds);
        CHECK(inOnePiece(level));
    }
    // Rooms drawn by hand: a plan with a problem is told apart, and a
    // good one comes out as drawn, turned any way, in one piece with the
    // rest, its marks reported where they lie.
    DungeonPlan plan{{"..#..", "..T..", "..~..", ".....", "#...#"}, 1};
    CHECK(planProblem(plan, "#T").empty());
    CHECK(!planProblem({{"....", "....", "...."}, 1}, "#").empty());
    CHECK(!planProblem({{"...", ".#.", "..."}, 1}, "#").empty());
    CHECK(!planProblem({{".#.", "###", ".#."}, 1}, "#").empty());
    CHECK(!planProblem({{"#.#", "...", "###"}, 1}, "#").empty());
    CHECK(!planProblem({{"...", "..", "..."}, 1}, "#").empty());
    CHECK(planProblem({{".#...", ".#.#.", "...#."}, 1}, "#").empty());
    for (int seed = 1; seed <= 10; seed++) {
        Rng rng(static_cast<std::uint64_t>(seed));
        DungeonOptions options;
        options.plans = {plan};
        options.planned = 0.5;
        options.solid = "#T";
        options.loopLength = 10;
        Dungeon level = dungeon(61, 31, rng, options);
        CHECK(inOnePiece(level));
        int planned = 0;
        for (const Dungeon::Room &room : level.rooms) {
            if (room.shape != Dungeon::Shape::Plan) continue;
            planned++;
            CHECK(room.plan == 0 && room.width == 5 && room.height == 5 && room.marks.size() == 2);
            int floor = 0;
            for (int y = room.y; y < room.y + 5; y++) {
                for (int x = room.x; x < room.x + 5; x++) floor += level.tiles.at(x, y) == 1 ? 1 : 0;
            }
            CHECK(floor == 21);
            for (const Dungeon::Mark &mark : room.marks) {
                CHECK(mark.mark == 'T' || mark.mark == '~');
                CHECK(level.tiles.at(mark.x, mark.y) == (mark.mark == 'T' ? 0 : 1));
                // Both are on a middle line of the room.
                CHECK(mark.x == room.x + 2 || mark.y == room.y + 2);
            }
        }
        CHECK(planned > 0);
    }
    // Caves and plans side by side leave a cave with rock beyond every way
    // out of it now and then, where no door can lead on: a tunnel does, but
    // never through the rock of a plan.
    for (int seed = 1; seed <= 300; seed++) {
        Rng rng(static_cast<std::uint64_t>(seed));
        DungeonOptions options;
        options.caves = 1;
        options.plans = {{{"#T.##", "##.##", ".....", "##.#T", "##.##"}, 1}};
        options.planned = 0.5;
        options.solid = "#T";
        Dungeon level = dungeon(61, 31, rng, options);
        CHECK(inOnePiece(level));
        for (const Dungeon::Room &room : level.rooms) {
            for (const Dungeon::Mark &mark : room.marks) CHECK(level.tiles.at(mark.x, mark.y) == (mark.mark == 'T' ? 0 : 1));
        }
    }
    // The same seed, the same dungeon.
    Rng a(5);
    Rng b(5);
    Dungeon first = dungeon(41, 21, a, {});
    Dungeon second = dungeon(41, 21, b, {});
    bool same = first.rooms.size() == second.rooms.size();
    for (int y = 0; y < 21; y++) {
        for (int x = 0; x < 41; x++) same = same && first.tiles.at(x, y) == second.tiles.at(x, y);
    }
    CHECK(same);
}

// A mouse or a finger: clicks, holds and drags out of its raw events.
static void testPointer() {
    using Kind = PointerEvent::Kind;
    using Events = std::vector<PointerEvent>;
    auto at = [](int x, int y) { return Pointer::Cell(std::make_pair(x, y)); };
    PointerEvent hover34{Kind::Hover, 3, 4, 0, 0, ""};
    PointerEvent leave{Kind::Leave, 0, 0, 0, 0, ""};
    {
        // A click is the left button let go where it went down.
        Pointer pointer;
        CHECK(pointer.move(at(3, 4)) == Events{hover34});
        CHECK(pointer.move(at(3, 4)).empty());
        CHECK(pointer.down(at(3, 4), "left").empty());
        CHECK(pointer.tick(0.1).empty());
        CHECK((pointer.up(at(3, 4), "left", false) == Events{{Kind::Click, 3, 4, 0, 0, "left"}}));
        // The other buttons click as they go down.
        CHECK((pointer.down(at(3, 4), "right") == Events{{Kind::Click, 3, 4, 0, 0, "right"}}));
        CHECK(pointer.up(at(3, 4), "right", false).empty());
        CHECK(pointer.move(std::nullopt) == Events{leave});
    }
    {
        // Kept down, it is a hold, once, and no click.
        Pointer pointer;
        pointer.move(at(3, 4));
        pointer.down(at(3, 4), "left");
        CHECK(pointer.tick(0.3).empty());
        CHECK((pointer.tick(0.2) == Events{{Kind::Hold, 3, 4, 0, 0, ""}}));
        CHECK(pointer.tick(1).empty());
        CHECK(pointer.up(at(3, 4), "left", false).empty());
    }
    {
        // A finger trembles: let go a cell off, it still clicks where it
        // went down, and kept down there it still holds.
        Pointer pointer;
        pointer.down(at(3, 4), "left");
        CHECK((pointer.move(at(4, 5)) == Events{{Kind::Hover, 4, 5, 0, 0, ""}}));
        CHECK((pointer.up(at(4, 5), "left", false) == Events{{Kind::Click, 3, 4, 0, 0, "left"}}));
        pointer.down(at(4, 5), "left");
        pointer.move(at(5, 5));
        CHECK((pointer.tick(0.5) == Events{{Kind::Hold, 4, 5, 0, 0, ""}}));
    }
    {
        // Moved farther while down, it is a drag once it is let go, from
        // where it went down to where it is let go, and no click or hold; on
        // its way it says so.
        Pointer pointer;
        pointer.move(at(3, 4));
        pointer.down(at(3, 4), "left");
        CHECK((pointer.move(at(5, 4)) == Events{{Kind::Hover, 5, 4, 0, 0, ""}, {Kind::Dragging, 5, 4, 3, 4, ""}}));
        CHECK(pointer.tick(1).empty());
        CHECK((pointer.move(at(3, 4)) == Events{{Kind::Hover, 3, 4, 0, 0, ""}, {Kind::Dragging, 3, 4, 3, 4, ""}}));
        CHECK((pointer.move(at(6, 6)) == Events{{Kind::Hover, 6, 6, 0, 0, ""}, {Kind::Dragging, 6, 6, 3, 4, ""}}));
        CHECK((pointer.up(at(6, 6), "left", false) == Events{{Kind::Drag, 6, 6, 3, 4, ""}}));
        CHECK((pointer.move(at(5, 5)) == Events{{Kind::Hover, 5, 5, 0, 0, ""}}));
        // Let go off the grid, it is nothing, and near where it went down too.
        pointer.down(at(5, 5), "left");
        pointer.move(at(8, 5));
        CHECK(pointer.up(std::nullopt, "left", false).empty());
        pointer.down(at(5, 5), "left");
        pointer.move(at(8, 5));
        CHECK((pointer.move(at(6, 4)) == Events{{Kind::Hover, 6, 4, 0, 0, ""}, {Kind::Dragging, 5, 5, 5, 5, ""}}));
        CHECK(pointer.up(at(6, 4), "left", false).empty());
    }
    {
        // A finger comes down from nowhere and is gone when it is up.
        Pointer pointer;
        CHECK(pointer.down(at(3, 4), "left") == Events{hover34});
        CHECK((pointer.up(at(3, 4), "left", true) == Events{{Kind::Click, 3, 4, 0, 0, "left"}, leave}));
        CHECK(pointer.down(at(3, 4), "left") == Events{hover34});
        pointer.tick(0.5);
        CHECK(pointer.up(at(3, 4), "left", true) == Events{leave});
        // Off the grid nothing clicks.
        CHECK(pointer.down(std::nullopt, "left").empty());
        CHECK(pointer.up(std::nullopt, "left", true).empty());
    }
    {
        // Dropped, a drag is none.
        Pointer pointer;
        pointer.down(at(3, 4), "left");
        CHECK(!pointer.dragging());
        pointer.move(at(8, 4));
        CHECK(pointer.dragging());
        pointer.drop();
        CHECK(!pointer.dragging() && pointer.up(at(8, 4), "left", false).empty());
    }
    {
        // One finger slides nothing, two what is between them; farther
        // apart they are turns of the wheel.
        Fingers fingers;
        fingers.down(1, 10, 10);
        CHECK(!fingers.two() && fingers.move(1, 12, 10).x == 0);
        fingers.down(2, 22, 10);
        CHECK(fingers.two());
        Fingers::Done done = fingers.move(1, 12, 14);
        CHECK(done.x == 0 && done.y == 2 && done.nearer == 0);
        CHECK(fingers.move(2, 32, 14).nearer == 2);
        CHECK(fingers.move(2, 21, 14).nearer == -2);
        // The one that is left points at nothing until it is up too.
        fingers.up(1);
        CHECK(fingers.two() && fingers.move(2, 40, 14).x == 0);
        fingers.up(2);
        CHECK(!fingers.two());
    }
    {
        // A mouse that drags slides what is under it, from where it went
        // down, where the game has it so, and is no drag then.
        auto place = [&](int x, int y) { return Hands::Place{at(x, y), x + 0.5, y + 0.5}; };
        for (bool slides : {false, true}) {
            Hands hands;
            hands.slides = slides;
            hands.move(place(3, 4), false);
            hands.down(place(3, 4), "left", false);
            CHECK(hands.move(place(4, 4), false).x == 0);
            Hands::Done done = hands.move(place(8, 3), false);
            CHECK(done.events.size() == (slides ? 1 : 2) && done.x == (slides ? 5 : 0) && done.y == (slides ? -1 : 0));
            done = hands.move(place(9, 3), false);
            CHECK(done.x == (slides ? 1 : 0) && done.y == 0);
            CHECK(hands.up(place(9, 3), "left", false).events.size() == (slides ? 0 : 1));
            CHECK(hands.move(place(12, 3), false).x == 0);
        }
        // A finger does not, and with two down the first is no mouse.
        Hands hands;
        hands.slides = true;
        CHECK(hands.touch(1, place(3, 4)).events.empty());
        hands.down(place(3, 4), "left", true);
        Hands::Done swiped = hands.move(place(9, 4), true);
        CHECK(swiped.x == 0 && swiped.events.size() == 2);
        CHECK((hands.touch(2, place(20, 4)).events == Events{leave}));
        CHECK(hands.move(place(5, 4), true).events.empty() && hands.down(place(5, 4), "left", true).events.empty());
        CHECK(hands.stroke(1, place(5, 4)).x == 1);
        CHECK(hands.up(place(5, 4), "left", true).events.empty());
        hands.lift(1);
        hands.lift(2);
        // The wheel turns when it has gone all of a turn.
        CHECK(hands.wheel(0.6).nearer == 0 && hands.wheel(0.6).nearer == 1 && hands.wheel(-2.2).nearer == -2);
        CHECK(hands.leave().events.empty());
    }
}

static void testPad() {
    using Keys = std::vector<std::string>;
    Pad pad;
    // A button is a key as it goes down, once.
    CHECK(pad.button(Pad::Button::A, true) == Keys{"pad_a"});
    CHECK(pad.button(Pad::Button::A, true).empty());
    CHECK(pad.button(Pad::Button::A, false).empty());
    CHECK(pad.button(Pad::Button::View, true) == Keys{"pad_view"});
    // A trigger is one pulled past half, and again only once let go.
    CHECK(pad.axis(Pad::Axis::Lt, 0.3).empty());
    CHECK(pad.axis(Pad::Axis::Lt, 0.8) == Keys{"pad_lt"});
    CHECK(pad.axis(Pad::Axis::Lt, 0.4).empty());
    CHECK(pad.axis(Pad::Axis::Lt, 0.9).empty());
    CHECK(pad.axis(Pad::Axis::Lt, 0.1).empty());
    CHECK(pad.axis(Pad::Axis::Lt, 0.6) == Keys{"pad_lt"});
    CHECK(pad.axis(Pad::Axis::Rt, 1.0) == Keys{"pad_rt"});
    // The D-pad: a direction when taken, two of it a diagonal, and it
    // repeats while kept.
    CHECK(pad.button(Pad::Button::Up, true) == Keys{"pad_up"});
    CHECK(pad.tick(0.2).empty());
    CHECK(pad.tick(0.2) == Keys{"pad_up"});
    CHECK(pad.tick(0.1).empty());
    CHECK(pad.tick(0.05) == Keys{"pad_up"});
    CHECK(pad.button(Pad::Button::Right, true) == Keys{"pad_upright"});
    CHECK(pad.button(Pad::Button::Up, false) == Keys{"pad_right"});
    CHECK(pad.button(Pad::Button::Right, false).empty());
    CHECK(pad.tick(1).empty());
    // The left stick is the same keys, in eight directions; the right
    // stick has its own.
    CHECK(pad.axis(Pad::Axis::LeftX, -0.3).empty());
    CHECK(pad.axis(Pad::Axis::LeftX, -0.9) == Keys{"pad_left"});
    CHECK(pad.axis(Pad::Axis::LeftY, 0.9) == Keys{"pad_downleft"});
    CHECK(pad.axis(Pad::Axis::LeftX, 0.0) == Keys{"pad_down"});
    CHECK(pad.axis(Pad::Axis::LeftY, 0.1).empty());
    CHECK(pad.axis(Pad::Axis::RightY, -1.0) == Keys{"pad2_up"});
    CHECK(pad.axis(Pad::Axis::RightX, 1.0) == Keys{"pad2_upright"});
    CHECK(pad.tick(0.4) == Keys{"pad2_upright"});
}

// A game whose picture stands still has its frames as a display would give
// them for a while, and then a few a second, until something moves again.
static void testPace() {
    Pace pace;
    CHECK(pace.after(0.02, true) == Pace::kFrame);
    double calm = 0;
    while (pace.after(0.02, false) == Pace::kFrame) calm += 0.02;
    CHECK(calm > Pace::kCalm - 0.05 && calm < Pace::kCalm);
    CHECK(pace.after(0.1, false) == Pace::kIdle);
    CHECK(pace.after(0.1, true) == Pace::kFrame);
    CHECK(pace.after(0.02, false) == Pace::kFrame);
}

static void testFont() {
    std::string error;
    std::vector<std::uint8_t> rgba = picture(2, 3, false);
    CHECK(!Font::fromPixels(rgba.data(), 31, 48, error) && !error.empty());

    for (bool transparent : {false, true}) {
        rgba = picture(2, 3, transparent);
        std::optional<Font> font = Font::fromPixels(rgba.data(), 32, 48, error);
        CHECK(font.has_value());
        if (!font) return;
        CHECK(font->glyphWidth() == 2 && font->glyphHeight() == 3 && font->unit() == 3);
        // Empty glyphs are missing, except the space.
        CHECK(font->chars().size() == 3);
    }

    // Magenta is empty in an opaque picture.
    rgba = picture(2, 3, false);
    for (std::size_t i = 0; i < rgba.size(); i += 4) {
        if (rgba[i] == 0) rgba[i] = rgba[i + 2] = 255;
    }
    std::optional<Font> font = Font::fromPixels(rgba.data(), 32, 48, error);
    CHECK(font && font->chars().size() == 3);

    CHECK(kCodePage437['@'] == U'@' && kCodePage437[1] == U'☺' && kCodePage437[219] == U'█');
}

// The terminal module: a line is said in its style only where a person
// reads it at a terminal, and plain anywhere else.
static void testTerminal() {
    for (bool styled : {false, true}) {
        Grid grid;
        Script script(grid);
        script.setEcho(false);
        script.setReader([](const std::filesystem::path &path, std::string &out) {
            if (path != "main.nox") return false;
            out = "import terminal;\nterminal.say(\"a\");\nterminal.say(\"b\", \"red\");\n"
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

static void testAtlas() {
    std::string error;
    std::vector<std::uint8_t> rgba = picture(2, 3, true);
    std::optional<Font> font = Font::fromPixels(rgba.data(), 32, 48, error);
    CHECK(font.has_value());
    if (!font) return;
    Atlas atlas(*font, 4);
    CHECK(atlas.scale() == 4 && atlas.cellSize() == 12);
    auto at = [&](char32_t glyph, int x, int y) {
        int slot = atlas.slot(glyph);
        return atlas.pixels()[(static_cast<std::size_t>(atlas.slotY(slot) + y) * atlas.width() + atlas.slotX(slot) + x) * 4 + 3];
    };

    CHECK(atlas.glyphCount() == 3 && atlas.has(U'A') && atlas.has(U' ') && !atlas.has(U'@'));
    // A glyph the font does not have is drawn as '?'.
    CHECK(atlas.slot(U'@') == atlas.slot(U'?'));
    // Slot 0 is solid.
    CHECK(atlas.pixels()[3] == 255 && atlas.pixels()[11 * 4 + 3] == 255);

    // 'A' is 2x3 pixels, 8x12 at scale 4, centred: 2 empty columns a side.
    bool sharp = true;
    for (int y = 0; y < 12; y++) {
        for (int x = 0; x < 12; x++) {
            bool inside = x >= 2 && x < 10;
            sharp = sharp && at(U'A', x, y) == (inside ? 255 : 0);
            // '?' is the top row: 4 pixels high.
            sharp = sharp && at(U'?', x, y) == (inside && y < 4 ? 255 : 0);
            sharp = sharp && at(U' ', x, y) == 0;
        }
    }
    CHECK(sharp);

    // Tiles: a picture of 2 by 1 tiles, 6 pixels a side, red and blue.
    std::vector<std::uint8_t> two(12 * 6 * 4, 255);
    for (int y = 0; y < 6; y++) {
        for (int x = 0; x < 12; x++) {
            std::uint8_t *p = &two[(static_cast<std::size_t>(y) * 12 + x) * 4];
            p[0] = x < 6 ? 255 : 0;
            p[1] = 0;
            p[2] = x < 6 ? 0 : 255;
        }
    }
    CHECK(!Tileset::fromPixels(two.data(), 12, 6, 5, error));
    std::optional<Tileset> tiles = Tileset::fromPixels(two.data(), 12, 6, 6, error);
    CHECK(tiles && tiles->count() == 2 && tiles->size() == 6);
    if (!tiles) return;
    // The font's unit is 3, the tiles' 6: cells of 6, glyphs twice as big.
    CHECK(Atlas::fits(*font, *tiles));
    Atlas both(*font, 2, &*tiles);
    CHECK(both.unit() == 6 && both.cellSize() == 12 && both.has(kFirstTile + 1) && !both.has(kFirstTile + 2));
    auto px = [&](char32_t glyph, int x, int y) {
        int slot = both.slot(glyph);
        return &both.pixels()[(static_cast<std::size_t>(both.slotY(slot) + y) * both.width() + both.slotX(slot) + x) * 4];
    };
    CHECK(px(kFirstTile, 0, 0)[0] == 255 && px(kFirstTile, 11, 11)[2] == 0);
    CHECK(px(kFirstTile + 1, 5, 7)[2] == 255 && px(kFirstTile + 1, 5, 7)[0] == 0);
    // 'A', 2x3 pixels at 4 times: 8x12, two empty columns a side.
    CHECK(px(U'A', 1, 0)[3] == 0 && px(U'A', 2, 0)[3] == 255 && px(U'A', 9, 11)[3] == 255);
    std::optional<Tileset> odd = Tileset::fromPixels(two.data(), 12, 6, 2, error);
    CHECK(odd && !Atlas::fits(*font, *odd));

    // A sheet: 16 cells of 2 pixels wide, 16 rows of glyphs and one of
    // tiles, the second of them blue.
    std::vector<std::uint8_t> page(32 * 34 * 4, 255);
    for (int y = 32; y < 34; y++) {
        for (int x = 2; x < 4; x++) page[(static_cast<std::size_t>(y) * 32 + x) * 4] = 0;
    }
    std::optional<Sheet> sheet = cutSheet(page.data(), 32, 34, error);
    CHECK(sheet && sheet->font.unit() == 2 && sheet->tiles && sheet->tiles->count() == 16 &&
          sheet->tiles->size() == 2);
    if (sheet && sheet->tiles) {
        Atlas cut(sheet->font, 1, &*sheet->tiles);
        int slot = cut.slot(kFirstTile + 1);
        CHECK(cut.pixels()[(static_cast<std::size_t>(cut.slotY(slot)) * cut.width() + cut.slotX(slot)) * 4] == 0);
    }
    // With the font alone it has no tiles; other sizes are no sheet.
    std::optional<Sheet> bare = cutSheet(page.data(), 32, 32, error);
    CHECK(bare && !bare->tiles);
    CHECK(!cutSheet(page.data(), 30, 34, error) && !error.empty());
    CHECK(!cutSheet(page.data(), 32, 33, error));
    CHECK(!cutSheet(page.data(), 32, 30, error));

    // Animations: frames in turn, from the first; scattered cells differ.
    Animations animations;
    animations.set(kFirstTile, {3, 0.5, false});
    CHECK(animations.frame(kFirstTile, 0, 0, 0.1) == kFirstTile);
    CHECK(animations.frame(kFirstTile, 5, 5, 0.6) == kFirstTile + 1);
    CHECK(animations.frame(kFirstTile, 0, 0, 1.6) == kFirstTile);
    CHECK(animations.frame(U'A', 0, 0, 1.0) == U'A');
    animations.set(kFirstTile, {3, 0.5, true});
    bool differ = false;
    for (int x = 1; x < 10; x++) differ = differ || animations.frame(kFirstTile, x, 0, 0) != animations.frame(kFirstTile, 0, 0, 0);
    CHECK(differ);
    animations.set(kFirstTile, {1, 0.5, false});
    CHECK(animations.empty());
}

// A map from rows of text: '#' is a wall, anything else floor. Gives the
// cost field (1 a floor, 0 a wall) and the opaque field (1 a wall).
static std::pair<Field, Field> map(const std::vector<std::string> &rows) {
    int width = static_cast<int>(rows[0].size());
    int height = static_cast<int>(rows.size());
    Field cost(width, height, 1);
    Field opaque(width, height, 0);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (rows[y][x] == '#') {
                cost.at(x, y) = 0;
                opaque.at(x, y) = 1;
            }
        }
    }
    return {cost, opaque};
}

// Drawing that is likely a mistake: off the grid, or text over text.
static void testOverdraw() {
    Overdraw drawn;
    drawn.begin(10, 3);
    CHECK(drawn.put(9, 2).empty());
    CHECK(drawn.put(10, 0) == "put off the grid at 10,0");
    CHECK(drawn.print(0, 0, U"hello", false).empty());
    CHECK(drawn.print(8, 1, U"abc", false) == "text off the grid at 8,1: abc");
    // Spaces cover nothing; a background of its own covers what is there.
    CHECK(drawn.print(5, 0, U" ok", false).empty());
    CHECK(drawn.print(3, 0, U"xy", false) == "text over text at 3,0: xy over hello");
    CHECK(drawn.print(0, 0, U"zz", true).empty());
    // A fill takes the texts away, and so does a new picture.
    CHECK(drawn.fill(0, 0, 10, 1).empty());
    CHECK(drawn.print(0, 0, U"again", false).empty());
    CHECK(drawn.fill(5, 2, 6, 1) == "fill off the grid at 5,2 6x1");
    drawn.begin(10, 3);
    CHECK(drawn.print(0, 0, U"again", false).empty());
}

static void testTape() {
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
        std::optional<Proof> odd = Proof::read("lucerna proof 1\ntape\nkey a\r\r\nframe 0.1 x167 x1\nframe 1 x3abc\n"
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

// The cells of a rectangle, and what of it lies in a map.
static void testCells() {
    auto cells = [](Area area) {
        std::vector<Point> found;
        for (Point at : area) found.push_back(at);
        return found;
    };
    CHECK((cells({2, 3, 2, 2}) == std::vector<Point>{{2, 3}, {3, 3}, {2, 4}, {3, 4}}));
    CHECK(cells({0, 0, 0, 5}).empty() && cells({0, 0, 5, 0}).empty() && cells({4, 4, -3, 2}).empty() && cells({4, 4, 2, -3}).empty());
    CHECK((Area{2, 3, 2, 2}.has({3, 4}) && !Area{2, 3, 2, 2}.has({4, 4}) && !Area{2, 3, 2, 2}.has({1, 3})));
    const Field map(4, 3);
    CHECK(cells(map.area()).size() == 12);
    CHECK((cells(map.part(-2, 1, 4, 9)) == std::vector<Point>{{0, 1}, {1, 1}, {0, 2}, {1, 2}}));
    CHECK(cells(map.part(7, 7, 2, 2)).empty() && cells(map.part(1, 1, -1, 2)).empty());
    constexpr int kMost = std::numeric_limits<int>::max();
    CHECK(cells(map.about({0, 0}, 1)).size() == 4 && cells(map.about({2, 1}, 0)).size() == 1);
    CHECK(cells(map.about({kMost, kMost}, kMost)).size() == 12 && cells(map.about({-kMost, 0}, 5)).empty() && cells(map.about({1, 1}, -1)).empty());
}

static void testRl() {
    // The same seed, the same numbers; save and restore go on from there.
    Rng a(42);
    Rng b(42);
    bool same = true;
    for (int i = 0; i < 100; i++) same = same && a.next() == b.next();
    CHECK(same);
    std::string saved = a.save();
    std::uint32_t next = a.next();
    CHECK(b.restore(saved) && b.next() == next);
    CHECK(!b.restore("xyz") && !b.restore(std::string(32, 'g')) && !b.restore(saved.substr(0, 31) + "-") && !b.restore(saved.substr(0, 31) + "0"));
    CHECK(b.next() == a.next());  // What it does not take leaves it as it was.
    // An item of a list, by the same dice as a number between two.
    CHECK(a.below(7) == b.between(0, 6) && a.below(std::size_t{1} << 40) == static_cast<std::size_t>(b.between(0, (1LL << 40) - 1)) && a.below(1) == 0);
    int counts[6] = {};
    bool inRange = true;
    for (int i = 0; i < 6000; i++) {
        std::int64_t roll = a.between(1, 6);
        inRange = inRange && roll >= 1 && roll <= 6;
        if (roll >= 1 && roll <= 6) counts[roll - 1]++;
        double unit = a.unit();
        inRange = inRange && unit >= 0 && unit < 1;
    }
    CHECK(inRange);
    CHECK(*std::min_element(counts, counts + 6) > 850);

    // Field of view: a pillar casts a shadow, the walls are seen.
    auto [cost, opaque] = map({
        "#########",
        "#.......#",
        "#.......#",
        "#...#...#",
        "#.......#",
        "#.......#",
        "#########",
    });
    Field seen = fieldOfView(opaque, {4, 5}, 10);
    CHECK(seen.at(4, 5) == 1 && seen.at(4, 3) == 1 && seen.at(4, 2) == 0 && seen.at(4, 1) == 0);
    CHECK(seen.at(1, 1) == 1 && seen.at(0, 0) == 1 && seen.at(8, 6) == 1);
    // The radius is a circle.
    Field near = fieldOfView(opaque, {4, 5}, 2);
    CHECK(near.at(4, 3) == 1 && near.at(2, 4) == 1 && near.at(1, 1) == 0);

    // Light: full in the middle, fading, stopped by the pillar; two
    // lights add up.
    Lighting lit = lighting(opaque, {{{4, 5}, 3, Color::fromHex(0xff8000)}});
    CHECK(lit.red.at(4, 5) == 1 && lit.green.at(4, 5) > 0.5 && lit.green.at(4, 5) < 0.51 && lit.blue.at(4, 5) == 0);
    CHECK(lit.red.at(4, 4) < 1 && lit.red.at(4, 4) > lit.red.at(4, 2) && lit.red.at(1, 1) == 0);
    CHECK(lit.brightness.at(4, 4) == lit.red.at(4, 4));
    Lighting dim = lighting(opaque, {{{2, 3}, 1, kWhite}, {{2, 3}, 1, kWhite}}, Color::fromHex(0x202020));
    CHECK(dim.red.at(2, 3) > 2 && std::abs(dim.blue.at(7, 1) - 0x20 / 255.0) < 1e-9);
    // Some of the lights on top of the light of others is all of them at once.
    const std::vector<Light> stays{{{4, 5}, 3, Color::fromHex(0xff8000)}, {{7, 1}, 9, kWhite}};
    const std::vector<Light> moves{{{2, 3}, 4.5, Color::fromHex(0x3060ff)}, {{50, 50}, 3, kWhite}};
    std::vector<Light> every = stays;
    every.insert(every.end(), moves.begin(), moves.end());
    const Lighting once = lighting(opaque, every, Color::fromHex(0x202020));
    const Lighting twice = lighting(opaque, moves, lighting(opaque, stays, Color::fromHex(0x202020)));
    CHECK(std::ranges::equal(once.red.all(), twice.red.all()) && std::ranges::equal(once.green.all(), twice.green.all()));
    CHECK(std::ranges::equal(once.blue.all(), twice.blue.all()) && std::ranges::equal(once.brightness.all(), twice.brightness.all()));
    // In the dark, only as far as darkvision, and what is lit.
    Field dark = fieldOfView(opaque, {1, 1}, 10, lit.brightness, 0.5, 1.5);
    CHECK(dark.at(2, 2) == 1 && dark.at(6, 1) == 0 && dark.at(4, 5) == 1 && dark.at(7, 1) == 0);

    // On a random map: A sees B exactly when B sees A, and a wall is seen
    // exactly when the ground along it is, or the ground that it is the
    // corner of. So none has a hole in it.
    Rng rng(7);
    Field randomOpaque(24, 18, 0);
    for (int y = 0; y < 18; y++) {
        for (int x = 0; x < 24; x++) randomOpaque.at(x, y) = rng.unit() < 0.3 ? 1 : 0;
    }
    std::vector<Field> views;
    for (int y = 0; y < 18; y++) {
        for (int x = 0; x < 24; x++) views.push_back(fieldOfView(randomOpaque, {x, y}, 30));
    }
    auto wall = [&](int x, int y) { return randomOpaque.inside(x, y) && randomOpaque.at(x, y) != 0; };
    auto ground = [&](const Field &view, int x, int y) { return view.inside(x, y) && !wall(x, y) && view.at(x, y) != 0; };
    auto shown = [&](const Field &view, Point at) {
        for (int dx : {-1, 1}) {
            for (int dy : {-1, 1}) {
                if (ground(view, at.x + dx, at.y) || ground(view, at.x, at.y + dy)) return true;
                if (ground(view, at.x + dx, at.y + dy) && wall(at.x + dx, at.y) && wall(at.x, at.y + dy)) return true;
            }
        }
        return false;
    };
    bool symmetric = true;
    bool whole = true;
    for (int i = 0; i < 24 * 18; i++) {
        for (int j = 0; j < 24 * 18; j++) {
            Point a{i % 24, i / 24};
            Point b{j % 24, j / 24};
            if (randomOpaque.at(a) != 0) continue;
            if (randomOpaque.at(b) != 0) {
                whole = whole && (views[i].at(b) != 0) == shown(views[i], b);
            } else {
                symmetric = symmetric && views[i].at(b) == views[j].at(a);
            }
        }
    }
    CHECK(symmetric && whole);

    // Dijkstra: diagonal steps cost as much as straight ones, but (5, 5)
    // takes a step more, as the pillar's corner cannot be cut.
    Field distances = dijkstra(cost, {{{1, 1}, 0}});
    CHECK(distances.at(1, 1) == 0 && distances.at(4, 4) == 4 && distances.at(5, 5) == 5 && distances.at(7, 1) == 6);
    CHECK(std::isinf(distances.at(0, 0)) && std::isinf(distances.at(4, 3)));
    std::optional<Point> step = downhill(distances, {1, 5});
    CHECK(step && *step == (Point{1, 4}));
    CHECK(!downhill(distances, {1, 1}));

    // No cutting corners: from (1,1) to (2,2) past a wall at (2,1).
    auto [corner, cornerOpaque] = map({
        "....",
        "..#.",
        "....",
    });
    (void)cornerOpaque;
    CHECK(path(corner, {1, 1}, {3, 0}).size() == 3);
    CHECK(path(corner, {1, 0}, {3, 1}).size() == 3);
    // A straight one takes no diagonal step where one could be taken.
    CHECK(path(corner, {0, 0}, {1, 2}).size() == 2);
    CHECK(path(corner, {0, 0}, {1, 2}, true).size() == 3);

    // A path goes around the pillar, as cheap as the Dijkstra map says.
    std::vector<Point> steps = path(cost, {4, 5}, {4, 1});
    CHECK(steps.size() == 4 && steps.back() == (Point{4, 1}));
    Field toTop = dijkstra(cost, {{{4, 1}, 0}});
    CHECK(toTop.at(4, 5) == 4);
    CHECK(path(cost, {4, 5}, {0, 0}).empty());
    CHECK(path(cost, {4, 5}, {4, 5}).empty());
    // Walled off: no path.
    auto [closed, closedOpaque] = map({
        ".#.",
        ".#.",
    });
    (void)closedOpaque;
    CHECK(path(closed, {0, 0}, {2, 1}).empty());

    // Start values from a field: the same as goals from a list.
    Field starts(cost.width(), cost.height(), std::numeric_limits<double>::infinity());
    starts.at(1, 1) = 0;
    Field fromField = dijkstra(cost, starts);
    bool sameMap = true;
    for (int y = 0; y < cost.height(); y++) {
        for (int x = 0; x < cost.width(); x++) {
            double a = fromField.at(x, y);
            double b = distances.at(x, y);
            sameMap = sameMap && (a == b || (std::isinf(a) && std::isinf(b)));
        }
    }
    CHECK(sameMap);

    // On any map, whatever its steps cost and wherever it starts, a cell is as
    // far as its own start says or the nearest cell beside it and a step more.
    bool nearest = true;
    for (int round = 0; round < 60; round++) {
        Field price(24, 18, 0);
        Field from(24, 18, std::numeric_limits<double>::infinity());
        // (From so far that a step more is no more.)
        double off = round % 10 == 4 ? 1e17 : -5;
        for (int y = 0; y < 18; y++) {
            for (int x = 0; x < 24; x++) {
                // One price for all, two far apart, or one for each.
                double dear = round % 3 == 0 ? 1 : round % 3 == 1 ? (rng.unit() < 0.1 ? 200 : 1) : rng.unit() + 0.1;
                if (rng.unit() < 0.7) price.at(x, y) = dear;
                if (rng.unit() < (round % 2 == 0 ? 0.01 : 0.9)) from.at(x, y) = std::floor(rng.unit() * 40) / 4 + off;
            }
        }
        Field far = dijkstra(price, from);
        for (Point at : price.area()) {
            double least = std::numeric_limits<double>::infinity();
            if (open(price, at)) {
                least = from.at(at);
                for (Point d : kNeighbours) {
                    if (!open(price, at + d) || !open(price, at + Point{d.x, 0}) || !open(price, at + Point{0, d.y})) continue;
                    least = std::min(least, far.at(at + d) + price.at(at));
                }
            }
            nearest = nearest && far.at(at) == least;
        }
    }
    CHECK(nearest);

    std::vector<Point> cells = line({0, 0}, {4, 2});
    CHECK(cells.size() == 5 && cells.front() == (Point{0, 0}) && cells.back() == (Point{4, 2}));
    CHECK(line({3, 3}, {3, 3}).size() == 1);
}

static bool readFile(const fs::path &path, std::string &out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::ostringstream text;
    text << file.rdbuf();
    out = text.str();
    // Files from a Windows checkout may have CRLF line ends.
    out.erase(std::remove(out.begin(), out.end(), '\r'), out.end());
    return true;
}

constexpr double kFrame = 1.0 / 60;

// A script test is name.nox, run as a game's main script. Then the engine
// runs one frame (update with 1/60 of a second, draw) and, for each line
// of name.keys if there is one, gives the script that key ("click x y
// button", "hover x y", "leave", "hold x y", "dragging fromX fromY x y",
// "drag fromX fromY x y" and "slide x y" are the mouse or a finger, "display
// width height density touch platform" is where the grid is shown) and runs
// another frame. Afterwards:
//   - name.grid, if present, must equal the glyphs of the grid;
//   - name.error, if present, must be found in the script's error, and
//     the script must have failed; without it, it must not have failed.
static void runScript(const fs::path &path) {
    Grid grid;
    Script script(grid);
    script.setEcho(false);
    script.setStepLimit(10'000'000);
    fs::path store = fs::temp_directory_path() / "lucerna-test-store";
    fs::remove_all(store);
    script.setStoreDir(store);
    script.load(path);
    script.update(kFrame);
    script.draw();

    std::string keys;
    if (readFile(fs::path(path).replace_extension(".keys"), keys)) {
        std::istringstream lines(keys);
        std::string line;
        while (std::getline(lines, line)) {
            if (line.empty()) continue;
            // A line of a tape, else a key's name alone; a frame after each.
            if (!tape::feed(script, line)) script.key(line);
            if (line.rfind("frame ", 0) != 0) {
                script.update(kFrame);
                script.draw();
            }
        }
    }

    std::string name = path.filename().string();
    std::string expectedError;
    if (readFile(fs::path(path).replace_extension(".error"), expectedError)) {
        while (!expectedError.empty() && expectedError.back() == '\n') expectedError.pop_back();
        if (!script.failed() || script.error().find(expectedError) == std::string::npos) {
            std::cerr << name << ": expected an error with\n  " << expectedError << "\ngot\n  "
                      << (script.failed() ? script.error() : "no error\n");
            failures++;
        }
    } else if (script.failed()) {
        std::cerr << name << ": failed:\n"
                  << script.error();
        failures++;
        return;
    }

    std::string expectedGrid;
    if (readFile(fs::path(path).replace_extension(".grid"), expectedGrid) && grid.text() != expectedGrid) {
        std::cerr << name << ": the grid is\n"
                  << grid.text() << "--- but should be\n"
                  << expectedGrid << "---\n";
        failures++;
    }
}

// Air gets into a cell, from the thinnest to the thickest, wherever it does by
// the plainest way: a voxel after another, as long as there is one.
static void testAir() {
    std::uint32_t dice = 11;
    constexpr int kSide = kCellVoxels;
    for (std::uint32_t thick = 0; thick <= 20; thick++) {
        Rows open(static_cast<std::size_t>(kSide) * (1 + thick % 6), 0);
        for (std::size_t i = 0; i < open.size() * kSide; i++) {
            dice = dice * 1664525 + 1013904223;
            if ((dice >> 8) % 20 >= thick) open[i / kSide] |= 1U << i % kSide;
        }
        Rows air(open.size(), 0);
        auto at = [&](int x, int y, int z) {
            if (z < 0 || z * kSide >= static_cast<int>(air.size())) return false;
            return x < 0 || y < 0 || x >= kSide || y >= kSide || (air[static_cast<std::size_t>(z * kSide + y)] >> x & 1) != 0;
        };
        for (bool more = true; more;) {
            more = false;
            for (int i = 0; i < static_cast<int>(open.size()) * kSide; i++) {
                int x = i % kSide, y = i / kSide % kSide, z = i / kSide / kSide;
                std::uint32_t voxel = 1U << x & open[static_cast<std::size_t>(i / kSide)];
                if (voxel == 0 || at(x, y, z)) continue;
                if (!at(x - 1, y, z) && !at(x + 1, y, z) && !at(x, y - 1, z) && !at(x, y + 1, z) && !at(x, y, z - 1) && !at(x, y, z + 1)) continue;
                air[static_cast<std::size_t>(i / kSide)] |= voxel;
                more = true;
            }
        }
        CHECK(aired(open) == air);
    }
}

// The bytes of a .vox file: a model of so many equal frames, `side` by `side`
// voxels wide, all of it of one colour and solid, or else glass. Each voxel is
// x | y << 8 | z << 16.
static std::string voxFile(int side, const std::vector<std::uint32_t> &voxels, int frames, bool glass = false, const std::string &color = "\xc8\x64\x32\xff") {
    auto number = [](std::size_t value) {
        std::string bytes;
        for (int i = 0; i < 4; i++) bytes += static_cast<char>(value >> 8 * i & 255);
        return bytes;
    };
    auto word = [&](const std::string &text) { return number(text.size()) + text; };
    const auto wide = static_cast<std::size_t>(side);
    std::string frame = "SIZE" + number(12) + number(0) + number(wide) + number(wide) + number(kMostHigh);
    frame += "XYZI" + number(4 + 4 * voxels.size()) + number(0) + number(voxels.size());
    for (std::uint32_t voxel : voxels) frame += number(voxel | 1U << 24);
    std::string all;
    for (int i = 0; i < frames; i++) all += frame;
    all += "RGBA" + number(1024) + number(0);
    for (int i = 0; i < 256; i++) all += color;
    const std::string kind = number(1) + number(1) + word("_type") + word("_glass");
    if (glass) all += "MATL" + number(kind.size()) + number(0) + kind;
    return "VOX " + number(150) + "MAIN" + number(0) + number(all.size()) + all;
}

// The pixels of a picture, but for so many at every edge.
static std::vector<std::uint32_t> inside(const Picture &picture, int margin) {
    const std::vector<std::uint32_t> pixels = picture.pixels();
    std::vector<std::uint32_t> all;
    for (int y = margin; y < picture.height - margin; y++) {
        auto from = pixels.begin() + static_cast<std::ptrdiff_t>(y) * picture.width;
        all.insert(all.end(), from + margin, from + picture.width - margin);
    }
    return all;
}

// Models of voxels are read from .vox files, move by their ticks, and are
// painted where the scene has them, in the light that falls there. (The
// model is the one of scripts/voxel.nox: a cube of 4 voxels for one tick,
// then of 8 for three, of the colour 200, 100, 50.)
static void testVoxels(const fs::path &folder) {
    std::ifstream in(folder / "cube.vox", std::ios::binary);
    std::stringstream bytes;
    bytes << in.rdbuf();
    std::string error;
    std::optional<Model> cube = Model::read(bytes.str(), error);
    CHECK(cube.has_value());
    if (!cube) return;
    CHECK(cube->moves() && cube->voxels(0).size() == 64 && cube->voxels(1).size() == 512);
    CHECK(cube->frameAt(0) == 0 && cube->frameAt(1) == 1 && cube->frameAt(3) == 1 && cube->frameAt(4) == 0 && cube->frameAt(-1) == 1);
    // A file cut anywhere, or of something else, is refused or read, and never harms.
    CHECK(!Model::read("", error) && !Model::read("not a model", error) && !error.empty());
    for (std::size_t size = 0; size < bytes.str().size(); size += 7) Model::read(std::string_view(bytes.str()).substr(0, size), error);
    // It has at most kMostFrames frames.
    CHECK(Model::read(voxFile(1, {0}, kMostFrames), error).has_value() && !Model::read(voxFile(1, {0}, kMostFrames + 1), error));

    Scene scene;
    scene.models.push_back(*cube);
    // (As deep as a ground is, it does not stand out: see the end.)
    scene.things.push_back({0, 2, 3, -12, 0, 0, Look::kLit, -1});
    scene.width = 20;
    scene.height = 10;
    scene.eyeX = 2;
    scene.eyeY = 3;
    scene.changes = 1;
    Painter painter;
    CHECK(painter.paint(scene, 160, 80, 1, 0));
    CHECK(painter.picture().width == 160 && painter.picture().pixels().size() == 160 * 80);
    // Every pixel is of a voxel, brightest on the top, or of nothing: a cube
    // of 4 has 4 by 4 tops and as many of each side, and no gaps.
    auto painted = [&] {
        std::map<std::uint32_t, int> count;
        for (std::uint32_t pixel : painter.picture().pixels()) count[pixel]++;
        count.erase(0);
        return count;
    };
    std::map<std::uint32_t, int> small = painted();
    CHECK(small.size() == 3 && small.count(0xffc86432) == 1);
    int pixels = 0;
    for (const auto &[color, count] : small) pixels += count;
    CHECK(pixels >= 48 && pixels <= 56);
    // It is painted again only when something is other than it was.
    CHECK(!painter.paint(scene, 160, 80, 1, 0) && !painter.paint(scene, 160, 80, 1, 4));
    CHECK(painter.paint(scene, 160, 80, 1, 1));
    CHECK(painted() != small);
    CHECK(cellSide(1280, 544, 160, 68, 8) == 8 && cellSide(1280, 544, 60, 34, 8) == 16 && cellSide(10, 10, 60, 34, 8) == 8);
    {
        // However many models have shown since, it looks as it did.
        Scene many = scene;
        Painter other;
        for (int i = 1; i <= 1100; i++) {
            many.models.push_back(*cube);
            many.things[0].model = i % 1100;
            many.changes++;
            other.paint(many, 160, 80, 1, 0);
        }
        CHECK(!painter.paint(scene, 160, 80, 1, 1) && painter.paint(scene, 160, 80, 1, 0) && other.picture().pixels() == painter.picture().pixels());
        painter.paint(scene, 160, 80, 1, 1);
    }
    // Held at a tick of its round, it stays there.
    scene.things[0].still = 0;
    scene.changes++;
    CHECK(cube->round() == 4 && painter.paint(scene, 160, 80, 1, 1) && painted() == small);
    CHECK(!painter.paint(scene, 160, 80, 1, 2));
    scene.things[0].still = -1;
    scene.changes++;
    scene.marks.push_back({2, 3, *Color::parse("#00ff00")});
    CHECK(painter.paint(scene, 160, 80, 1, 0));
    // A memory is dim with a hint of its hue, whatever the light; a thing in no light is black.
    scene.marks.clear();
    scene.things[0].look = Look::kMemory;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().count(0xffc86432) == 0);
    std::map<std::uint32_t, int> memory = painted();
    for (const auto &[color, count] : memory) CHECK(((color >> 16) & 255) < 100 && ((color >> 16) & 255) > (color & 255));
    CHECK(!painter.paint(scene, 160, 80, 1, 1));  // And it stands still.
    scene.light = {6, 6};
    scene.changes++;
    CHECK(!painter.paint(scene, 160, 80, 1, 0) && painted() == memory);
    // It has the hue of the dark.
    auto green = [&] {
        int all = 0;
        for (const auto &[color, count] : painted()) all += ((color >> 8) & 255) > (color & 255) + 16;
        return all;
    };
    CHECK(memory.size() == 3 && green() == 0);
    scene.dark = {150, 188, 138};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().size() == 3 && green() == 3);
    scene.dark = Scene{}.dark;
    scene.things[0].look = Look::kLit;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().size() == 1 && painted().count(0xff000000) == 1);
    // Beside its cell it is the same, elsewhere; struck, it blazes in any light.
    scene.light = {0, 0};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted() == small);
    std::vector<std::uint32_t> before = painter.picture().pixels();
    scene.things[0].dx = 4;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted() == small);
    std::size_t moved = 0;
    for (std::size_t i = 0; i < before.size(); i++) moved += before[i] != 0 && painter.picture().pixels()[i + 2 * 160 + 4] == before[i];
    CHECK(static_cast<int>(moved) == pixels);
    scene.things[0].dx = 0;
    scene.things[0].look = Look::kStruck;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().size() == 3 && painted().count(0xffc86432) == 0);
    // Tinted, it takes the hue and keeps how bright it is.
    scene.things[0].look = Look::kLit;
    scene.things[0].tint = Color{0, 0, 255};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().size() == 3 && painted().count(0xffc86432) == 0);
    bool blue = true;
    for (const auto &[color, count] : painted()) blue = blue && (color & 0xff) > (color >> 16 & 0xff);
    CHECK(blue);
    scene.things[0].tint.reset();
    // A stain colours what is highest, and leaves the sides under it.
    std::string dyed = bytes.str();
    std::size_t paint = dyed.find("\xc8\x64\x32");
    CHECK(paint != std::string::npos);
    if (paint == std::string::npos) return;
    dyed.replace(paint, 3, {0, 0, '\xc8'});
    std::optional<Model> dye = Model::read(dyed, error);
    CHECK(dye.has_value());
    if (!dye) return;
    scene.models.push_back(*dye);
    scene.things[0].stain = 1;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted()[0xff0000c8] == small[0xffc86432] && painted().count(0xffc86432) == 0);
    CHECK(painted().size() == 5);
    // What is nearer hides what is behind it.
    scene.things = {{0, 2, 3, -12, 0, 0, Look::kLit, -1}, {0, 2, 3, -12, 2, 0, Look::kLit, -1}};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 2, 0) && painted().count(0xffc86432) == 1);
    // Turned by 4 more it is the mirror image, left and right changed, of what
    // is turned as far the other way (but for the pixels along an edge).
    std::optional<Model> bent = Model::read(voxFile(kCellVoxels, {0, 1, 2, 2 | 1 << 8, 9 | 4 << 8}, 1), error);
    CHECK(bent.has_value());
    if (!bent) return;
    scene.models.push_back(*bent);
    auto drawn = [&](int turn) {
        scene.things = {{2, 2, 3, -12, turn, 0, Look::kLit, -1}};
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        return painter.picture().pixels();
    };
    auto mirrors = [](const std::vector<std::uint32_t> &one, const std::vector<std::uint32_t> &other) {
        for (std::size_t i = 0; i < one.size(); i++) {
            std::size_t across = i + 159 - 2 * (i % 160);
            if (one[i] != 0 && other[across - 1] == 0 && other[across] == 0 && other[across + 1] == 0) return false;
        }
        return true;
    };
    for (int turn = 0; turn < 4; turn++) {
        std::vector<std::uint32_t> image = drawn(4 + turn);
        std::vector<std::uint32_t> back = drawn((4 - turn) % 4);
        CHECK(mirrors(image, back) && mirrors(back, image) && !mirrors(image, image));
    }
    {
        // Some quarters of a model and the rest of it look as all of it does, turned
        // any way, and what lies before it is as much in shade: they are as solid,
        // though its file holds its faces alone.
        auto box = [&](std::uint32_t high) {
            std::vector<std::uint32_t> faces;
            for (std::uint32_t z = 0; z < high; z++) {
                for (std::uint32_t y = 2; y < 30; y++) {
                    for (std::uint32_t x = 4; x < 32; x++) {
                        if (x == 4 || x == 31 || y == 2 || y == 29 || z == 0 || z == high - 1) faces.push_back(x | y << 8 | z << 16);
                    }
                }
            }
            return Model::read(voxFile(kCellVoxels, faces, 1), error).value_or(Model::pane());
        };
        const Model wall = box(40);
        Scene parted = scene;
        parted.models = {box(12), wall, wall.part(quarters(1)), wall.part(quarters(6)), wall.part(quarters(14)).part(quarters(8))};
        Painter other;
        auto made = [&](const std::vector<int> &parts, int turn) {
            parted.things = {{0, 3, 3, -12, 0, 0, Look::kLit, -1}, {0, 2, 4, -12, 0, 0, Look::kLit, -1}};
            for (int part : parts) parted.things.push_back({part, 2, 3, -12, turn, 0, Look::kLit, -1});
            parted.changes++;
            other.paint(parted, 160, 80, 1, 0);
            return other.picture().pixels();
        };
        for (int turn = 0; turn < 8; turn++) CHECK(made({1}, turn) == made({2, 3, 4}, turn) && made({1}, turn) != made({2, 3}, turn));
        // What of a model lies where a part of another has a voxel, whichever way
        // that is turned, is told voxel by voxel.
        for (int turn = 0; turn < 8; turn++) {
            const Model part = wall.part(quarters(1));
            const Model fitted = wall.part(part.places(turn));
            std::set<std::array<int, 3>> there;
            for (const Voxel &voxel : wall.voxels(0)) {
                const Voxel at = turned(voxel, turn);
                if (voxel.x >= 16 && voxel.y >= 16) there.insert({at.x, at.y, at.z});
            }
            for (const Voxel &voxel : wall.voxels(0)) CHECK(fitted.holds(voxel) == there.contains({voxel.x, voxel.y, voxel.z}));
        }
        // What stands on another is as it was but for its height: in one of its frames
        // it touches that, and in none it is in it, whichever way that is turned. Of a
        // part only what there is of it counts, and what would be too high is left out.
        auto voxels = [&](const std::vector<std::array<std::uint32_t, 3>> &all) {
            std::vector<std::uint32_t> found;
            for (const auto &[x, y, z] : all) found.push_back(x | y << 8 | z << 16);
            return Model::read(voxFile(kCellVoxels, found, 1), error).value_or(Model::pane());
        };
        auto held = [](const Model &model) {
            std::vector<Voxel> all;
            for (int tick = 0; tick < model.round(); tick++) {
                for (const Voxel &voxel : model.voxels(model.frameAt(tick))) {
                    if (model.holds(voxel)) all.push_back(voxel);
                }
            }
            return all;
        };
        // (Of the cube the second frame alone comes to where some of these are.)
        const Model rough = voxels({{1, 1, 3}, {6, 2, 9}, {30, 1, 5}, {25, 3, 12}, {30, 30, 2}, {26, 29, 7}, {2, 30, 20}, {6, 25, 1}, {20, 20, 30}});
        const Model legs = voxels({{3, 3, 0}, {20, 20, 10}, {21, 20, 11}});
        const Model moving = Model::read(bytes.str(), error).value_or(Model::pane());
        const std::vector<Model> things{moving, legs, legs.part(quarters(1)), legs.part(legs.places(0)), legs.part(quarters(1)).atop(rough, 1), wall};
        for (int i = 0; i < 16 * static_cast<int>(things.size()); i++) {
            const Model &thing = things[static_cast<std::size_t>(i / 16)];
            const Model under = i / 8 % 2 == 0 ? rough : rough.part(quarters(5));
            std::map<std::pair<int, int>, int> high;
            for (const Voxel &voxel : under.voxels(0)) {
                const Voxel at = turned(voxel, i % 8);
                if (under.holds(voxel)) high[{at.x, at.y}] = at.z + 1;
            }
            const std::vector<Voxel> was = held(thing);
            const std::vector<Voxel> now = held(thing.atop(under, i % 8));
            int up = -kMostHigh;
            for (const Voxel &voxel : was) up = std::max(up, high[{voxel.x, voxel.y}] - voxel.z);
            std::vector<Voxel> right;
            for (Voxel voxel : was) {
                if (voxel.z + up >= kMostHigh) continue;
                voxel.z = static_cast<std::uint8_t>(voxel.z + up);
                right.push_back(voxel);
            }
            CHECK(std::equal(now.begin(), now.end(), right.begin(), right.end(), [](const Voxel &one, const Voxel &other) {
                return one.x == other.x && one.y == other.y && one.z == other.z && one.color == other.color;
            }));
        }
        CHECK(held(wall.atop(rough, 0)).size() < held(wall).size() && held(legs.atop(rough, 0)).size() == 3);
        // And each is seen where it is.
        parted.things = {{2, 2, 3, -12}, {3, 2, 3, -12}, {4, 2, 3, -12}};
        std::map<int, int> shows;
        for (int cell = 0; cell < 200; cell++) {
            for (int which : parted.seen(cell % 20, cell / 20)) shows[which]++;
        }
        CHECK(shows.size() == 3);
        // What is turned is painted again, whichever of its frames shows.
        parted.models = {Model::read(voxFile(kCellVoxels, {0, 9, 31, 31 << 8, 31 | 31 << 8}, 5), error).value_or(Model::pane())};
        for (int frame : {4, 0}) {
            parted.things = {{0, 2, 3, -12, frame == 0 ? 1 : 0, 0, Look::kFelt, frame}};
            parted.changes++;
            CHECK(other.paint(parted, 160, 80, 1, 0));
        }
    }
    // What stands on the ground stands out: the edge of its top is lit, and a
    // dark film is around it that hides none of it.
    scene.things = {{0, 2, 3, 0, 0, 0, Look::kLit, -1}};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0));
    std::map<std::uint32_t, int> standing = painted();
    CHECK(standing[0xffff964b] > 0 && standing[0xffc86432] + standing[0xffff964b] == small[0xffc86432]);
    int film = standing[0xff050509];
    int own = 0;
    for (const auto &[color, count] : standing) own += count;
    CHECK(film > 16 && own == pixels + film);

    // Midway between two cells it is as much beside the one as the other, and
    // stands in the light of there and shades the ground there.
    std::vector<std::uint32_t> all;
    for (std::uint32_t i = 0; i < kCellVoxels * kCellVoxels; i++) all.push_back(i % kCellVoxels | i / kCellVoxels << 8);
    std::optional<Model> ground = Model::read(voxFile(kCellVoxels, all, 1), error);
    CHECK(ground.has_value());
    if (!ground) return;
    scene.models.push_back(*ground);
    scene.light = {6, 6};
    for (int i = 0; i < 36; i++) scene.light.at(i % 6, i / 6) = {0.1F * static_cast<float>(i % 6), 0.5F, 1.0F};
    auto beside = [&](int x, int dx, int z) {
        scene.things = {{3, 2, 3, -12}, {3, 3, 3, -12}, {0, x, 3, z}};
        scene.things[2].dx = dx;
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 1);
        return painter.picture().pixels();
    };
    CHECK(beside(2, 16, 0) == beside(3, -16, 0) && beside(2, 16, 0) != beside(2, 12, 0));
    scene.light = {0, 0};
    // What stands behind the ground shades it, as much wherever in its block of
    // voxels it is, and as much when it is hollow; glass does not.
    std::vector<std::uint32_t> bare;
    auto shaded = [&](const std::optional<Model> &model, int z = -12) {
        scene.things = {{3, 2, 3, -12}};
        if (model) {
            scene.models.push_back(*model);
            scene.things.push_back({4, 1, 3, z});
        }
        scene.set++;
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        scene.models.resize(4);
        std::vector<std::uint32_t> pixels = painter.picture().pixels();
        for (std::size_t i = 0; i < bare.size(); i++) pixels[i] = bare[i] == 0 ? 0 : pixels[i];
        return pixels;
    };
    bare = shaded(std::nullopt);
    auto wall = [&](std::uint32_t from, std::uint32_t to, bool full) {
        std::vector<std::uint32_t> voxels;
        for (std::uint32_t i = 0; i < 24 * kCellVoxels * kCellVoxels; i++) {
            std::uint32_t x = i % kCellVoxels, y = i / kCellVoxels % kCellVoxels, z = i / kCellVoxels / kCellVoxels;
            bool inside = x > from && x < to && y > 0 && y < kCellVoxels - 1 && z > 0 && z < 23;
            if (x >= from && x <= to && (full || !inside)) voxels.push_back(x | y << 8 | z << 16);
        }
        return Model::read(voxFile(kCellVoxels, voxels, 1), error);
    };
    std::vector<std::uint32_t> thin = shaded(wall(28, 28, true));
    CHECK(thin != bare && thin == shaded(wall(29, 29, true)) && thin == shaded(wall(31, 31, true)));
    CHECK(shaded(wall(20, 31, true)) == shaded(wall(20, 31, false)) && shaded(wall(20, 31, true)) != thin);
    CHECK(shaded(Model::pane(), 0) == bare);
    // A mark shows on the ground of its cell, or on dark glass where there is
    // none; what is far below shows through that in its own colour.
    auto marked = [&](std::vector<Placed> things) {
        scene.things = std::move(things);
        scene.marks = {{2, 3, *Color::parse("#00ff00")}};
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        scene.marks.clear();
        return painted();
    };
    CHECK(marked({{3, 2, 3, -1}})[0xff64a519] > 900 && marked({})[0xff024103] > 1000);
    CHECK(marked({{0, 2, 3, -30}})[0xff5c6e19] == small[0xffc86432]);
    // Water, which is glass in the ground, lets as much of each colour through
    // as is said of its cell, all of it where nothing is, and the less the
    // deeper it is; from one cell to the next that changes by and by.
    scene.models.push_back(Model::pane());
    auto sunken = [&](int deep, int z) {
        scene.things = {{3, 2, 3, z - deep}, {3, 3, 3, z - deep}, {4, 2, 3, z}, {4, 3, 3, z}};
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        return painted();
    };
    auto most = [&](int deep, int z) {
        std::map<std::uint32_t, int> count = sunken(deep, z);
        std::uint32_t color = std::max_element(count.begin(), count.end(), [](const auto &one, const auto &other) { return one.second < other.second; })->first;
        return std::array<int, 3>{static_cast<int>(color >> 16 & 255), static_cast<int>(color >> 8 & 255), static_cast<int>(color & 255)};
    };
    const std::array<int, 3> bright = most(2, -12);
    const std::array<int, 3> above = most(2, -8);
    const std::size_t shades = sunken(2, -12).size();
    CHECK(most(8, -12)[0] < bright[0]);
    scene.water = {6, 6, {1, 0.5F, 0.25F}};
    const std::array<int, 3> tinted = most(2, -12);
    CHECK(tinted[0] == bright[0] && tinted[1] < bright[1] * 3 / 4 && tinted[2] < tinted[1] && sunken(2, -12).size() == shades && most(2, -8) == above);
    for (int y = 0; y < 6; y++) scene.water.at(2, y) = {1, 1, 1};
    CHECK(sunken(2, -12).size() > shades + kCellBlocks / 2);
    // Sight ends softly: beside a cell that is only remembered the ground goes
    // over into that by steps, from its middle on; what stands on it does not.
    auto lit = [&](int z, bool more) {
        scene.things = {{3, 2, 3, z}};
        if (more) scene.things.push_back({3, 3, 3, -12, 0, 0, Look::kMemory});
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        return painted();
    };
    const int whole = lit(-12, false)[0xffc86432];
    std::map<std::uint32_t, int> soft = lit(-12, true);
    CHECK(whole > 900 && soft[0xffc86432] > whole * 2 / 5 && soft[0xffc86432] < whole * 3 / 5);
    std::vector<int> steps;  // (Of red, from the memory on.)
    for (const auto &[color, count] : soft) {
        if (count > 100) steps.push_back(static_cast<int>(color >> 16 & 255));
    }
    CHECK(steps.size() == 2 + kCellBlocks / 2 && steps[1] - steps[0] < (steps.back() - steps[0]) / 4);
    CHECK(lit(0, true)[0xffc86432] == lit(0, false)[0xffc86432]);

    // Painted by the patches that changed, a picture is the one painted anew of
    // the same level somewhere else; also for one who is told only what was
    // painted. In the end there is one thing, larger than the small picture.
    std::uint32_t dice = 7;
    auto roll = [&](std::uint32_t sides) {
        dice = dice * 1664525 + 1013904223;
        return static_cast<int>((dice >> 8) % sides);
    };
    // (Far from the edges of the light, which are where the level's are.)
    scene.things = {{3, 10, 11, -12}, {4, 9, 10, -12}, {4, 10, 10, -12}, {3, 11, 11, -12}, {3, 10, 12, -12}, {3, 11, 12, -12}};
    for (int i = 0; i < 40; i++) scene.things.push_back({0, roll(8) + 6, roll(8) + 7, roll(9) - 4, roll(8), roll(4), static_cast<Look>(roll(4)), -1});
    scene.light = {60, 40, {0.5F, 0.7F, 1.0F}};
    scene.water = {60, 40, {0.9F, 0.4F, 0.6F}};
    std::vector<std::uint32_t> told;
    for (int step = 0; step < 160; step++) {
        if (step == 80) scene.things.resize(1);
        Placed &one = scene.things[static_cast<std::size_t>(roll(static_cast<std::uint32_t>(scene.things.size())))];
        scene.marks.clear();
        if (roll(4) == 0) scene.marks.push_back({roll(6) + 8, roll(6) + 8, *Color::parse("#00ff00")});
        if (roll(4) == 0) one.dx = roll(32) - 16;
        if (roll(4) == 0) one.x = roll(8) + 6;
        if (roll(4) == 0) one.stain = roll(3) - 1;
        if (one.z <= -12) one.look = static_cast<Look>(roll(2));
        if (roll(4) == 0) scene.light.at(roll(6) + 8, roll(6) + 8) = {1.0F, 0.2F, 0.1F};
        if (roll(4) == 0) scene.water.at(roll(6) + 8, roll(6) + 8) = {0.3F, 0.8F, 1.0F};
        if (roll(4) == 0) scene.rings = {{8 + roll(24) / 8.0, 9 + roll(24) / 8.0, (1 + roll(4)) / 4.0, roll(40), 0}, {10, 10, 1, roll(9), 9 + roll(9)}};
        if (roll(2) == 0) scene.eyeX = one.x + roll(32) / 16.0 - 1;
        if (roll(2) == 0) scene.eyeY = one.y + roll(32) / 16.0 - 1;
        scene.changes++;
        int wide = step % 20 < 10 ? 170 : 40;
        int scale = step % 20 < 5 ? 1 : 3;
        std::vector<std::uint32_t> last = painter.picture().pixels();
        bool another = painter.paint(scene, wide, 90, scale, step / 4);
        Picture picture = painter.picture();
        Scene on = scene;
        auto move = [](auto &x, auto &y) { x += 30, y += 10; };
        move(on.eyeX, on.eyeY);
        for (int y = 0; y < 30; y++) {
            for (int x = 0; x < 30; x++) {
                on.light.at(x + 30, y + 10) = scene.light.at(x, y);
                on.water.at(x + 30, y + 10) = scene.water.at(x, y);
            }
        }
        for (Placed &thing : on.things) move(thing.x, thing.y);
        for (Mark &mark : on.marks) move(mark.x, mark.y);
        for (Ring &ring : on.rings) move(ring.x, ring.y);
        Painter fresh;
        fresh.paint(on, wide, 90, scale, step / 4);
        CHECK(picture.pixels() == fresh.picture().pixels() && (another || picture.pixels() == last));
        CHECK(fresh.painted().size() == 1);
        std::vector<std::uint32_t> canvas(picture.canvas, picture.canvas + static_cast<std::ptrdiff_t>(picture.wide) * picture.high);
        told.resize(canvas.size());
        for (const Part &part : painter.painted()) {
            for (int y = part.y; y < part.y + part.height; y++) {
                auto from = static_cast<std::ptrdiff_t>(y) * picture.wide + part.x;
                std::copy_n(canvas.begin() + from, part.width, told.begin() + from);
            }
        }
        CHECK(told == canvas);
    }
    scene.eyeX = 2;
    scene.eyeY = 3;

    // Every cell of the level in the picture is found again from where it shows,
    // and reaches into it.
    int found = 0;
    for (int y = -4; y < 10; y++) {
        for (int x = -4; x < 10; x++) {
            std::optional<Point> at = scene.shown(x, y);
            if (!at) continue;
            found++;
            CHECK(scene.reaches(x, y));
            CHECK((scene.under(at->x, at->y) == Point{x, y}));
        }
    }
    CHECK(found > 20 && !scene.reaches(200, 0) && !scene.shown(200, 0) && !scene.under(20, 0));

    // What shows in a cell of the grid is what the picture there is not the same
    // without, first that of which the most does. (There can be the shade at the
    // rims of a thing too, where nothing else is.) Glass is seen through.
    scene.light = {0, 0};
    std::vector<std::uint32_t> tall;
    for (std::uint32_t i = 0; i < 40 * 16; i++) tall.push_back(i % 4 | (i / 4 % 4) << 8 | (i / 16) << 16);
    std::optional<Model> post = Model::read(voxFile(kCellVoxels, tall, 1), error);
    CHECK(post.has_value());
    if (!post) return;
    scene.models.push_back(*post);
    int several = 0;
    for (int scale : {1, 2}) {
        scene.zoom = 8 * scale;
        scene.things = {{3, 2, 3, -12}, {3, 1, 3, -12}, {4, 2, 3, 1}, {0, 2, 3, 0, 1}, {1, 2, 3, 9, 5, 0, Look::kLit, 0, 3, -4}, {2, 3, 2, 0, 6}, {1, 1, 2, 14}, {5, 2, 3, 0}};
        scene.changes++;
        painter.paint(scene, 160, 80, scale, 0);
        const std::vector<std::uint32_t> whole = painter.picture().pixels();
        std::vector<std::vector<std::uint32_t>> without;
        for (std::size_t i = 0; i < scene.things.size(); i++) {
            Scene less = scene;
            less.things.erase(less.things.begin() + static_cast<std::ptrdiff_t>(i));
            Painter fresh;
            fresh.paint(less, 160, 80, scale, 0);
            without.push_back(fresh.picture().pixels());
        }
        for (int cell = 0; cell < 200; cell++) {
            const std::vector<int> seen = scene.seen(cell % 20, cell / 20);
            several += seen.size() > 1;
            std::vector<int> lacks;
            for (int i = 0; i < static_cast<int>(without.size()); i++) {
                const std::vector<std::uint32_t> &less = without[static_cast<std::size_t>(i)];
                int other = 0;
                int alone = 0;
                for (int dot = 0; dot < 64; dot++) {
                    auto at = static_cast<std::size_t>((cell / 20 * 8 + dot / 8) * 160 + cell % 20 * 8 + dot % 8);
                    other += whole[at] != less[at];
                    alone += whole[at] != less[at] && less[at] == 0;
                }
                bool shows = std::count(seen.begin(), seen.end(), i) == 1;
                CHECK(shows ? other > 0 && i != 2 : alone <= 16 * scale || i == 2);
                lacks.push_back(other);
            }
            // (A ground is not the same either where only its shade is another.)
            for (std::size_t i = 1; i < seen.size(); i++) {
                if (seen[i] > 2) CHECK(lacks[static_cast<std::size_t>(seen[i - 1])] + 8 * scale >= lacks[static_cast<std::size_t>(seen[i])]);
            }
        }
    }
    CHECK(several > 10 && scene.seen(20, 0).empty() && scene.seen(-1, 3).empty());
    // What is nearer hides what is behind it, whichever was put first.
    Point middle = *scene.shown(2, 3);
    for (int upper : {0, 1}) {
        scene.things = {{3, 2, 3, -12}, {3, 2, 3, -12}};
        scene.things[static_cast<std::size_t>(upper)].z = -4;
        CHECK(scene.seen(middle.x, middle.y) == std::vector<int>{upper});
    }

    // Whatever stands about an edge of the picture, high up or beside its cell,
    // what shows of it is what a wider picture shows there. (Seen from here, the
    // canvas goes on as far as it can beyond the picture.)
    scene.zoom = 8;
    scene.eyeY = 3.5;
    auto framed = [&](int margin) {
        scene.width = 20 + 2 * margin;
        scene.height = 10 + 2 * margin;
        painter.paint(scene, scene.width * 8, scene.height * 8, 1, 0);
        return inside(painter.picture(), margin * 8);
    };
    for (int i = 0; i < 4 * 17 * 17; i++) {
        int beside = i % 4 < 3 ? (i % 4 - 1) * kCellVoxels : 0;
        scene.things = {{3, i / 4 % 17 - 6, i / 68 - 5, i % 4 < 3 ? 0 : kMostHigh}};
        scene.things[0].dx = beside;
        scene.things[0].dy = -beside;
        scene.changes++;
        CHECK(framed(0) == framed(4));
    }
}

// A pool of 5 by 5 cells in a floor of 9 by 9, its middle in the middle of the
// picture, with things about it and rings on it.
struct Pool {
    enum : std::uint8_t { kFloor,
                          kBed,
                          kWater,
                          kHigher,
                          kPost,
                          kPlate,
                          kStain,
                          kTable,
                          kBlock,
                          kHung,
                          kPond,
                          kPuddle,
                          kPane,
                          kWeed };
    static constexpr int kWide = 640;
    static constexpr int kMiddle = 200;
    using Pixels = std::vector<std::uint32_t>;
    Scene scene;
    Painter painter;
    Look look = Look::kLit;  // How the pool and the floor show.

    static constexpr std::uint32_t kRock = 2U << 24;  // From here a box is of rock amid glass.

    // Boxes of voxels: from where along both sides, how wide, and between which heights.
    static Model made(const std::vector<std::array<std::uint32_t, 4>> &boxes, bool glass = false, const std::string &color = "\xc8\x64\x32\xff") {
        std::string error;
        std::vector<std::uint32_t> all;
        for (const auto &[from, side, bottom, top] : boxes) {
            for (std::uint32_t i = side * side * bottom; i < side * side * top; i++) all.push_back((from + i % side) | (from + i / side % side) << 8 | i / side / side << 16);
        }
        return Model::read(voxFile(kCellVoxels, all, 1, glass, color), error).value_or(Model::pane());
    }
    Pool() {
        scene.models = {made({{0, 32, 11, 12}}), made({{0, 32, 2, 3}}), made({{0, 32, 10, 11}}, true), made({{0, 32, 16, 17}}, true),
                        made({{14, 4, 0, 24}}), made({{14, 4, 0, 1}}), made({{10, 12, 0, 1}}, false, "\x20\xff\x40\xff"),
                        made({{14, 4, 0, 10}, {10, 12, 10, 12}}), made({{0, 32, 0, 24}}), made({{14, 4, 12, 24}}),
                        made({{kRock, 32, 0, 14}, {0, 32, 16, 17}}, true), made({{0, 32, 12, 13}}, true), made({{0, 4, 28, 30}}, true),
                        made({{14, 4, 0, 8}}, true)};
        scene.water = {9, 9, {0.5F, 0.6F, 0.9F}};
        scene.eyeX = scene.eyeY = 4;
    }

    // The picture with these layers in the pool, dry if that is only its bed.
    Pixels shows(const std::vector<int> &layers, const std::vector<Placed> &things = {}, const std::vector<Ring> &rings = {}, long tick = 0) {
        scene.things = things;
        scene.rings = rings;
        for (int i = 0; i < 81; i++) {
            const Point at{i % 9, i / 9};
            const bool wet = std::abs(at.x - 4) < 3 && std::abs(at.y - 4) < 3;
            for (int layer : wet ? layers : std::vector<int>{kFloor}) scene.things.push_back({layer, at.x, at.y, -12, 0, 0, look});
        }
        scene.changes++;
        return at(tick);
    }
    Pixels at(long tick) {
        painter.paint(scene, kWide, 2 * kMiddle, 2, tick);
        return painter.picture().pixels();
    }
    // The same by a painter that has painted nothing before.
    Pixels anew(long tick) const {
        Painter fresh;
        fresh.paint(scene, kWide, 2 * kMiddle, 2, tick);
        return fresh.picture().pixels();
    }
    // Where two pictures differ: so many pixels right of the middle and under it, row
    // by row.
    static std::vector<Point> other(const Pixels &one, const Pixels &two) {
        std::vector<Point> all;
        for (int i = 0; i < 2 * kMiddle * kWide; i++) {
            if (one[static_cast<std::size_t>(i)] != two[static_cast<std::size_t>(i)]) all.push_back({i % kWide - kWide / 2, i / kWide - kMiddle});
        }
        return all;
    }
    static int red(const Pixels &one, Point at) { return static_cast<int>(one[static_cast<std::size_t>((at.y + kMiddle) * kWide + at.x + kWide / 2)] >> 16 & 255); }
};

// What is only felt shows through all that is before it: a wall, and the water it is in.
static void testFelt() {
    Pool pool;
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    // How many pixels it changes, and whether the pointer finds it, with these others.
    auto shows = [&](Look look, const std::vector<int> &layers, int z, std::vector<Placed> others) {
        const Pool::Pixels before = pool.shows(layers, others);
        others.push_back({Pool::kPost, 4, 4, z, 0, 0, look});
        const std::size_t many = Pool::other(before, pool.shows(layers, others)).size();
        const std::vector<int> found = pool.scene.seen(Pool::kWide / 16, Pool::kMiddle / 8 - 1);
        return std::pair{many, std::find(found.begin(), found.end(), static_cast<int>(others.size()) - 1) != found.end()};
    };
    const std::vector<Placed> wall{{Pool::kBlock, 5, 5}, {Pool::kBlock, 6, 6}, {Pool::kBlock, 5, 5, 24}};
    pool.scene.width = Pool::kWide / 8;
    pool.scene.height = Pool::kMiddle / 4;
    const auto open = shows(Look::kFelt, {Pool::kFloor}, 0, {});
    CHECK(open.first > 500 && open.second);
    CHECK(shows(Look::kFelt, {Pool::kFloor}, 0, wall) == open && shows(Look::kFelt, water, -10, {}).first == open.first);
    CHECK((shows(Look::kLit, {Pool::kFloor}, 0, wall) == std::pair{std::size_t{0}, false}));
}

// Water mirrors what stands about it, upside down and from its own face.
static void testMirrors() {
    Pool pool;
    // From which row to which a thing changes the picture.
    std::map<std::pair<int, int>, std::pair<int, int>> reaches;
    for (int water : {Pool::kWater, Pool::kPuddle, Pool::kHigher}) {
        const Pool::Pixels still = pool.shows({Pool::kBed, water});
        auto reach = [&](const Placed &thing) {
            const std::vector<Point> all = Pool::other(still, pool.shows({Pool::kBed, water}, {thing}));
            return std::pair{all.front().y, all.back().y};
        };
        for (int z : {8, 10}) reaches[{water, z}] = reach({Pool::kPost, 4, 4, z});
        // (What lies flat is not seen in it, nor is what is only felt, or is under it.)
        CHECK(reach({Pool::kPlate, 4, 4, 0}).second < 7 && reach({Pool::kPost, 4, 4, 8, 0, 0, Look::kFelt}).second < 0);
        CHECK((reach({Pool::kPost, 4, 4, -21}) == std::pair{-10, 33}));
    }
    // It is as deep in the water as it is high over that. Two voxels are four pixels.
    const auto [high, deep] = reaches[{Pool::kWater, 8}];
    CHECK(high < -60 && std::abs(high + deep) <= 2);
    CHECK((reaches[{Pool::kWater, 10}] == std::pair{high - 4, deep + 4}));
    // The faces of the others are two and six voxels higher, and so much less of it is
    // over those.
    CHECK((reaches[{Pool::kPuddle, 8}] == std::pair{high, deep - 8} && reaches[{Pool::kPuddle, 10}] == std::pair{high - 4, deep - 4}));
    CHECK((reaches[{Pool::kHigher, 8}] == std::pair{high, deep - 24} && reaches[{Pool::kHigher, 10}] == std::pair{high - 4, deep - 20}));

    // A stain on its top is not seen there, for that shows it from below.
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    Placed stained{Pool::kTable, 4, 4, 8};
    const Pool::Pixels clean = pool.shows(water, {stained});
    stained.stain = Pool::kStain;
    const std::vector<Point> spilled = Pool::other(clean, pool.shows(water, {stained}));
    CHECK(!spilled.empty() && spilled.back().y < -10);
    // What is behind one who wades is seen right before that.
    const Placed wades{Pool::kPost, 4, 4, -6};
    const std::vector<Point> behind = Pool::other(pool.shows(water, {wades}), pool.shows(water, {wades, {Pool::kPost, 3, 3, 8}}));
    CHECK(std::any_of(behind.begin(), behind.end(), [](Point at) { return std::abs(at.x) < 8 && at.y > 0; }));
    // One beside the water is seen in it too, though its middle is not over it. (It is
    // on no row under -4 itself, and no shadow falls on what is remembered.)
    pool.look = Look::kMemory;
    Placed block{Pool::kBlock, 1, 6};
    block.dx = -4;
    CHECK(Pool::other(pool.shows(water), pool.shows(water, {block})).back().y > 0);
    // The sides of water that is higher than the floor mirror nothing: its face ends
    // on row 149.
    const std::vector<int> higher{Pool::kBed, Pool::kHigher};
    CHECK(Pool::other(pool.shows(higher), pool.shows(higher, {{Pool::kPost, 6, 6, 8}})).back().y == 149);
    // Its bed takes nothing away of what it mirrors, though that is higher than the floor.
    auto seen = [&](const std::vector<int> &layers) { return Pool::other(pool.shows(layers), pool.shows(layers, {{Pool::kPost, 4, 4, 8}})); };
    CHECK(seen({Pool::kPond}) == seen(higher));
    // Right under what stands on the face its image begins.
    for (const auto &[layers, z] : {std::pair{water, -1}, std::pair{higher, 5}}) {
        std::set<int> rows;
        for (const Point at : Pool::other(pool.shows(layers), pool.shows(layers, {{Pool::kPost, 4, 4, z}}))) {
            if (at.x == 0) rows.insert(at.y);
        }
        CHECK(static_cast<int>(rows.size()) == *rows.rbegin() - *rows.begin() + 1);
    }
}

// What else is seen through, a cloud or a glass, lies over water as over stone.
static void testVeils() {
    Pool pool;
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    const Pool::Pixels wet = pool.shows(water);
    const Pool::Pixels dry = pool.shows({Pool::kBed});
    const Placed pane{Pool::kHigher, 4, 4};
    const Pool::Pixels over = pool.shows(water, {pane});
    const Pool::Pixels bare = pool.shows({Pool::kBed}, {pane});
    int many = 0;
    for (const Point at : Pool::other(wet, over)) {
        // (Not half of what is behind it is left.)
        const double less = (Pool::red(wet, at) - Pool::red(dry, at)) * 115 / 256.0;
        CHECK(std::abs(Pool::red(over, at) - Pool::red(bare, at) - less) <= 1);
        many += std::abs(less) > 4 ? 1 : 0;
    }
    CHECK(many > 1000);
    // But under water it does not show, up to its face.
    const Placed deep{Pool::kWeed, 4, 4, -10};
    const Placed upTo{Pool::kWeed, 4, 4, -9};
    CHECK(pool.shows(water, {deep}) == wet && pool.shows({Pool::kBed}, {deep}) != dry && pool.shows(water, {upTo}) != wet);

    // Of two solid voxels in one place the later placed shows.
    const Pool::Pixels wider = pool.shows({Pool::kStain});
    CHECK(pool.shows({Pool::kPlate, Pool::kStain}) == wider && pool.shows({Pool::kStain, Pool::kPlate}) != wider);
}

// A ring runs out on the water from its tick on, and again and again if it is said
// after how many.
static void testRings() {
    Pool pool;
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    // How many pixels it changes at each tick, and how much paler they are at the most:
    // whole voxels, and nothing but water.
    auto runs = [&](int face, const Ring &ring) {
        const Pool::Pixels dry = pool.shows({Pool::kBed});
        const Pool::Pixels still = pool.shows({Pool::kBed, face});
        pool.shows({Pool::kBed, face}, {}, {ring});
        std::vector<int> many;
        std::vector<int> pale;
        for (long tick = 0; tick < 80; tick++) {
            const Pool::Pixels now = pool.at(tick);
            const std::vector<Point> all = Pool::other(still, now);
            pale.push_back(0);
            for (std::size_t i = 0; i < all.size(); i++) {
                CHECK(Pool::red(still, all[i]) != Pool::red(dry, all[i]) && (i ^ 1) < all.size() && all[i].y == all[i ^ 1].y && std::abs(all[i].x - all[i ^ 1].x) == 1);
                pale.back() = std::max(pale.back(), Pool::red(now, all[i]) - Pool::red(still, all[i]));
            }
            many.push_back(static_cast<int>(all.size()));
        }
        return std::pair{many, pale};
    };
    const auto [strong, bright] = runs(Pool::kWater, {4, 2.25, 1, 45, 40});
    const auto [weak, dim] = runs(Pool::kWater, {4, 2.25, 0.5, 5, 0});
    for (int tick = 0; tick < 80; tick++) {
        const auto at = static_cast<std::size_t>(tick);
        CHECK((strong[at] > 0) == (tick % 40 >= 5 && tick % 40 < 20) && (tick < 40 || strong[at] == strong[at - 40]));
        CHECK((weak[at] > 0) == (tick >= 5 && tick < 10));
    }
    CHECK(!pool.painter.paint(pool.scene, Pool::kWide, 2 * Pool::kMiddle, 2, 81));
    // The weaker one is less pale; and as one goes on, more and more gaps come into it.
    CHECK(0 < dim[7] && dim[7] < bright[7]);
    const std::vector<int> many = runs(Pool::kWater, {4, 4, 1, 0, 0}).first;
    CHECK(many == runs(Pool::kHigher, {4, 4, 1, 0, 0}).first);
    const auto dense = [&](int tick) { return static_cast<double>(many[static_cast<std::size_t>(tick)]) / (1 + 3 * tick); };
    CHECK(dense(4) > 1.1 * dense(8) && dense(8) > 1.1 * dense(12));
    // One that begins farther out is at once where that comes to later, and goes no
    // farther; but the gaps come into it as if it had begun in the middle.
    const std::vector<int> wide = runs(Pool::kWater, {4, 4, 1, 0, 0, 6}).first;
    for (std::size_t tick = 0; tick < 20; tick++) {
        CHECK(tick < 4 ? wide[tick] == many[tick + 2] : wide[tick] >= many[tick + 2]);
        CHECK((wide[tick] > 0) == (many[tick + 2] > 0));
    }
    CHECK(wide[4] > 1.1 * many[6]);
    // On the blackest water it still has the colour of the light, and it is brighter
    // where it runs toward that.
    const Ring ring{4, 4, 1, 0, 0};
    pool.scene.light = {9, 9, {1.0F, 0.0F, 0.0F}};
    for (int i = 0; i < 45; i++) pool.scene.light.at({i % 5, i / 5})[0] = 0.9F;
    pool.scene.water.fill({});
    const Pool::Pixels black = pool.shows(water);
    const Pool::Pixels lit = pool.shows(water, {}, {ring}, 8);
    std::array<int, 2> most{};
    for (const Point at : Pool::other(black, lit)) {
        int &side = most[at.x + 2 * at.y > 0 ? 1 : 0];
        side = std::max(side, Pool::red(lit, at) - Pool::red(black, at));
    }
    CHECK(most[0] > 40 && most[1] > most[0] * 3 / 2);
    pool.scene.light = {0, 0};
    pool.scene.water.fill({0.5F, 0.6F, 0.9F});

    // What it runs through is not mirrored as it was, until it has gone by: it stirs
    // twelve voxels, and is 25 from the middle at this tick.
    const Placed post{Pool::kPost, 4, 4};
    const std::vector<Point> stirred = Pool::other(pool.shows(water, {post}), pool.shows(water, {post}, {ring}, 8));
    CHECK(static_cast<int>(stirred.size()) > many[8] * 5 / 4);
    for (const Point at : stirred) {
        const double away = std::hypot(at.x / 2.0, at.y - 2) / std::sqrt(2);
        CHECK(away > 12 && away < 27);
    }
    // As it runs on, and as a thing comes and goes, all is as if painted anew. (No
    // shadow comes with it on what is remembered; and no light of its own to a ring
    // that is as far as the corners of the cell.)
    pool.look = Look::kMemory;
    pool.shows(water, {post}, {ring});
    for (long tick = 1; tick < 16; tick++) CHECK(pool.at(tick) == pool.anew(tick));
    for (int i = 0; i < 64; i++) {
        const std::vector<int> layers{Pool::kBed, i / 16 % 2 == 0 ? Pool::kWater : Pool::kHigher};
        const long tick = i < 32 ? 3 : 7;
        Placed thing = post;
        thing.dx = 4 + i % 8;
        thing.dy = i / 8 % 2;
        const Pool::Pixels with = pool.shows(layers, {thing}, {ring}, tick);
        CHECK(with == pool.anew(tick));
        const Pool::Pixels without = pool.shows(layers, {}, {ring}, tick);
        CHECK(without == pool.anew(tick));
    }

    // It runs on the water it begins on, and on none beside that which is higher or
    // lower. Where there is none it does not begin.
    std::vector<Placed> step;
    for (int y = 2; y < 7; y++) step.push_back({Pool::kHigher, 5, y, -12});
    const Pool::Pixels even = pool.shows(water);
    const Pool::Pixels above = pool.shows(water, step);
    const Pool::Pixels evenly = pool.shows(water, {}, {ring}, 8);
    const Pool::Pixels under = pool.shows(water, step, {ring}, 8);
    const Pool::Pixels over = pool.shows(water, step, {{5, 4, 1, 0, 0}}, 8);
    bool climbs = false;
    bool falls = false;
    int higher = 0;
    for (std::size_t i = 0; i < even.size(); i++) {
        const bool up = even[i] != above[i];
        climbs = climbs || under[i] != (up ? above[i] : evenly[i]);
        falls = falls || (!up && over[i] != above[i]);
        higher += over[i] != above[i] ? 1 : 0;
    }
    CHECK(!climbs && !falls && higher > 100);
    CHECK(Pool::other(even, pool.shows(water, {}, {{1, 4, 1, 0, 0}}, 8)).empty());
    // On a pool that stands in a lower one it begins on the upper, whatever hangs over it
    // or grows in it.
    const Pool::Pixels pond = pool.shows({Pool::kPond}, {}, {ring}, 8);
    CHECK(pond != pool.shows({Pool::kPond}) && pond == pool.shows({Pool::kBed, Pool::kWater, Pool::kPond}, {}, {ring}, 8));
    CHECK(static_cast<int>(Pool::other(pool.shows({Pool::kPond, Pool::kPane}), pool.shows({Pool::kPond, Pool::kPane}, {}, {ring}, 8)).size()) > many[8] / 2);
    CHECK(pond == pool.shows({Pool::kPond, Pool::kWeed}, {}, {ring}, 8));
    // (All is painted anew when only the water it begins on is another.)
    pool.shows(water, {}, {ring}, 12);
    const Pool::Pixels raised = pool.shows(water, {{Pool::kHigher, 4, 4, -12}}, {ring}, 12);
    CHECK(raised == pool.anew(12));

    // Whatever is mirrored from beyond an edge of the picture and moved by a ring,
    // it shows there what a wider one does.
    pool.shows(water, {post}, {ring});
    for (int i = 0; i < 9 * 9; i++) {
        pool.scene.eyeX = 4 + (i % 9 - 2) / 8.0;
        pool.scene.eyeY = 4 + (i / 9 - 2) / 8.0;
        auto framed = [&](int margin) {
            pool.painter.paint(pool.scene, 40 + 2 * margin, 24 + 2 * margin, 2, 8);
            return inside(pool.painter.picture(), margin);
        };
        CHECK(framed(0) == framed(80));
    }
}

// A lamp lights the sides that look to it, glints on edges, and casts the shade of
// what stands in its light, voxel by voxel from its foot on.
static void testLamps() {
    Pool pool;
    Field open{9, 9};
    pool.scene.opaque = open;
    auto lamps = [&](const std::vector<Point> &at, double radius = 7) {
        pool.scene.lamps.clear();
        for (const Point one : at) pool.scene.lamps.push_back(hung(pool.scene.opaque, {one, radius, {255, 255, 255}}));
    };
    // The picture where a model casts its shade, and where it does not.
    auto both = [&](int model, const std::vector<int> &layers, const std::vector<Placed> &things) {
        pool.scene.models[static_cast<std::size_t>(model)].casts = false;
        const Pool::Pixels lit = pool.shows(layers, things);
        pool.scene.models[static_cast<std::size_t>(model)].casts = true;
        return std::pair{lit, pool.shows(layers, things)};
    };
    // On every voxel of the ground, so high, there is shade just where a post, 4 voxels
    // wide and 24 high, is before the lamp: all of it, or nothing.
    const std::vector<int> floor{Pool::kFloor};
    auto shaded = [&](const std::vector<int> &layers, int high, const Placed &post, Point lamp) {
        lamps({lamp});
        const auto [lit, dark] = both(Pool::kPost, layers, {post});
        const Body body{Rows(static_cast<std::size_t>(kCellVoxels * 24), 15U << 14), {14, 14, 0}, {18, 18, 24}};
        const int fromX = (post.x - post.y) * 64;
        const int fromY = (post.x + post.y - 8) * 32 - 2 * post.z;
        int many = 0;
        for (int i = 0; i < 2 * Pool::kMiddle * Pool::kWide; i++) {
            const Point at{i % Pool::kWide - Pool::kWide / 2, i / Pool::kWide - Pool::kMiddle};
            // (But where the post itself is seen.)
            if (std::abs(at.x - fromX) < 9 && at.y > fromY - 54 && at.y < fromY + 9) continue;
            // (The top of a voxel is two pixels wide and high.)
            const int across = (at.x + 1) >> 1;
            const int down = at.y + 2 * high;
            const int along = 288 + down - ((down ^ across) & 1);
            const Place from{(along + across) / 2 + 0.5 - 32 * post.x, (along - across) / 2 + 0.5 - 32 * post.y, 0.25 - post.z};
            const bool behind = stops(body, from, {32.0 * (lamp.x - post.x) + 16, 32.0 * (lamp.y - post.y) + 16, 48.0 - post.z});
            const int bright = Pool::red(lit, at);
            const int left = Pool::red(dark, at);
            CHECK(behind ? left * 100 < bright * 70 && left * 100 > bright * 45 : left == bright);
            many += behind ? 1 : 0;
        }
        return many;
    };
    CHECK(shaded(floor, 0, {Pool::kPost, 3, 4}, {1, 4}) > 1500);
    CHECK(shaded(floor, 0, {Pool::kPost, 5, 3}, {6, 5}) > 2000);
    // On the bottom of a pool it is right under where it would be on the ground.
    CHECK(shaded({Pool::kBed}, -9, {Pool::kPost, 4, 4, -9}, {3, 3}) > 400);

    // There is none on what is remembered, or of what is on the lamp's own cell or
    // only felt; and nobody takes light from what is on the same cell, but the ground
    // and what belongs to it does.
    auto casts = [&](int model, const std::vector<Placed> &things) {
        const auto [lit, dark] = both(model, floor, things);
        return Pool::other(lit, dark);
    };
    const Placed post{Pool::kPost, 4, 4};
    CHECK(!casts(Pool::kPost, {{Pool::kPost, 3, 4}}).empty() && casts(Pool::kPost, {{Pool::kPost, 3, 3}}).empty());
    CHECK(casts(Pool::kPost, {{Pool::kPost, 3, 4, 0, 0, 0, Look::kFelt}}).empty());
    // (Nor of whoever is on its way from there to the next cell, up to the middle.)
    for (const auto &[x, y] : std::vector<std::pair<int, int>>{{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}}) {
        const auto goes = [&](int far) { return !casts(Pool::kPost, {{Pool::kPost, 3, 3, 0, 0, 0, Look::kLit, -1, x * far, y * far}}).empty(); };
        CHECK(!goes(kCellVoxels / 4) && !goes(kCellVoxels / 2) && goes(kCellVoxels * 3 / 4));
    }
    pool.look = Look::kMemory;
    CHECK(casts(Pool::kPost, {{Pool::kPost, 3, 4}}).empty());
    pool.look = Look::kLit;
    lamps({{1, 4}});
    // (The top of the lower post is in the middle of rows -22 to -15.)
    Placed low{Pool::kPost, 4, 4, -10};
    Placed high{Pool::kPost, 4, 4};
    low.dx = 8;
    high.dx = -8;
    auto dims = [&] {
        const std::vector<Point> all = casts(Pool::kPost, {low, high});
        return std::any_of(all.begin(), all.end(), [](Point at) { return at.x == 16 && at.y == -19; });
    };
    CHECK(!dims());
    high.x--;
    high.dx += kCellVoxels;
    CHECK(dims());
    const std::vector<Point> laid = casts(Pool::kPost, {{Pool::kBlock, 4, 4, -12}, {Pool::kPost, 4, 4, 12}});
    CHECK(std::any_of(laid.begin(), laid.end(), [](Point at) { return at.x > 9 && at.y > -24 && at.y < -4; }));

    // What is in the shade of another is so where it is seen in the water, too: as much
    // of it, and as far down as it is high. (Black water shows nothing else as bright.
    // Its place on the ground is 64 pixels left of the middle and 36 under it, and from
    // 28 on only its sides are seen.)
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    lamps({{4, 8}});
    pool.scene.water.fill({});
    const auto [clear, dim] = both(Pool::kPost, water, {{Pool::kHung, 4, 5}, {Pool::kPost, 4, 7, 14}});
    std::array<int, 2> dimmed{};
    std::array<int, 2> reach{};
    for (const Point at : Pool::other(clear, dim)) {
        const int away = std::abs(at.y - 36);
        if (std::abs(at.x + 64) > 12 || away < 28 || Pool::red(clear, at) - Pool::red(dim, at) < 16) continue;
        const int side = at.y > 36 ? 1 : 0;
        dimmed.at(side)++;
        reach.at(side) = std::max(reach.at(side), away);
    }
    CHECK(dimmed[0] > 80 && std::abs(dimmed[1] - dimmed[0]) < dimmed[0] / 5);
    CHECK(reach[0] < 46 && std::abs(reach[1] - reach[0]) < 4);
    // (And so it is where the picture ends before that other.)
    pool.scene.eyeX = 4.625;
    pool.scene.eyeY = 5.625;
    auto framed = [&](int margin) {
        pool.painter.paint(pool.scene, 40 + 2 * margin, 24 + 2 * margin, 2, 0);
        return inside(pool.painter.picture(), margin);
    };
    CHECK(framed(0) == framed(80));
    pool.scene.eyeX = pool.scene.eyeY = 4;
    pool.scene.water.fill({0.5F, 0.6F, 0.9F});

    // The three sides of a block that are seen, by where the lamp is.
    auto sides = [&](const std::vector<Point> &at, double radius = 7) {
        lamps(at, radius);
        const Pool::Pixels all = pool.shows(floor, {{Pool::kBlock, 4, 4}});
        return std::array{Pool::red(all, {0, -48}), Pool::red(all, {-32, -8}), Pool::red(all, {32, -8})};
    };
    const auto plain = sides({});
    const auto left = sides({{4, 6}});
    const auto right = sides({{6, 4}});
    CHECK(left[0] == plain[0] && left[1] > plain[1] * 8 / 10 && left[2] < plain[2] * 6 / 10);
    CHECK(right[0] == plain[0] && right[2] > plain[2] * 8 / 10 && right[1] < plain[1] * 6 / 10);
    CHECK((sides({{4, 4}}) == plain));
    const Pool::Pixels goes = pool.shows(floor, {{Pool::kBlock, 5, 4, 0, 0, 0, Look::kLit, -1, -kCellVoxels / 2, -kCellVoxels / 2}});
    CHECK((std::array{Pool::red(goes, {64, -48}), Pool::red(goes, {32, -8}), Pool::red(goes, {96, -8})} == plain));
    // (Whoever stands on its cell, that is: of the tile there only what is in the
    // middle, and not what looks out of the cell.)
    for (const int model : {Pool::kBlock, Pool::kPost}) {
        const Point at = model == Pool::kBlock ? Point{32, 4} : Point{4, -6};
        lamps({});
        const int before = Pool::red(pool.shows(floor, {{model, 4, 4, -12}}), at);
        lamps({{4, 4}});
        const int under = Pool::red(pool.shows(floor, {{model, 4, 4, -12}}), at);
        CHECK(model == Pool::kBlock ? under < before * 6 / 10 : under == before);
    }
    // (So is the lowest voxel of a side, right on the ground.)
    lamps({{6, 4}});
    const Pool::Pixels foot = pool.shows(floor, {{Pool::kBlock, 4, 4}});
    CHECK(Pool::red(foot, {-8, 26}) == Pool::red(foot, {-8, 24}));
    // Each of two lamps gives its share; and one that is nearer gives more.
    const auto two = sides({{4, 6}, {6, 4}});
    CHECK(two[1] < left[1] && two[1] > right[1] && two[2] < right[2] && two[2] > left[2]);
    CHECK(sides({{4, 7}, {6, 4}})[1] < two[1]);
    // As far as its light goes a lamp casts shades.
    lamps({{1, 4}}, 3);
    const std::vector<Point> far = casts(Pool::kPost, {{Pool::kPost, 3, 4}});
    CHECK(std::find(far.begin(), far.end(), Point{23, 19}) != far.end());
    // None shines that is too far, or behind what is opaque.
    CHECK((sides({{1, 4}}, 2) == plain) && (sides({{1, 4}}, 3) != plain));
    for (int y = 0; y < 9; y++) pool.scene.opaque.at(2, y) = 1;
    CHECK((sides({{1, 4}}) == plain));
    pool.scene.opaque = open;
    // The same come from every side where nothing but the block is in sight.
    for (const Point at : {Point{1, 4}, Point{4, 1}, Point{7, 4}, Point{4, 7}}) {
        const auto all = sides({at});
        pool.look = Look::kMemory;
        CHECK(all != plain && sides({at}) == all);
        pool.look = Look::kLit;
    }
    // Into the ground light comes from right over it, whatever is there.
    lamps({});
    const Placed sunk{Pool::kPost, 4, 4, -26};
    const Pool::Pixels under = pool.shows({Pool::kBed}, {sunk});
    CHECK(under != pool.shows({Pool::kBed}));
    lamps({{4, 6}});
    CHECK(under == pool.shows({Pool::kBed}, {sunk}));

    // An edge glints in the light of a lamp, both sides of it: more than its top does,
    // though one looks away. One that may go on beside the cell does not.
    lamps({});
    const Pool::Pixels dull = pool.shows(floor, {post});
    lamps({{4, 6}});
    const Pool::Pixels bright = pool.shows(floor, {post});
    // (The nearest voxel of its top is on rows -46 to -43.)
    for (const Point at : {Point{0, -45}, Point{-2, -44}, Point{2, -45}}) CHECK(Pool::red(bright, at) > Pool::red(dull, at) * 12 / 10);
    CHECK(Pool::red(bright, {0, -49}) == Pool::red(dull, {0, -49}) && Pool::red(bright, {2, -41}) < Pool::red(dull, {2, -41}) * 6 / 10);
    // (And that of a block on rows -18 to -15.)
    const Pool::Pixels block = pool.shows(floor, {{Pool::kBlock, 4, 4}});
    CHECK(Pool::red(block, {0, -18}) == plain[0] && Pool::red(block, {0, -16}) == Pool::red(block, {0, -13}));

    // As lamps and things come and go all is as if painted anew.
    pool.scene.models[Pool::kTable].casts = true;
    for (int i = 0; i < 48; i++) {
        lamps({{i % 9, 2 + i % 5}, {5, 3}}, i % 7 == 0 ? 2 : 6);
        Placed other{Pool::kTable, 4, 5 - i / 3 % 2, i % 3};
        other.dx = i / 4 % 4;
        const Pool::Pixels shown = pool.shows(i % 4 < 2 ? floor : water, {{i % 2 == 0 ? Pool::kPost : Pool::kPlate, 3 + i / 8 % 3, 3}, other});
        CHECK(shown == pool.anew(0));
    }
    // (So it is once other models have their numbers.)
    const std::vector<Placed> same{{Pool::kPost, 3, 3}};
    pool.shows(floor, same);
    std::swap(pool.scene.models[Pool::kPost], pool.scene.models[Pool::kTable]);
    pool.scene.set++;
    const Pool::Pixels others = pool.shows(floor, same);
    CHECK(others == pool.anew(0));

    // A lamp hangs over the middle of its cell; in a wall that is open at one side only,
    // right before that.
    for (int y = 0; y < 9; y++) open.at(3, y) = 1;
    auto hangs = [&](Point at) {
        const Lamp lamp = hung(open, {at, 5, {}});
        return std::array{lamp.x, lamp.y};
    };
    CHECK((hangs({5, 4}) == std::array{176.0, 144.0} && hangs({3, 4}) == std::array{112.0, 144.0}));
    open.at(2, 4) = open.at(1, 3) = open.at(1, 5) = 1;
    CHECK((hangs({1, 4}) == std::array{48.0, 144.0}));
    CHECK((hangs({3, 4}) == std::array{132.0, 144.0} && hangs({0, 0}) == std::array{16.0, 16.0}));
    for (int x = 0; x < 9; x++) open.at(x, 0) = 1;
    CHECK((hangs({5, 0}) == std::array{176.0, 36.0}));
    // Its light fades out a cell beyond its radius.
    const Light light{{0, 0}, 3, {}};
    CHECK(light.strength(0) == 1 && light.strength(2) == 0.75 && light.strength(3) > 0.4 && light.strength(4) == 0 && light.strength(9) == 0);
}

// Light goes straight from a lamp to a voxel, but for what stands in its way; and
// nothing does but where it may.
static void testRays() {
    std::uint32_t state = 7;
    auto next = [&](int many) {
        state = state * 1664525 + 1013904223;
        return static_cast<int>(state >> 8) % many;
    };
    auto near = [&](int most) { return next(most * 1000) / 1000.0; };
    int stopped = 0;
    int within = 0;
    for (int round = 0; round < 400; round++) {
        // Some voxels in a corner of a cell, now many and now few.
        Body body{Rows(static_cast<std::size_t>(kCellVoxels * 24)), {kCellVoxels, kCellVoxels, 24}, {0, 0, 0}};
        std::vector<std::array<int, 3>> voxels;
        const std::array<int, 3> corner{next(24), next(24), next(16)};
        for (int i = 0; i < 1 + round % 40; i++) {
            const std::array<int, 3> voxel{corner[0] + next(8), corner[1] + next(8), corner[2] + next(8)};
            voxels.push_back(voxel);
            body.solid[static_cast<std::size_t>(voxel[2] * kCellVoxels + voxel[1])] |= 1U << voxel[0];
            for (std::size_t j = 0; j < 3; j++) {
                body.from[j] = std::min(body.from[j], voxel[j]);
                body.to[j] = std::max(body.to[j], voxel[j] + 1);
            }
        }
        const Place at{32.0 * (next(3) - 1), 32.0 * (next(3) - 1), static_cast<double>(next(12) - 4)};
        const Place lamp{near(300) - 150, near(300) - 150, 48};
        // Places about as far behind them as they are high, and the box these are in.
        std::vector<Place> places;
        Box box{lamp, lamp};
        for (int i = 0; i < 40; i++) {
            const std::array<int, 3> &voxel = voxels[static_cast<std::size_t>(i) % voxels.size()];
            const double far = 0.8 + near(2);
            Place place{};
            for (std::size_t j = 0; j < 3; j++) {
                place[j] = lamp[j] + (at[j] + voxel[j] - 2 + near(5) - lamp[j]) * far;
                box.from[j] = i == 0 ? place[j] : std::min(box.from[j], place[j]);
                box.to[j] = i == 0 ? place[j] : std::max(box.to[j], place[j]);
            }
            places.push_back(place);
        }
        const std::optional<Box> part = shades(body, at, lamp, box);
        for (const Place &from : places) {
            // Whether the way goes through any of its voxels.
            const bool dark = std::any_of(voxels.begin(), voxels.end(), [&](const std::array<int, 3> &voxel) {
                double begins = 0;
                double ends = 1;
                for (std::size_t j = 0; j < 3; j++) {
                    const double one = (at[j] + voxel[j] - from[j]) / (lamp[j] - from[j]);
                    const double other = (at[j] + voxel[j] + 1 - from[j]) / (lamp[j] - from[j]);
                    begins = std::max(begins, std::min(one, other));
                    ends = std::min(ends, std::max(one, other));
                }
                return begins < ends;
            });
            CHECK(stops(body, {from[0] - at[0], from[1] - at[1], from[2] - at[2]}, {lamp[0] - at[0], lamp[1] - at[1], lamp[2] - at[2]}) == dark);
            CHECK(!dark || (part && part->meets({from, from})));
            stopped += dark ? 1 : 0;
            within += part && part->meets({from, from}) ? 1 : 0;
        }
    }
    CHECK(stopped > 4000 && within > stopped);
    const Box one{{0, 0, 0}, {2, 2, 2}};
    CHECK(one.meets({{2, 1, 1}, {3, 3, 3}}) && !one.meets({{0, 0, 3}, {2, 2, 4}}) && !one.meets({{0, -2, 0}, {2, -1, 2}}));
    // Straight along the grid too.
    const Body wall{Rows(static_cast<std::size_t>(kCellVoxels * 4), 1U << 5), {5, 0, 0}, {6, kCellVoxels, 4}};
    CHECK(stops(wall, {0, 3, 2}, {9, 3, 2}) && stops(wall, {9, 3.5, 2.5}, {0, 3.5, 2.5}) && stops(wall, {5.5, 3, 0}, {5.5, 3, 9}));
    CHECK(!stops(wall, {0, 3, 4}, {9, 3, 4}) && !stops(wall, {0, 3, 2}, {4, 3, 2}) && !stops(wall, {6, 0, 0}, {6, 9, 3}));
    // A post half as high as the lamp darkens as much ground behind it as there is
    // from that to it, and nothing above that.
    const Body post{Rows(static_cast<std::size_t>(kCellVoxels * 24), 15U << 14), {14, 14, 0}, {18, 18, 24}};
    const auto ground = shades(post, {0, 0, 0}, {-46, 16, 48}, {{-200, -200, 0}, {200, 200, 0}});
    CHECK(ground && ground->from[0] == 14 && ground->to[0] == 82 && ground->from[1] == 12 && ground->to[1] == 20);
    CHECK(!shades(post, {0, 0, 0}, {-46, 16, 48}, {{19, 0, 24}, {200, 200, 48}}) && !shades(post, {0, 0, 0}, {-46, 16, 48}, {{-200, -200, 0}, {13, 200, 9}}));
}

// A crew does each part once, however many there are, and as often as asked.
void testCrew() {
    Crew crew(4);
    for (int parts : {3, 0, 1, 500, 2}) {
        std::vector<int> done(static_cast<std::size_t>(parts), 0);
        crew.share(parts, [&](int part) { done[static_cast<std::size_t>(part)]++; });
        CHECK(std::count(done.begin(), done.end(), 1) == parts);
    }
}

int main(int argc, char **argv) {
    testNumberIn();
    testColor();
    testPack();
    testDisk();
    testLauncher();
    testReloadAndCheck();
    testLay();
    testLetters();
    testFailedCloses();
    testMonkeyOffers();
    testUtf8();
    testGrid();
    testCells();
    testRl();
    testOverdraw();
    testTape();
    testDungeon();
    testPointer();
    testPad();
    testPace();
    testFont();
    testAtlas();
    testTerminal();
    testAir();
    testCrew();
    if (argc > 1) testVoxels(argv[1]);
    testFelt();
    testMirrors();
    testVeils();
    testRings();
    testLamps();
    testRays();

    int scripts = 0;
    // Each argument is a folder of script tests: tests/engine/scripts, and the
    // steps of the tutorial (tests/tutorial, docs/tutorial.md).
    for (int i = 1; i < argc; i++) {
        std::vector<fs::path> paths;
        for (const auto &entry : fs::directory_iterator(argv[i])) {
            if (entry.path().extension() == ".nox") paths.push_back(entry.path());
        }
        std::sort(paths.begin(), paths.end());
        for (const fs::path &path : paths) {
            runScript(path);
            scripts++;
        }
    }

    if (failures > 0) {
        std::cerr << failures << " failed\n";
        return 1;
    }
    std::cout << "core tests and " << scripts << " script tests passed\n";
    return 0;
}
