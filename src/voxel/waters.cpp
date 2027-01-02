#include "waters.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>

#include "parts.hpp"

namespace lucerna {

namespace {

// How far aside is what water mirrors where it is calm, by its rows, four in a line, so that
// it is never quite even; and where a ring stirs it, every other two rows to the other side.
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

Keeps keeps(const Scene &scene, const Spot &first) {
    Keeps all{};
    for (int spot = 0; spot < kFlat; spot++) {
        std::uint32_t &keeps = all[place(spot)];
        keeps = 1;  // (So that it is never 0.)
        for (const double part : between(scene.water, first, spot)) keeps = keeps << kKept | static_cast<std::uint32_t>(std::lround(part * 256));
    }
    return all;
}

Swell swell(const Scene &scene, const Ring &ring, int step, int face) {
    const Point cell = ring.cell();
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
              4 * static_cast<int>(std::ceil(7 * ring.strength)), way > 0.4 ? (way > 0.7 ? 2 : 4) : 0, face, 0};
    for (double part : {one.x, one.y, one.front, one.crest, one.toX, one.toY, static_cast<double>(one.face)}) one.sum = mixed(one.sum, std::bit_cast<std::uint64_t>(part));
    return one;
}

Wave waveAt(int x, int y, int z, const std::vector<const Swell *> &swells) {
    const int both = x + y;
    Wave wave{kRipple[around(both >> 2, 16)]};
    const bool other = (both >> 1 & 1) != 0;
    for (const Swell *swell : swells) {
        // (It goes neither up nor down to another water.)
        if (std::abs(z - swell->face) >= kBlockVoxels) continue;
        const double dx = x + 0.5 - swell->x;
        const double dy = y + 0.5 - swell->y;
        const double behind = swell->front - std::sqrt(dx * dx + dy * dy);
        if (behind < -1 || behind >= swell->stirs) continue;
        wave.aside += other ? kStir : -kStir;
        if (other || behind >= 1.5) continue;
        const int part = static_cast<int>((std::atan2(dy, dx) / std::numbers::pi + 1) / 2 * swell->parts);
        if (swell->gaps != 0 && part % swell->gaps == swell->gaps - 1) continue;
        wave.crest = std::max(wave.crest, static_cast<int>(256 * swell->crest * (dx * swell->toX + dy * swell->toY > 0 ? 1 : 0.5)));
    }
    wave.aside = std::clamp(wave.aside, -kAside, kAside);
    return wave;
}

std::uint32_t drowned(std::uint32_t behind, std::uint32_t deep, std::uint32_t own, std::uint32_t keeps, const Wave &wave, std::uint32_t image, std::uint32_t mirrored) {
    // The more of it shows the deeper it is, and the more of its colour what is
    // behind it takes.
    const std::uint32_t share = 256 * (deep + 5) / (deep + 11);
    std::uint32_t both = 0xff000000U;
    for (int c = 0, shift = 16; c < 3; c++, shift -= 8) {
        std::uint32_t a = ((behind >> shift) & 0xff) * (256 * 256 - share * (256 - kept(keeps, c))) >> 16;
        a = (a * (256 - share) + ((own >> shift) & 0xff) * share) >> 8;
        a = (a * (256 - mirrored) + ((image >> shift) & 0xff) * mirrored) >> 8;
        if (wave.crest > 0) a = std::min(255U, a + (static_cast<std::uint32_t>(wave.crest) * (a * 6 + wave.light[place(c)] * 4U) >> 11));
        both |= a << shift;
    }
    return both;
}

// What the water lets through on the blocks of every cell that has some.
void Painter::sink(const Scene &scene, const std::vector<Standing> &all) {
    waters_.clear();
    images_.clear();
    for (const Standing &one : all) {
        if (one.sprite->clear < 0 || !one.thing->isGround()) continue;
        auto [water, missing] = waters_.try_emplace(block(*one.thing));
        if (missing) {
            water->second.keeps = keeps(scene, water->first);
            water->second.sum = summed(0, water->second.keeps);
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
std::vector<Swell> Painter::swells(const Scene &scene) const {
    std::vector<Swell> all;
    for (std::size_t i = 0; i < scene.rings.size(); i++) {
        const int step = frames_[scene.things.size() + i];
        const Point cell = scene.rings[i].cell();
        const auto water = waters_.find({cell.x * kCellBlocks, cell.y * kCellBlocks});
        if (step >= 0 && water != waters_.end()) all.push_back(swell(scene, scene.rings[i], step, water->second.face));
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

// The voxel of the face of the water that is so `near` at a pixel, from the level's corner.
std::array<int, 3> Painter::face(int x, int y, std::int32_t near) const {
    // Which that is: by its x, y and z together and by the pixel's
    // middle, its x and y together are `both`, and its x less its y is `less`.
    const int all = ((near - 1) >> 2) - (2 - farthest_) * kCellVoxels - kUnder;
    const int both = rounds(2 * (y + (all + 1) * scale_) + 1, 3 * scale_);
    int less = rounds(x, scale_);
    less += (less ^ both) & 1;
    return {(both + less) / 2, (both - less) / 2, all - both};
}

// The light on a voxel of it.
std::array<std::uint16_t, 3> Painter::shining(int x, int y) const {
    const int column = rounds(x, kBlockVoxels);
    const int row = rounds(y, kBlockVoxels);
    const auto water = waters_.find({column - around(column, kCellBlocks), row - around(row, kCellBlocks)});
    if (water == waters_.end() || water->second.shade == nullptr) return {};
    return water->second.shade->light[place(around(row, kCellBlocks) * kCellBlocks + around(column, kCellBlocks))];
}

}  // namespace lucerna
