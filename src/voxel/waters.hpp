// What water does to what is seen in it, the same whoever paints it (painter.hpp,
// tracer.hpp): it keeps some of every colour of what is under it, its face mirrors what
// stands about, and rings run out on that.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "scene.hpp"
#include "shades.hpp"

namespace lucerna {

// How much of each colour the water on a cell lets through, on every block of that (kept,
// parts.hpp): never 0.
using Keeps = std::array<std::uint32_t, kFlat>;
Keeps keeps(const Scene &scene, const Spot &first);

// A ring on the water as it is now: its middle and how far from there it has
// run, in voxels, how far behind that the water is stirred, how bright it is
// and to which side the most, into how many parts it falls, which of them are
// missing, 0 for none, else one of so many, and how high that water is.
struct Swell {
    double x, y, front, stirs;
    double crest, toX, toY;
    int parts, gaps, face;
    std::uint64_t sum;
};
// A ring at a step of it (stepOf), on a water whose face is so high.
Swell swell(const Scene &scene, const Ring &ring, int step, int face);

// The face of the water at a voxel: how many halves of one aside is what it mirrors, toward x
// and as many from y; and how much of the light there, of 256, a ring throws back, and what
// light that is.
struct Wave {
    int aside = 0;
    int crest = 0;
    std::array<std::uint16_t, 3> light{};
};
Wave waveAt(int x, int y, int z, const std::vector<const Swell *> &swells);

// The colour of water, its own there and what it keeps, before what is behind it so many voxels
// under its face; and so much of an image, of 256, is mirrored in that.
std::uint32_t drowned(std::uint32_t behind, std::uint32_t deep, std::uint32_t own, std::uint32_t keeps, const Wave &wave, std::uint32_t image, std::uint32_t mirrored);

}  // namespace lucerna
