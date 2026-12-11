// Reads the pixel fonts: SDL's built-in one, drawn once into a picture, and
// PNG files.
#pragma once

#include <optional>
#include <string>

#include "../font/font.hpp"
#include "../font/tiles.hpp"

namespace lucerna {

// SDL's 8x8 debug font, ASCII only.
std::optional<Font> builtinFont(std::string &error);
// A PNG picture of 16 by 16 glyphs (see font.hpp).
std::optional<Font> loadFont(const std::string &path, std::string &error);
// A PNG picture of tiles [size] pixels a side (see tiles.hpp).
std::optional<Tileset> loadTiles(const std::string &path, int size, std::string &error);

}  // namespace lucerna
