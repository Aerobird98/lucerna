#include "tracer.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <utility>

#include "parts.hpp"

namespace lucerna {

namespace {

// How bright each of the six sides is, in hundredths; and of what glows or drifts,
// which has no hard ones.
constexpr int kFaces[6] = {100, 80, 62, 50, 80, 62};
constexpr int kSoftFaces[6] = {100, 96, 90, 84, 96, 90};
constexpr int kWay[6][3] = {{0, 0, 1}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}, {0, -1, 0}, {-1, 0, 0}};
constexpr int kVeil = 141;
constexpr std::uint32_t kNothing = 0xff05050aU;
constexpr int kReach = 20;
constexpr int kUnder = 12;
constexpr int kBright = 1024;
constexpr int kDim = 4;
constexpr double kHangs = 48;
constexpr double kBefore = 0.25;
constexpr double kStray = 0.1;
constexpr double kDeep = 128;
constexpr double kGlint = 1.6;
constexpr double kBehind = 8;
constexpr int kTones = 18;  // So many bits has the number of a tone that is kept.

double since(std::chrono::steady_clock::time_point &from) {
    const auto now = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(now - std::exchange(from, now)).count();
}

}  // namespace

// How open to the light from above the blocks of a cell are: what is solid keeps it, and
// with every layer the rest falls it spreads to all sides.
void Tracer::cover(Point cell, Glow &glow) const {
    constexpr int kWide = 3 * kCellBlocks;
    constexpr int kAll = kWide * kWide;
    std::array<std::uint16_t, kAll> sky{}, past{}, line{};
    std::array<std::uint8_t, kAll> over{};
    sky.fill(kBright);
    line.fill(4 * kBright);
    glow.open.fill(255);
    bool any = false;
    for (int layer = kLayers - 1; layer-- > 0;) {
        // (What is in the layer over this one.)
        const int above = layer + 1;
        bool something = false;
        for (int j = 0; j < 3; j++) {
            for (int i = 0; i < 3; i++) {
                const Point at{cell.x + i - 1, cell.y + j - 1};
                const Volume::Cube *cube = volume_.inside(at) && !volume_.cube(at.x, at.y, above / kCellBlocks)->empty() ? volume_.cube(at.x, at.y, above / kCellBlocks) : nullptr;
                for (int y = 0; y < kCellBlocks; y++) {
                    std::uint8_t *row = over.data() + (j * kCellBlocks + y) * kWide + i * kCellBlocks;
                    if (cube == nullptr) {
                        std::fill_n(row, kCellBlocks, std::uint8_t{0});
                        continue;
                    }
                    something = true;
                    const std::uint64_t *from = cube->solid.data() + (above % kCellBlocks * kCellBlocks + y) * kCellBlocks;
                    for (int x = 0; x < kCellBlocks; x++) row[x] = static_cast<std::uint8_t>(std::popcount(from[x]));
                }
            }
        }
        any = any || something;
        if (!any) continue;
        for (std::size_t i = 0; i < kAll; i++) past[i] = static_cast<std::uint16_t>(sky[i] * (64 - over[i]) >> 6);
        for (std::size_t i = 1; i + 1 < kAll; i++) line[i] = static_cast<std::uint16_t>(past[i - 1] + 2 * past[i] + past[i + 1]);
        for (std::size_t i = kWide; i + kWide < kAll; i++) sky[i] = static_cast<std::uint16_t>((line[i - kWide] + 2 * line[i] + line[i + kWide]) >> 4);
        for (int spot = 0; spot < kFlat; spot++) {
            const std::size_t at = place((kCellBlocks + spot / kCellBlocks) * kWide + kCellBlocks + spot % kCellBlocks);
            const int open = over[at] < 24 ? kDim + ((16 - kDim) * sky[at] + kBright / 2) / kBright : 16;
            glow.open[place(layer * kFlat + spot)] = static_cast<std::uint8_t>(open * 16 - 1);
        }
    }
}

void Tracer::shine(const Scene &scene, const std::vector<Lit> &lamps, Point cell, Glow &glow) const {
    const std::pair<int, int> first{cell.x * kCellBlocks, cell.y * kCellBlocks};
    std::array<double, kFlat> all{};
    all.fill(kStray);
    std::vector<std::array<double, kFlat>> bright;
    glow.beams.clear();
    auto way = [&](const Lamp &lamp, int spot) {
        return std::pair{lamp.x - (first.first + spot % kCellBlocks + 0.5) * kBlockVoxels, lamp.y - (first.second + spot / kCellBlocks + 0.5) * kBlockVoxels};
    };
    for (int spot = 0; spot < kFlat; spot++) {
        const std::array<double, 3> sum = between(scene.light, first, spot);
        const double most = std::max({sum[0], sum[1], sum[2]});
        const double step = most > 0 ? std::round(most * 12) / 12 / most : 0;
        for (std::size_t c = 0; c < 3; c++) glow.light[place(spot)][c] = static_cast<std::uint16_t>(std::clamp(std::round(sum[c] * step * 256), 0.0, 1024.0));
    }
    for (const auto &[lamp, cells, before] : lamps) {
        if (!cells.inside(cell) || cells.at(cell) == 0) continue;
        const double full = brightness(lamp->light.color.r, lamp->light.color.g, lamp->light.color.b) / 255.0;
        Beam &beam = glow.beams.emplace_back();
        beam.lamp = lamp;
        const Place corner{static_cast<double>(cell.x) * kCellVoxels, static_cast<double>(cell.y) * kCellVoxels, 0};
        const Box own{corner, {corner[0] + kCellVoxels, corner[1] + kCellVoxels, Volume::kStories * kCellVoxels}};
        for (const Before &other : before) {
            if (!other.part.meets(own)) continue;
            const std::optional<Box> part = shades(*other.one->body, other.one->at, {lamp->x, lamp->y, Volume::kDown + kHangs}, own);
            if (part) beam.before.push_back({other.one, *part});
        }
        std::array<double, kFlat> &from = bright.emplace_back();
        for (int spot = 0; spot < kFlat; spot++) {
            const auto [dx, dy] = way(*lamp, spot);
            from[place(spot)] = full * lamp->light.strength(std::sqrt(dx * dx + dy * dy) / kCellVoxels);
            all[place(spot)] += from[place(spot)];
        }
    }
    for (auto &face : glow.falls) face.fill(256);
    for (std::size_t i = 0; i < glow.beams.size(); i++) {
        Beam &beam = glow.beams[i];
        for (int spot = 0; spot < kFlat; spot++) {
            const std::size_t at = place(spot);
            const auto [dx, dy] = way(*beam.lamp, spot);
            const bool under = std::max(std::abs(dx), std::abs(dy)) <= kCellVoxels / 2.0;
            const double far = std::sqrt(dx * dx + dy * dy + kHangs * kHangs);
            const double part = kDeep * bright[i][at] / all[at];
            auto side = [&](double toward) {
                if (under && toward > -kBehind) return 1.0;
                return toward > 0 ? std::min(1.0, 0.3 + 1.1 * toward / far) : 0;
            };
            const double shares[7] = {1, side(dy), side(dx), 0, side(-dy), side(-dx), kGlint};
            for (std::size_t face = 0; face < 7; face++) beam.falls[face][at] = static_cast<std::uint16_t>(std::lround(part * shares[face]));
            for (std::size_t face = 0; face < 6; face++) glow.falls[face][at] = static_cast<std::uint16_t>(glow.falls[face][at] + beam.falls[face][at] - beam.falls[0][at]);
        }
    }
}

void Tracer::glow(const Scene &scene) {
    std::vector<Lit> lamps;
    for (const Lamp &lamp : scene.lamps) {
        const int reach = static_cast<int>(std::ceil(lamp.light.radius));
        Lit &lit = lamps.emplace_back(Lit{&lamp, fieldOfView(scene.opaque, lamp.light.at, reach), {}});
        const double most = (lamp.light.radius + 1) * kCellVoxels;
        const Box around{{lamp.x - most, lamp.y - most, 0}, {lamp.x + most, lamp.y + most, Volume::kDown + kHangs}};
        for (const Volume::Caster &one : volume_.casters()) {
            // (Not whoever is right under it.)
            if (std::max(std::abs(one.at[0] + kCellVoxels / 2.0 - lamp.x), std::abs(one.at[1] + kCellVoxels / 2.0 - lamp.y)) <= kCellVoxels / 2.0) continue;
            if (const std::optional<Box> part = shades(*one.body, one.at, {lamp.x, lamp.y, Volume::kDown + kHangs}, around)) lit.before.push_back({&one, *part});
        }
    }
    const int wide = volume_.width();
    glows_.resize(place(wide * volume_.height()));
    crew_.share(volume_.height(), [&](int row) {
        for (int column = 0; column < wide; column++) {
            const Point cell{column, row};
            Glow &glow = glows_[place(row * wide + column)];
            const std::uint64_t around = volume_.about(cell);
            if (std::exchange(glow.around, around) != around) cover(cell, glow);
            shine(scene, lamps, cell, glow);
        }
    });
}

// Whether something stands between a voxel and a lamp: from right over it, or before the
// side that is seen if nothing is seen of its top, and what is under the ground from
// right over that, where its light comes in.
bool Tracer::dark(const Volume::Hit &hit, const Beam &beam, bool above) const {
    if (beam.before.empty()) return false;
    const int *way = kWay[above ? 0 : hit.face];
    Place from{hit.x + 0.5, hit.y + 0.5, hit.z + 0.5};
    for (std::size_t i = 0; i < 3; i++) from[i] += (0.5 + kBefore) * way[i];
    from[2] = std::max(from[2], Volume::kDown + kBefore);
    return std::any_of(beam.before.begin(), beam.before.end(), [&](const Before &other) {
        if (!other.part.meets({from, from})) return false;
        // (Nothing takes light from what it is a part of, or is in.)
        const Body &body = *other.one->body;
        const Place at{from[0] - other.one->at[0], from[1] - other.one->at[1], from[2] - other.one->at[2]};
        if (hit.z >= Volume::kDown && at[0] >= body.from[0] && at[0] <= body.to[0] && at[1] >= body.from[1] && at[1] <= body.to[1] && at[2] - 1 <= body.to[2]) return false;
        return stops(body, at, {beam.lamp->x - other.one->at[0], beam.lamp->y - other.one->at[1], Volume::kDown + kHangs - other.one->at[2]});
    });
}

// The colour a side of a voxel shows in: by how the thing looks that it is of, what it is
// made of there, and the light on it.
std::uint32_t Tracer::lit(const Volume::Hit &hit, const Paint &paint) const {
    const Glow &glow = glows_[place((hit.y >> 5) * volume_.width() + (hit.x >> 5))];
    const std::size_t spot = place((hit.y >> 2 & 7) * kCellBlocks + (hit.x >> 2 & 7));
    const bool above = !volume_.solid(hit.x, hit.y, hit.z + 1);
    std::size_t face = hit.z < Volume::kDown ? 0 : place(hit.face);
    // The sides at which it ends, if its top shows: an edge, which glints toward a lamp.
    unsigned ends = 0;
    for (int i = 1; above && face != 0 && i < 6; i++) {
        if (i != kBottom && !volume_.solid(hit.x + kWay[i][0], hit.y + kWay[i][1], hit.z)) ends |= 1U << i;
    }
    if (above && hit.z >= Volume::kDown && hit.face == kTop) {
        for (int i : {1, 2, 4, 5}) {
            if (!volume_.solid(hit.x + kWay[i][0], hit.y + kWay[i][1], hit.z)) ends |= 1U << i;
        }
    }
    int falls = glow.falls[face][spot];
    for (const Beam &beam : glow.beams) {
        const double dx = beam.lamp->x - hit.x - 0.5;
        const double dy = beam.lamp->y - hit.y - 0.5;
        const bool glints = ((ends >> kToX & 1) != 0 && dx > 0) || ((ends >> kFromX & 1) != 0 && dx < 0) || ((ends >> kToY & 1) != 0 && dy > 0) || ((ends >> kFromY & 1) != 0 && dy < 0);
        const int own = beam.falls[glints ? 6 : face][spot];
        falls += own - beam.falls[face][spot];
        if (own > 0 && dark(hit, beam, above)) falls -= own;
    }
    const std::array<std::uint16_t, 3> &light = glow.light[spot];
    int lr = light[0] * falls >> 8;
    int lg = light[1] * falls >> 8;
    int lb = light[2] * falls >> 8;
    int strength = kFaces[hit.face];
    if ((paint.matter & kCloud) != 0) {
        const int mean = (lr + lg + lb) / 3;
        lr = mean + (lr - mean) / 3;
        lg = mean + (lg - mean) / 3;
        lb = mean + (lb - mean) / 3;
        strength = kSoftFaces[hit.face];
    }
    const int layer = std::max(0, hit.z - Volume::kDown) / kBlockVoxels;
    strength = strength * std::max(0, kReach - layer) / kReach;
    strength = strength * (glow.open[place(hit.z / kBlockVoxels * kFlat) + spot] + 1) / 100;
    const int cool = (256 - std::min(256, strength)) / 8;
    const int r = std::min(255, (paint.r * lr * std::max(0, strength - cool / 3)) >> 16);
    const int g = std::min(255, (paint.g * lg * strength) >> 16);
    const int b = std::min(255, (paint.b * lb * (strength + cool)) >> 16);
    return 0xff000000U | static_cast<std::uint32_t>(r << 16 | g << 8 | b);
}

std::uint32_t Tracer::tone(const Volume::Hit &hit) const {
    const Paint &paint = hit.cube->paint(hit.block, hit.bit);
    const int bright = brightness(paint.r, paint.g, paint.b);
    auto toned = [&](int r, int g, int b, const int(&faces)[6]) {
        const int share = faces[hit.face];
        return 0xff000000U | static_cast<std::uint32_t>(std::min(255, r) * share / 100 << 16 | std::min(255, g) * share / 100 << 8 | std::min(255, b) * share / 100);
    };
    switch (lookOf(paint)) {
        case Look::kFelt:
            return toned((60 + bright) * 170 / 128, (60 + bright) * 96 / 128, (60 + bright) * 190 / 128, kSoftFaces);
        case Look::kStruck: {
            const int pale = 150 + bright / 3;
            return toned(pale * 5 / 4, pale, pale * 4 / 5, kSoftFaces);
        }
        case Look::kMemory: {
            const int step = std::min(bright, 200) / 16 * 16 * 3 / 4 + std::min(bright, 200) / 4;
            auto dim = [&](int dark, int own) { return std::max(0, dark * (step + 24) * 7 / 2560 + (own - bright) / 3); };
            return toned(dim(dark_.r, paint.r), dim(dark_.g, paint.g), dim(dark_.b, paint.b), kFaces);
        }
        default:
            return (paint.matter & kGlow) != 0 ? toned(paint.r, paint.g, paint.b, kSoftFaces) : lit(hit, paint);
    }
}

// The tone of a side, found once for all pixels that see it.
std::uint32_t Tracer::known(const Volume::Hit &hit) {
    if (plain) return 0xff000000U | static_cast<std::uint32_t>(hit.face * 40 + 20) * 0x10101U;
    if (!tones) return tone(hit);
    const std::uint64_t key = ((static_cast<std::uint64_t>(hit.x) << 14 | static_cast<std::uint64_t>(hit.y)) << 7 | static_cast<std::uint64_t>(hit.z)) << 3 | static_cast<std::uint64_t>(hit.face + 1);
    std::atomic<std::uint64_t> &kept = tones_[(key * 0x9e3779b97f4a7c15U) >> (64 - kTones)];
    const std::uint64_t there = kept.load(std::memory_order_relaxed);
    if (there >> 24 == key) return 0xff000000U | static_cast<std::uint32_t>(there & 0xffffffU);
    const std::uint32_t color = tone(hit);
    kept.store(key << 24 | (color & 0xffffffU), std::memory_order_relaxed);
    return color;
}

// What a line out of the eye meets: something solid, and what it is seen through before.
std::uint32_t Tracer::seen(const std::array<float, 3> &from, const std::array<float, 3> &way, float least, float most) {
    int sum[3] = {0, 0, 0};
    int left = 256;
    Volume::Hit last;
    last.x = -2;
    auto add = [&](std::uint32_t color, int share) {
        for (int c = 0; c < 3; c++) sum[c] += static_cast<int>(color >> (16 - 8 * c) & 0xff) * (left * share >> 8);
        left -= left * share >> 8;
    };
    volume_.along<&Volume::Cube::shown>(from, way, least, most, [&](const Volume::Hit &hit) {
        if (!through(hit.cube->paint(hit.block, hit.bit).matter)) {
            add(known(hit), 256);
            return true;
        }
        // (Glass shows where the line comes into it, and not again at every voxel.)
        if (std::abs(hit.x - last.x) + std::abs(hit.y - last.y) + std::abs(hit.z - last.z) != 1) add(known(hit), kVeil);
        last = hit;
        return left < 8;
    });
    if (left > 0) add(kNothing, 256);
    return 0xff000000U | static_cast<std::uint32_t>(sum[0] >> 8 << 16 | sum[1] >> 8 << 8 | sum[2] >> 8);
}

bool Tracer::paint(const Scene &scene, int width, int height, long tick) {
    auto clock = std::chrono::steady_clock::now();
    const Eye eye = scene.eye.value_or(Eye{});
    const bool changed = volume_.fill(scene, tick, crew_) || scene.changes != changes_ || scene.dark != dark_;
    times_.fill = since(clock);
    if (!changed && eye == eye_ && width == width_ && height == height_) return false;
    changes_ = scene.changes;
    dark_ = scene.dark;
    eye_ = eye;
    if (changed) {
        glow(scene);
        if (tones_.empty()) {
            tones_ = std::vector<std::atomic<std::uint64_t>>(std::size_t{1} << kTones);
        } else {
            for (auto &tone : tones_) tone.store(0, std::memory_order_relaxed);
        }
    }
    times_.glow = since(clock);
    width_ = width;
    height_ = height;
    pixels_.resize(static_cast<std::size_t>(width) * height);

    const double ahead[3] = {std::cos(eye.turn) * std::cos(eye.up), std::sin(eye.turn) * std::cos(eye.up), std::sin(eye.up)};
    const double right[3] = {-std::sin(eye.turn), std::cos(eye.turn), 0};
    const double above[3] = {-std::cos(eye.turn) * std::sin(eye.up), -std::sin(eye.turn) * std::sin(eye.up), std::cos(eye.up)};
    const double pixel = 2 * std::tan(eye.high / 2) / height;
    const std::array<float, 3> from{static_cast<float>(eye.x), static_cast<float>(eye.y), static_cast<float>(eye.z + Volume::kDown)};
    constexpr float kFarthest = 4096;
    // By squares of so many pixels: no line of one is farther from that through its middle
    // than half of it, so that all go as far at once as nothing is that near.
    constexpr int kSquare = 8;
    auto way = [&](double x, double y) {
        const double side = (x - width / 2.0) * pixel;
        const double up = (height / 2.0 - y) * pixel;
        std::array<float, 3> way{};
        for (std::size_t i = 0; i < 3; i++) way[i] = static_cast<float>(ahead[i] + right[i] * side + above[i] * up);
        return way;
    };
    const auto apart = static_cast<float>(kBlockVoxels / (kSquare / 2.0 * pixel * std::numbers::sqrt2));
    crew_.share((height + kSquare - 1) / kSquare, [&](int band) {
        const int top = band * kSquare;
        for (int left = 0; left < width; left += kSquare) {
            const float least = volume_.clear(from, way(left + kSquare / 2.0, top + kSquare / 2.0), apart);
            for (int y = top; y < std::min(height, top + kSquare); y++) {
                for (int x = left; x < std::min(width, left + kSquare); x++) {
                    pixels_[static_cast<std::size_t>(y) * width + x] = seen(from, way(x + 0.5, y + 0.5), least, kFarthest);
                }
            }
        }
    });
    times_.trace = since(clock);
    return true;
}

}  // namespace lucerna
