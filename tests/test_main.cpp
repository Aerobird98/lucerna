// The tests: the core in C++, then the scripts in tests/scripts.
//
// A script test is name.nox, run as a game's main script. Then the engine
// runs one frame (update, draw) and, for each line of name.keys if there
// is one, gives the script that key and runs another frame. Afterwards:
//   - name.grid, if present, must equal the glyphs of the grid;
//   - name.error, if present, must be found in the script's error, and
//     the script must have failed; without it, it must not have failed.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "core/color.hpp"
#include "core/grid.hpp"
#include "core/utf8.hpp"
#include "script/script.hpp"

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

static void testColor() {
    CHECK(Color::parse("#ff8000") == Color::fromHex(0xff8000));
    CHECK(Color::parse("#F80") == Color::fromHex(0xff8800));
    CHECK(!Color::parse("ff8000"));
    CHECK(!Color::parse("#ff80"));
    CHECK(!Color::parse("#gg0000"));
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

static void runScript(const fs::path &path) {
    Grid grid;
    Script script(grid);
    script.setEcho(false);
    script.setStepLimit(10'000'000);
    script.load(path);
    script.update(0);
    script.draw();

    std::string keys;
    if (readFile(fs::path(path).replace_extension(".keys"), keys)) {
        std::istringstream lines(keys);
        std::string key;
        while (std::getline(lines, key)) {
            if (key.empty()) continue;
            script.key(key);
            script.update(0);
            script.draw();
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

int main(int argc, char **argv) {
    testColor();
    testUtf8();
    testGrid();

    int scripts = 0;
    if (argc > 1) {
        std::vector<fs::path> paths;
        for (const auto &entry : fs::directory_iterator(argv[1])) {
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
