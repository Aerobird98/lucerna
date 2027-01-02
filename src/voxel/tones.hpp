// The tone that a side of a voxel shows in, the same whoever paints it (painter.hpp,
// tracer.hpp): by its own colour, which side it is, how the thing looks that it is of, and the
// light there.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

#include "../core/color.hpp"
#include "model.hpp"
#include "parts.hpp"
#include "scene.hpp"

namespace lucerna {

// Red, green and blue, each up to 255.
using Tone = std::array<int, 3>;

// How bright the sides of a voxel are, in hundredths: the top, the one toward y and the one
// toward x, which are all that is seen from above, and those that look away from these; and
// of what glows or drifts, which has no hard sides.
inline constexpr std::array<int, 6> kFaces{100, 80, 62, 50, 80, 62};
inline constexpr std::array<int, 6> kSoftFaces{100, 96, 90, 84, 96, 90};
// How much of glass, a cloud or shade shows before what is behind it, in 256ths.
inline constexpr int kVeil = 141;
// How many blocks above the ground there would be no light left.
inline constexpr int kReach = 20;

inline int brightness(const Tone &tone) { return brightness(tone[0], tone[1], tone[2]); }
// So many hundredths of a tone.
inline Tone shared(const Tone &tone, int share) { return {tone[0] * share / 100, tone[1] * share / 100, tone[2] * share / 100}; }
inline std::uint32_t pixel(const Tone &tone) { return 0xff000000U | static_cast<std::uint32_t>(tone[0] << 16 | tone[1] << 8 | tone[2]); }

// What is only felt: violet light, whatever its colour, as bright as that is.
inline Tone felt(int bright) { return {std::min(255, (60 + bright) * 170 / 128), std::min(255, (60 + bright) * 96 / 128), std::min(255, (60 + bright) * 190 / 128)}; }
// One who was struck: its forms are still told apart, its colours are not.
inline Tone struck(int bright) {
    const int pale = 150 + bright / 3;
    return {std::min(255, pale * 5 / 4), std::min(255, pale), pale * 4 / 5};
}
// Two parts of a tint to one of its own, as bright as it was.
inline Tone tinted(Tone own, const Color &color) {
    const Tone tint{color.r, color.g, color.b};
    const int bright = brightness(own);
    // (No brighter than leaves it its hue.)
    const int full = std::max({40, brightness(tint), std::max({tint[0], tint[1], tint[2]}) * bright / 255});
    for (std::size_t c = 0; c < 3; c++) own[c] = (own[c] + 2 * std::min(255, tint[c] * bright / full)) / 3;
    return own;
}
// As it is remembered: dim, in the colour of the dark, and what is near alike is as
// bright. A third of its own hue is left, so that grass, water and stone are told apart.
inline Tone remembered(const Tone &own, const Color &dark) {
    const int bright = brightness(own);
    const int step = std::min(bright, 200) / 16 * 16 * 3 / 4 + std::min(bright, 200) / 4;
    auto dim = [&](int dark, int own) { return std::max(0, dark * (step + 24) * 7 / 2560 + (own - bright) / 3); };
    return {dim(dark.r, own[0]), dim(dark.g, own[1]), dim(dark.b, own[2])};
}

// The ground of a marked cell: it takes the hue of the mark, as bright whether that is a dark or
// a light one of it.
inline Tone marked(Tone tone, const Color &mark) {
    const Tone hue{mark.r, mark.g, mark.b};
    const int most = std::max({1, hue[0], hue[1], hue[2]});
    for (std::size_t c = 0; c < 3; c++) tone[c] = (tone[c] + hue[c] * 230 / most) / 2;
    return tone;
}

// The light on a side: how much of each colour there is, 256 for it as it is, and how much of
// that gets there, of 256; how high it is, in blocks over the ground; and how open it is there
// to the light from above, 255 where nothing stands about.
struct Falling {
    std::array<std::uint16_t, 3> light;
    int falls;
    int high;
    int open;
};
// Its own colour in the light, of which the upper edges of a figure take half as much again.
inline Tone lit(const Tone &own, std::uint8_t matter, int face, const Falling &falling, bool raised = false) {
    int lr = falling.light[0] * falling.falls >> 8;
    int lg = falling.light[1] * falling.falls >> 8;
    int lb = falling.light[2] * falling.falls >> 8;
    int strength = kFaces[static_cast<std::size_t>(face)];
    if ((matter & kCloud) != 0) {
        // A cloud takes the strength of the light, hardly its hue.
        const int mean = (lr + lg + lb) / 3;
        lr = mean + (lr - mean) / 3;
        lg = mean + (lg - mean) / 3;
        lb = mean + (lb - mean) / 3;
        strength = kSoftFaces[static_cast<std::size_t>(face)];
    }
    if (raised) strength = strength * 3 / 2;
    // Lamps are carried low: the higher, the less light, so that the tops of walls do not
    // outshine the ground.
    strength = strength * (kReach - std::max(0, falling.high)) / kReach;
    // Shade is cool: the less light, the more of it is blue.
    strength = strength * (falling.open + 1) / 100;
    const int cool = (256 - std::min(256, strength)) / 8;
    return {std::min(255, (own[0] * lr * std::max(0, strength - cool / 3)) >> 16), std::min(255, (own[1] * lg * strength) >> 16), std::min(255, (own[2] * lb * (strength + cool)) >> 16)};
}

// A side of a thing that looks so, of which so much, of 256, is only as it is remembered: the
// rest glows, or is as `fallen` finds it in the light.
template <typename Fallen>
Tone shownAs(Look look, const Tone &own, std::uint8_t matter, int face, int past, const Color &dark, const Fallen &fallen) {
    if (look == Look::kFelt) return felt(brightness(own));
    if (look == Look::kStruck) return shared(struck(brightness(own)), kSoftFaces[place(face)]);
    if (look == Look::kMemory) past = 256;
    Tone tone{};
    if (past < 256) tone = (matter & kGlow) != 0 ? shared(own, kSoftFaces[place(face)]) : fallen();
    if (past == 0) return tone;
    const Tone dim = shared(remembered(own, dark), kFaces[place(face)]);
    for (std::size_t c = 0; c < 3; c++) tone[c] = dim[c] + (tone[c] - dim[c]) * (256 - past) / 256;
    return tone;
}

}  // namespace lucerna
