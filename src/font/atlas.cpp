#include "atlas.hpp"

#include <algorithm>
#include <cmath>

namespace lucerna {

Atlas::Atlas(const Font &font, int scale) : scale_(std::max(1, scale)) {
    cellSize_ = font.unit() * scale_;
    // Slot 0 is solid, slot 1 empty, then the glyphs.
    int slots = static_cast<int>(font.chars().size()) + 2;
    columns_ = static_cast<int>(std::ceil(std::sqrt(static_cast<double>(slots))));
    width_ = columns_ * cellSize_;
    height_ = ((slots + columns_ - 1) / columns_) * cellSize_;
    pixels_.assign(static_cast<std::size_t>(width_) * height_, 0);

    for (int y = 0; y < cellSize_; y++) {
        std::fill_n(pixels_.begin() + static_cast<std::ptrdiff_t>(y) * width_, cellSize_, 255);
    }

    int glyphWidth = font.glyphWidth();
    int glyphHeight = font.glyphHeight();
    int offsetX = (cellSize_ - glyphWidth * scale_) / 2;
    int offsetY = (cellSize_ - glyphHeight * scale_) / 2;
    for (std::size_t i = 0; i < font.chars().size(); i++) {
        int slot = static_cast<int>(i) + 2;
        const std::vector<std::uint8_t> &glyph = font.glyph(i);
        for (int y = 0; y < glyphHeight * scale_; y++) {
            std::uint8_t *row = &pixels_[static_cast<std::size_t>(slotY(slot) + offsetY + y) * width_];
            for (int x = 0; x < glyphWidth * scale_; x++) {
                row[slotX(slot) + offsetX + x] =
                    glyph[static_cast<std::size_t>(y / scale_) * glyphWidth + x / scale_];
            }
        }
        slots_[font.chars()[i]] = slot;
    }

    auto question = slots_.find(U'?');
    missing_ = question != slots_.end() ? question->second : 1;
}

int Atlas::slot(char32_t glyph) const {
    auto found = slots_.find(glyph);
    return found != slots_.end() ? found->second : missing_;
}

}  // namespace lucerna
