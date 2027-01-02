// What can be seen from a cell, and how light falls.
#pragma once

#include <algorithm>
#include <vector>

#include "cells.hpp"
#include "color.hpp"

namespace lucerna {

// What can be seen from [from] within [radius] (a circle): 1 for a seen
// cell, 0 for the rest. A cell of [opaque] other than 0 is a wall: it blocks
// the view, and is seen where the open cell along it is, a corner with the
// two walls that meet there. Symmetric shadowcasting
// (albertford.com/shadowcasting): if A sees B, B sees A.
Field fieldOfView(const Field &opaque, Point from, int radius);
// The same, but in the dark only as far as [darkvision] (a circle, as
// [radius] is): an open cell farther away is seen only when its
// [brightness] (see lighting) is at least [least].
Field fieldOfView(const Field &opaque, Point from, int radius, const Field &brightness, double least,
                  double darkvision);

// A light: a colour that shines from a cell as far as [radius], at full in
// the middle and fading towards the edge, and that what blocks the view
// stops.
struct Light {
    Point at;
    double radius = 0;
    Color color;

    // How strong it is so many cells from there: it fades with the square of the
    // distance, so that the middle of its circle is bright and its edge still lit a
    // little, and is nothing a cell beyond that.
    double strength(double far) const { return std::max(0.0, 1 - (far / (radius + 1)) * (far / (radius + 1))); }

    friend bool operator==(const Light &, const Light &) = default;
};
// How much light falls on every cell, in each colour. 1 is a colour at full,
// as a white light gives in its middle; more lights may make more.
// brightness is the most of the three.
struct Lighting {
    Field red, green, blue;
    Field brightness{0, 0};
};
// The lights added up on top of [ambient]: a colour that is everywhere, or
// the light of others on the same map.
Lighting lighting(const Field &opaque, const std::vector<Light> &lights, Color ambient = kBlack);
Lighting lighting(const Field &opaque, const std::vector<Light> &lights, Lighting ambient);

}  // namespace lucerna
