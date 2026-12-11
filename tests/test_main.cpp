// The tests: the core in C++, then the scripts in tests/scripts.
//
// A script test is name.nox, run as a game's main script. Then the engine
// runs one frame (update, draw) and, for each line of name.keys if there
// is one, gives the script that key ("click x y button" and "hover x y"
// are the mouse) and runs another frame. Afterwards:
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
#include "font/atlas.hpp"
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

static void testAtlas() {
    std::string error;
    std::optional<Atlas> built = Atlas::build(kFont, kFontSize, 20, error);
    CHECK(built.has_value());
    if (!built) return;
    const Atlas &atlas = *built;
    auto at = [&](char32_t glyph, int x, int y) {
        int slot = atlas.slot(glyph);
        return atlas.pixels()[static_cast<std::size_t>(atlas.slotY(slot) + y) * atlas.width() + atlas.slotX(slot) + x];
    };

    CHECK(atlas.glyphCount() == 1363);
    CHECK(atlas.has(U'@') && atlas.has(U'\u2500') && atlas.has(U'\u00b7'));
    // A glyph the font does not have is drawn as '?'.
    CHECK(!atlas.has(U'\u2663'));
    CHECK(atlas.slot(U'\u2663') == atlas.slot(U'?'));

    // Slot 0 is solid; a space is empty.
    CHECK(atlas.pixels()[0] == 255 && atlas.pixels()[19] == 255);
    bool blank = true;
    for (int y = 0; y < 20; y++) {
        for (int x = 0; x < 20; x++) blank = blank && at(U' ', x, y) == 0;
    }
    CHECK(blank);

    // An ordinary glyph sits in the middle, clear of the cell's sides.
    bool sides = true;
    bool ink = false;
    for (int y = 0; y < 20; y++) {
        sides = sides && at(U'@', 0, y) == 0 && at(U'@', 19, y) == 0;
        for (int x = 0; x < 20; x++) ink = ink || at(U'@', x, y) > 0;
    }
    CHECK(sides && ink);

    // Box drawing reaches every side it points to, so neighbours meet.
    bool across = false;
    bool down = false;
    for (int i = 0; i < 20; i++) {
        across = across || (at(U'\u2500', 0, i) > 128 && at(U'\u2500', 19, i) > 128);
        down = down || (at(U'\u2502', i, 0) > 128 && at(U'\u2502', i, 19) > 128);
    }
    CHECK(across);
    CHECK(down);
    // A full block fills the cell.
    CHECK(at(U'\u2588', 0, 0) > 200 && at(U'\u2588', 19, 19) > 200 && at(U'\u2588', 10, 10) > 200);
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
            std::istringstream words(key);
            std::string word;
            words >> word;
            int x = 0;
            int y = 0;
            std::string button;
            if (word == "click" && words >> x >> y >> button) {
                script.click(x, y, button);
            } else if (word == "hover" && words >> x >> y) {
                script.hover(x, y);
            } else {
                script.key(key);
            }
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
    testAtlas();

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
