#include "volume.hpp"

#include <algorithm>
#include <bit>
#include <utility>

#include "parts.hpp"

namespace lucerna {

namespace {

constexpr int kFlat = kCellBlocks * kCellBlocks;
// How many fillings long what shows no more is kept, for when it does again.
constexpr std::uint64_t kLong = 200;

// The parts of a cell that something reaches on to which stands `beside` it by so
// many voxels: from the first cell on, and how many.
struct Span {
    int first, many;
};
Span span(int cell, int beside) {
    const int from = cell * kCellVoxels + beside;
    const int first = rounds(from, kCellVoxels);
    return {first, around(from, kCellVoxels) == 0 ? 1 : 2};
}

// Where a voxel is in its cube: its block and its bit in the mask of that.
int blockOf(int x, int y, int z) { return ((z >> 2 & 7) * 8 + (y >> 2 & 7)) * 8 + (x >> 2 & 7); }
int bitOf(int x, int y, int z) { return (z & 3) * 16 + (y & 3) * 4 + (x & 3); }

std::uint64_t told(std::uint64_t sum, std::optional<Color> tint) { return tint ? mixed(sum, 1U << 24 | static_cast<std::uint32_t>(tint->r << 16 | tint->g << 8 | tint->b)) : sum; }

// The colour of a voxel of a thing, tinted if that is, and how the thing looks as more
// bits of its matter.
Paint worn(const Placed &thing, Paint paint) {
    if (thing.tint) {
        // Two parts of the tint to one of its own, as bright as it was.
        const int tint[3] = {thing.tint->r, thing.tint->g, thing.tint->b};
        const int bright = brightness(paint.r, paint.g, paint.b);
        // (No brighter than leaves it its hue.)
        const int full = std::max({40, brightness(tint[0], tint[1], tint[2]), std::max({tint[0], tint[1], tint[2]}) * bright / 255});
        std::uint8_t *own[3] = {&paint.r, &paint.g, &paint.b};
        for (int c = 0; c < 3; c++) *own[c] = static_cast<std::uint8_t>((*own[c] + 2 * std::min(255, tint[c] * bright / full)) / 3);
    }
    paint.matter |= static_cast<std::uint8_t>(static_cast<int>(thing.look) << kLookShift);
    return paint;
}

}  // namespace

const Volume::Cube Volume::kAir;

const Volume::Shape &Volume::shape(const Model &model, int number, int frame, int turn) {
    auto [found, missing] = shapes_.try_emplace(static_cast<std::uint64_t>(number) << 20 | static_cast<std::uint64_t>(frame) << 3 | static_cast<std::uint64_t>(turn));
    Shape &shape = found->second;
    shape.used = fills_;
    if (!missing) return shape;
    // (Over the highest there is one layer of air, if there is room.)
    int tall = 1;
    for (const Voxel &voxel : model.voxels(frame)) tall = std::max(tall, std::min(voxel.z + 2, kMostHigh));
    Rows open(static_cast<std::size_t>(tall) * kCellVoxels, ~0U);
    Rows part(open.size(), 0);
    for (const Voxel &voxel : model.voxels(frame)) {
        const Voxel lies = turned(voxel, turn);
        const std::size_t row = static_cast<std::size_t>(lies.z) * kCellVoxels + lies.y;
        if (!through(model.paint(lies.color).matter)) open[row] &= ~(1U << lies.x);
        if (model.holds(voxel)) shape.voxels.push_back(lies);
    }
    // What no air reaches is solid, though a file holds only the voxels that can be seen.
    Rows &solid = shape.body.solid = aired(open);
    for (std::uint32_t &row : solid) row = ~row;
    // (Of a part it is so but where that is.)
    for (int z = 0; z < tall; z++) {
        for (int i = 0; i < kCellVoxels * kCellVoxels; i++) {
            const Voxel whole{static_cast<std::uint8_t>(i % kCellVoxels), static_cast<std::uint8_t>(i / kCellVoxels), static_cast<std::uint8_t>(z)};
            if (model.holds(whole)) {
                const Voxel lies = turned(whole, turn);
                part[static_cast<std::size_t>(lies.z) * kCellVoxels + lies.y] |= 1U << lies.x;
            }
        }
    }
    shape.body.from = {kCellVoxels, kCellVoxels, tall};
    for (std::size_t i = 0; i < part.size(); i++) {
        solid[i] &= part[i];
        if (solid[i] == 0) continue;
        const std::array<int, 3> first{std::countr_zero(solid[i]), static_cast<int>(i % kCellVoxels), static_cast<int>(i / kCellVoxels)};
        const std::array<int, 3> last{kCellVoxels - std::countl_zero(solid[i]), first[1] + 1, first[2] + 1};
        for (std::size_t j = 0; j < 3; j++) {
            shape.body.from[j] = std::min(shape.body.from[j], first[j]);
            shape.body.to[j] = std::max(shape.body.to[j], last[j]);
        }
    }
    return shape;
}

// Puts a thing where it stands on a cell, or reaches on to it, over what is there.
void Volume::put(const Lying &one, Point cell, Pile &pile) const {
    const Placed &thing = *one.thing;
    const Shape &shape = shapes_.at(static_cast<std::uint64_t>(thing.model) << 20 | static_cast<std::uint64_t>(one.frame) << 3 | static_cast<std::uint64_t>(thing.turn));
    const int left = (thing.x - cell.x) * kCellVoxels + thing.dx;
    const int top = (thing.y - cell.y) * kCellVoxels + thing.dy;
    const int foot = thing.z + kDown;
    auto cubeAt = [&](int z) -> Cube & {
        std::unique_ptr<Cube> &cube = pile.cubes[place(z / kCellVoxels)];
        if (!cube) cube = std::make_unique<Cube>();
        return *cube;
    };
    for (std::size_t i = 0; i < shape.body.solid.size(); i++) {
        const int y = top + static_cast<int>(i % kCellVoxels);
        const int z = foot + static_cast<int>(i / kCellVoxels);
        if (shape.body.solid[i] == 0 || y < 0 || y >= kCellVoxels || z < 0 || z >= kStories * kCellVoxels) continue;
        const std::uint32_t row = left >= 0 ? shape.body.solid[i] << left : shape.body.solid[i] >> -left;
        if (row == 0) continue;
        Cube &cube = cubeAt(z);
        for (int column = 0; column < kCellBlocks; column++) {
            cube.solid[place(blockOf(column * kBlockVoxels, y, z))] |= static_cast<std::uint64_t>(row >> column * kBlockVoxels & 15U) << bitOf(0, y, z);
        }
    }
}

bool Volume::fill(const Scene &scene, long tick, Crew &crew) {
    fills_++;
    if (scene.set != set_) {
        known_.clear();
        shapes_.clear();
        piles_.clear();
        set_ = scene.set;
    }
    int wide = scene.opaque.width();
    int high = scene.opaque.height();
    for (const Placed &thing : scene.things) {
        wide = std::max(wide, span(thing.x, thing.dx).first + span(thing.x, thing.dx).many);
        high = std::max(high, span(thing.y, thing.dy).first + span(thing.y, thing.dy).many);
    }
    bool changed = wide != width_ || high != height_;
    width_ = wide;
    height_ = high;
    const std::size_t cells = static_cast<std::size_t>(wide) * high;
    if (changed) piles_.clear();
    piles_.resize(cells, nullptr);
    cubes_.resize(cells * kStories, &kAir);

    // What lies on every cell, and the key of it all.
    casters_.clear();
    std::vector<std::vector<Lying>> lying(cells);
    std::vector<std::uint64_t> keys(cells, 0);
    for (const Placed &thing : scene.things) {
        const long at = thing.look == Look::kMemory ? 0 : thing.still >= 0 ? thing.still
                                                                           : tick - thing.late;
        const Model &model = scene.models[place(thing.model)];
        const Lying one{&thing, model.frameAt(at)};
        std::uint64_t key = mixed(mixed(0, paired(thing.model + 1, one.frame)), paired(thing.z, thing.turn * 4 + static_cast<int>(thing.look)));
        key = told(mixed(key, paired(thing.stain, thing.stainTurn)), thing.tint);
        if (model.casts && thing.look != Look::kFelt) {
            casters_.push_back({&shape(model, thing.model, one.frame, thing.turn).body, {static_cast<double>(thing.x * kCellVoxels + thing.dx), static_cast<double>(thing.y * kCellVoxels + thing.dy), static_cast<double>(thing.z + kDown)}});
        }
        const Span columns = span(thing.x, thing.dx);
        const Span rows = span(thing.y, thing.dy);
        for (Point at : Area{columns.first, rows.first, columns.many, rows.many}) {
            if (!inside(at)) continue;
            const std::size_t cell = static_cast<std::size_t>(at.y) * wide + at.x;
            lying[cell].push_back(one);
            keys[cell] = mixed(mixed(keys[cell], key), paired((thing.x - at.x) * kCellVoxels + thing.dx, (thing.y - at.y) * kCellVoxels + thing.dy));
        }
    }
    struct Missing {
        Pile *pile;
        Point cell;
        const std::vector<Lying> *all;
    };
    std::vector<Missing> missing;
    for (Point at : Area{0, 0, wide, high}) {
        const std::size_t cell = static_cast<std::size_t>(at.y) * wide + at.x;
        auto [found, fresh] = known_.try_emplace(keys[cell]);
        if (fresh) {
            found->second = std::make_unique<Pile>();
            found->second->key = keys[cell];
            missing.push_back({found->second.get(), at, &lying[cell]});
            for (const Lying &one : lying[cell]) shape(scene.models[place(one.thing->model)], one.thing->model, one.frame, one.thing->turn);
        }
        found->second->used = fills_;
        changed = changed || piles_[cell] != found->second.get();
        piles_[cell] = found->second.get();
    }
    crew.share(static_cast<int>(missing.size()), [&](int i) {
        const Missing &one = missing[place(i)];
        // The colours, as they come to lie over one another, and then those that are left.
        std::array<std::vector<Paint>, kStories> paints;
        for (const Lying &lies : *one.all) {
            put(lies, one.cell, *one.pile);
            const Placed &thing = *lies.thing;
            const Model &model = scene.models[place(thing.model)];
            const Shape &shape = shapes_.at(static_cast<std::uint64_t>(thing.model) << 20 | static_cast<std::uint64_t>(lies.frame) << 3 | static_cast<std::uint64_t>(thing.turn));
            for (const Voxel &voxel : shape.voxels) {
                const int x = (thing.x - one.cell.x) * kCellVoxels + thing.dx + voxel.x;
                const int y = (thing.y - one.cell.y) * kCellVoxels + thing.dy + voxel.y;
                const int z = thing.z + kDown + voxel.z;
                if (x < 0 || y < 0 || z < 0 || x >= kCellVoxels || y >= kCellVoxels || z >= kStories * kCellVoxels) continue;
                const std::size_t story = place(z / kCellVoxels);
                std::unique_ptr<Cube> &cube = one.pile->cubes[story];
                if (!cube) cube = std::make_unique<Cube>();
                if (paints[story].empty()) paints[story].resize(static_cast<std::size_t>(kBlocks) * 64);
                const int block = blockOf(x, y, z);
                const int bit = bitOf(x, y, z);
                cube->shown[place(block)] |= std::uint64_t{1} << bit;
                paints[story][place(block * 64 + bit)] = worn(thing, model.paint(voxel.color));
            }
        }
        for (std::size_t story = 0; story < kStories; story++) {
            if (!one.pile->cubes[story]) continue;
            Cube &cube = *one.pile->cubes[story];
            for (std::size_t block = 0; block < place(kBlocks); block++) {
                cube.first[block] = static_cast<std::uint32_t>(cube.paints.size());
                for (std::uint64_t left = cube.shown[block]; left != 0; left &= left - 1) cube.paints.push_back(paints[story][block * 64 + place(std::countr_zero(left))]);
            }
        }
    });
    for (int story = 0; story < kStories; story++) {
        for (std::size_t cell = 0; cell < cells; cell++) {
            const std::unique_ptr<Cube> &cube = piles_[cell]->cubes[place(story)];
            cubes_[cells * place(story) + cell] = cube ? cube.get() : &kAir;
        }
    }
    if (changed) {
        near_.resize(cubes_.size());
        about_.resize(cells, 0);
        crew.share(high, [&](int row) {
            for (int column = 0; column < wide; column++) {
                std::uint64_t key = 1;
                for (int i = 0; i < 9; i++) {
                    const Point at{column + i % 3 - 1, row + i / 3 - 1};
                    key = mixed(key, inside(at) ? pile(at).key : 0);
                }
                std::uint64_t &known = about_[static_cast<std::size_t>(row) * wide + column];
                if (std::exchange(known, key) != key) widen({column, row});
            }
        });
    }
    // What has not shown for long makes room.
    if (fills_ % (kLong / 4) == 0) {
        std::erase_if(known_, [&](const auto &one) { return one.second->used + kLong < fills_; });
        std::erase_if(shapes_, [&](const auto &one) { return one.second.used + kLong < fills_; });
    }
    return changed;
}

// Finds the blocks of a cell that have anything in them or beside them.
void Volume::widen(Point cell) {
    constexpr int kAll = kStories * kCellBlocks;
    // A row of blocks as bits, with one more at each end; rows and layers with one more too.
    std::array<std::array<std::uint32_t, kCellBlocks + 2>, kAll + 2> full{};
    for (int i = 0; i < 9; i++) {
        const Point at{cell.x + i % 3 - 1, cell.y + i / 3 - 1};
        if (!inside(at)) continue;
        for (int story = 0; story < kStories; story++) {
            const Cube *cube = this->cube(at.x, at.y, story);
            if (cube->empty()) continue;
            for (int block = 0; block < kBlocks; block++) {
                if (cube->shown[place(block)] == 0) continue;
                const int x = block % kCellBlocks + (at.x - cell.x) * kCellBlocks + 1;
                const int y = block / kCellBlocks % kCellBlocks + (at.y - cell.y) * kCellBlocks + 1;
                if (x < 0 || y < 0 || x > kCellBlocks + 1 || y > kCellBlocks + 1) continue;
                full[place(story * kCellBlocks + block / kFlat + 1)][place(y)] |= 1U << x;
            }
        }
    }
    for (int layer = 0; layer < kAll; layer++) {
        std::uint64_t bits = 0;
        for (int y = 0; y < kCellBlocks; y++) {
            std::uint32_t row = 0;
            for (int i = 0; i < 9; i++) row |= full[place(layer + i / 3)][place(y + i % 3)];
            row = (row | row << 1 | row >> 1) >> 1 & 0xffU;
            bits |= static_cast<std::uint64_t>(row) << y * kCellBlocks;
        }
        near_[(place(layer / kCellBlocks) * place(height_) + place(cell.y)) * place(width_) + place(cell.x)][place(layer % kCellBlocks)] = bits;
    }
}

float Volume::clear(const std::array<float, 3> &from, const std::array<float, 3> &way, float most) const {
    constexpr float kLeast = 1e-6F;
    std::array<float, 3> d = way;
    std::array<int, 3> at{};
    const std::array<int, 3> size{width_ * kCellVoxels, height_ * kCellVoxels, kStories * kCellVoxels};
    for (std::size_t i = 0; i < 3; i++) {
        if (std::abs(d[i]) < kLeast) d[i] = kLeast;
        // (From outside nothing is said.)
        if (from[i] < 0 || from[i] >= static_cast<float>(size[i])) return 0;
        at[i] = static_cast<int>(from[i]);
    }
    for (float far = 0; far < most;) {
        for (std::size_t i = 0; i < 3; i++) {
            if (at[i] < 0 || at[i] >= size[i]) return most;
        }
        const auto &near = near_[(place(at[2] >> 5) * place(height_) + place(at[1] >> 5)) * place(width_) + place(at[0] >> 5)];
        int over = 5;
        for (std::uint64_t layer : near) over = layer != 0 ? 2 : over;
        if ((near[place(at[2] >> 2 & 7)] >> ((at[1] >> 2 & 7) * 8 + (at[0] >> 2 & 7)) & 1) != 0) return far;
        float least = most;
        std::size_t by = 3;
        for (std::size_t i = 0; i < 3; i++) {
            const int end = ((at[i] >> over) + (d[i] > 0 ? 1 : 0)) << over;
            const float to = (static_cast<float>(end) - from[i]) / d[i];
            if (to < least) {
                least = to;
                by = i;
            }
        }
        if (by == 3) return most;
        far = least;
        for (std::size_t i = 0; i < 3; i++) {
            const int first = at[i] >> over << over;
            at[i] = i == by ? (d[i] > 0 ? first + (1 << over) : first - 1) : std::clamp(static_cast<int>(from[i] + d[i] * far), first, first + (1 << over) - 1);
        }
    }
    return most;
}

}  // namespace lucerna
