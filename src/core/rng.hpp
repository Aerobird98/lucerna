// The random number generator of the `rl` module: seeded, and the same
// numbers on every system.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace lucerna {

// PCG32 (pcg-random.org): small, fast, and its whole state fits a string,
// so a game can save it.
class Rng {
   public:
    explicit Rng(std::uint64_t seed = 0, std::uint64_t stream = 0x5851f42d4c957f2dULL);

    std::uint32_t next();
    // A whole number from [low] to [high], both included, each as likely.
    std::int64_t between(std::int64_t low, std::int64_t high);
    // One from 0 up to but not including [size]: an item of a list so long.
    template <typename Size>
    Size below(Size size) { return static_cast<Size>(between(0, static_cast<std::int64_t>(size) - 1)); }
    // A number from 0 up to but not including 1.
    double unit();

    // 32 hex digits; restore() takes them back, false for anything else.
    std::string save() const;
    bool restore(std::string_view text);

   private:
    std::uint64_t state_ = 0;
    std::uint64_t increment_ = 1;
};

}  // namespace lucerna
