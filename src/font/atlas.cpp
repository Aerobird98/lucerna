#include "atlas.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

namespace lucerna {

bool Atlas::fits(const Font &font, const Tileset &tiles) {
    int small = std::min(font.unit(), tiles.size());
    int large = std::max(font.unit(), tiles.size());
    return small > 0 && large % small == 0;
}

Atlas::Atlas(const Font &font, int scale, const Tileset *tiles) : scale_(std::max(1, scale)) {
    if (tiles != nullptr && !fits(font, *tiles)) tiles = nullptr;
    unit_ = std::max(font.unit(), tiles != nullptr ? tiles->size() : 0);
    cellSize_ = unit_ * scale_;
    // Slot 0 is solid, slot 1 empty, then the glyphs, then the tiles.
    int glyphs = static_cast<int>(font.chars().size());
    int slots = glyphs + 2 + (tiles != nullptr ? tiles->count() : 0);
    // Its sides are powers of two: a place in it divided by them, as it is
    // told to what draws it, stays exact.
    auto side = [this](int cells) { return static_cast<int>(std::bit_ceil(static_cast<unsigned>(cells * cellSize_))); };
    width_ = side(static_cast<int>(std::ceil(std::sqrt(static_cast<double>(slots)))));
    columns_ = width_ / cellSize_;
    height_ = side((slots + columns_ - 1) / columns_);
    pixels_.assign(static_cast<std::size_t>(width_) * height_ * 4, 0);

    auto pixel = [&](int slot, int x, int y) {
        return &pixels_[(static_cast<std::size_t>(slotY(slot) + y) * width_ + slotX(slot) + x) * 4];
    };
    for (int y = 0; y < cellSize_; y++) {
        for (int x = 0; x < cellSize_; x++) std::fill_n(pixel(0, x, y), 4, 255);
    }

    // A glyph's pixel is a square of [zoom] pixels, centred.
    int glyphWidth = font.glyphWidth();
    int glyphHeight = font.glyphHeight();
    int zoom = scale_ * (unit_ / font.unit());
    int offsetX = (cellSize_ - glyphWidth * zoom) / 2;
    int offsetY = (cellSize_ - glyphHeight * zoom) / 2;
    for (int i = 0; i < glyphs; i++) {
        int slot = i + 2;
        const std::vector<std::uint8_t> &glyph = font.glyph(static_cast<std::size_t>(i));
        for (int y = 0; y < glyphHeight * zoom; y++) {
            for (int x = 0; x < glyphWidth * zoom; x++) {
                std::uint8_t *p = pixel(slot, offsetX + x, offsetY + y);
                p[0] = p[1] = p[2] = 255;
                p[3] = glyph[static_cast<std::size_t>(y / zoom) * glyphWidth + x / zoom];
            }
        }
        slots_[font.chars()[static_cast<std::size_t>(i)]] = slot;
    }

    if (tiles != nullptr) {
        int size = tiles->size();
        int tileZoom = scale_ * (unit_ / size);
        for (int i = 0; i < tiles->count(); i++) {
            int slot = glyphs + 2 + i;
            const std::vector<std::uint8_t> &tile = tiles->tile(i);
            for (int y = 0; y < cellSize_; y++) {
                for (int x = 0; x < cellSize_; x++) {
                    const std::uint8_t *from = &tile[(static_cast<std::size_t>(y / tileZoom) * size + x / tileZoom) * 4];
                    std::copy_n(from, 4, pixel(slot, x, y));
                }
            }
            slots_[kFirstTile + static_cast<char32_t>(i)] = slot;
        }
    }

    auto question = slots_.find(U'?');
    missing_ = question != slots_.end() ? question->second : 1;
}

int Atlas::slot(char32_t glyph) const {
    auto found = slots_.find(glyph);
    return found != slots_.end() ? found->second : missing_;
}

}  // namespace lucerna
