// Paints a scene of voxels (scene.hpp) as pixels, on the processor: every
// voxel in whole pixels and strictly on its grid, the same picture on
// every system. Knows nothing of SDL or Nox.
//
// A model seen from one side, turned one way, is always the same dots: they
// are worked out once and kept (the Flyweight pattern), each knowing its
// depth and the block of voxels it is in, so that the light, which falls on
// blocks, colours it where it stands.
#pragma once

#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "scene.hpp"

namespace lucerna {

// Rows of pixels from the top, each 0xAARRGGBB; clear where nothing is.
struct Picture {
    int width = 0;
    int height = 0;
    std::vector<std::uint32_t> pixels;
};

class Painter {
   public:
    // Paints the scene as it is at a tick into a picture of so many pixels,
    // [scale] pixels a voxel. True if the picture is another than the last.
    bool paint(const Scene &scene, int width, int height, int scale, long tick);
    const Picture &picture() const { return picture_; }

   private:
    // The blocks of a cell, from 12 voxels under the ground to 52 over it.
    static constexpr int kLayers = 16;
    static constexpr int kUnder = 12;
    static constexpr int kFlat = kCellBlocks * kCellBlocks;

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
    };
    // What the light does to the blocks of a cell.
    struct Shade {
        std::array<std::array<std::uint16_t, 3>, kFlat> light{};  // 256 for a colour as it is.
        std::array<std::uint8_t, kLayers * kFlat> open{};         // 255 where nothing stands about.
    };

    const Sprite &sprite(const Scene &scene, int model, int frame, int turn);
    Sprite draw(const Model &model, int frame, int turn) const;
    void shade(const Scene &scene);
    void blit(const Sprite &sprite, const Placed &thing, const Shade &shade, const Color *mark, int left, int top);

    Picture picture_;
    int scale_ = 0;
    std::uint64_t changes_ = ~std::uint64_t{0};
    std::uint64_t set_ = 0;
    std::unordered_map<std::uint64_t, Sprite> sprites_;
    std::vector<Mark> marks_;  // As last painted,
    std::vector<int> frames_;  // and the frame of every thing.

    // The cells anything stands on, a rectangle, and the light on each.
    int cellsX_ = 0, cellsY_ = 0, cellsWide_ = 0, cellsHigh_ = 0;
    std::vector<Shade> shades_;

    // How near what each pixel shows is: solid, and seen through.
    std::vector<std::int32_t> depth_;
    std::vector<std::int32_t> veil_;
    std::vector<std::uint32_t> film_;
};

}  // namespace lucerna
