#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <utility>

#include "parts.hpp"

namespace lucerna {

namespace {

// How much of what stands behind it water mirrors, of 256; how many voxels aside
// that is where it is calm, by its rows, four in a line, so that it is never quite
// even; and how many where a ring stirs it, every other two rows to the other side.
constexpr std::uint32_t kMirror = 120;
constexpr int kRipple[16] = {0, 0, 1, 1, 1, 0, 0, -1, -1, 0, 0, 1, 0, 0, -1, -1};
constexpr int kStir = 3;

// How far a ring has run at a step of it, a step for each tick, and how far it
// does at all, both in voxels.
double front(const Ring &ring, long step) { return ring.from + 1 + static_cast<double>(step) * (1 + 2 * ring.strength); }
double most(const Ring &ring) { return 44 * ring.strength * ring.strength; }

}  // namespace

int stepOf(const Ring &ring, long tick) {
    long step = tick - ring.late;
    if (ring.every > 0) step = (step % ring.every + ring.every) % ring.every;
    return step < 0 || front(ring, step) >= most(ring) ? -1 : static_cast<int>(step);
}

// What the water lets through on the blocks of every cell that has some.
void Painter::sink(const Scene &scene, const std::vector<Standing> &all) {
    waters_.clear();
    images_.clear();
    for (const Standing &one : all) {
        if (one.sprite->clear < 0 || one.thing->z > -kUnder) continue;
        auto [water, missing] = waters_.try_emplace(block(*one.thing));
        for (int spot = 0; missing && spot < kFlat; spot++) {
            std::uint32_t &keeps = water->second.keeps[place(spot)];
            keeps = 1;  // (So that it is never 0.)
            for (double part : between(scene.water, water->first, spot)) keeps = keeps << kKept | static_cast<std::uint32_t>(std::lround(part * 256));
            water->second.sum = mixed(water->second.sum, keeps);
        }
        if (one.thing->look == Look::kLit) water->second.shade = &shades_.at(water->first);
        // (A pool can stand in another, and is the higher then. What falls into a water
        // or hangs over it has no bed, and what grows in it is lower.)
        const int face = one.sprite->clear + one.thing->z;
        const bool bed = one.sprite->body.from[2] == 0;
        if (missing || (bed && face > water->second.face)) water->second.face = face;
        images_.insert(ownOf(imageOf(water->second.face)));
    }
}

// The rings that run now.
std::vector<Painter::Swell> Painter::swells(const Scene &scene) const {
    std::vector<Swell> all;
    for (std::size_t i = 0; i < scene.rings.size(); i++) {
        const Ring &ring = scene.rings[i];
        const int step = frames_[scene.things.size() + i];
        const Point cell{static_cast<int>(std::lround(ring.x)), static_cast<int>(std::lround(ring.y))};
        const auto water = waters_.find({cell.x * kCellBlocks, cell.y * kCellBlocks});
        if (step < 0 || water == waters_.end()) continue;
        // It is the brightest where it runs toward the light.
        auto light = [&](int dx, int dy) {
            const Point at{cell.x + dx, cell.y + dy};
            if (!scene.light.inside(at)) return 0.0F;
            const auto &[red, green, blue] = scene.light.at(at);
            return red + green + blue;
        };
        // As it goes on gaps come into it, and at last it is but dashes.
        const double way = (front(ring, step) - ring.from) / (most(ring) - ring.from);
        Swell one{(ring.x + 0.5) * kCellVoxels, (ring.y + 0.5) * kCellVoxels, front(ring, step), 4 + 8 * ring.strength,
                  0.3 + 0.7 * ring.strength, light(1, 0) - light(-1, 0), light(0, 1) - light(0, -1),
                  4 * static_cast<int>(std::ceil(7 * ring.strength)), way > 0.4 ? (way > 0.7 ? 2 : 4) : 0, water->second.face, 0};
        for (double part : {one.x, one.y, one.front, one.crest, one.toX, one.toY, static_cast<double>(one.face)}) one.sum = mixed(one.sum, std::bit_cast<std::uint64_t>(part));
        all.push_back(one);
    }
    return all;
}

// Whether a ring stirs water on a patch, so many from the first that shows.
bool Painter::stirs(const Swell &swell, int column, int row) const {
    const int wet = wet_[patch(column, row)];
    if (wet == 0) return false;
    // The patch's middle on the face of the lowest water, by x less y and by both
    // together.
    const double across = (firstX_ + column + 0.5) * kPatch / scale_ - (swell.x - swell.y);
    const double down = 2 * ((firstY_ + row + 0.5) * kPatch / scale_ - 1) - (swell.x + swell.y);
    const double away = std::sqrt((across * across + down * down) / 2);
    // (Half a patch is so far at the most, and higher water is nearer to the eye.)
    const double half = 26.0 / scale_ + (wet - 1) / 1.4;
    return away - half <= swell.front && away + half >= swell.front - swell.stirs;
}

// The face of the water at a pixel, from the level's corner, that is so `near`.
Painter::Wave Painter::wave(int x, int y, std::int32_t near, const std::vector<const Swell *> &swells) const {
    // Which voxel of it that is: by its x, y and z together and by the pixel's
    // middle, its x and y together are `both`, and its x less its y is `less`.
    const int all = ((near - 1) >> 2) - (2 - farthest_) * kCellVoxels - kUnder;
    const int both = rounds(2 * (y + (all + 1) * scale_) + 1, 3 * scale_);
    int less = rounds(x, scale_);
    less += (less ^ both) & 1;
    const int atX = (both + less) / 2;
    const int atY = (both - less) / 2;
    Wave wave{kRipple[around(both >> 2, 16)], imageOf(all - both)};
    const bool other = (both >> 1 & 1) != 0;
    for (const Swell *swell : swells) {
        // (It goes neither up nor down to another water.)
        if (std::abs(all - both - swell->face) >= kBlockVoxels) continue;
        const double dx = atX + 0.5 - swell->x;
        const double dy = atY + 0.5 - swell->y;
        const double behind = swell->front - std::sqrt(dx * dx + dy * dy);
        if (behind < -1 || behind >= swell->stirs) continue;
        wave.aside += other ? kStir : -kStir;
        if (other || behind >= 1.5) continue;
        const int part = static_cast<int>((std::atan2(dy, dx) / std::numbers::pi + 1) / 2 * swell->parts);
        if (swell->gaps != 0 && part % swell->gaps == swell->gaps - 1) continue;
        wave.crest = std::max(wave.crest, static_cast<int>(256 * swell->crest * (dx * swell->toX + dy * swell->toY > 0 ? 1 : 0.5)));
    }
    wave.aside = std::clamp(wave.aside, -kAside, kAside);
    if (wave.crest > 0) {
        const int column = rounds(atX, kBlockVoxels);
        const int row = rounds(atY, kBlockVoxels);
        const auto water = waters_.find({column - around(column, kCellBlocks), row - around(row, kCellBlocks)});
        if (water != waters_.end() && water->second.shade != nullptr) wave.light = water->second.shade->light[place(around(row, kCellBlocks) * kCellBlocks + around(column, kCellBlocks))];
    }
    return wave;
}

// The colour of water before what is behind it, with what its face mirrors.
std::uint32_t Painter::drowned(const Seen &one, const Wave &wave, const Image &image) const {
    // The more of it shows the deeper it is, and the more of its colour what is
    // behind it takes. (One voxel straight down is three on the way from the eye.)
    const std::uint32_t deep = static_cast<std::uint32_t>(one.water.near - one.solid.near) / 12;
    const std::uint32_t share = 256 * (deep + 5) / (deep + 11);
    std::uint32_t both = 0xff000000U;
    for (int c = 0, shift = 16; c < 3; c++, shift -= 8) {
        std::uint32_t a = ((one.solid.color >> shift) & 0xff) * (256 * 256 - share * (256 - kept(one.keeps, c))) >> 16;
        a = (a * (256 - share) + ((one.water.color >> shift) & 0xff) * share) >> 8;
        if (image.near != 0) a = (a * (256 - kMirror) + ((image.color >> shift) & 0xff) * kMirror) >> 8;
        if (wave.crest > 0) a = std::min(255U, a + (static_cast<std::uint32_t>(wave.crest) * (a * 6 + wave.light[place(c)] * 4U) >> 11));
        both |= a << shift;
    }
    return both;
}

}  // namespace lucerna
