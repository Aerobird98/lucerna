// The grid of cells: the one thing the core knows about what is drawn.
//
// A script writes glyphs and colours into it; whatever draws the screen
// reads it every frame. Nothing here knows about windows or fonts.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "color.hpp"

namespace lucerna {

struct Cell {
    char32_t glyph = U' ';
    Color fg = kWhite;
    Color bg = kBlack;
    // No ground of its own: what is drawn under the grid shows (Grid::open),
    // until a ground is painted on the cell.
    bool open = false;

    friend bool operator==(const Cell &, const Cell &) = default;
};

// The side of the cells of a grid so many wide and high in a room of pixels:
// the largest that fits of whole pixels for each of the [unit] of the font.
int cellSide(int width, int height, int cols, int rows, int unit);

class Grid {
   public:
    Grid() = default;
    Grid(int cols, int rows) { resize(cols, rows); }

    // Every cell becomes a blank one.
    void resize(int cols, int rows);

    int cols() const { return cols_; }
    int rows() const { return rows_; }
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < cols_ && y < rows_; }

    // The cell at x, y, which must be inside.
    const Cell &at(int x, int y) const { return cells_[index(x, y)]; }

    // Writes one glyph. A colour left out keeps the one the cell has, so a
    // glyph can be put on a background painted before. Outside the grid it
    // does nothing.
    void put(int x, int y, char32_t glyph, std::optional<Color> fg = {}, std::optional<Color> bg = {});

    // Writes the text from x, y to the right, one code point a cell, and
    // returns how many cells it wrote. What falls outside is cut off.
    int print(int x, int y, std::u32string_view text, std::optional<Color> fg = {}, std::optional<Color> bg = {});

    // Writes [glyph] into every cell of the rectangle that is inside.
    void fill(int x, int y, int width, int height, char32_t glyph, std::optional<Color> fg = {},
              std::optional<Color> bg = {});

    // Every cell of the rectangle becomes a blank one with no ground, for a
    // picture that lies under the grid.
    void open(int x, int y, int width, int height);

    // Every cell becomes a space on [bg], keeping no glyph or colour.
    void clear(Color bg = kBlack);

    // The glyphs as UTF-8 text, a line per row, without the spaces at the
    // end of a line or the empty lines at the end: what tests compare.
    std::string text() const;

    // [seed] carried on through the size and every cell (FNV-1a): runs
    // that drew the same frames, in order, end with the same number.
    std::uint64_t hash(std::uint64_t seed) const;

   private:
    std::size_t index(int x, int y) const { return static_cast<std::size_t>(y) * cols_ + x; }
    void write(int x, int y, char32_t glyph, std::optional<Color> fg, std::optional<Color> bg);

    int cols_ = 0;
    int rows_ = 0;
    std::vector<Cell> cells_;
};

}  // namespace lucerna
