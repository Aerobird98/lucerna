// Tiles: pictures a cell in size, in their own colours, cut from a PNG
// picture of square tiles, left to right and then top to bottom. They go
// into the same atlas as the glyphs of the font, so that text and pictures
// are drawn alike: a script puts a tile into a cell as the character
// kFirstTile + its number, in Unicode's private use area.
//
// This knows neither SDL nor files.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace lucerna {

inline constexpr char32_t kFirstTile = 0xE000;
inline constexpr int kMaxTiles = 0x1900;  // The rest of the private use area.

class Tileset {
   public:
    // [width] by [height] pixels of RGBA, cut into tiles [size] pixels a
    // side. Nothing, with [error] set, if they do not divide the picture.
    static std::optional<Tileset> fromPixels(const std::uint8_t *rgba, int width, int height, int size,
                                             std::string &error);

    int size() const { return size_; }
    int count() const { return static_cast<int>(tiles_.size()); }
    // size() * size() pixels of RGBA, row by row.
    const std::vector<std::uint8_t> &tile(int index) const { return tiles_[static_cast<std::size_t>(index)]; }

   private:
    int size_ = 0;
    std::vector<std::vector<std::uint8_t>> tiles_;
};

}  // namespace lucerna
