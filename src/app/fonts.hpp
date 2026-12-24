// Reads the pixel fonts: SDL's built-in one, drawn once into a picture, and
// PNG files, read through the game's reader (files.hpp).
#pragma once

#include <optional>
#include <string>

#include "../font/font.hpp"
#include "../font/sheet.hpp"
#include "../script/script.hpp"
#include "files.hpp"

namespace lucerna {

// SDL's 8x8 debug font, ASCII only.
std::optional<Font> builtinFont(std::string &error);

// What a grid is drawn with: the font (16 by 16 glyphs, see font.hpp) and the tiles (tiles.hpp) that
// a script asks for, or both in one sheet (sheet.hpp), out of PNG files.
// Where one cannot be used, [error] says why, and what is built in stands
// in its place.
Sheet loadLooks(const Reader &read, const ScreenConfig &config, const Font &builtin, std::string &error);

// Writes the built-in font as a PNG picture, white on nothing: a font or
// a sheet of one's own to start from.
bool saveBuiltinFont(const std::string &path, std::string &error);

}  // namespace lucerna
