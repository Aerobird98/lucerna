// Reads the pixel fonts: SDL's built-in one, drawn once into a picture, and
// PNG files, read through the game's reader (files.hpp).
#pragma once

#include <optional>
#include <string>

#include "../font/font.hpp"
#include "../font/sheet.hpp"
#include "../font/tiles.hpp"
#include "files.hpp"

namespace lucerna {

// SDL's 8x8 debug font, ASCII only.
std::optional<Font> builtinFont(std::string &error);
// A PNG picture of 16 by 16 glyphs (see font.hpp).
std::optional<Font> loadFont(const Reader &read, const std::string &path, std::string &error);
// A PNG picture of tiles [size] pixels a side (see tiles.hpp).
std::optional<Tileset> loadTiles(const Reader &read, const std::string &path, int size, std::string &error);

// A PNG picture of a font with tiles under it (see sheet.hpp).
std::optional<Sheet> loadSheet(const Reader &read, const std::string &path, std::string &error);
// Writes the built-in font as a PNG picture, white on nothing: a font or
// a sheet of one's own to start from.
bool saveBuiltinFont(const std::string &path, std::string &error);

}  // namespace lucerna
