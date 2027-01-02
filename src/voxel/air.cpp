#include "air.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "parts.hpp"
#include "tones.hpp"

namespace lucerna {

namespace {

using Hue = std::array<double, 3>;  // How much of red, green and blue,
using Way = std::array<double, 3>;  // and where to, a voxel long.

// How much of each colour the air overhead throws aside, how much of it ozone keeps, and how
// much the haze throws aside of all of them, and how little that is off its way.
constexpr Hue kBlue{0.0464, 0.1085, 0.2648};
constexpr Hue kOzone{0.0098, 0.0282, 0.0013};
constexpr double kHaze = 0.006;
constexpr double kAhead = 0.86;
// How much of the light of the sky is thrown aside once more, and of that on the ground back.
constexpr double kAgain = 0.35;
constexpr double kBack = 0.25;
// As bright are the moon and a lamp, where the sun is 1, and this much light is there at night
// without any of them.
constexpr double kMoonlight = 3e-6;
constexpr double kLamplight = 3e-5;
constexpr Hue kAirglow{5e-8, 7e-8, 1e-7};
// An eye gets used to the light but for so much of it: it sees that the night is dark.
constexpr double kUsed = 0.74;
// How bright the sky and the ground show then, and how flat.
constexpr double kSky = 1.3, kSkyFlat = 1.7;
constexpr double kGround = 1.05, kGroundFlat = 2.2;
// What little light there is at night shows blue, all of it at the least of these and none at the most.
constexpr Hue kNight{0.72, 0.95, 1.35};
constexpr double kDarkest = 3e-6, kDusk = 3e-3;
// How far the sky leans: so far from right overhead the sun is at noon.
constexpr double kLean = 0.5;
// How far off half of it has faded, in voxels.
constexpr double kHalf = 520;
// How bright the sun, the moon and what is dark on that show, and the fainter half of the stars;
// how many of these there are; and how wide the sun and the moon are from the middle to the edge.
constexpr std::array<double, 3> kBodies{30, 2.2e-4, 9e-5};
constexpr double kStar = 5.5e-6;
constexpr int kStars = 1500;
constexpr double kDisc = 1.0 / 16;
// The seas of the moon, each a round: how far it is to the right and up, and how wide, where the moon is 1.
constexpr double kSeas[][3] = {{-0.3, 0.42, 0.32}, {-0.62, 0.05, 0.26}, {0.3, 0.3, 0.26}, {0.58, 0, 0.22}, {-0.25, -0.35, 0.2}};

// How many times as much air there is along a way as overhead, by the sine of how high
// that goes (Kasten and Young).
double mass(double up) {
    const double high = std::asin(std::clamp(up, 0.0, 1.0)) * 180 / std::numbers::pi;
    return 1 / (std::max(up, 0.0) + 0.50572 * std::pow(high + 6.07995, -1.6364));
}

// A light in the sky: where it is, the air its light comes through to here, and what of that is
// left.
struct Source {
    Way at;
    Hue left;
    double high, through;  // (The first of these in degrees.)

    explicit Source(const Way &at, double bright) : at(at), high(std::asin(at[2]) * 180 / std::numbers::pi), through(mass(at[2])) {
        for (std::size_t c = 0; c < 3; c++) left[c] = bright * std::exp(-kOzone[c] * std::min(through, 12.0));
    }
    // What of it comes here straight, while it is over the edge.
    Hue straight() const {
        Hue light;
        for (std::size_t c = 0; c < 3; c++) light[c] = left[c] * std::exp(-(kBlue[c] + kHaze) * through) * std::clamp(high / 3, 0.0, 1.0);
        return light;
    }
    // What the air throws aside of it along a way: so high that goes, and so near it is to this.
    Hue aside(double up, double near) const {
        double along = mass(up);
        if (std::abs(along - through) < 1e-3) along = through + 1e-3;
        const double air = 0.75 * (1 + near * near);
        const double haze = (1 - kAhead * kAhead) / std::pow(1 + kAhead * kAhead - 2 * kAhead * near, 1.5);
        // (From under the edge of the world it still lights the air high over that for a while, but
        // the less, the lower and the farther from it one looks: there the edge is another.)
        const double there = std::exp(0.8 * std::min(0.0, high + 0.08 * std::min(0.0, near) / (up + 0.05)));
        Hue light;
        for (std::size_t c = 0; c < 3; c++) {
            const double all = kBlue[c] + kHaze;
            light[c] = there * left[c] * (kBlue[c] * air + kHaze * haze) / all * along / (along - through) * (std::exp(-all * through) - std::exp(-all * along));
        }
        return light;
    }
};

// Numbers from 0 to 1, as if thrown (the last steps of SplitMix64).
double thrown(int which, std::uint64_t number) {
    std::uint64_t all = (static_cast<std::uint64_t>(which) * 3 + number + 1) * 0x9e3779b97f4a7c15U;
    all = (all ^ all >> 30) * 0xbf58476d1ce4e5b9U;
    all = (all ^ all >> 27) * 0x94d049bb133111ebU;
    return static_cast<double>((all ^ all >> 31) >> 11) * 0x1p-53;
}

template <typename Number>
Number dot(const std::array<Number, 3> &one, const std::array<Number, 3> &other) { return one[0] * other[0] + one[1] * other[1] + one[2] * other[2]; }

}  // namespace

Air::Square::Square(const std::array<float, 3> &way) : side(std::abs(way[1]) > std::abs(way[0]) ? 1 : 0) {
    if (std::abs(way[2]) > std::abs(way[side])) side = 2;
    const float most = std::abs(way[side]);
    for (std::size_t i = 0; i < 2; i++) at[i] = std::clamp(static_cast<int>((way[i < side ? i : i + 1] / most + 1) * kSquares), 0, 2 * kSquares - 1);
    if (way[side] < 0) side += 3;
}

std::array<float, 3> Air::Square::middle() const {
    std::array<float, 3> way{};
    way[side % 3] = side < 3 ? 1.0F : -1.0F;
    for (std::size_t i = 0; i < 2; i++) way[i < side % 3 ? i : i + 1] = (static_cast<float>(at[i]) + 0.5F) / kSquares - 1;
    const float far = std::sqrt(dot(way, way));
    for (float &part : way) part /= far;
    return way;
}

Air::Air(double time) {
    const double turn = 2 * std::numbers::pi * (time - 0.25);
    const Way rises{1, 0, 0}, noon{0, std::sin(kLean), std::cos(kLean)}, about{0, -noon[2], noon[1]};
    Way sun, third, moon;
    for (std::size_t i = 0; i < 3; i++) {
        sun[i] = std::cos(turn) * rises[i] + std::sin(turn) * noon[i];
        third[i] = -std::sin(turn) * rises[i] + std::cos(turn) * noon[i];
        moon[i] = -sun[i];
    }
    // (It goes from corner to corner of the squares.)
    for (std::size_t i = 0; i < 3; i++) sun_[i] = static_cast<float>(sun[i]);
    const float side = std::max({std::abs(sun_[0]), std::abs(sun_[1]), std::abs(sun_[2])});
    for (float &part : sun_) part = std::round(part / side * kSquares);
    const float far = std::sqrt(dot(sun_, sun_));
    for (float &part : sun_) part /= far;

    const Source day(sun, 1), night(moon, kMoonlight);
    const Source &lit = sun[2] >= 0 ? day : night;
    // (The moon is right opposite the sun.)
    Hue mean{};
    auto once = [&](double up, double near) {
        const Hue one = day.aside(up, near), other = night.aside(up, -near);
        return Hue{one[0] + other[0] + kAirglow[0], one[1] + other[1] + kAirglow[1], one[2] + other[2] + kAirglow[2]};
    };
    auto sky = [&](double up, double near) {
        Hue all = once(up, near);
        for (std::size_t c = 0; c < 3; c++) all[c] += kAgain * mean[c] * (1 - std::exp(-1.5 * (kBlue[c] + kHaze) * mass(up)));
        return all;
    };

    // The light from all over the sky on every side of a voxel, 1 for a top where the sky is that
    // bright all over, and what of it comes back from the ground.
    constexpr int kRows = 12, kColumns = 32;
    auto each = [&](auto visit) {
        for (int i = 0; i < kRows * kColumns; i++) {
            const int row = i / kColumns;
            const double up = (row + 0.5) / kRows, flat = std::sqrt(1 - up * up), turn = (i % kColumns + 0.5) / kColumns * 2 * std::numbers::pi;
            visit(Way{flat * std::cos(turn), flat * std::sin(turn), up});
        }
    };
    constexpr double kPart = 2.0 / (kRows * kColumns);
    Hue first{};
    each([&](const Way &way) {
        const Hue light = once(way[2], dot(way, sun));
        for (std::size_t c = 0; c < 3; c++) first[c] += light[c] * way[2] * kPart;
    });
    mean = first;
    std::array<Hue, kRimmed + 1> sides{};
    each([&](const Way &way) {
        const Hue light = sky(way[2], dot(way, sun));
        for (std::size_t face = 0; face < kRimmed; face++) {
            const double part = std::max(0.0, dot(way, {static_cast<double>(kToward[face][0]), static_cast<double>(kToward[face][1]), static_cast<double>(kToward[face][2])})) * kPart;
            for (std::size_t c = 0; c < 3; c++) sides[face][c] += light[c] * part;
        }
    });
    const Hue straight = lit.straight();
    const double high = std::max(0.0, lit.at[2]), flat = std::hypot(lit.at[0], lit.at[1]);
    Hue ground;
    double all = 0;  // (What is seen is as bright as the ground, and as what stands there and looks to the sun.)
    for (std::size_t c = 0; c < 3; c++) {
        ground[c] = sides[kTop][c] + straight[c] * high;
        all += (ground[c] + sides[kTop][c] / 2 + straight[c] * flat) / 6;
    }
    for (std::size_t face = 1; face < kRimmed; face++) {
        for (std::size_t c = 0; c < 3; c++) sides[face][c] += ground[c] * kBack * (face == kBottom ? 1 : 0.5);
    }
    sides[kRimmed] = sides[kTop];

    // As an eye sees it that got used to that.
    const double used = std::pow(all, -kUsed);
    const double late = std::clamp(std::log(kDusk / all) / std::log(kDusk / kDarkest), 0.0, 1.0);
    auto hue = [&](std::size_t c) { return 1 + late * (kNight[c] - 1); };
    // (What is too bright for it turns white: so does the sun itself, but half of the light of the
    // sky keeps its hue.)
    auto shown = [&](const Hue &light, bool sky) {
        Tone tone;
        const double most = std::max({light[0], light[1], light[2]}), keeps = sky ? 0.5 : 0;
        for (std::size_t c = 0; c < 3; c++) {
            const double part = (1 - keeps) * (1 - std::exp(-light[c] * used * kSky)) + keeps * (1 - std::exp(-most * used * kSky)) * light[c] / most;
            tone[c] = static_cast<int>(std::lround(std::min(255.0, 255 * std::pow(part, 1 / kSkyFlat) * (sky ? hue(c) : 1))));
        }
        return pixel(tone);
    };
    auto falls = [&](double light) { return std::pow(light * used * kGround, 1 / kGroundFlat); };
    lamps_ = static_cast<int>(std::lround(256 * std::min(1.0, falls(kLamplight))));
    for (std::size_t face = 0; face <= kRimmed; face++) {
        // (An edge is bevelled every way.)
        const Way &at = lit.at;
        const double toward = face == kRimmed ? (high + std::max(std::abs(at[0]), std::abs(at[1]))) / std::numbers::sqrt2 : std::max(0.0, at[0] * kToward[face][0] + at[1] * kToward[face][1] + at[2] * kToward[face][2]);
        for (int open = 0; open <= kOpen; open++) {
            for (std::size_t c = 0; c < 3; c++) {
                const double shade = sides[face][c] * open / kOpen;
                light_[face][0][static_cast<std::size_t>(open)][c] = static_cast<std::uint16_t>(std::lround(256 * falls(shade) * hue(c)));
                light_[face][1][static_cast<std::size_t>(open)][c] = static_cast<std::uint16_t>(std::lround(256 * falls(shade + straight[c] * toward) * hue(c)));
            }
        }
    }
    const double least = std::max(high, flat / kLongest);
    const double whole = std::hypot(flat, least);
    toward_ = {static_cast<float>(lit.at[0] / whole), static_cast<float>(lit.at[1] / whole), static_cast<float>(least / whole)};

    for (int i = 0; i < 2 * kRings * kHighs; i++) {
        const double up = std::pow((i % kHighs + 0.5) / kHighs, 2), near = 1 - std::pow((i / kHighs % kRings + 0.5) / kRings, 2);
        bands_[static_cast<std::size_t>(i)] = shown(sky(up, i < kRings * kHighs ? near : -near), true);
    }
    auto dimmed = [&](double bright, double up) {
        Hue light;
        for (std::size_t c = 0; c < 3; c++) light[c] = bright * std::exp(-(kBlue[c] + kHaze) * mass(up));
        return light;
    };
    for (std::size_t body = 0; body < bodies_.size(); body++) bodies_[body] = shown(dimmed(kBodies[body], body == 0 ? sun[2] : moon[2]), false);
    // Every star is in one square, wherever the sky has turned.
    for (int i = 0; i < kStars; i++) {
        const double along = 2 * thrown(i, 0) - 1, round = thrown(i, 1) * 2 * std::numbers::pi, out = std::sqrt(1 - along * along);
        std::array<float, 3> way{};
        for (std::size_t c = 0; c < 3; c++) way[c] = static_cast<float>(about[c] * along + out * (std::cos(round) * sun[c] + std::sin(round) * third[c]));
        if (way[2] > 0) stars_[Square(way).index()] = static_cast<std::uint8_t>(shown(dimmed(kStar / (0.05 + thrown(i, 2)), way[2]), false) & 255);
    }
    // (All of it is gone where the window on the level ends.)
    constexpr double kEnd = (kFarthest - 1) * kCellVoxels;
    for (int i = 0; i < kFades; i++) {
        auto left = [](double far) { return std::exp(-std::numbers::ln2 * std::pow(far / kHalf, 3)); };
        const double far = std::sqrt(static_cast<double>(i) / (kFades - 1)) * kEnd;
        fades_[static_cast<std::size_t>(i)] = static_cast<std::uint16_t>(std::lround(256 * std::max(0.0, left(far) - left(kEnd)) / (1 - left(kEnd))));
    }
}

std::size_t Air::band(float up, float near) {
    const int high = std::min(kHighs - 1, static_cast<int>(std::sqrt(std::max(0.0F, up)) * kHighs));
    const int ring = std::min(kRings - 1, static_cast<int>(std::sqrt(std::max(0.0F, 1 - std::abs(near))) * kRings));
    return place(((near < 0 ? kRings : 0) + ring) * kHighs + high);
}

std::uint32_t Air::sky(const std::array<float, 3> &way) const {
    // (A square shows as its middle does.)
    const Square square(way);
    const std::array<float, 3> middle = square.middle();
    const float near = dot(middle, sun_);
    const std::uint32_t color = bands_[band(middle[2], near)];
    if (middle[2] <= 0) return color;
    constexpr float kEdge = 1 - static_cast<float>(kDisc * kDisc / 2);
    std::uint32_t other = stars_[square.index()] * 0x10101U;
    if (near > kEdge) other = bodies_[0];
    if (near < -kEdge) {
        // How far to the right of its middle it is, and how far over that.
        const float flat = std::hypot(sun_[0], sun_[1]);
        const double right = (middle[1] * sun_[0] - middle[0] * sun_[1]) / flat / -kDisc;
        const double over = (middle[2] * flat - (middle[0] * sun_[0] + middle[1] * sun_[1]) / flat * sun_[2]) / kDisc;
        other = bodies_[std::ranges::any_of(kSeas, [&](const auto &sea) { return std::hypot(right - sea[0], over - sea[1]) < sea[2]; }) ? 2 : 1];
    }
    std::uint32_t all = 0xff000000U;
    for (const int shift : {0, 8, 16}) {
        const std::uint32_t one = color >> shift & 255, more = other >> shift & 255;
        all |= (one + more - one * more / 255) << shift;
    }
    return all;
}

std::uint32_t Air::far(std::uint32_t color, const std::array<float, 3> &off) const {
    constexpr float kEnd = (kFarthest - 1) * kCellVoxels;
    const float flat = off[0] * off[0] + off[1] * off[1];
    const std::uint32_t left = fades_[static_cast<std::size_t>(std::min(kFades - 1.0F, flat * ((kFades - 1) / (kEnd * kEnd))))];
    if (left == 256) return color;
    const float far = std::sqrt(flat + off[2] * off[2]);
    const std::uint32_t air = bands_[band(off[2] / far, dot(off, sun_) / far)];
    std::uint32_t all = 0xff000000U;
    for (const int shift : {0, 8, 16}) all |= ((color >> shift & 255) * left + (air >> shift & 255) * (256 - left)) >> 8 << shift;
    return all;
}

}  // namespace lucerna
