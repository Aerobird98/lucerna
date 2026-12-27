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
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../core/crew.hpp"
#include "scene.hpp"

namespace lucerna {

// A part of a canvas, in pixels.
struct Part {
    int x = 0, y = 0;
    int width = 0, height = 0;
};

// A picture on a canvas: rows of pixels from the top, each 0xAARRGGBB; clear
// where nothing is. The canvas goes round both ways: what would lie over its
// end lies at its beginning. So whatever shows stays where it is on the canvas
// when the eye moves (a ring buffer, for rows and columns).
struct Picture {
    int width = 0, height = 0;
    int left = 0, top = 0;   // Where it begins on the canvas,
    int wide = 0, high = 0;  // which is so wide and high.
    const std::uint32_t *canvas = nullptr;

    // All of its pixels, row after row.
    std::vector<std::uint32_t> pixels() const;
};

class Painter {
   public:
    // Paints the scene as it is at a tick into a picture of so many pixels,
    // [scale] pixels a voxel. True if the picture is another than the last.
    bool paint(const Scene &scene, int width, int height, int scale, long tick);
    Picture picture() const;
    // The parts of the canvas that were painted then.
    std::vector<Part> painted() const;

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
        std::int8_t high;   // how many voxels high, from the model's foot.
    };
    struct Sprite {
        std::vector<Dot> dots;   // Line by line, and
        std::vector<int> lines;  // where in them each line begins, from `top` on, and the last one ends.
        // How many voxels of each block are solid.
        std::array<std::uint8_t, kLayers * kFlat> solid{};
        bool clear = false;  // Whether any of it is glass.
        // The first and last column and row it has a dot in.
        int left = 0, top = 0, right = 0, bottom = 0;
        std::uint64_t shown = 0;  // By which painting it last was.
    };
    // What the light does to the blocks that something stands on, as many as
    // are in a cell.
    struct Shade {
        std::array<std::array<std::uint16_t, 3>, kFlat> light{};  // 256 for a colour as it is.
        std::array<std::uint8_t, kLayers * kFlat> open{};         // 255 where nothing stands about.
        std::array<std::uint16_t, kFlat> past{};                  // How much of the ground is as it is remembered, 256 for all of it.
        std::uint64_t sum = 0;                                    // Of all of it: another for another light.
    };

    // And what water does: how much of each colour it keeps there.
    struct Water {
        std::array<std::uint32_t, kFlat> keeps{};
        std::uint64_t sum = 0;
    };

    // What stands in the scene, and what of that shows: how, and where from the
    // first patch that does.
    struct Standing {
        const Placed *thing;
        int frame;
        Sprite *sprite;
    };
    struct Shown {
        const Placed *thing;
        const Sprite *sprite;
        const Shade *shade;
        const Water *water;
        const Color *mark;
        int left, top;
    };

    // The first of the blocks a thing stands on, as many from the level's
    // corner. What is beside its cell stands on those nearest to it.
    static std::pair<int, int> block(const Placed &thing);
    std::vector<Standing> standing(const Scene &scene, const std::vector<Placed> &panes);
    Sprite draw(const Model &model, int frame, int turn, const Model *stain, int stainTurn, bool stands) const;
    std::vector<Dot> raise(std::vector<Dot> &dots, int wide, int left, int above) const;
    void shade(const Scene &scene, const std::vector<Standing> &all);
    void sink(const Scene &scene, const std::vector<Standing> &all);
    void follow(int width, int height, int left, int top);
    std::size_t patch(int column, int row) const;
    static bool isWater(const Dot &dot, const Placed &thing);
    std::uint32_t shown(const Dot &dot, const Shown &one) const;
    void paintRow(int row, const std::vector<Shown> &shown);
    void blit(const Shown &one, int from, int to, const std::uint8_t *stale, std::size_t canvas);
    void veil(std::size_t at, std::size_t wide);

    // The canvas: whole patches, on which the level goes round and round, so
    // that each patch of it has its own place there.
    int wide_ = 0, high_ = 0;
    std::vector<std::uint32_t> pixels_;
    int width_ = 0, height_ = 0;
    int left_ = 0, top_ = 0;       // Where the picture begins, from the level's corner,
    int firstX_ = 0, firstY_ = 0;  // and the first patch of it that shows.
    int scale_ = 0;
    std::uint64_t changes_ = ~std::uint64_t{0};
    std::uint64_t set_ = 0;
    std::unordered_map<std::uint64_t, Sprite> sprites_;
    std::uint64_t paints_ = 0;  // How many paintings there were.
    std::vector<Mark> marks_;   // As last painted,
    std::vector<int> frames_;   // and the frame of every thing,
    Color dark_;                // and the colour of what no light falls on.

    const Model pane_ = Model::pane();  // What a mark lies on where there is no ground.

    // The light on all that shows in it, by where that stands.
    std::map<std::pair<int, int>, Shade> shades_;
    std::map<std::pair<int, int>, Water> waters_;  // And the water, by where that is.
    int farthest_ = 0;  // The least x and y together of any thing: the one farthest from the eye.

    // What each patch shows, as one sum, once they are painted: it is painted
    // again only when that is another (the Dirty Flag pattern, for every patch
    // its own); and which are to be painted now.
    int patchesWide_ = 0, patchesHigh_ = 0;
    std::vector<std::uint64_t> patches_;
    std::vector<std::uint8_t> stale_;

    // How near what each pixel shows is: solid, and seen through.
    std::vector<std::int32_t> depth_;
    std::vector<std::int32_t> veil_;
    std::vector<std::uint32_t> film_;
    std::vector<std::uint32_t> keeps_;  // How much that keeps of what is behind it, 0 if it is no water.

    Crew crew_;  // Sprites are drawn and rows of patches painted by whoever is free.
};

}  // namespace lucerna
