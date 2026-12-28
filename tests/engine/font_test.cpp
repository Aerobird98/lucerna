// The pictures of the glyphs: a sheet, a font and the atlas of them.
#include "font/font.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/animation.hpp"
#include "font/atlas.hpp"
#include "font/sheet.hpp"
#include "font/tiles.hpp"
#include "test.hpp"

using namespace lucerna;

// A picture of 16 by 16 glyphs, each [w] by [h] pixels: 'A' is a solid
// glyph, '?' its top row only, the rest empty. Opaque black and white, or
// with transparency.
static std::vector<std::uint8_t> picture(int w, int h, bool transparent) {
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(16 * w) * 16 * h * 4, 0);
    for (std::size_t i = 0; i < rgba.size(); i += 4) rgba[i + 3] = transparent ? 0 : 255;
    auto ink = [&](int index, int x, int y) {
        std::size_t at = (static_cast<std::size_t>(index / 16 * h + y) * 16 * w + index % 16 * w + x) * 4;
        rgba[at] = rgba[at + 1] = rgba[at + 2] = rgba[at + 3] = 255;
    };
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) ink('A', x, y);
    }
    for (int x = 0; x < w; x++) ink('?', x, 0);
    return rgba;
}

TEST(Font) {
    std::string error;
    std::vector<std::uint8_t> rgba = picture(2, 3, false);
    CHECK(!Font::fromPixels(rgba.data(), 31, 48, error) && !error.empty());

    for (bool transparent : {false, true}) {
        rgba = picture(2, 3, transparent);
        std::optional<Font> font = Font::fromPixels(rgba.data(), 32, 48, error);
        CHECK(font.has_value());
        if (!font) return;
        CHECK(font->glyphWidth() == 2 && font->glyphHeight() == 3 && font->unit() == 3);
        // Empty glyphs are missing, except the space.
        CHECK(font->chars().size() == 3);
    }

    // Magenta is empty in an opaque picture.
    rgba = picture(2, 3, false);
    for (std::size_t i = 0; i < rgba.size(); i += 4) {
        if (rgba[i] == 0) rgba[i] = rgba[i + 2] = 255;
    }
    std::optional<Font> font = Font::fromPixels(rgba.data(), 32, 48, error);
    CHECK(font && font->chars().size() == 3);

    CHECK(kCodePage437['@'] == U'@' && kCodePage437[1] == U'☺' && kCodePage437[219] == U'█');
}

TEST(Atlas) {
    std::string error;
    std::vector<std::uint8_t> rgba = picture(2, 3, true);
    std::optional<Font> font = Font::fromPixels(rgba.data(), 32, 48, error);
    CHECK(font.has_value());
    if (!font) return;
    Atlas atlas(*font, 4);
    CHECK(atlas.scale() == 4 && atlas.cellSize() == 12);
    auto at = [&](char32_t glyph, int x, int y) {
        int slot = atlas.slot(glyph);
        return atlas.pixels()[(static_cast<std::size_t>(atlas.slotY(slot) + y) * atlas.width() + atlas.slotX(slot) + x) * 4 + 3];
    };

    CHECK(atlas.glyphCount() == 3 && atlas.has(U'A') && atlas.has(U' ') && !atlas.has(U'@'));
    // A glyph the font does not have is drawn as '?'.
    CHECK(atlas.slot(U'@') == atlas.slot(U'?'));
    // Slot 0 is solid.
    CHECK(atlas.pixels()[3] == 255 && atlas.pixels()[11 * 4 + 3] == 255);

    // 'A' is 2x3 pixels, 8x12 at scale 4, centred: 2 empty columns a side.
    bool sharp = true;
    for (int y = 0; y < 12; y++) {
        for (int x = 0; x < 12; x++) {
            bool inside = x >= 2 && x < 10;
            sharp = sharp && at(U'A', x, y) == (inside ? 255 : 0);
            // '?' is the top row: 4 pixels high.
            sharp = sharp && at(U'?', x, y) == (inside && y < 4 ? 255 : 0);
            sharp = sharp && at(U' ', x, y) == 0;
        }
    }
    CHECK(sharp);

    // Tiles: a picture of 2 by 1 tiles, 6 pixels a side, red and blue.
    std::vector<std::uint8_t> two(12 * 6 * 4, 255);
    for (int y = 0; y < 6; y++) {
        for (int x = 0; x < 12; x++) {
            std::uint8_t *p = &two[(static_cast<std::size_t>(y) * 12 + x) * 4];
            p[0] = x < 6 ? 255 : 0;
            p[1] = 0;
            p[2] = x < 6 ? 0 : 255;
        }
    }
    CHECK(!Tileset::fromPixels(two.data(), 12, 6, 5, error));
    std::optional<Tileset> tiles = Tileset::fromPixels(two.data(), 12, 6, 6, error);
    CHECK(tiles && tiles->count() == 2 && tiles->size() == 6);
    if (!tiles) return;
    // The font's unit is 3, the tiles' 6: cells of 6, glyphs twice as big.
    CHECK(Atlas::fits(*font, *tiles));
    Atlas both(*font, 2, &*tiles);
    CHECK(both.unit() == 6 && both.cellSize() == 12 && both.has(kFirstTile + 1) && !both.has(kFirstTile + 2));
    auto px = [&](char32_t glyph, int x, int y) {
        int slot = both.slot(glyph);
        return &both.pixels()[(static_cast<std::size_t>(both.slotY(slot) + y) * both.width() + both.slotX(slot) + x) * 4];
    };
    CHECK(px(kFirstTile, 0, 0)[0] == 255 && px(kFirstTile, 11, 11)[2] == 0);
    CHECK(px(kFirstTile + 1, 5, 7)[2] == 255 && px(kFirstTile + 1, 5, 7)[0] == 0);
    // 'A', 2x3 pixels at 4 times: 8x12, two empty columns a side.
    CHECK(px(U'A', 1, 0)[3] == 0 && px(U'A', 2, 0)[3] == 255 && px(U'A', 9, 11)[3] == 255);
    std::optional<Tileset> odd = Tileset::fromPixels(two.data(), 12, 6, 2, error);
    CHECK(odd && !Atlas::fits(*font, *odd));

    // A sheet: 16 cells of 2 pixels wide, 16 rows of glyphs and one of
    // tiles, the second of them blue.
    std::vector<std::uint8_t> page(32 * 34 * 4, 255);
    for (int y = 32; y < 34; y++) {
        for (int x = 2; x < 4; x++) page[(static_cast<std::size_t>(y) * 32 + x) * 4] = 0;
    }
    std::optional<Sheet> sheet = cutSheet(page.data(), 32, 34, error);
    CHECK(sheet && sheet->font.unit() == 2 && sheet->tiles && sheet->tiles->count() == 16 &&
          sheet->tiles->size() == 2);
    if (sheet && sheet->tiles) {
        Atlas cut(sheet->font, 1, &*sheet->tiles);
        int slot = cut.slot(kFirstTile + 1);
        CHECK(cut.pixels()[(static_cast<std::size_t>(cut.slotY(slot)) * cut.width() + cut.slotX(slot)) * 4] == 0);
    }
    // With the font alone it has no tiles; other sizes are no sheet.
    std::optional<Sheet> bare = cutSheet(page.data(), 32, 32, error);
    CHECK(bare && !bare->tiles);
    CHECK(!cutSheet(page.data(), 30, 34, error) && !error.empty());
    CHECK(!cutSheet(page.data(), 32, 33, error));
    CHECK(!cutSheet(page.data(), 32, 30, error));

    // Animations: frames in turn, from the first; scattered cells differ.
    Animations animations;
    animations.set(kFirstTile, {3, 0.5, false});
    CHECK(animations.frame(kFirstTile, 0, 0, 0.1) == kFirstTile);
    CHECK(animations.frame(kFirstTile, 5, 5, 0.6) == kFirstTile + 1);
    CHECK(animations.frame(kFirstTile, 0, 0, 1.6) == kFirstTile);
    CHECK(animations.frame(U'A', 0, 0, 1.0) == U'A');
    animations.set(kFirstTile, {3, 0.5, true});
    bool differ = false;
    for (int x = 1; x < 10; x++) differ = differ || animations.frame(kFirstTile, x, 0, 0) != animations.frame(kFirstTile, 0, 0, 0);
    CHECK(differ);
    animations.set(kFirstTile, {1, 0.5, false});
    CHECK(animations.empty());
}
