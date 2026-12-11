// The glyph atlas: every glyph of the font drawn once into a square slot
// the size of a cell, so that a whole grid is drawn from one texture.
//
// A glyph sits in the middle of its cell, as wide as the font makes it.
// Box drawing and block characters (U+2500 to U+259F) are stretched to fill
// the cell instead, so that the lines and blocks of neighbouring cells meet.
//
// This knows FreeType, not SDL: what it makes is a plain buffer of coverage,
// one byte a pixel, that the program uploads as a texture.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace lucerna {

// JetBrains Mono NL Regular, built into the program (src/font/font_data.cpp).
extern const unsigned char kFont[];
extern const std::size_t kFontSize;

class Atlas {
   public:
    // Draws every glyph of the font at [cellSize] pixels a cell. Nothing,
    // with [error] set, if FreeType cannot read the font.
    static std::optional<Atlas> build(const unsigned char *font, std::size_t size, int cellSize, std::string &error);

    int cellSize() const { return cellSize_; }
    int width() const { return width_; }
    int height() const { return height_; }
    // width() * height() bytes of coverage, 0 to 255, row by row.
    const std::vector<std::uint8_t> &pixels() const { return pixels_; }

    // The slot of a glyph: '?' for one the font does not have. Slot 0 is
    // solid, for the backgrounds.
    int slot(char32_t glyph) const;
    int slotX(int slot) const { return (slot % columns_) * cellSize_; }
    int slotY(int slot) const { return (slot / columns_) * cellSize_; }
    bool has(char32_t glyph) const { return slots_.count(glyph) > 0; }
    int glyphCount() const { return static_cast<int>(slots_.size()); }

   private:
    int cellSize_ = 0;
    int columns_ = 1;
    int width_ = 0;
    int height_ = 0;
    std::vector<std::uint8_t> pixels_;
    std::unordered_map<char32_t, int> slots_;
    int missing_ = 0;
};

}  // namespace lucerna
