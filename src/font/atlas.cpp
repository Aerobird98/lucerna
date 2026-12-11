#include "atlas.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <cmath>
#include <memory>

namespace lucerna {

namespace {

struct Library {
    FT_Library library = nullptr;
    FT_Face face = nullptr;
    ~Library() {
        if (face != nullptr) FT_Done_Face(face);
        if (library != nullptr) FT_Done_FreeType(library);
    }
};

// Copies the rendered glyph into the slot at [left, top], with its origin
// at [originX, baseline] inside the slot; what falls outside is cut off.
void blit(const FT_Bitmap &bitmap, int left, int top, int originX, int baseline, int bitmapLeft, int bitmapTop,
          int cell, int atlasWidth, std::vector<std::uint8_t> &pixels) {
    for (unsigned int row = 0; row < bitmap.rows; row++) {
        int y = baseline - bitmapTop + static_cast<int>(row);
        if (y < 0 || y >= cell) continue;
        for (unsigned int column = 0; column < bitmap.width; column++) {
            int x = originX + bitmapLeft + static_cast<int>(column);
            if (x < 0 || x >= cell) continue;
            std::uint8_t value = bitmap.buffer[row * static_cast<unsigned int>(bitmap.pitch) + column];
            std::uint8_t &out = pixels[static_cast<std::size_t>(top + y) * atlasWidth + left + x];
            out = std::max(out, value);
        }
    }
}

}  // namespace

std::optional<Atlas> Atlas::build(const unsigned char *font, std::size_t size, int cellSize, std::string &error) {
    Library ft;
    if (FT_Init_FreeType(&ft.library) != 0 ||
        FT_New_Memory_Face(ft.library, font, static_cast<FT_Long>(size), 0, &ft.face) != 0) {
        error = "FreeType cannot read the font";
        return std::nullopt;
    }
    FT_Face face = ft.face;

    // The line of the font (ascender to descender) fills the cell's height.
    double line = static_cast<double>(face->ascender - face->descender);
    double em = cellSize * face->units_per_EM / line;
    FT_Set_Char_Size(face, 0, static_cast<FT_F26Dot6>(std::lround(em * 64)), 0, 0);
    double scale = em / face->units_per_EM;  // Pixels per font unit.
    double ascender = face->ascender * scale;
    double lineHeight = line * scale;  // The cell's height, but for rounding.

    // Every character the font maps, in order.
    std::vector<char32_t> glyphs;
    FT_UInt index = 0;
    for (FT_ULong c = FT_Get_First_Char(face, &index); index != 0; c = FT_Get_Next_Char(face, c, &index)) {
        glyphs.push_back(static_cast<char32_t>(c));
    }

    Atlas atlas;
    atlas.cellSize_ = cellSize;
    int slots = static_cast<int>(glyphs.size()) + 1;
    atlas.columns_ = static_cast<int>(std::ceil(std::sqrt(static_cast<double>(slots))));
    atlas.width_ = atlas.columns_ * cellSize;
    atlas.height_ = ((slots + atlas.columns_ - 1) / atlas.columns_) * cellSize;
    atlas.pixels_.assign(static_cast<std::size_t>(atlas.width_) * atlas.height_, 0);

    // Slot 0: solid.
    for (int y = 0; y < cellSize; y++) {
        std::fill_n(atlas.pixels_.begin() + static_cast<std::ptrdiff_t>(y) * atlas.width_, cellSize, 255);
    }

    int baseline = static_cast<int>(std::lround((cellSize - lineHeight) / 2 + ascender));
    for (std::size_t i = 0; i < glyphs.size(); i++) {
        char32_t glyph = glyphs[i];
        int slot = static_cast<int>(i) + 1;
        int left = atlas.slotX(slot);
        int top = atlas.slotY(slot);
        if (FT_Load_Char(face, glyph, FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT) == 0) {
            FT_GlyphSlot rendered = face->glyph;
            int originX = static_cast<int>(std::lround((cellSize - rendered->advance.x / 64.0) / 2));
            blit(rendered->bitmap, left, top, originX, baseline, rendered->bitmap_left, rendered->bitmap_top,
                 cellSize, atlas.width_, atlas.pixels_);
        }
        atlas.slots_[glyph] = slot;
    }

    auto question = atlas.slots_.find(U'?');
    atlas.missing_ = question != atlas.slots_.end() ? question->second : 0;
    return atlas;
}

int Atlas::slot(char32_t glyph) const {
    auto found = slots_.find(glyph);
    return found != slots_.end() ? found->second : missing_;
}

}  // namespace lucerna
