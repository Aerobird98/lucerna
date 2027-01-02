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
#include <optional>
#include <unordered_map>
#include <vector>

#include "../core/crew.hpp"
#include "casts.hpp"
#include "scene.hpp"
#include "shades.hpp"

namespace lucerna {

// What shows where there is nothing, as deep in the earth.
inline constexpr Paint kNothing{5, 5, 10};

// How a thing looks (Look) is told by the bits from this one on of the matter of its voxels; and
// by the one before, that it lies in the ground. What that has of glass is water.
inline constexpr int kLookShift = 4;
inline constexpr std::uint8_t kLies = 8;
inline Look lookOf(const Paint &paint) { return static_cast<Look>(paint.matter >> kLookShift); }
inline bool isWater(const Paint &paint) { return (paint.matter & ~(~0U << kLookShift)) == (kGlass | kLies); }

class Volume {
   public:
    // It is a window on the level, so many cells wide each way: what is beyond is too far off
    // to be seen. All places are from the corner of that, and as high as in the level.
    static constexpr int kWide = 2 * kFarthest;
    static constexpr int kCells = kWide * kWide;
    // All that is on a cell of the level is a pile: so many cubes one over another, each as high
    // as a cell is wide, and the lowest of them on the earth. That goes on down as this cube is, and
    // is dark where there is nothing in it.
    static constexpr int kStories = 6;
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
        int top = 0;                                        // How many voxels of it there are up to the highest.
        Solid solid;                                        // How much of it keeps the light from above.
        std::optional<int> water;                           // How high the face of the water on it is over the ground,
        std::optional<Color> mark;                          // and the colour that it stands out in.
        std::uint64_t key = 0;
        std::uint64_t used = 0;  // By which change it last was.

        bool empty() const { return top == 0; }
    };
    // Where a line meets something: the voxel, and how far over the ground of its cell that is;
    // the side of it that it comes through, and how far off.
    struct Hit {
        int x = 0, y = 0, z = 0;
        int over = 0;
        int face = kTop;
        float far = 0;
        const Cube *cube = nullptr;
        int block = 0, bit = 0;
    };

    // All that stands in a scene at a tick is there, about the `middle`, a cell of the level.
    // (A pile is put together only if another lay there before, the Dirty Flag pattern, and
    // where the same lies on two cells, however high those are, it is one, the Flyweight
    // pattern.) True if anything of it changed.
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
    const Pile &pile(Point cell) const { return *piles_[index(cell)]; }
    const Cube *cube(Point cell, int story) const { return columns_[index(cell)].cubes[static_cast<std::size_t>(story)]; }
    // How high the ground of a cell is; of one beyond the window it is that of the lowest.
    int ground(Point cell) const { return (inside(cell) ? columns_[index(cell)].low : lowest_) + kEarth; }
    // From how low on light comes to what is on a cell, and to the earth under it: from the lowest
    // pile beside it on, for there is hardly a hole in the earth that lets it deeper.
    int foot(Point cell) const;
    // From how high on there is nothing but air over a cell, and over all of them.
    int top(Point cell) const { return columns_[index(cell)].low + columns_[index(cell)].top; }
    int highest() const { return highest_; }
    // Whether a voxel is solid, as the earth under a pile is.
    bool solid(int x, int y, int z) const;

    // Lines that are gone along side by side, so many as a processor can keep going at once:
    // a number for each of them.
    static constexpr std::size_t kLines = 8;
    using Ways = std::array<float, kLines>;
    // Goes along lines from one place each, from so far on as `least` says, one voxel after
    // another, but at once over empty blocks and cubes and over all that is on a cell: each voxel
    // that is shown is given to visit(line, hit), until that says to stop or the line leaves the
    // window.
    template <typename Visit>
    void along(const std::array<Ways, 3> &from, const std::array<Ways, 3> &ways, const Ways &least, Visit visit) const;

    // How far a line goes until anything that is shown is within a block of it, each way;
    // it may be asked from any place.
    float clear(const std::array<float, 3> &from, const std::array<float, 3> &way, float most) const;

   private:
    // A frame of a model, turned by so many quarters.
    struct Shape {
        std::vector<Voxel> voxels;  // Those of it that can be seen,
        Body body;                  // and what of it no air gets to;
        std::optional<int> clear;   // and how high the highest glass of it is.
        std::uint64_t used = 0;

        void take(const Model &model, int frame, int turn);
    };
    // A thing that reaches on to a cell, and the shape of it as it is now.
    struct Lying {
        const Placed *thing;
        const Shape *shape;
    };
    static const Cube kAir;   // What there is where nothing is,
    static const Cube kDark;  // and deep in the earth.
    // How high a place is that has nothing but air over it up to the sky.
    static constexpr int kSky = 1 << 20;
    // All that a line has to know of a pile, in one line of the cache: its cubes, how high the
    // lowest voxel of it is, and from how many over that on there is but air.
    struct alignas(64) Column {
        std::array<const Cube *, kStories> cubes{};
        int low = 0;
        int top = 0;
    };
    // The cube of a pile that a place so many voxels over its lowest is in, or so deep in the
    // earth under that, as far down as the earth of any is.
    const Cube *cubeAt(const Column &column, int high) const {
        if (high >= 0) return column.cubes[static_cast<std::size_t>(high >> 5)];
        return column.cubes[0] == &kAir || column.low + high < lowest_ ? &kDark : column.cubes[0];
    }
    // The blocks of a pile that have anything in them or beside them, a bit for each, layer by
    // layer, and from how many voxels over its lowest on none has.
    struct Near {
        std::array<std::array<std::uint64_t, kCellBlocks>, kStories> blocks{};
        int top = 0;
    };
    // Every place on a line is taken to be so far on: where it goes through an edge, a number
    // that is hardly off must not take it back, or it would go round and round there.
    static constexpr float kHair = 1.0F / 1024;
    static std::size_t index(Point cell) { return static_cast<std::size_t>(cell.y) * kWide + static_cast<std::size_t>(cell.x); }
    static void put(const Lying &one, Point cell, int low, Pile &pile);
    void widen(Point cell);

    Point corner_;
    std::vector<Column> columns_ = std::vector<Column>(kCells);
    int highest_ = 0;  // From how high on there is nothing but air in all of them,
    int lowest_ = 0;   // and how high the lowest of them begins.
    std::vector<Caster> casters_;
    std::vector<const Pile *> piles_ = std::vector<const Pile *>(kCells, nullptr);
    // By their slots: what is near each, and by which piles that is so.
    std::vector<Near> near_ = std::vector<Near>(kCells);
    std::vector<std::uint64_t> about_ = std::vector<std::uint64_t>(kCells, 0);
    std::unordered_map<std::uint64_t, std::unique_ptr<Pile>> known_;
    std::unordered_map<std::uint64_t, Shape> shapes_;
    const Model pane_ = Model::pane();  // What a mark lies on where there is no ground.
    std::uint64_t set_ = 0;
    std::uint64_t fills_ = 0;
};

inline const Paint &Volume::Cube::paint(int block, int bit) const {
    const std::uint64_t before = shown[static_cast<std::size_t>(block)] & ((std::uint64_t{1} << bit) - 1);
    return paints[first[static_cast<std::size_t>(block)] + static_cast<std::size_t>(std::popcount(before))];
}

inline bool Volume::solid(int x, int y, int z) const {
    const Point cell{x >> 5, y >> 5};
    if (!inside(cell)) return false;
    const Column &column = columns_[index(cell)];
    const int up = z - column.low;
    if (column.top == 0 || up >= column.top) return false;
    const int block = ((up >> 2 & 7) * 8 + (y >> 2 & 7)) * 8 + (x >> 2 & 7);
    return (cubeAt(column, up)->solid[static_cast<std::size_t>(block)] >> ((up & 3) * 16 + (y & 3) * 4 + (x & 3)) & 1) != 0;
}

template <typename Visit>
void Volume::along(const std::array<Ways, 3> &from, const std::array<Ways, 3> &ways, const Ways &least, Visit visit) const {
    static_assert(kCellVoxels == 32 && kBlockVoxels == 4);
    using Ints = std::array<int, kLines>;
    // (Here it is from the lowest voxel of all on that is counted, for no number to be below 0.)
    const std::array<int, 3> all{kWide * kCellVoxels, kWide * kCellVoxels, highest_ - lowest_};
    constexpr int kFace[3][2] = {{kToX, kFromX}, {kToY, kFromY}, {kTop, kBottom}};
    std::array<Ways, 3> begins = from, hence, way, per;
    for (float &high : begins[2]) high -= static_cast<float>(lowest_);
    std::array<Ints, 3> at, up;  // (All bits of `up` are set if it goes up that way.)
    Ways far = least;
    Ints by{};  // Which way the last step was.
    for (std::size_t i = 0; i < 3; i++) {
        for (std::size_t line = 0; line < kLines; line++) {
            // (A line along the grid is hardly off it, so that nothing has to be divided by 0.)
            constexpr float kLeast = 1e-6F;
            way[i][line] = std::abs(ways[i][line]) < kLeast ? kLeast : ways[i][line];
            per[i][line] = 1 / way[i][line];
            up[i][line] = way[i][line] > 0 ? ~0 : 0;
            hence[i][line] = begins[i][line] + (way[i][line] > 0 ? kHair : -kHair);
        }
    }
    // From outside it begins where it comes in.
    for (std::size_t i = 0; i < 3; i++) {
        for (std::size_t line = 0; line < kLines; line++) {
            if (begins[i][line] >= 0 && begins[i][line] <= static_cast<float>(all[i])) continue;
            const float in = (static_cast<float>(all[i] & ~up[i][line]) - begins[i][line]) * per[i][line];
            if (in <= far[line]) continue;
            far[line] = in;
            by[line] = static_cast<int>(i);
        }
    }
    std::array<bool, kLines> over{};
    std::size_t left = kLines;
    for (std::size_t i = 0; i < 3; i++) {
        for (std::size_t line = 0; line < kLines; line++) {
            const float place = hence[i][line] + way[i][line] * far[line];
            // (What is not to be gone along begins nowhere.)
            over[line] = over[line] || !(place >= -0.01F && place <= static_cast<float>(all[i]) + 0.01F);
            at[i][line] = over[line] ? 0 : static_cast<int>(std::clamp(place, 0.0F, static_cast<float>(all[i] - 1)));
        }
    }
    for (const bool one : over) left -= one ? 1 : 0;
    const Column *columns = columns_.data();
    while (left > 0) {
        // (How far it is to the last voxel of the block or the cube that there is nothing in, if so,
        // and from where to where that is high.)
        Ints size{}, foot{}, head{};
        for (std::size_t line = 0; line < kLines; line++) {
            if (over[line]) continue;
            auto ends = [&] {
                over[line] = true;
                left--;
            };
            const int x = at[0][line], y = at[1][line], z = at[2][line];
            const auto across = static_cast<unsigned>(x >> 5), down = static_cast<unsigned>(y >> 5);
            if (across >= static_cast<unsigned>(kWide) || down >= static_cast<unsigned>(kWide)) {
                ends();
                continue;
            }
            const Column &column = columns[static_cast<std::size_t>(down) * kWide + across];
            const int high = z + lowest_ - column.low;
            // (Where nothing lies there is no earth either.)
            if ((high < 0 && column.top == 0) || (z >= all[2] && up[2][line] != 0)) {
                ends();
                continue;
            }
            if (high >= column.top) {
                size[line] = kCellVoxels - 1;
                foot[line] = column.low - lowest_ + column.top;
                head[line] = kSky;
                continue;
            }
            const Cube *cube = cubeAt(column, high);
            const int block = ((high >> 2 & 7) * 8 + (y >> 2 & 7)) * 8 + (x >> 2 & 7);
            const int bit = (high & 3) * 16 + (y & 3) * 4 + (x & 3);
            const std::uint64_t mask = cube->shown[static_cast<std::size_t>(block)];
            if ((mask >> bit & 1) != 0) {
                // (It comes in by the side that looks back to where it is from.)
                const auto i = static_cast<std::size_t>(by[line]);
                if (visit(line, Hit{x, y, z + lowest_, high - kEarth, kFace[i][up[i][line] != 0 ? 1 : 0], far[line], cube, block, bit})) {
                    ends();
                    continue;
                }
            }
            size[line] = mask != 0 ? 0 : cube != &kAir ? kBlockVoxels - 1
                                                       : kCellVoxels - 1;
            foot[line] = z - (high & size[line]);
            head[line] = foot[line] + size[line] + 1;
        }
        // To the nearest of the three sides at which it leaves that. (All bits of `byX` are set if
        // that is the one along x: without a branch it is worked out for all lines at once.)
        for (std::size_t line = 0; line < kLines; line++) {
            const int firstX = at[0][line] & ~size[line], firstY = at[1][line] & ~size[line];
            const int endX = firstX + ((size[line] + 1) & up[0][line]), endY = firstY + ((size[line] + 1) & up[1][line]);
            const int endZ = (head[line] & up[2][line]) | (foot[line] & ~up[2][line]);
            const float toX = (static_cast<float>(endX) - begins[0][line]) * per[0][line];
            const float toY = (static_cast<float>(endY) - begins[1][line]) * per[1][line];
            const float toZ = (static_cast<float>(endZ) - begins[2][line]) * per[2][line];
            const float side = std::min(toX, toY);
            const float to = std::min(side, toZ);
            const int byZ = -static_cast<int>(toZ < side);
            const int byX = -static_cast<int>(toX <= toY) & ~byZ;
            const int byY = ~(byX | byZ);
            auto within = [&](std::size_t i, int first, int last) { return static_cast<int>(std::min(std::max(hence[i][line] + way[i][line] * to, static_cast<float>(first)), static_cast<float>(last))); };
            auto then = [](int over, int beyond, int inside) { return (over & beyond) | (~over & inside); };
            at[0][line] = then(byX, endX + ~up[0][line], within(0, firstX, firstX + size[line]));
            at[1][line] = then(byY, endY + ~up[1][line], within(1, firstY, firstY + size[line]));
            at[2][line] = then(byZ, endZ + ~up[2][line], within(2, foot[line], head[line] - 1));
            by[line] = (byY & 1) | (byZ & 2);
            far[line] = to;
        }
    }
}

}  // namespace lucerna
