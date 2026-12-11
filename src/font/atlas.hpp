// The glyph atlas: every glyph of a pixel font drawn once into a square
// slot the size of a cell, so that a whole grid is drawn from one texture.
//
// A cell is the font's unit (its larger side) times a whole scale, and each
// pixel of the font becomes a square of scale by scale pixels, centred in
// the cell. This knows nothing of SDL: what it makes is a plain buffer of
// coverage, one byte a pixel, that the program uploads as a texture.
#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "font.hpp"

namespace lucerna {

class Atlas {
   public:
    // Draws every glyph of [font] [scale] times its size (1 or more).
    Atlas(const Font &font, int scale);

    int scale() const { return scale_; }
    int cellSize() const { return cellSize_; }
    int width() const { return width_; }
    int height() const { return height_; }
    // width() * height() bytes of coverage, 0 to 255, row by row.
    const std::vector<std::uint8_t> &pixels() const { return pixels_; }

    // The slot of a glyph: '?' for one the font does not have, or an empty
    // slot without '?'. Slot 0 is solid, for the backgrounds.
    int slot(char32_t glyph) const;
    int slotX(int slot) const { return (slot % columns_) * cellSize_; }
    int slotY(int slot) const { return (slot / columns_) * cellSize_; }
    bool has(char32_t glyph) const { return slots_.count(glyph) > 0; }
    int glyphCount() const { return static_cast<int>(slots_.size()); }

   private:
    int scale_ = 1;
    int cellSize_ = 0;
    int columns_ = 1;
    int width_ = 0;
    int height_ = 0;
    std::vector<std::uint8_t> pixels_;
    std::unordered_map<char32_t, int> slots_;
    int missing_ = 1;
};

}  // namespace lucerna
