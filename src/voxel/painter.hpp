// Paints a scene of voxels (scene.hpp) as pixels, on the processor: every
// voxel in whole pixels, strictly on its grid, and the same on every system.
//
// A model seen from one side, turned one way, is always the same dots: they
// are worked out once and kept while they show (the Flyweight pattern), each knowing its
// depth and its block of voxels, which the light falls on. And only the
// patches of the picture that show something else than before are painted: they
// lie fast on the level, so that when the eye moves only its edge is painted.
#pragma once

#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "scene.hpp"

namespace lucerna {

// Rows of pixels from the top, each 0xAARRGGBB; clear where nothing is. They
// are a part of something wider: a row begins `stride` pixels after the last.
struct Picture {
    int width = 0;
    int height = 0;
    int stride = 0;
    const std::uint32_t *first = nullptr;

    // All of them, row after row.
    std::vector<std::uint32_t> pixels() const;
};

class Painter {
   public:
    // Paints the scene as it is at a tick into a picture of so many pixels,
    // [scale] pixels a voxel. True if the picture is another than the last.
    bool paint(const Scene &scene, int width, int height, int scale, long tick);
    Picture picture() const;

   private:
    // The blocks of a cell, from 12 voxels under the ground to 52 over it.
    static constexpr int kLayers = 16;
    static constexpr int kUnder = 12;
    static constexpr int kFlat = kCellBlocks * kCellBlocks;
    // It is painted by patches, so many pixels wide and high.
    static constexpr int kPatch = 32;

    // What a dot of what stands on the ground may be too, as more bits of its
    // matter: on an upper edge, which is lit, or in the shade around it.
    static constexpr std::uint8_t kEdge = 8;
    static constexpr std::uint8_t kAround = 16;

    // A pixel of a model seen from the eye.
    struct Dot {
        std::int16_t x, y;    // From where the cell's far corner is, on the ground.
        std::uint16_t depth;  // How near it is, and which face it is of.
        std::uint8_t r, g, b;
        std::uint8_t matter;
        std::uint8_t spot;  // Its block on the ground, and
        std::int8_t layer;  // how many blocks high, from the model's foot.
    };
    struct Sprite {
        std::vector<Dot> dots;
        // How many voxels of each block are solid.
        std::array<std::uint8_t, kLayers * kFlat> solid{};
        // The first and last column and row it has a dot in.
        int left = 0, top = 0, right = 0, bottom = 0;
        std::uint64_t shown = 0;  // By which painting it last was.
    };
    // What the light does to the blocks of a cell.
    struct Shade {
        std::array<std::array<std::uint16_t, 3>, kFlat> light{};  // 256 for a colour as it is.
        std::array<std::uint8_t, kLayers * kFlat> open{};         // 255 where nothing stands about.
        std::uint64_t sum = 0;                                    // Of all of it: another for another light.
    };

    // A rectangle of cells, none at first.
    struct Cells {
        int left = 0, top = 0, right = -1, bottom = -1;
        int wide() const { return right - left + 1; }
        int high() const { return bottom - top + 1; }
        // The number of a cell in it, row by row, and back.
        std::size_t at(int x, int y) const { return static_cast<std::size_t>(y - top) * wide() + (x - left); }
        int x(std::size_t at) const { return left + static_cast<int>(at) % wide(); }
        int y(std::size_t at) const { return top + static_cast<int>(at) / wide(); }
        // Grows until a cell is in it.
        void take(int x, int y);
    };

    const Sprite &sprite(const Scene &scene, const Placed &thing, int frame);
    Sprite draw(const Model &model, int frame, int turn, const Model *stain, int stainTurn, bool stands) const;
    std::vector<Dot> raise(std::vector<Dot> &dots, int wide, int left, int above) const;
    void shade(const Scene &scene);
    void follow(int width, int height, int left, int top);
    static std::uint32_t shown(const Dot &dot, const Placed &thing, const Shade *shade, const Color *mark);
    void blit(const Sprite &sprite, const Placed &thing, const Shade *shade, const Color *mark, int left, int top);
    void veil(std::size_t at, std::size_t wide);
    template <typename Visit>
    void eachRow(std::size_t patch, Visit visit) const;

    // The canvas: whole patches, and the picture somewhere in it. What
    // stands on the level at so many pixels from its corner is `firstX_`,
    // `firstY_` patches less on the canvas.
    int wide_ = 0, high_ = 0;
    std::vector<std::uint32_t> pixels_;
    int firstX_ = 0, firstY_ = 0;
    int width_ = 0, height_ = 0;
    int left_ = 0, top_ = 0;  // Where the picture begins, from the level's corner.
    int scale_ = 0;
    std::uint64_t changes_ = ~std::uint64_t{0};
    std::uint64_t set_ = 0;
    std::unordered_map<std::uint64_t, Sprite> sprites_;
    std::uint64_t paints_ = 0;  // How many paintings there were.
    std::vector<Mark> marks_;   // As last painted,
    std::vector<int> frames_;   // and the frame of every thing.

    // The cells that show in the light, a rectangle, and the light on each.
    Cells lit_;
    std::vector<Shade> shades_;
    int farthest_ = 0;  // The least x and y together of any thing: the one farthest from the eye.

    // What each patch shows, as one sum: it is painted again only when that
    // is another (the Dirty Flag pattern, for every patch its own); and
    // which are to be painted now.
    int patchesWide_ = 0;
    std::vector<std::uint64_t> patches_;
    std::vector<std::uint8_t> stale_;

    // How near what each pixel shows is: solid, and seen through.
    std::vector<std::int32_t> depth_;
    std::vector<std::int32_t> veil_;
    std::vector<std::uint32_t> film_;
};

}  // namespace lucerna
