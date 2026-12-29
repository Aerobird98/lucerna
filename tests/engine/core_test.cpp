// The core by itself: numbers, colours, letters, the grid, files and who shares work.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/color.hpp"
#include "core/crew.hpp"
#include "core/disk.hpp"
#include "core/grid.hpp"
#include "core/number.hpp"
#include "core/overdraw.hpp"
#include "core/utf8.hpp"
#include "test.hpp"

using namespace lucerna;

TEST(NumberIn) {
    CHECK(numberIn<int>("12") == 12 && numberIn<int>("-12") == -12 && numberIn<std::uint32_t>("ff", 16) == 255u);
    for (const char *none : {"", "x", "12x", " 12", "-1", "4294967296"}) CHECK(!numberIn<std::uint32_t>(none));
}

TEST(Color) {
    CHECK(Color::parse("#ff8000") == Color::fromHex(0xff8000));
    CHECK(Color::parse("#F80") == Color::fromHex(0xff8800));
    CHECK(!Color::parse("ff8000"));
    CHECK(!Color::parse("#ff80"));
    CHECK(!Color::parse("#gg0000") && !Color::parse("#00000g") && !Color::parse("#-12345") && !Color::parse("#+12"));
}

TEST(Utf8) {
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

TEST(Grid) {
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

    // Dimmed, the cells keep their glyphs, and an open one shows less of what is
    // under it.
    grid.put(1, 1, U'#', Color::fromHex(0x80ff40), Color::fromHex(0x0000ff));
    grid.open(2, 1, 1, 1);
    std::uint64_t bright = grid.hash(0);
    grid.dim(0, 0, 9, 9, 0.5);
    CHECK(grid.at(1, 1).glyph == U'#' && grid.at(1, 1).fg == Color::fromHex(0x408020) && grid.at(1, 1).bg == Color::fromHex(0x000080));
    CHECK(grid.at(2, 1).open && grid.at(2, 1).under == 128 && grid.hash(0) != bright);
    grid.open(2, 1, 1, 1);
    CHECK(grid.at(2, 1).under == 255);

    grid.clear(Color::fromHex(0x102030));
    CHECK(grid.text().empty());
    CHECK(grid.at(4, 2).bg == Color::fromHex(0x102030));
}

// Drawing that is likely a mistake: off the grid, or text over text.
TEST(Overdraw) {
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

// A file whose name is not in ASCII, written and read whole.
TEST(Disk) {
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

// A crew does each part once, however many there are, and as often as asked.
TEST(Crew) {
    Crew crew(4);
    for (int parts : {3, 0, 1, 500, 2}) {
        std::vector<int> done(static_cast<std::size_t>(parts), 0);
        crew.share(parts, [&](int part) { done[static_cast<std::size_t>(part)]++; });
        CHECK(std::count(done.begin(), done.end(), 1) == parts);
    }
}
