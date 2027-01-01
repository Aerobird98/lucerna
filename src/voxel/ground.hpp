// What a body does not go through: the voxels of all that rests and is settled in a
// scene (scene.hpp), on one grid. For whoever moves by voxels, not by cells. Knows
// nothing of a picture.
#pragma once

#include <cstdint>
#include <memory>
#include <unordered_map>

#include "rays.hpp"
#include "scene.hpp"

namespace lucerna {

class Ground {
   public:
    // All that is settled in a scene is there, but what moves (grass, water, a flame):
    // worked out again only when that is another (the Dirty Flag pattern), and once for
    // all cells on which the same lies (the Flyweight pattern).
    void lay(const Scene &scene);

    // Whether a body fits in there, all of it in the air: so many voxels wide each way and
    // so many high, the first of them at this place, from the corner of the level and the
    // ground.
    bool fits(int x, int y, int z, int wide, int high) const;
    // How much of a line from one place to another is in the air, until it meets
    // something: 1 for all of it.
    double free(const Place &from, const Place &to) const;

   private:
    // It reaches from so many voxels under the ground to so many over it.
    static constexpr int kDown = kMostHigh;
    static constexpr int kAll = 3 * kMostHigh;

    std::uint32_t row(int cellX, int y, int z) const;

    Cells<const Rows *> cells_{0, 0};
    std::unordered_map<std::uint64_t, std::unique_ptr<Rows>> known_;
    std::uint64_t set_ = 0;
    std::uint64_t changes_ = ~std::uint64_t{0};
    std::uint64_t laid_ = 0;  // The sum of all that lies there.
};

}  // namespace lucerna
