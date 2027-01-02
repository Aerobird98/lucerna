// What a body does not go through: the voxels of all that lies on a level (scene.hpp)
// and rests. For whoever moves by voxels, not by cells. Knows nothing of a picture.
#pragma once

#include <cstdint>
#include <unordered_map>

#include "rays.hpp"
#include "scene.hpp"

namespace lucerna {

class Ground {
   public:
    // Whether a body fits in on the level of a scene, all of it in the air: so many voxels
    // wide each way and so many high, the first of them at this place, from the corner of
    // the level and a height of 0.
    bool fits(const Scene &scene, const std::array<int, 3> &at, int wide, int high);
    // How much of a line from one place there to another is in the air, until it meets
    // something: 1 for all of it.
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
