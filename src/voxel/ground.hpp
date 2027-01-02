// What is in the way of a line: the voxels of all that lies on a level (scene.hpp) and
// rests. Knows nothing of a picture.
#pragma once

#include <cstdint>
#include <unordered_map>

#include "rays.hpp"
#include "scene.hpp"

namespace lucerna {

class Ground {
   public:
    // How much of a line from one place of the level to another is in the air, in voxels from
    // the corner of that and a height of 0, until it meets something: 1 for all of it.
    double free(const Scene &scene, const Place &from, const Place &to);

   private:
    // All on a cell that is in the way, but what moves (grass, water, a flame): its first
    // layer, so many voxels over the ground there, and the rows of that one and those over it.
    struct Pile {
        int foot = 0;
        Rows rows;
        // A row along x, as bits.
        std::uint32_t row(int y, int z) const;
    };
    const Pile &pile(const Scene &scene, Point cell);

    // It is found once for all cells on which the same lies (the Flyweight pattern).
    std::unordered_map<std::uint64_t, Pile> known_;
};

}  // namespace lucerna
