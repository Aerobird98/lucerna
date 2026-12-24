// SplitMix64: a stream of numbers out of one seed, every one from the one
// before, for the seeds the engine hands out.
#pragma once

#include <cstdint>

namespace lucerna {

struct SplitMix {
    std::uint64_t state = 0;

    std::uint64_t next() {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
};

}  // namespace lucerna
