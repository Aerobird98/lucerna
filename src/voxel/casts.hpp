// What stands in the light of the lamps of a scene (scene.hpp): which bodies have to be
// asked if they take it from a voxel (rays.hpp), for whoever paints one.
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "../core/grid.hpp"
#include "rays.hpp"
#include "scene.hpp"

namespace lucerna {

// A body that casts a shade: the cell it is on; where that begins, as far as the body is
// beside it and over the ground, in voxels from the corner of the level; and the sum of it
// all.
struct Caster {
    const Body *body;
    Point cell;
    Place at;
    std::uint64_t key;
};

// One that stands before something, and where on that its shade can be.
struct Before {
    Caster one;
    Box part;
    // Whether it takes the light of the lamp from a place.
    bool takes(const Lamp &lamp, const Place &from) const;
};

class Casts {
   public:
    // All of these stand there, in the light of these lamps.
    Casts(const std::vector<Lamp> &lamps, const std::vector<Caster> &all);

    // What of it stands before something in a box, as one of the lamps shines.
    std::vector<Before> before(const Lamp &lamp, const Box &box) const;

   private:
    std::vector<std::pair<Lamp, std::vector<Before>>> lamps_;  // What is near each of them, but not right under it.
};

}  // namespace lucerna
