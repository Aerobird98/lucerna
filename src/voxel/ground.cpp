#include "ground.hpp"

#include <algorithm>
#include <cmath>

#include "parts.hpp"

namespace lucerna {

std::uint32_t Ground::Pile::row(int y, int z) const {
    const int at = (z - foot) * kCellVoxels + y;
    if (z < -kEarth) return rows.empty() ? 0 : ~0U;
    return at < 0 || at >= static_cast<int>(rows.size()) ? 0 : rows[place(at)];
}

const Ground::Pile &Ground::pile(const Scene &scene, Point cell) {
    static const Pile kAir;
    if (!scene.piles.inside(cell)) return kAir;
    const std::vector<Placed> &things = scene.piles.at(cell);
    std::uint64_t key = 0;
    for (const Placed &thing : things) key = mixed(mixed(key, paired(thing.model, thing.turn)), static_cast<std::uint32_t>(thing.z));
    const auto [found, missing] = known_.try_emplace(key);
    Pile &pile = found->second;
    if (!missing) return pile;
    // From the earth to the highest that shows, and then only from the first to the last that
    // anything is in.
    Rows all(static_cast<std::size_t>(3 * kMostHigh) * kCellVoxels, 0);
    for (const Placed &thing : things) {
        const Model &model = scene.models[place(thing.model)];
        if (model.moves()) continue;
        // (What it closes in is as much in the way.)
        Rows open = model.places(thing.turn);
        for (std::uint32_t &row : open) row = ~row;
        const Rows air = aired(open);
        const int foot = (thing.z + kEarth) * kCellVoxels;
        for (std::size_t i = place(std::max(0, -foot)); i < air.size() && foot + static_cast<int>(i) < static_cast<int>(all.size()); i++) all[place(foot) + i] |= ~air[i];
    }
    auto full = [](std::uint32_t row) { return row != 0; };
    const auto first = std::find_if(all.begin(), all.end(), full) - all.begin();
    const auto last = std::find_if(all.rbegin(), all.rend() - first, full).base();
    pile.foot = static_cast<int>(first / kCellVoxels) - kEarth;
    pile.rows.assign(all.begin() + first / kCellVoxels * kCellVoxels, last);
    return pile;
}

bool Ground::fits(const Scene &scene, const std::array<int, 3> &at, int wide, int high) {
    const auto [x, y, z] = at;
    for (int row = rounds(y, kCellVoxels); row * kCellVoxels < y + wide; row++) {
        for (int column = rounds(x, kCellVoxels); column * kCellVoxels < x + wide; column++) {
            const Pile &pile = this->pile(scene, {column, row});
            const int foot = z - scene.high({column, row});
            const int left = std::max(0, x - column * kCellVoxels);
            const int right = std::min(kCellVoxels, x + wide - column * kCellVoxels);
            const std::uint32_t over = ~0U >> (kCellVoxels - (right - left)) << left;
            for (int layer = foot; layer < foot + high; layer++) {
                for (int line = std::max(0, y - row * kCellVoxels); line < std::min(kCellVoxels, y + wide - row * kCellVoxels); line++) {
                    if ((pile.row(line, layer) & over) != 0) return false;
                }
            }
        }
    }
    return true;
}

double Ground::free(const Scene &scene, const Place &from, const Place &to) {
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
    Point cell;
    int ground = 0;
    const Pile *pile = nullptr;
    for (double part = 0; part < 1;) {
        const Point on{rounds(at[0], kCellVoxels), rounds(at[1], kCellVoxels)};
        if (pile == nullptr || on != cell) {
            pile = &this->pile(scene, cell = on);
            ground = scene.high(cell);
        }
        if ((pile->row(around(at[1], kCellVoxels), at[2] - ground) >> around(at[0], kCellVoxels) & 1U) != 0) return part;
        const std::size_t nearest = next[0] <= next[1] && next[0] <= next[2] ? 0 : next[1] <= next[2] ? 1
                                                                                                      : 2;
        part = next[nearest];
        next[nearest] += each[nearest];
        at[nearest] += by[nearest];
    }
    return 1;
}

}  // namespace lucerna
