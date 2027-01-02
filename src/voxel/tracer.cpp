#include "tracer.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <utility>

#include "parts.hpp"
#include "tones.hpp"

namespace lucerna {

namespace {

constexpr std::uint32_t kNothing = 0xff05050aU;

}  // namespace

// The light on all cells of the window that anything is on. Where that is another, or
// anything else is there or about it or stands before a lamp, its tones are to be found again.
// Whether there is any such cell.
bool Tracer::glow(const Scene &scene) {
    const Point corner = volume_.corner();
    std::vector<Lying> lying;
    std::vector<Spot> places;
    for (Point cell : Area{0, 0, Volume::kWide, Volume::kWide}) {
        const Volume::Pile &pile = volume_.pile(cell);
        if (pile.empty()) continue;
        places.emplace_back((cell.x + corner.x) * kCellBlocks, (cell.y + corner.y) * kCellBlocks);
        lying.push_back({&pile.solid, places.back(), 0});
    }
    shades_.fall(scene, lying, places, crew_);

    const Casts casts(scene.lamps, volume_.casters());
    std::atomic<bool> old = scene.dark != std::exchange(dark_, scene.dark);
    std::atomic<bool> changed = old.load();
    crew_.share(Volume::kWide, [&](int row) {
        for (int column = 0; column < Volume::kWide; column++) {
            const Point cell{column, row};
            if (volume_.pile(cell).empty()) continue;
            const Point own = cell + corner;
            // (All places that its voxels are asked at, also before its sides.)
            const Box all{{own.x * kCellVoxels - kBefore, own.y * kCellVoxels - kBefore, 0}, {(own.x + 1) * kCellVoxels + kBefore, (own.y + 1) * kCellVoxels + kBefore, Volume::kStories * kCellVoxels}};
            const std::size_t slot = volume_.slot(cell);
            Glow &glow = glows_[slot];
            glow.shade = &shades_.at({own.x * kCellBlocks, own.y * kCellBlocks});
            glow.before.clear();
            std::uint64_t sum = mixed(volume_.about(cell), glow.shade->sum);
            for (const Beam &beam : glow.shade->beams) {
                sum = summed(sum, std::array{beam.lamp.x, beam.lamp.y});
                glow.before.push_back(casts.before(beam.lamp, all));
                for (const Before &other : glow.before.back()) sum = mixed(sum, other.one.key);
            }
            if (std::exchange(glow.sum, sum) == sum) continue;
            changed = true;
            // (Ages go round: then no tone may be left of the last time.)
            if (++ages_[slot] == 0) {
                ages_[slot] = 1;
                old = true;
            }
        }
    });
    if (old) {
        for (auto &tone : tones_) tone.store(0, std::memory_order_relaxed);
    }
    return changed;
}

// Whether something stands between a voxel and a lamp: from right over it, or before the
// side that is seen if nothing is seen of its top, and what is under the ground from
// right over that, where its light comes in.
bool Tracer::dark(const Volume::Hit &hit, const Lamp &lamp, const std::vector<Before> &before, bool above) const {
    const int *way = kToward[above ? kTop : hit.face];
    const Point corner = volume_.corner();
    const int high = hit.z - Volume::kDown;
    Place from{corner.x * kCellVoxels + hit.x + 0.5, corner.y * kCellVoxels + hit.y + 0.5, high + 0.5};
    for (std::size_t i = 0; i < 3; i++) from[i] += (0.5 + kBefore) * way[i];
    from[2] = std::max(from[2], kBefore);
    return std::any_of(before.begin(), before.end(), [&](const Before &other) {
        // (Nothing takes light from what it is a part of, or is in.)
        const Body &body = *other.one.body;
        const Place at{from[0] - other.one.at[0], from[1] - other.one.at[1], from[2] - other.one.at[2]};
        if (high >= 0 && at[0] >= body.from[0] && at[0] <= body.to[0] && at[1] >= body.from[1] && at[1] <= body.to[1] && at[2] - 1 <= body.to[2]) return false;
        return other.takes(lamp, from);
    });
}

// A side of a voxel in the light that falls on it.
Tone Tracer::fallen(const Volume::Hit &hit, const Paint &paint) const {
    const Glow &glow = glows_[volume_.slot({hit.x >> 5, hit.y >> 5})];
    const Shade &shade = *glow.shade;
    const std::size_t spot = place((hit.y >> 2 & 7) * kCellBlocks + (hit.x >> 2 & 7));
    // (Into the ground light comes from right over it. All sides of a voxel at an edge glint,
    // as does the bevel of a stone, whichever way the lamp is.)
    const bool above = !volume_.solid(hit.x, hit.y, hit.z + 1);
    const bool edge = above && hit.face != kBottom && !(volume_.solid(hit.x + 1, hit.y, hit.z) && volume_.solid(hit.x - 1, hit.y, hit.z) && volume_.solid(hit.x, hit.y + 1, hit.z) && volume_.solid(hit.x, hit.y - 1, hit.z));
    const std::size_t face = hit.z < Volume::kDown ? kTop : edge ? kRimmed
                                                                 : hit.face;
    int falls = shade.falls[face][spot];
    for (std::size_t i = 0; i < shade.beams.size(); i++) {
        const int own = shade.beams[i].falls[face][spot];
        if (own > 0 && dark(hit, shade.beams[i].lamp, glow.before[i], above)) falls -= own;
    }
    const int high = rounds(hit.z - Volume::kDown, kBlockVoxels);
    const int layer = std::clamp(high + kUnder / kBlockVoxels, 0, kLayers - 1);
    return lit({paint.r, paint.g, paint.b}, paint.matter, hit.face, {shade.light[spot], falls, high, shade.open[place(layer * kFlat) + spot]});
}

// The colour a side of a voxel shows in: by how the thing looks that it is of, what it is
// made of there, and the light on it.
std::uint32_t Tracer::tone(const Volume::Hit &hit) const {
    const Paint &paint = hit.cube->paint(hit.block, hit.bit);
    const Tone own{paint.r, paint.g, paint.b};
    const std::size_t face = place(hit.face);
    switch (lookOf(paint)) {
        case Look::kFelt:
            return pixel(shared(felt(brightness(own)), kSoftFaces[face]));
        case Look::kStruck:
            return pixel(shared(struck(brightness(own)), kSoftFaces[face]));
        case Look::kMemory:
            return pixel(shared(remembered(own, dark_), kFaces[face]));
        default:
            return pixel((paint.matter & kGlow) != 0 ? shared(own, kSoftFaces[face]) : fallen(hit, paint));
    }
}

// The tone of a side, found once for all pixels that see it, and all pictures in which the
// light on it is the same.
std::uint32_t Tracer::known(const Volume::Hit &hit) {
    static_assert(Volume::kCells == 1 << 12 && Volume::kStories * kCellVoxels == 1 << 7);
    const std::size_t slot = volume_.slot({hit.x >> 5, hit.y >> 5});
    const std::uint64_t voxel = ((static_cast<std::uint64_t>(slot) << 5 | static_cast<std::uint64_t>(hit.y & 31)) << 5 | static_cast<std::uint64_t>(hit.x & 31)) << 7 | static_cast<std::uint64_t>(hit.z);
    const std::uint64_t key = (voxel << 3 | static_cast<std::uint64_t>(hit.face)) << 8 | ages_[slot];
    std::atomic<std::uint64_t> &kept = tones_[(key * 0x9e3779b97f4a7c15U) >> (64 - kTones)];
    const std::uint64_t there = kept.load(std::memory_order_relaxed);
    if (there >> 24 == key) return 0xff000000U | static_cast<std::uint32_t>(there & 0xffffffU);
    const std::uint32_t color = tone(hit);
    kept.store(key << 24 | (color & 0xffffffU), std::memory_order_relaxed);
    return color;
}

// What lines out of the eye meet: something solid, and what it is seen through before.
Tracer::Row Tracer::seen(const std::array<float, 3> &from, const std::array<Volume::Ways, 3> &ways, float least) {
    struct Sight {
        int sum[3] = {0, 0, 0};
        int left = 256;
        int x = -2, y = 0, z = 0;  // The last voxel that it went through.
    };
    std::array<Sight, Volume::kLines> sights;
    auto add = [](Sight &sight, std::uint32_t color, int share) {
        for (int c = 0; c < 3; c++) sight.sum[c] += static_cast<int>(color >> (16 - 8 * c) & 0xff) * (sight.left * share >> 8);
        sight.left -= sight.left * share >> 8;
    };
    volume_.along(from, ways, least, [&](std::size_t line, const Volume::Hit &hit) {
        Sight &sight = sights[line];
        if (!hit.cube->clear || !through(hit.cube->paint(hit.block, hit.bit).matter)) {
            add(sight, known(hit), 256);
            return true;
        }
        // (Glass shows where the line comes into it, and not again at every voxel.)
        if (std::abs(hit.x - sight.x) + std::abs(hit.y - sight.y) + std::abs(hit.z - sight.z) != 1) add(sight, known(hit), kVeil);
        sight.x = hit.x;
        sight.y = hit.y;
        sight.z = hit.z;
        return sight.left < 8;
    });
    Row row{};
    for (std::size_t line = 0; line < Volume::kLines; line++) {
        Sight &sight = sights[line];
        add(sight, kNothing, 256);
        row[line] = 0xff000000U | static_cast<std::uint32_t>(sight.sum[0] >> 8 << 16 | sight.sum[1] >> 8 << 8 | sight.sum[2] >> 8);
    }
    return row;
}

bool Tracer::paint(const Scene &scene, int width, int height, long tick) {
    const Eye eye = scene.eye.value_or(Eye{});
    // (What changes may show nowhere, as where all that was taken away is put back.)
    const bool told = std::exchange(changes_, scene.changes) != scene.changes;
    bool changed = volume_.fill(scene, eye.cell(), tick, crew_);
    if (changed || told) changed = glow(scene) || changed;
    if (!changed && eye == eye_ && width == width_ && height == height_) return false;
    eye_ = eye;
    width_ = width;
    height_ = height;
    pixels_.resize(static_cast<std::size_t>(width) * height);

    const double ahead[3] = {std::cos(eye.turn) * std::cos(eye.up), std::sin(eye.turn) * std::cos(eye.up), std::sin(eye.up)};
    const double right[3] = {-std::sin(eye.turn), std::cos(eye.turn), 0};
    const double above[3] = {-std::cos(eye.turn) * std::sin(eye.up), -std::sin(eye.turn) * std::sin(eye.up), std::cos(eye.up)};
    const double pixel = 2 * std::tan(eye.high / 2) / height;
    const Point corner = volume_.corner();
    const std::array<float, 3> from{static_cast<float>(eye.x - corner.x * kCellVoxels), static_cast<float>(eye.y - corner.y * kCellVoxels), static_cast<float>(eye.z + Volume::kDown)};
    // By squares of so many pixels: no line of one is farther from that through its middle
    // than half of it, so that all go as far at once as nothing is that near.
    constexpr int kSquare = Volume::kLines;
    auto way = [&](std::size_t i, double x, double y) {
        return static_cast<float>(ahead[i] + right[i] * ((x - width / 2.0) * pixel) + above[i] * ((height / 2.0 - y) * pixel));
    };
    const auto apart = static_cast<float>(kBlockVoxels / (kSquare / 2.0 * pixel * std::numbers::sqrt2));
    crew_.share((height + kSquare - 1) / kSquare, [&](int band) {
        const int top = band * kSquare;
        for (int left = 0; left < width; left += kSquare) {
            const double x = left + kSquare / 2.0, y = top + kSquare / 2.0;
            const float least = volume_.clear(from, {way(0, x, y), way(1, x, y), way(2, x, y)}, apart);
            for (int y = top; y < std::min(height, top + kSquare); y++) {
                std::array<Volume::Ways, 3> ways;
                for (std::size_t i = 0; i < 3; i++) {
                    for (std::size_t line = 0; line < Volume::kLines; line++) ways[i][line] = way(i, left + static_cast<int>(line) + 0.5, y + 0.5);
                }
                const Row row = seen(from, ways, least);
                std::copy_n(row.begin(), std::min(kSquare, width - left), pixels_.begin() + static_cast<std::ptrdiff_t>(y) * width + left);
            }
        }
    });
    return true;
}

}  // namespace lucerna
