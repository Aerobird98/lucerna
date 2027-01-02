#include "volume.hpp"

#include <algorithm>
#include <bit>
#include <utility>

#include "parts.hpp"
#include "tones.hpp"

namespace lucerna {

namespace {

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

// A mark lies on the ground of its cell, and lower than any ground on a pane of glass, which
// shows over a chasm or where nothing is known.
Placed paneOf(const Mark &mark) {
    Placed pane{-1, mark.x, mark.y, -kBlockVoxels, 0, 0, Look::kMemory};
    pane.tint = mark.color;
    return pane;
}
bool isPane(const Placed &thing) { return thing.model < 0; }

// The colour of a voxel of a thing, tinted if that is, and how the thing looks as more
// bits of its matter.
Paint worn(const Placed &thing, Paint paint) {
    if (thing.tint) {
        const Tone tone = tinted({paint.r, paint.g, paint.b}, *thing.tint);
        paint = {static_cast<std::uint8_t>(tone[0]), static_cast<std::uint8_t>(tone[1]), static_cast<std::uint8_t>(tone[2]), paint.matter};
    }
    paint.matter |= static_cast<std::uint8_t>(static_cast<int>(thing.look) << kLookShift);
    if (thing.z <= -kUnder) paint.matter |= kLies;
    return paint;
}

}  // namespace

const Volume::Cube Volume::kAir;

void Volume::Shape::take(const Model &model, int frame, int turn) {
    // (Over the highest there is one layer of air, if there is room.)
    int tall = 1;
    for (const Voxel &voxel : model.voxels(frame)) tall = std::max(tall, std::min(voxel.z + 2, kMostHigh));
    Rows open(static_cast<std::size_t>(tall) * kCellVoxels, ~0U);
    for (const Voxel &voxel : model.voxels(frame)) {
        const Voxel lies = turned(voxel, turn);
        const std::uint8_t matter = model.paint(lies.color).matter;
        if (!through(matter)) open[rowOf(lies)] &= ~(1U << lies.x);
        if (!model.holds(voxel)) continue;
        voxels.push_back(lies);
        if (matter == kGlass) clear = std::max<int>(clear.value_or(0), lies.z);
    }
    // What no air reaches is solid, though a file holds only the voxels that can be seen: of
    // a part it is so but where that is.
    body.solid = aired(open);
    const Rows part = turned(model.held(), turn);
    body.from = {kCellVoxels, kCellVoxels, tall};
    for (std::size_t i = 0; i < body.solid.size(); i++) {
        std::uint32_t &row = body.solid[i];
        row = ~row & (part.empty() ? ~0U : part[i]);
        if (row == 0) continue;
        const std::array<int, 3> first{std::countr_zero(row), static_cast<int>(i % kCellVoxels), static_cast<int>(i / kCellVoxels)};
        const std::array<int, 3> last{kCellVoxels - std::countl_zero(row), first[1] + 1, first[2] + 1};
        for (std::size_t j = 0; j < 3; j++) {
            body.from[j] = std::min(body.from[j], first[j]);
            body.to[j] = std::max(body.to[j], last[j]);
        }
    }
}

// Puts a thing where it stands on a cell, or reaches on to it, over what is there.
void Volume::put(const Lying &one, Point cell, Pile &pile) {
    const Placed &thing = *one.thing;
    const Rows &solid = one.shape->body.solid;
    const int left = (thing.x - cell.x) * kCellVoxels + thing.dx;
    const int top = (thing.y - cell.y) * kCellVoxels + thing.dy;
    const int foot = thing.z + kDown;
    auto cubeAt = [&](int z) -> Cube & {
        std::unique_ptr<Cube> &cube = pile.cubes[place(z / kCellVoxels)];
        if (!cube) cube = std::make_unique<Cube>();
        return *cube;
    };
    for (std::size_t i = 0; i < solid.size(); i++) {
        const int y = top + static_cast<int>(i % kCellVoxels);
        const int z = foot + static_cast<int>(i / kCellVoxels);
        if (solid[i] == 0 || y < 0 || y >= kCellVoxels || z < 0 || z >= kStories * kCellVoxels) continue;
        const std::uint32_t row = left >= 0 ? solid[i] << left : solid[i] >> -left;
        if (row == 0) continue;
        Cube &cube = cubeAt(z);
        for (int column = 0; column < kCellBlocks; column++) {
            cube.solid[place(blockOf(column * kBlockVoxels, y, z))] |= static_cast<std::uint64_t>(row >> column * kBlockVoxels & 15U) << bitOf(0, y, z);
        }
    }
}

bool Volume::fill(const Scene &scene, Point middle, long tick, Crew &crew) {
    fills_++;
    if (scene.set != set_) {
        known_.clear();
        shapes_.clear();
        std::fill(piles_.begin(), piles_.end(), nullptr);
        set_ = scene.set;
    }
    const Point corner{middle.x - kWide / 2, middle.y - kWide / 2};
    bool changed = std::exchange(corner_, corner) != corner;

    // All that is there, the panes under the rest.
    std::vector<Placed> panes;
    for (const Mark &mark : scene.marks) panes.push_back(paneOf(mark));
    std::vector<const Placed *> all;
    all.reserve(panes.size() + scene.things.size());
    for (const Placed &pane : panes) all.push_back(&pane);
    for (const Placed &thing : scene.things) all.push_back(&thing);
    auto modelOf = [&](const Placed &thing) -> const Model & { return isPane(thing) ? pane_ : scene.models[place(thing.model)]; };

    // The key of all that lies on every cell, and what casts a shade.
    casters_.clear();
    std::vector<std::uint64_t> keys(kCells, mixed(1, scene.set));
    std::vector<int> frames(all.size(), 0);
    // The shape of a thing at a frame: one that is not known yet is found before it is needed.
    struct Unknown {
        Shape *shape;
        const Placed *thing;
        int frame;
    };
    std::vector<Unknown> unknown;
    auto shape = [&](const Placed &thing, int frame) -> const Shape * {
        const auto [found, fresh] = shapes_.try_emplace(static_cast<std::uint64_t>(thing.model) << 20 | static_cast<std::uint64_t>(frame) << 3 | static_cast<std::uint64_t>(thing.turn));
        found->second.used = fills_;
        if (fresh) unknown.push_back({&found->second, &thing, frame});
        return &found->second;
    };
    auto each = [&](const Placed &thing, auto visit) {
        const Span columns = span(thing.x, thing.dx);
        const Span rows = span(thing.y, thing.dy);
        for (Point at : Area{columns.first - corner.x, rows.first - corner.y, columns.many, rows.many}) {
            if (inside(at)) visit(at, place(at.y * kWide + at.x));
        }
    };
    for (std::size_t i = 0; i < all.size(); i++) {
        const Placed &thing = *all[i];
        const long at = thing.look == Look::kMemory ? 0 : thing.still >= 0 ? thing.still
                                                                           : tick - thing.late;
        const Model &model = modelOf(thing);
        frames[i] = model.frameAt(at);
        std::uint64_t key = mixed(mixed(0, paired(thing.model + 1, frames[i])), paired(thing.z, thing.turn * 4 + static_cast<int>(thing.look)));
        key = told(mixed(key, paired(thing.stain, thing.stainTurn)), thing.tint);
        if (model.casts && thing.look != Look::kFelt && inside({thing.x - corner.x, thing.y - corner.y})) {
            const Place at{static_cast<double>(thing.x * kCellVoxels + thing.dx), static_cast<double>(thing.y * kCellVoxels + thing.dy), static_cast<double>(thing.z)};
            casters_.push_back({&shape(thing, frames[i])->body, {thing.x, thing.y}, at, mixed(mixed(key, paired(thing.x, thing.y)), paired(thing.dx, thing.dy))});
        }
        each(thing, [&](Point cell, std::size_t index) {
            keys[index] = mixed(mixed(keys[index], key), paired((thing.x - corner.x - cell.x) * kCellVoxels + thing.dx, (thing.y - corner.y - cell.y) * kCellVoxels + thing.dy));
        });
    }
    // What is not known yet is to be put together.
    struct Missing {
        Pile *pile;
        Point cell;
        std::vector<Lying> all;
    };
    std::vector<Missing> missing;
    std::vector<int> which;  // Which of these a cell is, from 1 on.
    for (Point at : Area{0, 0, kWide, kWide}) {
        const std::size_t index = place(at.y * kWide + at.x);
        auto [found, fresh] = known_.try_emplace(keys[index]);
        if (fresh) {
            found->second = std::make_unique<Pile>();
            found->second->key = keys[index];
            which.resize(kCells, 0);
            missing.push_back({found->second.get(), {at.x + corner.x, at.y + corner.y}, {}});
            which[index] = static_cast<int>(missing.size());
        }
        found->second->used = fills_;
        changed = changed || piles_[index] != found->second.get();
        piles_[index] = found->second.get();
    }
    for (std::size_t i = 0; !missing.empty() && i < all.size(); i++) {
        const Placed &thing = *all[i];
        each(thing, [&](Point, std::size_t index) {
            if (which[index] != 0) missing[place(which[index] - 1)].all.push_back({&thing, shape(thing, frames[i])});
        });
    }
    crew.share(static_cast<int>(unknown.size()), [&](int i) {
        const auto &[shape, thing, frame] = unknown[place(i)];
        shape->take(modelOf(*thing), frame, thing->turn);
    });
    crew.share(static_cast<int>(missing.size()), [&](int i) {
        const Missing &one = missing[place(i)];
        // The colours, as they come to lie over one another, and then those that are left.
        std::array<std::vector<Paint>, kStories> paints;
        for (const Lying &lies : one.all) {
            const Placed &thing = *lies.thing;
            const Shape &shape = *lies.shape;
            if (thing.look != Look::kFelt) put(lies, one.cell, *one.pile);
            auto show = [&](const Voxel &voxel, const Paint &paint) {
                const int x = (thing.x - one.cell.x) * kCellVoxels + thing.dx + voxel.x;
                const int y = (thing.y - one.cell.y) * kCellVoxels + thing.dy + voxel.y;
                const int z = thing.z + kDown + voxel.z;
                if (x < 0 || y < 0 || z < 0 || x >= kCellVoxels || y >= kCellVoxels || z >= kStories * kCellVoxels) return;
                const std::size_t story = place(z / kCellVoxels);
                std::unique_ptr<Cube> &cube = one.pile->cubes[story];
                if (!cube) cube = std::make_unique<Cube>();
                if (paints[story].empty()) paints[story].resize(static_cast<std::size_t>(kBlocks) * 64);
                const int block = blockOf(x, y, z);
                const int bit = bitOf(x, y, z);
                cube->shown[place(block)] |= std::uint64_t{1} << bit;
                paints[story][place(block * 64 + bit)] = worn(thing, paint);
                cube->clear = cube->clear || through(paint.matter);
            };
            const Model &model = modelOf(thing);
            for (const Voxel &voxel : shape.voxels) show(voxel, model.paint(voxel.color));
            if (thing.stain >= 0) {
                const Model &stain = scene.models[place(thing.stain)];
                for (const Voxel &voxel : stain.landed(thing.stainTurn, shape.body.solid)) show(voxel, stain.paint(voxel.color));
            }
            if (isPane(thing)) one.pile->mark = thing.tint;
            // (A pool can stand in another, and is the higher then. What falls into a water
            // or hangs over it has no bed, and what grows in it is lower.)
            std::optional<int> &water = one.pile->water;
            if (shape.clear && thing.z <= -kUnder && (!water || (shape.body.from[2] == 0 && *shape.clear + thing.z > *water))) water = *shape.clear + thing.z;
        }
        for (std::size_t story = 0; story < kStories; story++) {
            if (!one.pile->cubes[story]) continue;
            Cube &cube = *one.pile->cubes[story];
            for (std::size_t block = 0; block < place(kBlocks); block++) {
                cube.first[block] = static_cast<std::uint32_t>(cube.paints.size());
                for (std::uint64_t left = cube.shown[block]; left != 0; left &= left - 1) cube.paints.push_back(paints[story][block * 64 + place(std::countr_zero(left))]);
            }
        }
        // And how much of it keeps the light, from as far under the ground as that is asked for.
        Solid &solid = one.pile->solid;
        for (int layer = 0; layer < kLayers; layer++) {
            const int own = layer + (kDown - kUnder) / kBlockVoxels;
            const Cube *cube = one.pile->cubes[place(own / kCellBlocks)].get();
            if (cube == nullptr) continue;
            solid.layers = layer + 1;
            for (int spot = 0; spot < kFlat; spot++) {
                const std::uint64_t block = cube->solid[place(own % kCellBlocks * kFlat + spot)];
                solid.rows[place(layer * kCellBlocks + spot / kCellBlocks)][place(spot % kCellBlocks)] = static_cast<std::uint8_t>(std::popcount(block));
            }
        }
        solid.sum = summed(0, solid.rows);
    });
    if (changed) {
        for (std::size_t i = 0; i < cubes_.size(); i++) {
            const std::unique_ptr<Cube> &cube = piles_[i % kCells]->cubes[i / kCells];
            cubes_[i] = cube ? cube.get() : &kAir;
        }
        crew.share(kWide, [&](int row) {
            for (int column = 0; column < kWide; column++) {
                std::uint64_t key = 1;
                for (int i = 0; i < 9; i++) {
                    const Point at{column + i % 3 - 1, row + i / 3 - 1};
                    key = mixed(key, inside(at) ? piles_[place(at.y * kWide + at.x)]->key : 0);
                }
                if (std::exchange(about_[slot({column, row})], key) != key) widen({column, row});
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
        near_[slot(cell)][place(layer / kCellBlocks)][place(layer % kCellBlocks)] = bits;
    }
}

float Volume::clear(const std::array<float, 3> &from, const std::array<float, 3> &way, float most) const {
    constexpr float kLeast = 1e-6F;
    std::array<float, 3> d = way;
    std::array<int, 3> at{};
    constexpr std::array<int, 3> size{kWide * kCellVoxels, kWide * kCellVoxels, kStories * kCellVoxels};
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
        const auto &near = near_[slot({at[0] >> 5, at[1] >> 5})][place(at[2] >> 5)];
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
