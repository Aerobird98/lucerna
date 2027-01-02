// Noise: numbers by chance that run softly from place to place, over a plane without an
// end and the same on every system. It is Ken Perlin's, as he mended it in 2002
// (mrl.cs.nyu.edu/~perlin/paper445.pdf): at each corner of a grid the ground leans some way by
// chance, and between them the four slopes about a place go over into one another.
#pragma once

#include <cstdint>

namespace lucerna {

// That at a place, for a grid of squares 1 wide: from -1 to 1, and 0 at their corners.
double noise(std::uint64_t seed, double x, double y);

}  // namespace lucerna
