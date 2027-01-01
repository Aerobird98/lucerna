// All the voxels of a scene on one grid, as whoever is among them meets them: an
// eye, a body or light, each along a line. Every model stands in whole voxels
// (scene.hpp), so there is one place for each and nothing has to be worked out twice.
#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#include "../core/crew.hpp"
#include "rays.hpp"
#include "scene.hpp"

namespace lucerna {

// The sides of a voxel: the top, toward y and toward x, as the three that are seen
// from above, and then those that look away from them.
enum Face : std::uint8_t { kTop = 0,
                           kToY = 1,
                           kToX = 2,
                           kBottom = 3,
                           kFromY = 4,
                           kFromX = 5 };

// How a thing looks (Look) is told by the bits from this one on of the matter of its voxels.
inline constexpr int kLookShift = 4;
inline Look lookOf(const Paint &paint) { return static_cast<Look>(paint.matter >> kLookShift); }

class Volume {
   public:
    // How many voxels under the ground it begins, and a cell of it is as high as wide:
    // so many of those one over another are a pile, all that is on a cell of the level.
    static constexpr int kDown = kCellVoxels;
    static constexpr int kStories = 4;
    static constexpr int kBlocks = kCellBlocks * kCellBlocks * kCellBlocks;
    using Masks = std::array<std::uint64_t, kBlocks>;

    // What fills a cube as wide as a cell, by blocks: a bit for each voxel of one, x
    // before y before z.
    struct Cube {
        Masks shown{};                             // Those that are there to be seen,
        Masks solid{};                             // those that stop a body and the light, the inside of a model too,
        std::array<std::uint32_t, kBlocks> first{};  // and where the colours of a block begin:
        std::vector<Paint> paints;                 // one for each of its voxels that is shown, in their order.

        bool empty() const { return this == &kAir; }
        const Paint &paint(int block, int bit) const;
    };
    struct Pile {
        std::array<std::unique_ptr<Cube>, kStories> cubes;  // None where there is but air.
        std::uint64_t key = 0;
        std::uint64_t used = 0;  // By which change it last was.
    };
    // Where a line meets something: the voxel, from the corner of the level and its
    // lowest layer, the side of it that it comes through, and how far off that is.
    struct Hit {
        int x = 0, y = 0, z = 0;
        int face = kTop;
        float far = 0;
        const Cube *cube = nullptr;
        int block = 0, bit = 0;
    };

    // A thing that casts a shade: its body, and where its cell begins.
    struct Caster {
        const Body *body;
        Place at;
    };

    // All that stands in a scene at a tick is there. (A pile is put together only if
    // another lay there before, the Dirty Flag pattern, and where the same lies on two
    // cells it is one, the Flyweight pattern.) True if anything changed.
    bool fill(const Scene &scene, long tick, Crew &crew);

    int width() const { return width_; }
    int height() const { return height_; }
    bool inside(Point cell) const { return cell.x >= 0 && cell.y >= 0 && cell.x < width_ && cell.y < height_; }
    // What lies on a cell; another key for another pile.
    const Pile &pile(Point cell) const { return *piles_[static_cast<std::size_t>(cell.y) * width_ + cell.x]; }
    // And another for other piles on it or about it.
    std::uint64_t about(Point cell) const { return about_[static_cast<std::size_t>(cell.y) * width_ + cell.x]; }
    const std::vector<Caster> &casters() const { return casters_; }
    const Cube *cube(int x, int y, int story) const { return cubes_[(static_cast<std::size_t>(story) * height_ + y) * width_ + x]; }
    // Whether a voxel is solid.
    bool solid(int x, int y, int z) const;

    // Goes along a line from a place (in voxels from the corner of the level and its
    // lowest layer), one voxel after another, but over empty blocks and cubes at once:
    // each that is in the `masks` of its cube is given to visit(hit), until that says
    // to stop, it has gone as far as `most`, or it leaves the level.
    template <Masks Cube::*masks, typename Visit>
    void along(const std::array<float, 3> &from, const std::array<float, 3> &way, float least, float most, Visit visit) const;

    // How far a line goes until anything that is shown is within a block of it, each way;
    // it may be asked from any place.
    float clear(const std::array<float, 3> &from, const std::array<float, 3> &way, float most) const;

   private:
    struct Shape {
        std::vector<Voxel> voxels;  // As they are turned,
        Body body;                  // and what of it no air gets to.
        std::uint64_t used = 0;
    };
    // A thing that reaches on to a cell, at the frame it shows.
    struct Lying {
        const Placed *thing;
        int frame;
    };
    static const Cube kAir;  // What there is where nothing is.
    const Shape &shape(const Model &model, int number, int frame, int turn);
    void put(const Lying &one, Point cell, Pile &pile) const;
    void widen(Point cell);

    int width_ = 0, height_ = 0;
    std::vector<const Cube *> cubes_;
    std::vector<Caster> casters_;
    std::vector<const Pile *> piles_;
    // For every cube the blocks that have anything in them or beside them, a bit for each,
    // layer by layer; and by which piles that is so.
    std::vector<std::array<std::uint64_t, kCellBlocks>> near_;
    std::vector<std::uint64_t> about_;
    std::unordered_map<std::uint64_t, std::unique_ptr<Pile>> known_;
    std::unordered_map<std::uint64_t, Shape> shapes_;
    std::uint64_t set_ = 0;
    std::uint64_t fills_ = 0;
};

inline const Paint &Volume::Cube::paint(int block, int bit) const {
    const std::uint64_t before = shown[static_cast<std::size_t>(block)] & ((std::uint64_t{1} << bit) - 1);
    return paints[first[static_cast<std::size_t>(block)] + static_cast<std::size_t>(std::popcount(before))];
}

inline bool Volume::solid(int x, int y, int z) const {
    const int column = x >> 5, row = y >> 5, story = z >> 5;
    if (column < 0 || row < 0 || story < 0 || column >= width_ || row >= height_ || story >= kStories) return false;
    const Cube *cube = this->cube(column, row, story);
    const int block = ((z >> 2 & 7) * 8 + (y >> 2 & 7)) * 8 + (x >> 2 & 7);
    return (cube->solid[static_cast<std::size_t>(block)] >> ((z & 3) * 16 + (y & 3) * 4 + (x & 3)) & 1) != 0;
}

template <Volume::Masks Volume::Cube::*masks, typename Visit>
void Volume::along(const std::array<float, 3> &from, const std::array<float, 3> &way, float least, float most, Visit visit) const {
    static_assert(kCellVoxels == 32 && kBlockVoxels == 4);
    // (A line along the grid is hardly off it, so that nothing has to be divided by 0.)
    constexpr float kLeast = 1e-6F;
    const float ways[3] = {std::abs(way[0]) < kLeast ? kLeast : way[0], std::abs(way[1]) < kLeast ? kLeast : way[1], std::abs(way[2]) < kLeast ? kLeast : way[2]};
    const int size[3] = {width_ * kCellVoxels, height_ * kCellVoxels, kStories * kCellVoxels};
    float far = least;
    int by = 0;  // Which way the last step was.
    // From outside it begins where it comes in.
    for (int i = 0; i < 3; i++) {
        const float in = ((ways[i] > 0 ? 0.0F : static_cast<float>(size[i])) - from[static_cast<std::size_t>(i)]) / ways[i];
        if (in > far) {
            far = in;
            by = i;
        }
    }
    int at[3];
    for (int i = 0; i < 3; i++) {
        const float place = from[static_cast<std::size_t>(i)] + ways[i] * far;
        if (place < -0.01F || place > static_cast<float>(size[i]) + 0.01F) return;
        at[i] = std::clamp(static_cast<int>(place), 0, size[i] - 1);
    }
    int x = at[0], y = at[1], z = at[2];
    const float fromX = from[0], fromY = from[1], fromZ = from[2];
    const float dx = ways[0], dy = ways[1], dz = ways[2];
    const float perX = 1 / dx, perY = 1 / dy, perZ = 1 / dz;
    const int onX = dx > 0 ? 1 : 0, onY = dy > 0 ? 1 : 0, onZ = dz > 0 ? 1 : 0;
    const Cube *const *cubes = cubes_.data();
    const auto wide = static_cast<unsigned>(width_), high = static_cast<unsigned>(height_);
    while (far < most) {
        const auto column = static_cast<unsigned>(x >> 5), row = static_cast<unsigned>(y >> 5), story = static_cast<unsigned>(z >> 5);
        if (column >= wide || row >= high || story >= static_cast<unsigned>(kStories)) return;
        const Cube *cube = cubes[(static_cast<std::size_t>(story) * high + row) * wide + column];
        const int block = ((z >> 2 & 7) * 8 + (y >> 2 & 7)) * 8 + (x >> 2 & 7);
        const int bit = (z & 3) * 16 + (y & 3) * 4 + (x & 3);
        const std::uint64_t mask = (cube->*masks)[static_cast<std::size_t>(block)];
        if ((mask >> bit & 1) != 0) {
            static constexpr int kFace[3][2] = {{kToX, kFromX}, {kToY, kFromY}, {kTop, kBottom}};
            if (visit(Hit{x, y, z, kFace[by][by == 0 ? onX : by == 1 ? onY : onZ], far, cube, block, bit})) return;
        }
        // To the nearest of the three sides at which it leaves the voxel, or the block or
        // the cube that there is nothing in. (Without a branch: no one could foretell it.)
        const int over = mask != 0 ? 0 : cube != &kAir ? 2 : 5;
        const int last = (1 << over) - 1;
        const int firstX = x & ~last, firstY = y & ~last, firstZ = z & ~last;
        const int endX = firstX + (onX << over), endY = firstY + (onY << over), endZ = firstZ + (onZ << over);
        const float toX = (static_cast<float>(endX) - fromX) * perX;
        const float toY = (static_cast<float>(endY) - fromY) * perY;
        const float toZ = (static_cast<float>(endZ) - fromZ) * perZ;
        const float side = std::min(toX, toY);
        far = std::min(side, toZ);
        const bool byX = (toX <= toY) & (toX <= toZ);
        const bool byZ = toZ < side;
        const bool byY = !(byX | byZ);
        auto within = [](float place, int first, int last) { return static_cast<int>(std::min(std::max(place, static_cast<float>(first)), static_cast<float>(first + last))); };
        const int thenX = within(fromX + dx * far, firstX, last);
        const int thenY = within(fromY + dy * far, firstY, last);
        const int thenZ = within(fromZ + dz * far, firstZ, last);
        x = byX ? endX + onX - 1 : thenX;
        y = byY ? endY + onY - 1 : thenY;
        z = byZ ? endZ + onZ - 1 : thenZ;
        by = byX ? 0 : byY ? 1 : 2;
    }
}

}  // namespace lucerna
