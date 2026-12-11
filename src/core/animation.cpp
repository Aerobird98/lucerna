#include "animation.hpp"

#include <cmath>
#include <cstdint>

namespace lucerna {

void Animations::set(char32_t first, Animation animation) {
    if (animation.frames <= 1 || !(animation.seconds > 0)) {
        animations_.erase(first);
    } else {
        animations_[first] = animation;
    }
}

char32_t Animations::frame(char32_t glyph, int x, int y, double time) const {
    auto found = animations_.find(glyph);
    if (found == animations_.end()) return glyph;
    const Animation &animation = found->second;
    auto step = static_cast<std::int64_t>(std::floor(time / animation.seconds));
    if (animation.scatter) {
        // A hash of the cell, so that neighbours differ.
        auto h = static_cast<std::uint32_t>(x) * 73856093u ^ static_cast<std::uint32_t>(y) * 19349663u;
        step += h % 97u;
    }
    auto frames = static_cast<std::int64_t>(animation.frames);
    return glyph + static_cast<char32_t>(((step % frames) + frames) % frames);
}

}  // namespace lucerna
