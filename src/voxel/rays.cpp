#include "rays.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace lucerna {

bool Box::meets(const Box &other) const {
    for (std::size_t i = 0; i < 3; i++) {
        if (to[i] < other.from[i] || from[i] > other.to[i]) return false;
    }
    return true;
}

// (Seen from the lamp, what a box hides is the box again, so many times as far and
// as large, from 1 on: for all such numbers for which the two meet along each of
// the three ways.)
std::optional<Box> shades(const Body &body, const Place &at, const Place &lamp, const Box &box) {
    double least = 1;
    double most = std::numeric_limits<double>::infinity();
    // Keeps the numbers that times `one` come to no more than `end`.
    auto within = [&](double one, double end) {
        if (one > 0) {
            most = std::min(most, end / one);
        } else if (one < 0) {
            least = std::max(least, end / one);
        } else if (end < 0) {
            most = 0;
        }
    };
    for (std::size_t i = 0; i < 3; i++) {
        within(at[i] + body.from[i] - lamp[i], box.to[i] - lamp[i]);
        within(lamp[i] - at[i] - body.to[i], lamp[i] - box.from[i]);
    }
    if (least > most) return std::nullopt;
    Box part = box;
    for (std::size_t i = 0; i < 3; i++) {
        const double from = at[i] + body.from[i] - lamp[i];
        const double to = at[i] + body.to[i] - lamp[i];
        part.from[i] = std::max(box.from[i], lamp[i] + std::min(from * least, from * most));
        part.to[i] = std::min(box.to[i], lamp[i] + std::max(to * least, to * most));
    }
    return part;
}

bool stops(const Body &body, const Place &from, const Place &to) {
    // From which part of the way on it is in the box, and until which.
    double part = 0;
    double last = 1;
    Place way{};
    for (std::size_t i = 0; i < 3; i++) {
        way[i] = to[i] - from[i];
        if (way[i] == 0) {
            if (from[i] < body.from[i] || from[i] >= body.to[i]) return false;
            continue;
        }
        const double one = (body.from[i] - from[i]) / way[i];
        const double other = (body.to[i] - from[i]) / way[i];
        part = std::max(part, std::min(one, other));
        last = std::min(last, std::max(one, other));
    }
    if (part >= last) return false;
    // There it goes from row to row, over the next one of y or of the height, and
    // of each it is over so many voxels at once.
    struct Step {
        int at, by;
        double next, each;
    };
    auto step = [&](std::size_t i) {
        const int at = std::clamp(static_cast<int>(std::floor(from[i] + way[i] * part)), body.from[i], body.to[i] - 1);
        const double never = std::numeric_limits<double>::infinity();
        if (way[i] == 0) return Step{at, 0, never, never};
        return Step{at, way[i] < 0 ? -1 : 1, (at + (way[i] < 0 ? 0 : 1) - from[i]) / way[i], std::abs(1 / way[i])};
    };
    Step row = step(1);
    Step layer = step(2);
    auto column = [&](double at) { return std::clamp(static_cast<int>(std::floor(from[0] + way[0] * at)), 0, kCellVoxels - 1); };
    for (int x = column(part);;) {
        const double next = std::min({row.next, layer.next, last});
        const int then = column(next);
        const std::uint32_t over = (2U << std::max(x, then)) - (1U << std::min(x, then));
        const int at = layer.at * kCellVoxels + row.at;
        if ((body.solid[static_cast<std::size_t>(at)] & over) != 0) return true;
        if (next >= last) return false;
        Step &on = row.next <= layer.next ? row : layer;
        const std::size_t i = row.next <= layer.next ? 1 : 2;
        on.at += on.by;
        on.next += on.each;
        if (on.at < body.from[i] || on.at >= body.to[i]) return false;
        x = then;
    }
}

}  // namespace lucerna
