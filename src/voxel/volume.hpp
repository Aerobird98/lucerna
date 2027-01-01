// The voxels of a scene about an eye on one grid, as whoever is among them meets them: an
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
    // It is a window on the level, so many cells wide each way: what is beyond is too far off
    // to be seen. All places are from the corner of that.
    static constexpr int kWide = 64;
    static constexpr int kCells = kWide * kWide;
    // How many voxels under the ground it begins, and a cell of it is as high as wide:
    // so many of those one over another are a pile, all that is on a cell of the level.
    static constexpr int kDown = kCellVoxels;
    static constexpr int kStories = 4;
    static constexpr int kBlocks = kCellBlocks * kCellBlocks * kCellBlocks;
    using Masks = std::array<std::uint64_t, kBlocks>;

    // What fills a cube as wide as a cell, by blocks: a bit for each voxel of one, x
    // before y before z.
    struct Cube {
        Masks shown{};                               // Those that are there to be seen,
        Masks solid{};                               // those that stop a body and the light, the inside of a model too,
        std::array<std::uint32_t, kBlocks> first{};  // and where the colours of a block begin:
        std::vector<Paint> paints;                   // one for each of its voxels that is shown, in their order.
        bool clear = false;                          // Whether anything shows through any of it.

        bool empty() const { return this == &kAir; }
        const Paint &paint(int block, int bit) const;
    };
    struct Pile {
        std::array<std::unique_ptr<Cube>, kStories> cubes;  // None where there is but air.
        std::uint64_t key = 0;
        std::uint64_t used = 0;  // By which change it last was.
    };
    // Where a line meets something: the voxel, from the corner and the lowest layer, the side
    // of it that it comes through, and how far off that is.
    struct Hit {
        int x = 0, y = 0, z = 0;
        int face = kTop;
        float far = 0;
        const Cube *cube = nullptr;
        int block = 0, bit = 0;
    };

    // A thing that casts a shade: its body, where its cell begins (from the corner of the
    // level and the lowest layer), and the key of both.
    struct Caster {
        const Body *body;
        Place at;
        std::uint64_t key;
    };

    // All that stands in a scene at a tick is there, about the `middle`, a cell of the level.
    // (A pile is put together only if another lay there before, the Dirty Flag pattern, and
    // where the same lies on two cells it is one, the Flyweight pattern.) True if anything of
    // it changed.
    bool fill(const Scene &scene, Point middle, long tick, Crew &crew);

    // The cell of the level in its corner; and where whatever is kept of one of its cells
    // lies, which stays the same as long as that is in it, wherever it moves (a ring buffer, for
    // rows and columns).
    Point corner() const { return corner_; }
    std::size_t slot(Point cell) const { return static_cast<std::size_t>((cell.y + corner_.y) & (kWide - 1)) * kWide + static_cast<std::size_t>((cell.x + corner_.x) & (kWide - 1)); }
    static bool inside(Point cell) { return cell.x >= 0 && cell.y >= 0 && cell.x < kWide && cell.y < kWide; }
    // Of all that lies on a cell and about it: another for anything else.
    std::uint64_t about(Point cell) const { return about_[slot(cell)]; }
    const std::vector<Caster> &casters() const { return casters_; }
    const Cube *cube(int x, int y, int story) const { return cubes_[(static_cast<std::size_t>(story) * kWide + static_cast<std::size_t>(y)) * kWide + static_cast<std::size_t>(x)]; }
    // Whether a voxel is solid.
    bool solid(int x, int y, int z) const;

    // Lines that are gone along side by side, so many as a processor can keep going at once:
    // how far each of them goes, for one of the three ways.
    static constexpr std::size_t kLines = 8;
    using Ways = std::array<float, kLines>;
    // Goes along lines from one place (in voxels from the corner and the lowest layer), one
    // voxel after another, but over empty blocks and cubes at once: each voxel that is shown
    // is given to visit(line, hit), until that says to stop or the line leaves the window.
    template <typename Visit>
    void along(const std::array<float, 3> &from, const std::array<Ways, 3> &ways, float least, Visit visit) const;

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

    Point corner_;
    std::vector<const Cube *> cubes_ = std::vector<const Cube *>(static_cast<std::size_t>(kCells) * kStories, &kAir);
    std::vector<Caster> casters_;
    std::vector<const Pile *> piles_ = std::vector<const Pile *>(kCells, nullptr);
    // For every cube the blocks that have anything in them or beside them, a bit for each,
    // layer by layer; and by which piles that is so (both by their slots).
    std::vector<std::array<std::array<std::uint64_t, kCellBlocks>, kStories>> near_ = std::vector<std::array<std::array<std::uint64_t, kCellBlocks>, kStories>>(kCells);
    std::vector<std::uint64_t> about_ = std::vector<std::uint64_t>(kCells, 0);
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
    if (column < 0 || row < 0 || story < 0 || column >= kWide || row >= kWide || story >= kStories) return false;
    const Cube *cube = this->cube(column, row, story);
    const int block = ((z >> 2 & 7) * 8 + (y >> 2 & 7)) * 8 + (x >> 2 & 7);
    return (cube->solid[static_cast<std::size_t>(block)] >> ((z & 3) * 16 + (y & 3) * 4 + (x & 3)) & 1) != 0;
}

template <typename Visit>
void Volume::along(const std::array<float, 3> &from, const std::array<Ways, 3> &ways, float least, Visit visit) const {
    static_assert(kCellVoxels == 32 && kBlockVoxels == 4);
    using Ints = std::array<int, kLines>;
    constexpr std::array<int, 3> size{kWide * kCellVoxels, kWide * kCellVoxels, kStories * kCellVoxels};
    constexpr int kFace[3][2] = {{kToX, kFromX}, {kToY, kFromY}, {kTop, kBottom}};
    std::array<Ways, 3> way, per;
    std::array<Ints, 3> at, up;  // (All bits of `up` are set if it goes up that way.)
    Ways far;
    Ints by{};  // Which way the last step was.
    far.fill(least);
    for (std::size_t i = 0; i < 3; i++) {
        for (std::size_t line = 0; line < kLines; line++) {
            // (A line along the grid is hardly off it, so that nothing has to be divided by 0.)
            constexpr float kLeast = 1e-6F;
            way[i][line] = std::abs(ways[i][line]) < kLeast ? kLeast : ways[i][line];
            per[i][line] = 1 / way[i][line];
            up[i][line] = way[i][line] > 0 ? ~0 : 0;
        }
    }
    // From outside it begins where it comes in.
    for (std::size_t i = 0; i < 3; i++) {
        if (from[i] >= 0 && from[i] <= static_cast<float>(size[i])) continue;
        for (std::size_t line = 0; line < kLines; line++) {
            const float in = (static_cast<float>(size[i] & ~up[i][line]) - from[i]) * per[i][line];
            if (in <= far[line]) continue;
            far[line] = in;
            by[line] = static_cast<int>(i);
        }
    }
    std::array<bool, kLines> over{};
    std::size_t left = kLines;
    for (std::size_t i = 0; i < 3; i++) {
        for (std::size_t line = 0; line < kLines; line++) {
            const float place = from[i] + way[i][line] * far[line];
            over[line] = over[line] || place < -0.01F || place > static_cast<float>(size[i]) + 0.01F;
            at[i][line] = static_cast<int>(std::clamp(place, 0.0F, static_cast<float>(size[i] - 1)));
        }
    }
    for (const bool one : over) left -= one ? 1 : 0;
    const Cube *const *cubes = cubes_.data();
    constexpr unsigned wide = kWide;
    while (left > 0) {
        // (How far it is to the last voxel of the block or the cube that there is nothing in, if so.)
        Ints last{};
        for (std::size_t line = 0; line < kLines; line++) {
            if (over[line]) continue;
            const int x = at[0][line], y = at[1][line], z = at[2][line];
            const auto column = static_cast<unsigned>(x >> 5), row = static_cast<unsigned>(y >> 5), story = static_cast<unsigned>(z >> 5);
            if (column >= wide || row >= wide || story >= static_cast<unsigned>(kStories)) {
                over[line] = true;
                left--;
                continue;
            }
            const Cube *cube = cubes[(static_cast<std::size_t>(story) * wide + row) * wide + column];
            const int block = ((z >> 2 & 7) * 8 + (y >> 2 & 7)) * 8 + (x >> 2 & 7);
            const int bit = (z & 3) * 16 + (y & 3) * 4 + (x & 3);
            const std::uint64_t mask = cube->shown[static_cast<std::size_t>(block)];
            if ((mask >> bit & 1) != 0) {
                // (It comes in by the side that looks back to where it is from.)
                const auto i = static_cast<std::size_t>(by[line]);
                if (visit(line, Hit{x, y, z, kFace[i][up[i][line] != 0 ? 1 : 0], far[line], cube, block, bit})) {
                    over[line] = true;
                    left--;
                    continue;
                }
            }
            last[line] = mask != 0 ? 0 : cube != &kAir ? kBlockVoxels - 1
                                                       : kCellVoxels - 1;
        }
        // To the nearest of the three sides at which it leaves that. (All bits of `byX` are set if
        // that is the one along x: without a branch it is worked out for all lines at once.)
        for (std::size_t line = 0; line < kLines; line++) {
            const int firstX = at[0][line] & ~last[line], firstY = at[1][line] & ~last[line], firstZ = at[2][line] & ~last[line];
            const int endX = firstX + ((last[line] + 1) & up[0][line]), endY = firstY + ((last[line] + 1) & up[1][line]), endZ = firstZ + ((last[line] + 1) & up[2][line]);
            const float toX = (static_cast<float>(endX) - from[0]) * per[0][line];
            const float toY = (static_cast<float>(endY) - from[1]) * per[1][line];
            const float toZ = (static_cast<float>(endZ) - from[2]) * per[2][line];
            const float side = std::min(toX, toY);
            const float to = std::min(side, toZ);
            const int byZ = -static_cast<int>(toZ < side);
            const int byX = -static_cast<int>(toX <= toY) & ~byZ;
            const int byY = ~(byX | byZ);
            auto within = [&](float place, int first) { return static_cast<int>(std::min(std::max(place, static_cast<float>(first)), static_cast<float>(first + last[line]))); };
            auto then = [](int over, int beyond, int inside) { return (over & beyond) | (~over & inside); };
            at[0][line] = then(byX, endX + ~up[0][line], within(from[0] + way[0][line] * to, firstX));
            at[1][line] = then(byY, endY + ~up[1][line], within(from[1] + way[1][line] * to, firstY));
            at[2][line] = then(byZ, endZ + ~up[2][line], within(from[2] + way[2][line] * to, firstZ));
            by[line] = (byY & 1) | (byZ & 2);
            far[line] = to;
        }
    }
}

}  // namespace lucerna
