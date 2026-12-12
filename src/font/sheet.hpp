// A sheet: a font and tiles in one picture, so that all a game draws with
// is in one place. It is 16 square cells wide; its first 16 rows are the
// glyphs of a font (see font.hpp) and every row after them is tiles (see
// tiles.hpp), numbered from 0.
//
// This knows neither SDL nor files.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "font.hpp"
#include "tiles.hpp"

namespace lucerna {

struct Sheet {
    Font font;
    std::optional<Tileset> tiles;  // None if the sheet ends with the font.
};

// [width] by [height] pixels of RGBA, row by row. Nothing, with [error]
// set, if the picture is not 16 cells wide and 16 or more whole rows high.
std::optional<Sheet> cutSheet(const std::uint8_t *rgba, int width, int height, std::string &error);

}  // namespace lucerna
