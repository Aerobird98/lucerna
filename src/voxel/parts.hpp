// What the parts of the painter (painter.hpp) share, a file for each subject:
// how a model comes to be a sprite (sprites.cpp), how light falls (shades.cpp) and
// what stands in it (casts.cpp), what water does (waters.cpp) and the picture of it
// all (painter.cpp).
#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "painter.hpp"

namespace lucerna {

// The way that each side of a voxel looks (Face).
inline constexpr int kToward[6][3] = {{0, 0, 1}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}, {0, -1, 0}, {-1, 0, 0}};

// A place in a list, worked out of whole numbers.
inline std::size_t place(int index) { return static_cast<std::size_t>(index); }

// What a sum comes to with one more number, so that either tells (FNV-1a, by words). It
// begins with 0: of two numbers that are no sums yet, others come to the same.
inline std::uint64_t mixed(std::uint64_t sum, std::uint64_t value) {
    sum = (sum ^ value) * 0x100000001b3U;
    return sum ^ (sum >> 29);
}

// Two whole numbers as one.
inline std::uint64_t paired(int one, int other) { return static_cast<std::uint64_t>(static_cast<std::uint32_t>(one)) << 32 | static_cast<std::uint32_t>(other); }

// What a sum comes to with all of these, arrays of plain numbers.
template <typename Numbers>
std::uint64_t summed(std::uint64_t sum, const Numbers &numbers) {
    for (const std::uint64_t word : std::bit_cast<std::array<std::uint64_t, sizeof(Numbers) / 8>>(numbers)) sum = mixed(sum, word);
    return sum;
}

inline int brightness(int r, int g, int b) { return (r * 77 + g * 151 + b * 28) >> 8; }

// Where a number is of so many that go round, below 0 too, and how often it went.
inline int around(int number, int many) { return ((number % many) + many) % many; }
inline int rounds(int number, int many) { return (number - around(number, many)) / many; }

// How many voxels over the ground lamps hang, and how far before a voxel their light is
// asked for.
inline constexpr double kHangs = 48;
inline constexpr double kBefore = 0.25;
// What a block has of a field of the level, which runs on between the middles
// of the four cells around it (shades.cpp).
std::array<double, 3> between(const Cells<std::array<float, 3>> &field, const Spot &first, int spot);

// How much water keeps of red, green and blue, 256 for all of it, is one number:
// each of them so many bits of it.
inline constexpr int kKept = 10;
inline std::uint32_t kept(std::uint32_t keeps, int channel) { return keeps >> (2 - channel) * kKept & ((1U << kKept) - 1); }
// How many voxels aside of a pixel at the most is what water mirrors there.
inline constexpr int kAside = 6;
// How many voxels under the face of a water, that is so high above the ground,
// what it mirrors is found, as that is drawn as the lowest water shows it; and from
// where on that is what is over such a water alone, 0 for all about as high as the
// ground, up to so many voxels.
constexpr int imageOf(int face) { return 2 * std::max(0, face + 2); }
inline constexpr int kNear = 4;
constexpr int ownOf(int under) { return under > kNear ? under : 0; }
// The step a ring is at, below 0 while none of it is there (waters.cpp).
int stepOf(const Ring &ring, long tick);

}  // namespace lucerna
