#include "sheet.hpp"

namespace lucerna {

std::optional<Sheet> cutSheet(const std::uint8_t *rgba, int width, int height, std::string &error) {
    int cell = width / 16;
    if (width <= 0 || height <= 0 || width % 16 != 0 || height % cell != 0 || height < 16 * cell) {
        error = "the picture is " + std::to_string(width) + "x" + std::to_string(height) +
                " pixels, which is not 16 square cells wide and 16 or more rows of them high";
        return std::nullopt;
    }
    std::optional<Font> font = Font::fromPixels(rgba, width, 16 * cell, error);
    if (!font) return std::nullopt;
    Sheet sheet{std::move(*font), std::nullopt};
    if (height > 16 * cell) {
        sheet.tiles = Tileset::fromPixels(rgba + static_cast<std::size_t>(16 * cell) * width * 4, width,
                                          height - 16 * cell, cell, error);
        if (!sheet.tiles) return std::nullopt;
    }
    return sheet;
}

}  // namespace lucerna
