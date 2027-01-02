#include "tracer.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <numbers>
#include <utility>

#include "parts.hpp"
#include "tones.hpp"

namespace lucerna {

namespace {

constexpr std::uint32_t kNothing = 0xff05050aU;
// How deep water shows that has nothing under it.
constexpr int kBottomless = kCellVoxels;
// How far behind a voxel something still may be of the same figure.
constexpr float kBehind = kCellVoxels / 2.0F;
// What a line that is not gone along begins at.
constexpr float kNever = std::numeric_limits<float>::infinity();

// Which block of its cell a voxel is on.
std::size_t spotOf(const Volume::Hit &hit) { return place((hit.y >> 2 & 7) * kCellBlocks + (hit.x >> 2 & 7)); }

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
        lying.push_back({&pile.solid, places.back(), (volume_.ground(cell) - kEarth + kUnder) / kBlockVoxels});
    }
    shades_.fall(scene, lying, places, crew_);

    const Casts casts(scene.lamps, volume_.casters());
    dark_ = scene.dark;
    std::atomic<bool> changed = false;
    crew_.share(Volume::kWide, [&](int row) {
        for (int column = 0; column < Volume::kWide; column++) {
            const Point cell{column, row};
            if (volume_.pile(cell).empty()) continue;
            const Point own = cell + corner;
            // (All places that its voxels are asked at, also before its sides.)
            const double ground = volume_.ground(cell);
            const Box all{{own.x * kCellVoxels - kBefore, own.y * kCellVoxels - kBefore, ground}, {(own.x + 1) * kCellVoxels + kBefore, (own.y + 1) * kCellVoxels + kBefore, ground + Volume::kStories * kCellVoxels}};
            const std::size_t slot = volume_.slot(cell);
            Glow &glow = glows_[slot];
            glow.shade = &shades_.at({own.x * kCellBlocks, own.y * kCellBlocks});
            glow.before.clear();
            std::uint64_t sum = mixed(mixed(volume_.about(cell), glow.shade->sum), static_cast<std::uint64_t>(dark_.r << 16 | dark_.g << 8 | dark_.b));
            if (air_) sum = mixed(mixed(sum, std::bit_cast<std::uint64_t>(*time_)), toward(cell));
            for (const Beam &beam : glow.shade->beams) {
                sum = summed(sum, std::array{beam.lamp.x, beam.lamp.y});
                glow.before.push_back(casts.before(beam.lamp, all));
                for (const Before &other : glow.before.back()) sum = mixed(sum, other.one.key);
            }
            if (volume_.pile(cell).water) {
                std::uint64_t water = 1;
                for (Point at : Area{own.x - 1, own.y - 1, 3, 3}) {
                    const auto [red, green, blue] = scene.water.inside(at) ? scene.water.at(at) : std::array{-1.0F, 0.0F, 0.0F};
                    water = mixed(mixed(water, std::bit_cast<std::uint64_t>(std::array{red, green})), std::bit_cast<std::uint32_t>(blue));
                }
                if (std::exchange(glow.water, water) != water) glow.keeps = keeps(scene, {own.x * kCellBlocks, own.y * kCellBlocks});
                sum = mixed(sum, water);
            }
            if (std::exchange(glow.sum, sum) == sum) continue;
            changed = true;
            ages_[slot]++;
        }
    });
    return changed;
}

// The rings that run now on the water in the window, and over which cells they do. Whether any of
// that is other than before.
bool Tracer::stir(const Scene &scene, long tick) {
    const Point corner = volume_.corner();
    std::vector<Swell> swells;
    for (const Ring &ring : scene.rings) {
        const int step = stepOf(ring, tick);
        const Point cell = ring.cell() - corner;
        if (step >= 0 && Volume::inside(cell) && volume_.pile(cell).water) swells.push_back(swell(scene, ring, step, volume_.ground(cell) + *volume_.pile(cell).water));
    }
    const bool changed = !std::ranges::equal(swells, swells_, {}, &Swell::sum, &Swell::sum);
    if (swells.empty() && !changed) return false;
    swells_ = std::move(swells);
    for (auto &cell : stirs_) cell.clear();
    for (const Swell &swell : swells_) {
        auto cell = [&](double at) { return static_cast<int>(std::floor(at / kCellVoxels)); };
        const Point first = Point{cell(swell.x - swell.front), cell(swell.y - swell.front)} - corner;
        const Point last = Point{cell(swell.x + swell.front), cell(swell.y + swell.front)} - corner;
        for (Point at : Area{first.x, first.y, last.x - first.x + 1, last.y - first.y + 1}) {
            if (Volume::inside(at)) stirs_[volume_.slot(at)].push_back(&swell);
        }
    }
    return changed;
}

// The sum of all that can stand between the sun, or the moon, and what is on a cell.
std::uint64_t Tracer::toward(Point cell) const {
    // From one row of cells to the next on the way there, and how much aside and up that goes.
    const auto &[x, y, up] = air_->toward();
    const bool across = std::abs(x) > std::abs(y);
    const float along = across ? x : y;
    const float aside = (across ? y : x) / std::abs(along);
    const float rises = up / std::abs(along) * kCellVoxels;
    const int foot = volume_.ground(cell) - kEarth + volume_.pile(cell).foot;
    std::uint64_t sum = 0;
    for (int far = 1; far < Volume::kWide; far++) {
        const float least = static_cast<float>(foot) + static_cast<float>(far - 1) * rises;
        if (least >= static_cast<float>(volume_.highest())) break;
        const auto [from, to] = std::minmax({static_cast<float>(far - 1) * aside, static_cast<float>(far + 1) * aside});
        for (int i = static_cast<int>(std::floor(from)); static_cast<float>(i) < to + 1; i++) {
            const int on = along < 0 ? -far : far;
            const Point at = cell + (across ? Point{on, i} : Point{i, on});
            if (Volume::inside(at) && static_cast<float>(volume_.top(at)) > least) sum = mixed(mixed(mixed(sum, paired(far, i)), volume_.pile(at).key), static_cast<std::uint32_t>(volume_.ground(at)));
        }
    }
    return sum;
}

// How far over the ground a side of a voxel is that looks at that.
int Tracer::over(const Volume::Hit &hit) const {
    const int *way = kToward[hit.face];
    return hit.z - volume_.ground({(hit.x + way[0]) >> 5, (hit.y + way[1]) >> 5});
}

// Where the light on a voxel is asked for: right over it, or before the side that is seen if
// nothing is of its top.
Place Tracer::before(const Volume::Hit &hit, bool above) const {
    const int *way = kToward[above ? kTop : hit.face];
    Place at{hit.x + 0.5, hit.y + 0.5, hit.z + 0.5};
    for (std::size_t i = 0; i < 3; i++) at[i] += (0.5 + kBefore) * way[i];
    return at;
}

// Whether something stands between a voxel and a lamp. What is under the ground is asked from
// right over that, where its light comes in.
bool Tracer::dark(const Volume::Hit &hit, const Lamp &lamp, const std::vector<Before> &before, bool above) const {
    const Point corner = volume_.corner();
    const Place at = this->before(hit, above);
    const Place from{corner.x * kCellVoxels + at[0], corner.y * kCellVoxels + at[1], std::max(at[2], hit.z - over(hit) + kBefore)};
    return std::any_of(before.begin(), before.end(), [&](const Before &other) {
        // (Nothing takes light from what it is a part of, or is in.)
        const Body &body = *other.one.body;
        const Place at{from[0] - other.one.at[0], from[1] - other.one.at[1], from[2] - other.one.at[2]};
        if (over(hit) >= 0 && at[0] >= body.from[0] && at[0] <= body.to[0] && at[1] >= body.from[1] && at[1] <= body.to[1] && at[2] - 1 <= body.to[2]) return false;
        return other.takes(lamp, from);
    });
}

// Whether something solid stands between a voxel and the sun, or the moon.
bool Tracer::shaded(const Volume::Hit &hit, bool above) const {
    const Place at = before(hit, above);
    std::array<Volume::Ways, 3> from{}, ways{};
    for (std::size_t i = 0; i < 3; i++) std::tie(from[i][0], ways[i][0]) = std::pair{static_cast<float>(at[i]), air_->toward()[i]};
    Volume::Ways least;
    least.fill(kNever);
    least[0] = 0;
    bool dark = false;
    volume_.along(from, ways, least, [&](std::size_t, const Volume::Hit &other) {
        const Paint &paint = other.cube->paint(other.block, other.bit);
        dark = !through(paint.matter) && (paint.matter & kGlow) == 0 && lookOf(paint) != Look::kFelt;
        return dark;
    });
    return dark;
}

// A side of a voxel in the light that falls on it.
Tone Tracer::fallen(const Volume::Hit &hit, const Paint &paint, const Tone &own, bool raised) const {
    const Glow &glow = glows_[volume_.slot({hit.x >> 5, hit.y >> 5})];
    const Shade &shade = *glow.shade;
    const std::size_t spot = spotOf(hit);
    // (Into the ground light comes from right over it. All sides of a voxel at an edge glint,
    // as does the bevel of a stone, whichever way the lamp is.)
    const bool above = !volume_.solid(hit.x, hit.y, hit.z + 1);
    const bool edge = above && hit.face != kBottom && !(volume_.solid(hit.x + 1, hit.y, hit.z) && volume_.solid(hit.x - 1, hit.y, hit.z) && volume_.solid(hit.x, hit.y + 1, hit.z) && volume_.solid(hit.x, hit.y - 1, hit.z));
    const std::size_t face = over(hit) < 0 ? kTop : edge ? kRimmed
                                                         : hit.face;
    int falls = shade.falls[face][spot];
    for (std::size_t i = 0; i < shade.beams.size(); i++) {
        const int own = shade.beams[i].falls[face][spot];
        if (own > 0 && dark(hit, shade.beams[i].lamp, glow.before[i], above)) falls -= own;
    }
    const int high = rounds(hit.over, kBlockVoxels);
    const int layer = std::clamp(high + kUnder / kBlockVoxels, 0, kLayers - 1);
    const int open = shade.open[place(layer * kFlat) + spot];
    Tone tone = lit(own, paint.matter, hit.face, {shade.light[spot], falls, high, open}, raised);
    if (!air_) return tone;
    const int *way = kToward[hit.face];
    const auto &toward = air_->toward();
    const bool faces = edge || toward[0] * static_cast<float>(way[0]) + toward[1] * static_cast<float>(way[1]) + toward[2] * static_cast<float>(way[2]) > 0;
    const auto &day = air_->light(place(edge ? int{kRimmed} : hit.face), faces && !shaded(hit, above), (open + 1) * Air::kOpen / 256);
    for (std::size_t c = 0; c < 3; c++) tone[c] = std::min(255, (tone[c] * air_->lamps() + own[c] * day[c] * (raised ? 3 : 2) / 2) >> 8);
    return tone;
}

// The colour a side of a voxel shows in: by how the thing looks that it is of, what it is
// made of there, and the light on it; and by the mark of its cell, if it is of the ground or in
// that.
std::uint32_t Tracer::tone(const Volume::Hit &hit, bool raised) const {
    const Paint &paint = hit.cube->paint(hit.block, hit.bit);
    const Point cell{hit.x >> 5, hit.y >> 5};
    const Glow &glow = glows_[volume_.slot(cell)];
    Tone own{paint.r, paint.g, paint.b};
    if (isWater(paint)) {
        for (int c = 0; c < 3; c++) own[place(c)] = own[place(c)] * kept(glow.keeps[spotOf(hit)], c) >> 8;
    }
    const int past = (paint.matter & kLies) != 0 ? glow.shade->past[spotOf(hit)] : 0;
    Tone tone = shownAs(lookOf(paint), own, paint.matter, hit.face, past, dark_, [&] { return fallen(hit, paint, own, raised); });
    const std::optional<Color> &mark = volume_.pile(cell).mark;
    if (mark && ((paint.matter & kLies) != 0 || hit.over < 0) && hit.over >= -kUnder) tone = marked(tone, *mark);
    return pixel(tone);
}

// The tone of a side, found once for all pixels that see it, and all pictures in which the
// light on it is the same.
std::uint32_t Tracer::known(const Volume::Hit &hit, bool raised) {
    // So many bits has the number of a side, and the rest are the age of the light there.
    constexpr int kSides = 34;
    static_assert(Volume::kCells == 1 << 12 && Volume::kStories * kCellVoxels <= 1 << 8);
    const std::size_t slot = volume_.slot({hit.x >> 5, hit.y >> 5});
    const std::uint64_t cell = static_cast<std::uint64_t>(slot) << 10 | static_cast<std::uint64_t>((hit.y & 31) << 5 | (hit.x & 31));
    const std::uint64_t side = ((cell << 8 | static_cast<std::uint64_t>(hit.over + kEarth)) << 3 | static_cast<std::uint64_t>(hit.face)) << 1 | (raised ? 1 : 0);
    const std::uint64_t number = static_cast<std::uint64_t>(ages_[slot]) << kSides | side;
    // That is spread over all bits, so that no two come to the same: the first of these are
    // where the tone is kept, and the others are kept with it.
    const std::uint64_t spread = (number << (kColors - kTones)) * 0x9e3779b97f4a7c15U;
    std::atomic<std::uint64_t> &kept = tones_[spread >> (64 - kTones)];
    const std::uint64_t own = spread << kTones;
    const std::uint64_t there = kept.load(std::memory_order_relaxed);
    if ((there ^ own) >> kColors == 0) return 0xff000000U | static_cast<std::uint32_t>(there & 0xffffffU);
    const std::uint32_t color = tone(hit, raised);
    kept.store(own | (color & 0xffffffU), std::memory_order_relaxed);
    return color;
}

// That of a voxel as it shows from so far off.
std::uint32_t Tracer::far(std::uint32_t color, const std::array<float, 3> &from, const Volume::Hit &hit) const {
    return air_ ? air_->far(color, {static_cast<float>(hit.x) + 0.5F - from[0], static_cast<float>(hit.y) + 0.5F - from[1], static_cast<float>(hit.z) + 0.5F - from[2]}) : color;
}

// What a line out of the eye meets: something solid, and what it is seen through before.
struct Tracer::Sight {
    int sum[3] = {0, 0, 0};
    int left = 256;
    int x = -2, y = 0, z = 0;  // The last voxel that it went through.
    std::optional<Volume::Hit> water, solid;
    bool raised = false;  // Whether that is an upper edge.
    Wave wave;
    std::uint32_t image = kNothing, mirrored = 0;

    void add(std::uint32_t color, int share) {
        for (int c = 0; c < 3; c++) sum[c] += static_cast<int>(color >> (16 - 8 * c) & 0xff) * (left * share >> 8);
        left -= left * share >> 8;
    }
};

// What stands on the ground stands out from what is behind it, whatever the colours of both: lit
// are its upper edges, all voxels right over which the eye sees that and nothing more of it. What
// glows needs none.
void Tracer::raise(const std::array<float, 3> &from, Sights &sights) const {
    std::array<Volume::Ways, 3> eyes, over{};
    Volume::Ways least, most{};
    for (std::size_t i = 0; i < 3; i++) eyes[i].fill(from[i]);
    least.fill(kNever);
    bool any = false;
    for (std::size_t line = 0; line < Volume::kLines; line++) {
        const std::optional<Volume::Hit> &hit = sights[line].solid;
        if (!hit) continue;
        if ((hit->cube->paint(hit->block, hit->bit).matter & kLies) != 0 || volume_.solid(hit->x, hit->y, hit->z + 1)) continue;
        // (Through the middle of the voxel over it, and on for as far as it may reach.)
        const std::array<float, 3> at{static_cast<float>(hit->x) + 0.5F, static_cast<float>(hit->y) + 0.5F, static_cast<float>(hit->z) + 1.5F};
        for (std::size_t i = 0; i < 3; i++) over[i][line] = at[i] - from[i];
        least[line] = 1;
        most[line] = 1 + kBehind / std::hypot(over[0][line], over[1][line], over[2][line]);
        any = true;
    }
    if (!any) return;
    volume_.along(eyes, over, least, [&](std::size_t line, const Volume::Hit &hit) {
        const Paint &paint = hit.cube->paint(hit.block, hit.bit);
        if (through(paint.matter)) return false;
        sights[line].raised = (paint.matter & kLies) != 0 || hit.far > most[line];
        return true;
    });
}

// From the face of water a line goes on as from a mirror: as if the eye were as far under that as it
// is over it, and looked up through the middle of the voxel.
void Tracer::mirror(const std::array<float, 3> &from, Sights &sights) {
    const Point corner = volume_.corner();
    std::array<Volume::Ways, 3> eyes, up{};
    Volume::Ways least;
    for (std::size_t i = 0; i < 3; i++) eyes[i].fill(from[i]);
    least.fill(kNever);
    for (std::size_t line = 0; line < Volume::kLines; line++) {
        Sight &sight = sights[line];
        if (!sight.water || sight.water->face != kTop) continue;
        const auto [x, y, z] = std::array{sight.water->x, sight.water->y, sight.water->z};
        const std::size_t slot = volume_.slot({x >> 5, y >> 5});
        sight.wave = waveAt(x + corner.x * kCellVoxels, y + corner.y * kCellVoxels, z, stirs_[slot]);
        sight.wave.light = glows_[slot].shade->light[spotOf(*sight.water)];
        const float aside = static_cast<float>(sight.wave.aside) / 2;
        const float top = static_cast<float>(z) + 1;
        eyes[2][line] = 2 * top - from[2];
        const std::array<float, 3> at{static_cast<float>(x) + 0.5F + aside, static_cast<float>(y) + 0.5F - aside, top};
        for (std::size_t i = 0; i < 3; i++) up[i][line] = at[i] - eyes[i][line];
        // (What it meets it does no nearer than there.)
        least[line] = 1.001F;
        // (The flatter it is looked at, the more it does.)
        const float flat = 1 - up[2][line] / std::hypot(up[0][line], up[1][line], up[2][line]);
        sight.mirrored = static_cast<std::uint32_t>(256 * flat * flat * flat);
        if (air_) sight.image = air_->sky({up[0][line], up[1][line], up[2][line]});
    }
    volume_.along(eyes, up, least, [&](std::size_t line, const Volume::Hit &hit) {
        const Paint &paint = hit.cube->paint(hit.block, hit.bit);
        if (through(paint.matter) || lookOf(paint) == Look::kFelt) return false;
        sights[line].image = far(known(hit), {from[0], from[1], eyes[2][line]}, hit);
        return true;
    });
}

// The colours of what lines out of the eye meet, from so far on.
Tracer::Row Tracer::seen(const std::array<float, 3> &from, const std::array<Volume::Ways, 3> &ways, float least) {
    Sights sights;
    std::array<Volume::Ways, 3> eyes;
    for (std::size_t i = 0; i < 3; i++) eyes[i].fill(from[i]);
    Volume::Ways first;
    first.fill(least);
    bool wet = false;
    volume_.along(eyes, ways, first, [&](std::size_t line, const Volume::Hit &hit) {
        Sight &sight = sights[line];
        const Paint *paint = hit.cube->clear ? &hit.cube->paint(hit.block, hit.bit) : nullptr;
        if (paint == nullptr || !through(paint->matter)) {
            sight.solid = hit;
            return true;
        }
        // (What else is seen through shows before the face of water, but not under it.)
        if (sight.water) return false;
        if (isWater(*paint)) {
            sight.water = hit;
            wet = true;
            return false;
        }
        // (Glass shows where the line comes into it, and not again at every voxel.)
        if (std::abs(hit.x - sight.x) + std::abs(hit.y - sight.y) + std::abs(hit.z - sight.z) != 1) sight.add(far(known(hit), from, hit), kVeil);
        sight.x = hit.x;
        sight.y = hit.y;
        sight.z = hit.z;
        return sight.left < 8;
    });
    raise(from, sights);
    if (wet) mirror(from, sights);
    Row row{};
    for (std::size_t line = 0; line < Volume::kLines; line++) {
        Sight &sight = sights[line];
        std::uint32_t color = sight.solid ? far(known(*sight.solid, sight.raised), from, *sight.solid) : kNothing;
        if (air_ && !sight.solid && !sight.water) color = air_->sky({ways[0][line], ways[1][line], ways[2][line]});
        if (sight.water) {
            const Volume::Hit &face = *sight.water;
            const int deep = sight.solid ? std::max(0, face.z - sight.solid->z) : kBottomless;
            const std::uint32_t keeps = glows_[volume_.slot({face.x >> 5, face.y >> 5})].keeps[spotOf(face)];
            color = far(drowned(color, static_cast<std::uint32_t>(deep), known(face), keeps, sight.wave, sight.image, sight.mirrored), from, face);
        }
        sight.add(color, 256);
        row[line] = 0xff000000U | static_cast<std::uint32_t>(sight.sum[0] >> 8 << 16 | sight.sum[1] >> 8 << 8 | sight.sum[2] >> 8);
    }
    return row;
}

bool Tracer::paint(const Scene &scene, int width, int height, long tick) {
    const Eye eye = scene.eye.value_or(Eye{});
    // (What changes may show nowhere, as where all that was taken away is put back.)
    const bool told = std::exchange(changes_, scene.changes) != scene.changes;
    bool changed = volume_.fill(scene, eye.cell(), tick, crew_);
    if (std::exchange(time_, scene.time) != scene.time) {
        air_ = time_ ? std::optional<Air>(*time_) : std::nullopt;
        changed = true;
    }
    if (changed || told) changed = glow(scene) || changed;
    changed = stir(scene, tick) || changed;
    if (!changed && eye == eye_ && width == width_ && height == height_) return false;
    eye_ = eye;
    width_ = width;
    height_ = height;
    pixels_.resize(static_cast<std::size_t>(width) * height);

    const std::array<Place, 3> ways = eye.ways();
    const double pixel = eye.row(height);
    const Point corner = volume_.corner();
    const std::array<float, 3> from{static_cast<float>(eye.x - corner.x * kCellVoxels), static_cast<float>(eye.y - corner.y * kCellVoxels), static_cast<float>(eye.z)};
    // By squares of so many pixels: no line of one is farther from that through its middle
    // than half of it, so that all go as far at once as nothing is that near.
    constexpr int kSquare = Volume::kLines;
    auto way = [&](std::size_t i, double x, double y) {
        return static_cast<float>(ways[0][i] + ways[1][i] * ((x - width / 2.0) * pixel) + ways[2][i] * ((height / 2.0 - y) * pixel));
    };
    const auto apart = static_cast<float>(kBlockVoxels / (kSquare / 2.0 * pixel * std::numbers::sqrt2));
    crew_.share((height + kSquare - 1) / kSquare, [&](int band) {
        const int top = band * kSquare;
        for (int left = 0; left < width; left += kSquare) {
            const double x = left + kSquare / 2.0, y = top + kSquare / 2.0;
            const float least = volume_.clear(from, {way(0, x, y), way(1, x, y), way(2, x, y)}, apart);
            for (int y = top; y < std::min(height, top + kSquare); y++) {
                std::array<Volume::Ways, 3> lines;
                for (std::size_t i = 0; i < 3; i++) {
                    for (std::size_t line = 0; line < Volume::kLines; line++) lines[i][line] = way(i, left + static_cast<int>(line) + 0.5, y + 0.5);
                }
                const Row row = seen(from, lines, least);
                std::copy_n(row.begin(), std::min(kSquare, width - left), pixels_.begin() + static_cast<std::ptrdiff_t>(y) * width + left);
            }
        }
    });
    return true;
}

}  // namespace lucerna
