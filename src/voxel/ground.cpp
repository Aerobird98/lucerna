#include "ground.hpp"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "parts.hpp"

namespace lucerna {

void Ground::lay(const Scene &scene) {
    if (scene.set != set_) {
        known_.clear();
        laid_ = 0;
        set_ = scene.set;
        changes_ = ~scene.changes;
    }
    if (std::exchange(changes_, scene.changes) == scene.changes) return;
    std::uint64_t all = 1;
    int wide = 0;
    int high = 0;
    std::vector<const Placed *> rests;
    for (std::size_t i = 0; i < std::min(scene.settled, scene.things.size()); i++) {
        const Placed &thing = scene.things[i];
        if (scene.models[place(thing.model)].moves()) continue;
        rests.push_back(&thing);
        all = mixed(mixed(mixed(all, paired(thing.model, thing.turn)), paired(thing.x, thing.y)), paired(thing.z, thing.dx * kCellVoxels * 2 + thing.dy));
        wide = std::max(wide, thing.x + 2);
        high = std::max(high, thing.y + 2);
    }
    if (std::exchange(laid_, all) == all) return;

    // What lies on every cell, or reaches on to it.
    Cells<std::vector<const Placed *>> lying{wide, high};
    for (const Placed *thing : rests) {
        const int left = thing->x + (thing->dx < 0 ? -1 : 0);
        const int top = thing->y + (thing->dy < 0 ? -1 : 0);
        for (Point at : lying.part(left, top, thing->dx == 0 ? 1 : 2, thing->dy == 0 ? 1 : 2)) lying.at(at).push_back(thing);
    }
    cells_ = {wide, high, nullptr};
    for (Point cell : cells_.area()) {
        const std::vector<const Placed *> &things = lying.at(cell);
        if (things.empty()) continue;
        std::uint64_t key = 1;
        auto left = [&](const Placed &thing) { return (thing.x - cell.x) * kCellVoxels + thing.dx; };
        auto top = [&](const Placed &thing) { return (thing.y - cell.y) * kCellVoxels + thing.dy; };
        for (const Placed *thing : things) key = mixed(mixed(mixed(key, paired(thing->model, thing->turn)), paired(left(*thing), top(*thing))), static_cast<std::uint32_t>(thing->z));
        std::unique_ptr<Rows> &rows = known_[key];
        if (!rows) {
            rows = std::make_unique<Rows>(place(kAll * kCellVoxels), 0U);
            for (const Placed *thing : things) {
                const Model &model = scene.models[place(thing->model)];
                // (What they close in is as much in the way.)
                Rows open = model.places(thing->turn);
                for (std::uint32_t &one : open) one = ~one;
                const Rows air = aired(open);
                for (int i = 0; i < static_cast<int>(air.size()); i++) {
                    const int y = top(*thing) + i % kCellVoxels;
                    const int z = thing->z + kDown + i / kCellVoxels;
                    if (y < 0 || y >= kCellVoxels || z < 0 || z >= kAll) continue;
                    const std::uint32_t solid = ~air[place(i)];
                    (*rows)[place(z * kCellVoxels + y)] |= left(*thing) >= 0 ? solid << left(*thing) : solid >> -left(*thing);
                }
            }
        }
        cells_.at(cell) = rows.get();
    }
}

// A row of a cell along x, as bits: what of it is in the way.
std::uint32_t Ground::row(int cellX, int y, int z) const {
    const Point cell{cellX, rounds(y, kCellVoxels)};
    if (z < -kDown || z >= kAll - kDown || !cells_.inside(cell) || cells_.at(cell) == nullptr) return 0;
    return (*cells_.at(cell))[place((z + kDown) * kCellVoxels + around(y, kCellVoxels))];
}

bool Ground::fits(int x, int y, int z, int wide, int high) const {
    for (int cell = rounds(x, kCellVoxels); cell * kCellVoxels < x + wide; cell++) {
        const int first = std::max(0, x - cell * kCellVoxels);
        const int last = std::min(kCellVoxels, x + wide - cell * kCellVoxels);
        const std::uint32_t over = ~0U >> (kCellVoxels - (last - first)) << first;
        for (int i = 0; i < wide * high; i++) {
            if ((row(cell, y + i % wide, z + i / wide) & over) != 0) return false;
        }
    }
    return true;
}

double Ground::free(const Place &from, const Place &to) const {
    std::array<int, 3> at{};
    std::array<double, 3> next{}, each{};
    std::array<int, 3> by{};
    for (std::size_t i = 0; i < 3; i++) {
        const double way = to[i] - from[i];
        at[i] = static_cast<int>(std::floor(from[i]));
        by[i] = way < 0 ? -1 : 1;
        // (A way along the grid never gets to its next voxel.)
        each[i] = way == 0 ? 2 : std::abs(1 / way);
        next[i] = way == 0 ? 2 : (at[i] + (way < 0 ? 0 : 1) - from[i]) / way;
    }
    for (double part = 0; part < 1;) {
        if ((row(rounds(at[0], kCellVoxels), at[1], at[2]) >> around(at[0], kCellVoxels) & 1U) != 0) return part;
        const std::size_t on = next[0] <= next[1] && next[0] <= next[2] ? 0 : next[1] <= next[2] ? 1
                                                                                                 : 2;
        part = next[on];
        next[on] += each[on];
        at[on] += by[on];
    }
    return 1;
}

}  // namespace lucerna
