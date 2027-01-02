// Light that goes from a lamp to a voxel in a straight line, and what stands in
// its way, voxel by voxel. Knows nothing of a scene or a picture.
#pragma once

#include <array>
#include <optional>
#include <utility>

#include "model.hpp"

namespace lucerna {

// A place by its x, its y and its height, in voxels, and all from one to another.
using Place = std::array<double, 3>;
struct Box {
    Place from, to;
    bool meets(const Box &other) const;
    // From which part of a way on, that begins at a place, it goes through this, and until
    // which: none that is more, if it never does.
    std::pair<double, double> crossed(const Place &start, const Place &way) const;
};

// A body in a cell: which of its voxels stop light, and the box that all of it is
// in, from the first of them each way to one after the last.
struct Body {
    Rows solid;
    std::array<int, 3> from{}, to{};
};

// Where in a box a body, whose cell begins at a place, can take the light of a lamp
// from anything, if at all: nothing beyond need be asked.
std::optional<Box> shades(const Body &body, const Place &at, const Place &lamp, const Box &box);

// Whether a body is in the way from one place to another, both from the corner of
// its cell.
bool stops(const Body &body, const Place &from, const Place &to);

}  // namespace lucerna
