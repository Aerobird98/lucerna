// How light falls on the things of a scene (scene.hpp), by blocks of 4 voxels: how
// bright it is there, how much of it comes down past what stands about, and how much is
// of which lamp. What a lamp does not get to, voxel by voxel, is for the painter to
// find (casts.cpp).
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

// The blocks of a cell, from 12 voxels under the ground to 52 over it.
inline constexpr int kLayers = kMostHigh / kBlockVoxels;
inline constexpr int kUnder = 12;
inline constexpr int kFlat = kCellBlocks * kCellBlocks;

// The first of the blocks a thing stands on, as many from the level's corner both ways.
// What is beside its cell stands on those nearest to it.
using Spot = std::pair<int, int>;
Spot block(const Placed &thing);

// How many voxels of each block of a thing are solid, from its foot up, in so many
// layers; and the sum of that, another for other ones.
struct Solid {
    using Row = std::array<std::uint8_t, kCellBlocks>;
    std::array<Row, kLayers * kCellBlocks> rows{};
    int layers = 0;
    std::uint64_t sum = 0;
};

// How much of something there is on each block of a cell for each of the three
// faces of a voxel, and for one on a rim, 256 for all of it.
using Falls = std::array<std::array<std::uint16_t, kFlat>, 4>;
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
    Falls falls{};                                            // How much of the light gets to a face,
    std::vector<Beam> beams;                                  // and what of that comes from each lamp.
    std::uint64_t sum = 0;                                    // Of all of it: another for another light.
};

// Whether something is right under a lamp, by the first of its blocks: no farther beside
// it than half a cell, as whoever takes a lamp along is while it goes from cell to cell.
bool isUnder(const Lamp &lamp, const Spot &first);

class Shades {
   public:
    // The light is as it falls on the things of a scene, each so solid: there is a shade for
    // every place where one stands that is lit.
    void fall(const Scene &scene, const std::vector<const Solid *> &solid, Crew &crew);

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
    // What has the first of its blocks on a cell: which that is, and who has it there
    // before it, -1 for no one.
    struct Lying {
        const Solid *solid;
        int column, row, layer;
        int before;
    };
    // The last of those on a cell, and the sum of all that is on it or reaches on to it.
    struct Pile {
        int last = -1;
        std::uint64_t sum = 0;
    };
    // What the light falls on: the piles on all cells, from those before the first ones on,
    // where something can stand beside them; and of every cell whether it is a memory, and
    // whether it is known.
    struct Level {
        std::vector<Lying> lying;
        Cells<Pile> piles;
        Cells<std::array<float, 3>> known;
        const Pile &pile(Point at) const;
    };

    static std::uint64_t key(const Spot &first) { return static_cast<std::uint64_t>(static_cast<std::uint32_t>(first.first)) << 32 | static_cast<std::uint32_t>(first.second); }
    static Level level(const Scene &scene, const std::vector<const Solid *> &solid);
    void light(const Scene &scene);
    static void cover(const Level &level, const Spot &first, Shade &shade);
    void shine(const Scene &scene, const Level &level, const Spot &first, Shade &shade) const;

    std::unordered_map<std::uint64_t, Kept> kept_;
    std::vector<Lit> lamps_;
    Field opaque_{0, 0};  // What stops them.
};

}  // namespace lucerna
