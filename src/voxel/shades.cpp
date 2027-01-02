#include "shades.hpp"

#include <algorithm>
#include <cmath>

#include "parts.hpp"

namespace lucerna {

namespace {

// The light that comes from above where nothing stands about, and how many
// sixteenths of it the darkest corner has left.
constexpr int kBright = 1024;
constexpr int kDim = 4;
// How much light is of no lamp, where one that is white gives 1 right under it; how
// much of the light on a block, of 256, what no lamp gets to goes without, if all of
// it is of lamps; how many times as much of theirs a rim gets; and how far behind a
// lamp a side on its own cell is still lit.
constexpr double kStray = 0.1;
constexpr double kDeep = 128;
constexpr double kGlint = 1.6;
constexpr double kBehind = 8;

// The first of the blocks below a lamp.
Spot below(const Lamp &lamp) { return {lamp.light.at.x * kCellBlocks, lamp.light.at.y * kCellBlocks}; }

// The cell that the middle of so many blocks as a cell has is on.
Point middle(const Spot &first) { return {rounds(first.first + kCellBlocks / 2, kCellBlocks), rounds(first.second + kCellBlocks / 2, kCellBlocks)}; }

// The cells that these blocks are on, so many each way from the first.
Area cells(int column, int row, int many) {
    const Point from{rounds(column, kCellBlocks), rounds(row, kCellBlocks)};
    return {from.x, from.y, rounds(column + many - 1, kCellBlocks) - from.x + 1, rounds(row + many - 1, kCellBlocks) - from.y + 1};
}

}  // namespace

void Solid::add() {
    sum = 0;
    for (const Row &row : rows) sum = summed(sum, row);
}

bool isUnder(const Lamp &lamp, const Spot &first) {
    const auto [column, row] = below(lamp);
    return std::max(std::abs(first.first - column), std::abs(first.second - row)) <= kCellBlocks / 2;
}

std::array<double, 3> between(const Cells<std::array<float, 3>> &field, const Spot &first, int spot) {
    const int column = first.first + spot % kCellBlocks;
    const int row = first.second + spot / kCellBlocks;
    double x = (column + 0.5) / kCellBlocks - 0.5;
    double y = (row + 0.5) / kCellBlocks - 0.5;
    int x0 = static_cast<int>(std::floor(x));
    int y0 = static_cast<int>(std::floor(y));
    std::array<double, 3> sum{};
    double weight = 0;
    for (int k = 0; k < 4; k++) {
        const Point at{x0 + (k & 1), y0 + (k >> 1)};
        if (!field.inside(at)) continue;
        double part = ((k & 1) ? x - x0 : 1 - (x - x0)) * ((k >> 1) ? y - y0 : 1 - (y - y0));
        for (std::size_t c = 0; c < 3; c++) sum[c] += field.at(at)[c] * part;
        weight += part;
    }
    if (weight > 0) {
        for (double &value : sum) value /= weight;
    } else if (field.all().empty()) {
        sum.fill(1);  // The colours as they are, where none is said.
    }
    return sum;
}

void Shades::fall(const Scene &scene, const std::vector<Lying> &all, const std::vector<Spot> &places, Crew &crew) {
    const Level level = Shades::level(scene, all);
    light(scene);
    for (auto &[key, one] : kept_) one.used = false;
    // Only those of which anything is other are worked out again.
    struct Stale {
        Kept *one;
        std::uint64_t about, light;
        int ground;  // How many layers up that is.
    };
    std::vector<Stale> stale;
    for (const Spot &first : places) {
        Kept &kept = kept_[key(first)];
        if (std::exchange(kept.used, true)) continue;
        kept.first = first;
        Stale now{&kept, 1, 1, scene.high(middle(first)) / kBlockVoxels};
        now.about = mixed(now.about, static_cast<std::uint32_t>(now.ground));
        for (Point at : cells(first.first - kCellBlocks, first.second - kCellBlocks, 3 * kCellBlocks)) {
            now.about = mixed(now.about, level.pile(at).sum);
            for (const Cells<std::array<float, 3>> *field : {&scene.light, &level.known}) {
                if (!field->inside(at)) continue;
                const auto &[one, two, three] = field->at(at);
                now.light = mixed(summed(now.light, std::array{one, two}), std::bit_cast<std::uint32_t>(three));
            }
        }
        for (const Lit &lamp : lamps_) {
            if (lamp.gets(first)) now.light = mixed(now.light, lamp.sum);
        }
        if (now.about != kept.about || now.light != kept.light) stale.push_back(now);
    }
    std::erase_if(kept_, [](const auto &one) { return !one.second.used; });
    crew.share(static_cast<int>(stale.size()), [&](int i) {
        const auto &[one, about, light, ground] = stale[place(i)];
        Shade &shade = one->shade;
        if (std::exchange(one->about, about) != about) cover(level, one->first, ground, shade);
        if (std::exchange(one->light, light) != light) shine(scene, level, one->first, shade);
        shade.sum = summed(summed(summed(0, shade.light), shade.open), shade.past);
        for (const Beam &beam : shade.beams) shade.sum = summed(shade.sum, beam.falls);
    });
}

Shades::Level Shades::level(const Scene &scene, const std::vector<Lying> &all) {
    int across = 0;
    int down = 0;
    for (const auto &[solid, first, layer] : all) {
        across = std::max(across, rounds(first.first, kCellBlocks) + 2);
        down = std::max(down, rounds(first.second, kCellBlocks) + 2);
    }
    Level level{all, std::vector<int>(all.size(), -1), {across + 1, down + 1}, {across, down}};
    for (const Placed &thing : scene.things) {
        if (thing.isGround() && level.known.inside(thing.x, thing.y)) level.known.at(thing.x, thing.y) = {thing.look == Look::kMemory ? 1.0F : 0.0F, 1.0F, 0.0F};
    }
    for (std::size_t i = 0; i < all.size(); i++) {
        const auto &[solid, first, layer] = all[i];
        const std::uint64_t sum = mixed(mixed(solid->sum, paired(first.first, first.second)), static_cast<std::uint32_t>(layer));
        const Area on = cells(first.first, first.second, kCellBlocks);
        for (Point at : level.piles.part(on.x + 1, on.y + 1, on.width, on.height)) level.piles.at(at).sum = mixed(level.piles.at(at).sum, sum);
        if (level.piles.inside(on.x + 1, on.y + 1)) level.before[i] = std::exchange(level.piles.at(on.x + 1, on.y + 1).last, static_cast<int>(i));
    }
    return level;
}

const Shades::Pile &Shades::Level::pile(Point at) const {
    static constexpr Pile kNone;
    const Point here = at + Point{1, 1};
    return piles.inside(here) ? piles.at(here) : kNone;
}

// (The middle of it is on a cell that the lamp gets to.)
bool Shades::Lit::gets(const Spot &first) const {
    const Point cell = middle(first);
    return cells.inside(cell) && cells.at(cell) != 0;
}

// Finds which cells the lamps get to: only for those that are new, as long as the same is
// in their way.
void Shades::light(const Scene &scene) {
    if (!opaque_.fits(scene.opaque) || !std::ranges::equal(opaque_.all(), scene.opaque.all())) {
        opaque_ = scene.opaque;
        lamps_.clear();
    }
    std::vector<Lit> lamps;
    for (const Lamp &lamp : scene.lamps) {
        const auto was = std::find_if(lamps_.begin(), lamps_.end(), [&](const Lit &one) { return one.lamp == lamp; });
        if (was != lamps_.end()) {
            lamps.push_back(std::move(*was));
            lamps_.erase(was);
            continue;
        }
        const auto &[at, radius, color] = lamp.light;
        const std::uint64_t sum = summed(paired(at.x, at.y), std::array{lamp.x, lamp.y, lamp.z, radius});
        lamps.push_back({lamp, fieldOfView(scene.opaque, at, static_cast<int>(std::ceil(radius))), mixed(sum, static_cast<std::uint64_t>(color.r << 16 | color.g << 8 | color.b))});
    }
    lamps_ = std::move(lamps);
}

// How much of the light from above comes down to each block: what is solid keeps it, and
// with every layer the rest falls it spreads to all sides. So what is high has a wide soft
// shade at its foot, and what is low a narrow one.
void Shades::cover(const Level &level, const Spot &first, int ground, Shade &shade) {
    // How full each block is, 64 for all of it, there and as many about it: that far what
    // stands beside them shades them too. (Around those is room for what reaches on to them.)
    constexpr int kRoom = 5 * kCellBlocks;
    std::array<std::array<std::uint8_t, static_cast<std::size_t>(kRoom) * kRoom>, kTallest> full;
    const int left = first.first - 2 * kCellBlocks;
    const int top = first.second - 2 * kCellBlocks;
    int high = 0;  // (Only so many layers have anything.)
    for (Point at : cells(left + 1, top + 1, 4 * kCellBlocks - 1)) {
        for (int i = level.pile(at).last; i >= 0; i = level.before[place(i)]) {
            const auto &[solid, first, layer] = level.all[place(i)];
            const int lift = layer - ground;
            const int column = first.first - left;
            const int row = first.second - top;
            if (std::min(column, row) < 1 || std::max(column, row) >= 4 * kCellBlocks) continue;
            for (int layer = std::max(0, lift); layer < std::min(kTallest, lift + solid->layers()); layer++) {
                for (; high <= layer; high++) full[place(high)].fill(0);
                for (int y = 0; y < kCellBlocks; y++) {
                    std::uint8_t *to = &full[place(layer)][place((row + y) * kRoom + column)];
                    const Solid::Row from = solid->rows[place((layer - lift) * kCellBlocks + y)];
                    for (std::size_t x = 0; x < from.size(); x++) to[x] = static_cast<std::uint8_t>(std::min(64, to[x] + from[x]));
                }
            }
        }
    }
    constexpr int kWide = 3 * kCellBlocks;
    constexpr std::size_t kAll = static_cast<std::size_t>(kWide) * kWide;
    std::array<std::uint16_t, kAll> sky{};
    std::array<std::uint16_t, kAll> past{};
    std::array<std::uint16_t, kAll> line{};
    sky.fill(kBright);
    line.fill(4 * kBright);
    shade.open.fill(255);
    for (int layer = high - 1; layer-- > 0;) {
        for (int y = 0; y < kWide; y++) {
            const std::uint8_t *over = &full[place(layer + 1)][place((kCellBlocks + y) * kRoom + kCellBlocks)];
            std::uint16_t *to = &past[place(y * kWide)];
            const std::uint16_t *from = &sky[place(y * kWide)];
            for (int x = 0; x < kWide; x++) {
                const auto light = static_cast<std::uint16_t>(from[x] << 5);
                const auto open = static_cast<std::uint16_t>((64 - over[x]) << 5);
                to[x] = static_cast<std::uint16_t>((light * open) >> 16);
            }
        }
        for (std::size_t i = 1; i + 1 < kAll; i++) line[i] = static_cast<std::uint16_t>(past[i - 1] + 2 * past[i] + past[i + 1]);
        for (std::size_t i = kWide; i + kWide < kAll; i++) sky[i] = static_cast<std::uint16_t>(static_cast<std::uint16_t>(line[i - kWide] + 2 * line[i] + line[i + kWide]) >> 4);
        for (int y = 0; layer < kLayers && y < kCellBlocks; y++) {
            const std::uint8_t *over = &full[place(layer + 1)][place((2 * kCellBlocks + y) * kRoom + 2 * kCellBlocks)];
            for (int x = 0; x < kCellBlocks; x++) {
                // Only what has air over it: a wall keeps its bricks.
                const int open = over[x] < 24 ? kDim + ((16 - kDim) * sky[place((kCellBlocks + y) * kWide + kCellBlocks + x)] + kBright / 2) / kBright : 16;
                shade.open[place((layer * kCellBlocks + y) * kCellBlocks + x)] = static_cast<std::uint8_t>(open * 16 - 1);
            }
        }
    }
}

// How bright it is on each block: the light on the level, one of a cell, runs from the middle
// of one to the next in steps. Sight ends softly: from the middle of a cell on, the ground
// is more and more as it is in memory, if the next one is only that.
//
// And how much of that light comes from each lamp and gets to each side of a voxel: the
// less, the more aslant it falls on a side, and none to one that looks away from it; and
// more than all of it to a rim, which glints.
void Shades::shine(const Scene &scene, const Level &level, const Spot &first, Shade &shade) const {
    for (int spot = 0; spot < kFlat; spot++) {
        const std::array<double, 3> about = between(level.known, first, spot);
        shade.past[place(spot)] = static_cast<std::uint16_t>(about[1] > 0 ? std::min(256.0, std::round(512 * about[0] / about[1])) : 0);
        const std::array<double, 3> sum = between(scene.light, first, spot);
        const double most = std::max({sum[0], sum[1], sum[2]});
        // How bright it is goes in steps, so that the light too is on
        // the grid; its hue does not, or the steps would be motley.
        const double step = most > 0 ? std::round(most * 12) / 12 / most : 0;
        for (std::size_t c = 0; c < 3; c++) {
            shade.light[place(spot)][c] = static_cast<std::uint16_t>(std::clamp(std::round(sum[c] * step * 256), 0.0, 1024.0));
        }
    }

    std::array<double, kFlat> all{};
    all.fill(kStray);
    std::vector<std::array<double, kFlat>> bright;
    auto way = [&](const Lamp &lamp, int spot) {
        // (Whatever is under it is lit as if it stood there.)
        const auto [column, row] = isUnder(lamp, first) ? below(lamp) : first;
        const Point at{column + spot % kCellBlocks, row + spot / kCellBlocks};
        return std::pair{lamp.x - (at.x + 0.5) * kBlockVoxels, lamp.y - (at.y + 0.5) * kBlockVoxels};
    };
    shade.beams.clear();
    for (const Lit &lit : lamps_) {
        if (!lit.gets(first)) continue;
        const Lamp &lamp = lit.lamp;
        const double full = brightness(lamp.light.color.r, lamp.light.color.g, lamp.light.color.b) / 255.0;
        shade.beams.push_back({lamp});
        std::array<double, kFlat> &from = bright.emplace_back();
        for (int spot = 0; spot < kFlat; spot++) {
            const auto [dx, dy] = way(lamp, spot);
            from[place(spot)] = full * lamp.light.strength(std::sqrt(dx * dx + dy * dy) / kCellVoxels);
            all[place(spot)] += from[place(spot)];
        }
    }
    for (auto &face : shade.falls) face.fill(256);
    for (std::size_t i = 0; i < shade.beams.size(); i++) {
        Beam &beam = shade.beams[i];
        // (What is right under it is lit from all about, but not what looks out of the
        // cell.)
        const bool under = isUnder(beam.lamp, first);
        for (int spot = 0; spot < kFlat; spot++) {
            const std::size_t at = place(spot);
            const auto [dx, dy] = way(beam.lamp, spot);
            const double far = std::sqrt(dx * dx + dy * dy + kHangs * kHangs);
            const double part = kDeep * bright[i][at] / all[at];
            auto side = [&](double toward) {
                if (under && toward > -kBehind) return 1.0;
                return toward > 0 ? std::min(1.0, 0.3 + 1.1 * toward / far) : 0;
            };
            const double shares[kRimmed + 1] = {1, side(dy), side(dx), 0, side(-dy), side(-dx), kGlint};
            for (std::size_t face = 0; face < std::size(shares); face++) {
                beam.falls[face][at] = static_cast<std::uint16_t>(std::lround(part * shares[face]));
                shade.falls[face][at] = static_cast<std::uint16_t>(shade.falls[face][at] + beam.falls[face][at] - beam.falls[0][at]);
            }
        }
    }
}

}  // namespace lucerna
