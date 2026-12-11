// A pixel font: a picture of 16 by 16 glyphs in the order of code page 437,
// the layout of most roguelike tilesets, so ASCII sits where it always does.
//
// This knows neither SDL nor files: the program decodes the picture and
// hands over its pixels.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace lucerna {

class Font {
   public:
    // [width] by [height] pixels of RGBA, row by row. A glyph is its
    // pixels' alpha in a picture with transparency, and their brightness in
    // one without (magenta, #ff00ff, counts as empty). Nothing, with [error]
    // set, if 16 by 16 glyphs do not divide the picture evenly.
    static std::optional<Font> fromPixels(const std::uint8_t *rgba, int width, int height, std::string &error);

    int glyphWidth() const { return glyphWidth_; }
    int glyphHeight() const { return glyphHeight_; }
    // The side of the smallest square cell that holds a glyph; cells are
    // whole multiples of it, so that every pixel of the font stays sharp.
    int unit() const { return std::max(glyphWidth_, glyphHeight_); }

    // The characters the font draws (an empty glyph other than the space
    // counts as missing), and the coverage of each, 0 to 255,
    // glyphWidth() * glyphHeight() bytes row by row.
    const std::vector<char32_t> &chars() const { return chars_; }
    const std::vector<std::uint8_t> &glyph(std::size_t index) const { return glyphs_[index]; }

   private:
    int glyphWidth_ = 0;
    int glyphHeight_ = 0;
    std::vector<char32_t> chars_;
    std::vector<std::vector<std::uint8_t>> glyphs_;
};

// The character of each glyph of a 16 by 16 tileset; 0 for glyph 0, which
// stands for no character.
extern const char32_t kCodePage437[256];

}  // namespace lucerna
