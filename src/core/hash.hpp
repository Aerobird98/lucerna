// FNV-1a (isthe.com/chongo/tech/comp/fnv): a sum of whatever is given it, the
// same on every system.
#pragma once

#include <cstdint>

namespace lucerna {

inline constexpr std::uint64_t kHashStart = 14695981039346656037ULL;
constexpr std::uint64_t hashed(std::uint64_t sum, std::uint64_t value) { return (sum ^ value) * 1099511628211ULL; }

}  // namespace lucerna
