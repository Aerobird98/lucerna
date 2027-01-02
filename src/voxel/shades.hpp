// How light falls on a scene (scene.hpp), by blocks of 4 voxels: how bright it is there,
// how much of it comes down past what stands about, and how much is of which lamp. What
// stands in the light of that, voxel by voxel, is for whoever paints it to find
// (casts.hpp).
//
// The light on a cell is worked out once, and again only when something changes that it
// goes by (the Dirty Flag pattern, for every cell its own).
#pragma once

#include <array>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../core/crew.hpp"
#include "scene.hpp"

namespace lucerna {

// The blocks of a cell, from those of the ground itself on up; and how many layers of them
// what is still higher takes light from, as a cliff beside it does or the crown of a tree.
inline constexpr int kLayers = kMostHigh / kBlockVoxels;
inline constexpr int kTallest = 3 * kLayers;
inline constexpr int kFlat = kCellBlocks * kCellBlocks;

// The first of the blocks that something stands on, as many from the level's corner both
// ways; and that nearest to a place, so many voxels from there.
using Spot = std::pair<int, int>;
inline Spot block(int x, int y) { return {(x + kBlockVoxels / 2) >> 2, (y + kBlockVoxels / 2) >> 2}; }
inline Spot block(const Placed &thing) { return block(thing.x * kCellVoxels + thing.dx, thing.y * kCellVoxels + thing.dy); }

// How many voxels of each block of a thing are solid, from its foot up, layer by layer;
// and the sum of that, another for other ones.
struct Solid {
    using Row = std::array<std::uint8_t, kCellBlocks>;
    std::vector<Row> rows;
    std::uint64_t sum = 0;

    explicit Solid(int layers = 0) : rows(static_cast<std::size_t>(layers) * kCellBlocks) {}
    int layers() const { return static_cast<int>(rows.size()) / kCellBlocks; }
    void add();
};

// Something that lies there: how solid it is, and how many layers it begins over the lowest of
// a cell whose ground is at 0.
struct Lying {
    const Solid *solid;
    Spot first;
    int layer;
};

// How much of something there is on each block of a cell for each side of a voxel (Face),
// 256 for all of it.
using Falls = std::array<std::array<std::uint16_t, kFlat>, kRimmed + 1>;
// How much of the light there comes from a lamp.
struct Beam {
    Lamp lamp;
    Falls falls{};
};
// What the light does to the blocks that something stands on, as many as
// are in a cell.
struct Shade {
    std::array<std::array<std::uint16_t, 3>, kFlat> light{};  // 256 for a colour as it is.
    std::array<std::uint8_t, kLayers * kFlat> open{};         // 255 where nothing stands about.
    std::array<std::uint16_t, kFlat> past{};                  // How much of the ground is as it is remembered, 256 for all of it.
    Falls falls{};                                            // How much of the light gets to a side,
    std::vector<Beam> beams;                                  // and what of that comes from each lamp.
    std::uint64_t sum = 0;                                    // Of all of it: another for another light.
};

// Whether something is right under a lamp, by the first of its blocks: no farther beside
// it than half a cell, as whoever takes a lamp along is while it goes from cell to cell.
bool isUnder(const Lamp &lamp, const Spot &first);

class Shades {
   public:
    // The light is as it falls on a scene in which all this lies: there is a shade for each of
    // these places.
    void fall(const Scene &scene, const std::vector<Lying> &all, const std::vector<Spot> &places, Crew &crew);

    const Shade &at(const Spot &first) const { return kept_.at(key(first)).shade; }

   private:
    // A shade, and the sums of what it was worked out from: of all that stands there and
    // about it, and of the light.
    struct Kept {
        Spot first;
        Shade shade;
        std::uint64_t about = 0;
        std::uint64_t light = 0;
        bool used = false;
    };
    // A lamp, 1 for every cell that it gets to, and the sum of it.
    struct Lit {
        Lamp lamp;
        Field cells;
        std::uint64_t sum;
        bool gets(const Spot &first) const;
    };
    // The last of what has the first of its blocks on a cell, by its place in the list of
    // all, -1 for none; and the sum of all that is on it or reaches on to it.
    struct Pile {
        int last = -1;
        std::uint64_t sum = 0;
    };
    // What the light falls on: all that lies there, each with who has its first block on the
    // same cell before it; the piles on all cells, from those before the first ones on,
    // where something can stand beside them; and of every cell whether it is a memory, and
    // whether it is known.
    struct Level {
        const std::vector<Lying> &all;
        std::vector<int> before;
        Cells<Pile> piles;
        Cells<std::array<float, 3>> known;
        const Pile &pile(Point at) const;
    };

    static std::uint64_t key(const Spot &first) { return static_cast<std::uint64_t>(static_cast<std::uint32_t>(first.first)) << 32 | static_cast<std::uint32_t>(first.second); }
    static Level level(const Scene &scene, const std::vector<Lying> &all);
    void light(const Scene &scene);
    static void cover(const Level &level, const Spot &first, int ground, Shade &shade);
    void shine(const Scene &scene, const Level &level, const Spot &first, Shade &shade) const;

    std::unordered_map<std::uint64_t, Kept> kept_;
    std::vector<Lit> lamps_;
    Field opaque_{0, 0};  // What stops them.
};

}  // namespace lucerna
