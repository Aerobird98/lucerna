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

constexpr int kWay[6][3] = {{0, 0, 1}, {0, 1, 0}, {1, 0, 0}, {0, 0, -1}, {0, -1, 0}, {-1, 0, 0}};
constexpr std::uint32_t kNothing = 0xff05050aU;

std::uint64_t told(std::uint64_t sum, double value) { return mixed(sum, std::bit_cast<std::uint64_t>(value)); }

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
        for (Point at : Area{0, 0, 3, 3}) {
            const Point beside = cell + at - Point{1, 1};
            const Volume::Cube *cube = Volume::inside(beside) ? volume_.cube(beside.x, beside.y, above / kCellBlocks) : nullptr;
            const bool empty = cube == nullptr || cube->empty();
            any = any || !empty;
            for (int y = 0; y < kCellBlocks; y++) {
                std::uint8_t *row = over.data() + (at.y * kCellBlocks + y) * kWide + at.x * kCellBlocks;
                const std::uint64_t *from = empty ? nullptr : cube->solid.data() + (above % kCellBlocks * kCellBlocks + y) * kCellBlocks;
                for (int x = 0; x < kCellBlocks; x++) row[x] = empty ? 0 : static_cast<std::uint8_t>(std::popcount(from[x]));
            }
        }
        if (!any) continue;
        for (std::size_t i = 0; i < kAll; i++) past[i] = static_cast<std::uint16_t>(sky[i] * (64 - over[i]) >> 6);
        for (std::size_t i = 1; i + 1 < kAll; i++) line[i] = static_cast<std::uint16_t>(past[i - 1] + 2 * past[i] + past[i + 1]);
        for (std::size_t i = kWide; i + kWide < kAll; i++) sky[i] = static_cast<std::uint16_t>((line[i - kWide] + 2 * line[i] + line[i + kWide]) >> 4);
        for (int spot = 0; spot < kFlat; spot++) {
            const std::size_t at = place((kCellBlocks + spot / kCellBlocks) * kWide + kCellBlocks + spot % kCellBlocks);
            glow.open[place(layer * kFlat + spot)] = static_cast<std::uint8_t>(openness(sky[at], over[at]) * 16 - 1);
        }
    }
}

// The light on a cell of the window, and how much of it each lamp gives to each side of a voxel
// there.
void Tracer::shine(const Scene &scene, const std::vector<Lit> &lamps, Point cell, Glow &glow) const {
    const Point own = cell + volume_.corner();
    const std::pair<int, int> first{own.x * kCellBlocks, own.y * kCellBlocks};
    const Place corner{static_cast<double>(own.x) * kCellVoxels, static_cast<double>(own.y) * kCellVoxels, 0};
    const Box all{corner, {corner[0] + kCellVoxels, corner[1] + kCellVoxels, Volume::kStories * kCellVoxels}};
    for (int spot = 0; spot < kFlat; spot++) glow.light[place(spot)] = stepped(between(scene.light, first, spot));
    auto way = [&](double x, double y, int spot) {
        return std::pair{x - (first.first + spot % kCellBlocks + 0.5) * kBlockVoxels, y - (first.second + spot / kCellBlocks + 0.5) * kBlockVoxels};
    };
    std::array<double, kFlat> sum{};
    sum.fill(kStray);
    std::vector<std::array<double, kFlat>> bright;
    glow.beams.clear();
    for (const auto &[lamp, cells, before, key] : lamps) {
        if (!cells->inside(own) || cells->at(own) == 0) continue;
        const double full = brightness(lamp->light.color.r, lamp->light.color.g, lamp->light.color.b) / 255.0;
        Beam &beam = glow.beams.emplace_back(Beam{lamp->x, lamp->y, {}, {}});
        for (const Before &other : before) {
            if (!other.part.meets(all)) continue;
            const std::optional<Box> part = shades(*other.one.body, other.one.at, {lamp->x, lamp->y, Volume::kDown + kHangs}, all);
            if (part) beam.before.push_back({other.one, *part});
        }
        std::array<double, kFlat> &from = bright.emplace_back();
        for (int spot = 0; spot < kFlat; spot++) {
            const auto [dx, dy] = way(lamp->x, lamp->y, spot);
            from[place(spot)] = full * lamp->light.strength(std::sqrt(dx * dx + dy * dy) / kCellVoxels);
            sum[place(spot)] += from[place(spot)];
        }
    }
    for (auto &face : glow.falls) face.fill(256);
    for (std::size_t i = 0; i < glow.beams.size(); i++) {
        Beam &beam = glow.beams[i];
        for (int spot = 0; spot < kFlat; spot++) {
            const std::size_t at = place(spot);
            const auto [dx, dy] = way(beam.x, beam.y, spot);
            // (What is right under it is lit from all about, but not what looks away.)
            const bool under = std::max(std::abs(dx), std::abs(dy)) <= kCellVoxels / 2.0;
            const double far = std::sqrt(dx * dx + dy * dy + kHangs * kHangs);
            const double part = kDeep * bright[i][at] / sum[at];
            const double shares[7] = {1, slant(dy, far, under), slant(dx, far, under), 0, slant(-dy, far, under), slant(-dx, far, under), kGlint};
            for (std::size_t face = 0; face < 7; face++) beam.falls[face][at] = static_cast<std::uint16_t>(std::lround(part * shares[face]));
            for (std::size_t face = 0; face < 6; face++) glow.falls[face][at] = static_cast<std::uint16_t>(glow.falls[face][at] + beam.falls[face][at] - beam.falls[0][at]);
        }
    }
}

// The lamps that give any light in the window, each with what stands in that.
std::vector<Tracer::Lit> Tracer::lamps(const Scene &scene) {
    if (!std::ranges::equal(opaque_.all(), scene.opaque.all())) {
        opaque_ = scene.opaque;
        views_.clear();
    }
    for (View &view : views_) view.used = false;
    const Point corner = volume_.corner();
    std::vector<std::size_t> which;
    std::vector<Lit> lamps;
    for (const Lamp &lamp : scene.lamps) {
        const int reach = static_cast<int>(std::ceil(lamp.light.radius));
        const Point at = lamp.light.at;
        if (!Area{corner.x - reach, corner.y - reach, Volume::kWide + 2 * reach, Volume::kWide + 2 * reach}.has(at)) continue;
        auto view = std::find_if(views_.begin(), views_.end(), [&](const View &one) { return one.at == at && one.reach == reach; });
        if (view == views_.end()) view = views_.insert(view, View{at, reach, fieldOfView(scene.opaque, at, reach), true});
        view->used = true;
        which.push_back(static_cast<std::size_t>(view - views_.begin()));
        Lit &lit = lamps.emplace_back(Lit{&lamp, nullptr, {}, 0});
        lit.key = told(told(told(1, lamp.x), lamp.y), lamp.light.radius);
        lit.key = mixed(lit.key, static_cast<std::uint64_t>(lamp.light.color.r << 16 | lamp.light.color.g << 8 | lamp.light.color.b));
        const double most = (lamp.light.radius + 1) * kCellVoxels;
        const Box around{{lamp.x - most, lamp.y - most, 0}, {lamp.x + most, lamp.y + most, Volume::kDown + kHangs}};
        for (const Volume::Caster &one : volume_.casters()) {
            // (Not whoever is right under it.)
            if (std::max(std::abs(one.at[0] + kCellVoxels / 2.0 - lamp.x), std::abs(one.at[1] + kCellVoxels / 2.0 - lamp.y)) <= kCellVoxels / 2.0) continue;
            if (const std::optional<Box> part = shades(*one.body, one.at, {lamp.x, lamp.y, Volume::kDown + kHangs}, around)) lit.before.push_back({one, *part});
        }
    }
    for (std::size_t i = 0; i < lamps.size(); i++) lamps[i].cells = &views_[which[i]].cells;
    return lamps;
}

// The light on all cells of the window: on each found again only if anything else is there or
// about it, or another light falls there.
void Tracer::glow(const Scene &scene) {
    const std::vector<Lit> lamps = this->lamps(scene);
    const Point corner = volume_.corner();
    std::atomic<bool> old = scene.dark != std::exchange(dark_, scene.dark);
    auto light = [&](Point at) {
        if (!scene.light.inside(at)) return std::uint64_t{0};
        const std::array<float, 3> &value = scene.light.at(at);
        return mixed(paired(std::bit_cast<int>(value[0]), std::bit_cast<int>(value[1])), std::bit_cast<std::uint32_t>(value[2]));
    };
    crew_.share(Volume::kWide, [&](int row) {
        for (int column = 0; column < Volume::kWide; column++) {
            const Point cell{column, row};
            const Point own = cell + corner;
            bool any = false;
            for (int story = 0; story < Volume::kStories; story++) any = any || !volume_.cube(column, row, story)->empty();
            if (!any) continue;
            const std::uint64_t about = volume_.about(cell);
            std::uint64_t key = about;
            for (Point at : Area{own.x - 1, own.y - 1, 3, 3}) key = mixed(key, light(at));
            const Box all{{static_cast<double>(own.x) * kCellVoxels, static_cast<double>(own.y) * kCellVoxels, 0},
                          {(own.x + 1.0) * kCellVoxels, (own.y + 1.0) * kCellVoxels, Volume::kStories * kCellVoxels}};
            for (const Lit &lit : lamps) {
                if (!lit.cells->inside(own) || lit.cells->at(own) == 0) continue;
                key = mixed(key, lit.key);
                for (const Before &other : lit.before) {
                    if (other.part.meets(all)) key = mixed(key, other.one.key);
                }
            }
            const std::size_t slot = volume_.slot(cell);
            Glow &glow = glows_[slot];
            if (std::exchange(glow.key, key) == key) continue;
            if (std::exchange(glow.about, about) != about) cover(cell, glow);
            shine(scene, lamps, cell, glow);
            // (Ages go round: then no tone may be left of the last time.)
            if (++ages_[slot] == 0) {
                ages_[slot] = 1;
                old = true;
            }
        }
    });
    std::erase_if(views_, [](const View &view) { return !view.used; });
    if (!old) return;
    for (auto &tone : tones_) tone.store(0, std::memory_order_relaxed);
}

// Whether something stands between a voxel and a lamp: from right over it, or before the
// side that is seen if nothing is seen of its top, and what is under the ground from
// right over that, where its light comes in.
bool Tracer::dark(const Volume::Hit &hit, const Beam &beam, bool above) const {
    if (beam.before.empty()) return false;
    const int *way = kWay[above ? 0 : hit.face];
    const Point corner = volume_.corner();
    Place from{corner.x * kCellVoxels + hit.x + 0.5, corner.y * kCellVoxels + hit.y + 0.5, hit.z + 0.5};
    for (std::size_t i = 0; i < 3; i++) from[i] += (0.5 + kBefore) * way[i];
    from[2] = std::max(from[2], Volume::kDown + kBefore);
    return std::any_of(beam.before.begin(), beam.before.end(), [&](const Before &other) {
        if (!other.part.meets({from, from})) return false;
        // (Nothing takes light from what it is a part of, or is in.)
        const Body &body = *other.one.body;
        const Place &cell = other.one.at;
        const Place at{from[0] - cell[0], from[1] - cell[1], from[2] - cell[2]};
        if (hit.z >= Volume::kDown && at[0] >= body.from[0] && at[0] <= body.to[0] && at[1] >= body.from[1] && at[1] <= body.to[1] && at[2] - 1 <= body.to[2]) return false;
        return stops(body, at, {beam.x - cell[0], beam.y - cell[1], Volume::kDown + kHangs - cell[2]});
    });
}

// A side of a voxel in the light that falls on it.
Tone Tracer::fallen(const Volume::Hit &hit, const Paint &paint) const {
    const Glow &glow = glows_[volume_.slot({hit.x >> 5, hit.y >> 5})];
    const std::size_t spot = place((hit.y >> 2 & 7) * kCellBlocks + (hit.x >> 2 & 7));
    const bool above = !volume_.solid(hit.x, hit.y, hit.z + 1);
    const std::size_t face = hit.z < Volume::kDown ? 0 : place(hit.face);
    // The sides at which it ends, if its top shows: an edge, which glints toward a lamp.
    std::array<bool, 6> ends{};
    if (above && hit.z >= Volume::kDown && hit.face != kBottom) {
        for (std::size_t i : {kToY, kToX, kFromY, kFromX}) ends[i] = !volume_.solid(hit.x + kWay[i][0], hit.y + kWay[i][1], hit.z);
    }
    int falls = glow.falls[face][spot];
    for (const Beam &beam : glow.beams) {
        const double dx = beam.x - volume_.corner().x * kCellVoxels - hit.x - 0.5;
        const double dy = beam.y - volume_.corner().y * kCellVoxels - hit.y - 0.5;
        const bool glints = (ends[kToX] && dx > 0) || (ends[kFromX] && dx < 0) || (ends[kToY] && dy > 0) || (ends[kFromY] && dy < 0);
        const int own = beam.falls[glints ? 6 : face][spot];
        falls += own - beam.falls[face][spot];
        if (own > 0 && dark(hit, beam, above)) falls -= own;
    }
    return lit({paint.r, paint.g, paint.b}, paint.matter, hit.face, {glow.light[spot], falls, rounds(hit.z - Volume::kDown, kBlockVoxels), glow.open[place(hit.z / kBlockVoxels * kFlat) + spot]});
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
    const Point over{rounds(static_cast<int>(std::floor(eye.x)), kCellVoxels), rounds(static_cast<int>(std::floor(eye.y)), kCellVoxels)};
    const bool changed = volume_.fill(scene, over, tick, crew_) || scene.changes != changes_;
    if (!changed && eye == eye_ && width == width_ && height == height_) return false;
    if (changed) glow(scene);
    changes_ = scene.changes;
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
