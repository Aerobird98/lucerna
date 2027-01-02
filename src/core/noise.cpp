#include "noise.hpp"

#include <cmath>

#include "splitmix.hpp"

namespace lucerna {

double noise(std::uint64_t seed, double x, double y) {
    const double left = std::floor(x), top = std::floor(y);
    const double right = x - left, down = y - top;
    // How high it is at the place by the slope of one corner.
    auto by = [&](double across, double along) {
        // (One after the other, so that no corner goes with those beside it.)
        const auto bits = [](double at) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(at)); };
        const std::uint64_t all = SplitMix{SplitMix{seed + bits(left + across)}.next() + bits(top + along)}.next();
        const auto lean = [](std::uint64_t some) { return static_cast<double>(static_cast<std::int32_t>(static_cast<std::uint32_t>(some))) / 2147483648.0; };
        return lean(all >> 32) * (right - across) + lean(all) * (down - along);
    };
    const auto soft = [](double at) { return at * at * at * (at * (at * 6 - 15) + 10); };
    const auto between = [](double one, double other, double at) { return one + (other - one) * at; };
    return between(between(by(0, 0), by(1, 0), soft(right)), between(by(0, 1), by(1, 1), soft(right)), soft(down));
}

}  // namespace lucerna
