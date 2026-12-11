// The atlas: every glyph of a pixel font, and every tile, drawn once into a
// square slot the size of a cell, so that a whole grid is drawn from one
// texture.
//
// A cell is the unit (the font's larger side, or the tiles' side if that is
// larger) times a whole scale. Each pixel of the font or of a tile becomes
// a square of whole pixels, centred in the cell: the unit must be a whole
// multiple of the font's and the tiles' size, which the program checks
// (fits()). This knows nothing of SDL: what it makes is a plain buffer of
// RGBA that the program uploads as a texture. Glyphs are white, their alpha
// the coverage, so that a colour tints them; tiles keep their own colours,
// which a colour multiplies.
#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "font.hpp"
#include "tiles.hpp"

namespace lucerna {

class Atlas {
   public:
    // Draws every glyph of [font] and every tile of [tiles], if any, at
    // [scale] (1 or more).
    Atlas(const Font &font, int scale, const Tileset *tiles = nullptr);

    // Whether a font and tiles can share cells: the larger size is a whole
    // multiple of the smaller.
    static bool fits(const Font &font, const Tileset &tiles);

    int scale() const { return scale_; }
    int unit() const { return unit_; }
    int cellSize() const { return cellSize_; }
    int width() const { return width_; }
    int height() const { return height_; }
    // width() * height() pixels of RGBA, row by row.
    const std::vector<std::uint8_t> &pixels() const { return pixels_; }

    // The slot of a glyph or a tile: '?' for one there is not, or an empty
    // slot without '?'. Slot 0 is solid white, for the backgrounds.
    int slot(char32_t glyph) const;
    int slotX(int slot) const { return (slot % columns_) * cellSize_; }
    int slotY(int slot) const { return (slot / columns_) * cellSize_; }
    bool has(char32_t glyph) const { return slots_.count(glyph) > 0; }
    int glyphCount() const { return static_cast<int>(slots_.size()); }

   private:
    int scale_ = 1;
    int unit_ = 1;
    int cellSize_ = 0;
    int columns_ = 1;
    int width_ = 0;
    int height_ = 0;
    std::vector<std::uint8_t> pixels_;
    std::unordered_map<char32_t, int> slots_;
    int missing_ = 1;
};

}  // namespace lucerna
