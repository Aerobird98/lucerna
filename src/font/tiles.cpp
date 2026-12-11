#include "tiles.hpp"

#include <cstring>

namespace lucerna {

std::optional<Tileset> Tileset::fromPixels(const std::uint8_t *rgba, int width, int height, int size,
                                           std::string &error) {
    if (size <= 0 || width <= 0 || height <= 0 || width % size != 0 || height % size != 0) {
        error = "the picture is " + std::to_string(width) + "x" + std::to_string(height) +
                " pixels, which is not a whole number of tiles " + std::to_string(size) + " pixels a side";
        return std::nullopt;
    }
    int columns = width / size;
    int count = columns * (height / size);
    if (count > kMaxTiles) {
        error = "the picture has " + std::to_string(count) + " tiles, more than " + std::to_string(kMaxTiles);
        return std::nullopt;
    }
    Tileset tiles;
    tiles.size_ = size;
    for (int index = 0; index < count; index++) {
        std::vector<std::uint8_t> tile(static_cast<std::size_t>(size) * size * 4);
        int left = (index % columns) * size;
        int top = (index / columns) * size;
        for (int y = 0; y < size; y++) {
            std::memcpy(&tile[static_cast<std::size_t>(y) * size * 4],
                        rgba + (static_cast<std::size_t>(top + y) * width + left) * 4, static_cast<std::size_t>(size) * 4);
        }
        tiles.tiles_.push_back(std::move(tile));
    }
    return tiles;
}

}  // namespace lucerna
