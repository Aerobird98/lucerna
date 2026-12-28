#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <utility>

#include "parts.hpp"

namespace lucerna {

namespace {

// The light that comes from above where nothing stands about, and how many
// sixteenths of it the darkest corner has left.
constexpr int kBright = 1024;
constexpr int kDim = 4;
// How many voxels over the ground lamps hang; how far before a voxel their light is
// asked for; how much light is of none of them, where one that is white gives 1
// right under it; how much of the light on a block, of 256, what no lamp gets to
// goes without, if all of it is of lamps; how many times as much of theirs a rim
// gets; and how far behind a lamp a side on its own cell is still lit.
constexpr double kHangs = 48;
constexpr double kBefore = 0.25;
constexpr double kStray = 0.1;
constexpr double kDeep = 128;
constexpr double kGlint = 1.6;
constexpr double kBehind = 8;

// The first of the blocks below a lamp; and whether something is under it, by the
// first of its own: no farther beside it than half a cell, as whoever takes a lamp
// along is while it goes from cell to cell.
std::pair<int, int> below(const Lamp &lamp) { return {lamp.light.at.x * kCellBlocks, lamp.light.at.y * kCellBlocks}; }
bool isUnder(const Lamp &lamp, const std::pair<int, int> &first) {
    const auto [column, row] = below(lamp);
    return std::max(std::abs(first.first - column), std::abs(first.second - row)) <= kCellBlocks / 2;
}

}  // namespace

std::array<double, 3> between(const Cells<std::array<float, 3>> &field, const std::pair<int, int> &first, int spot) {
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

// The light on every block that something lit stands on: the level's, one of a
// cell, runs from the middle of one to the next in steps; and less of it comes
// down where something stands about. Sight ends softly: from the middle of a
// cell on, the ground is more and more as it is in memory, if the next one is
// only that.
void Painter::shade(const Scene &scene, const std::vector<Standing> &all) {
    shades_.clear();
    for (const Placed &thing : scene.things) {
        if (thing.look == Look::kLit) shades_[block(thing)];
    }
    if (shades_.empty()) return;

    // How full each block is, 64 for all of it: of a rectangle with all of
    // these in it and, as what stands beside them shades them too, a cell more
    // to each side.
    auto [left, top] = shades_.begin()->first;
    auto [right, bottom] = shades_.rbegin()->first;
    for (const auto &[first, shade] : shades_) {
        top = std::min(top, first.second);
        bottom = std::max(bottom, first.second);
    }
    left -= kCellBlocks;
    top -= kCellBlocks;
    int wide = right + 2 * kCellBlocks - left;
    int high = bottom + 2 * kCellBlocks - top;
    std::size_t flat = static_cast<std::size_t>(wide) * high;
    std::vector<std::uint8_t> full(flat * kLayers, 0);
    for (const Standing &one : all) {
        const Placed &thing = *one.thing;
        auto [column, row] = block(thing);
        column -= left;
        row -= top;
        if (thing.look == Look::kFelt || column < 0 || row < 0 || column + kCellBlocks > wide || row + kCellBlocks > high) continue;
        int lift = (thing.z + kUnder) / kBlockVoxels;
        for (int layer = std::max(0, -lift); layer < kLayers && layer + lift < kLayers; layer++) {
            std::uint8_t *to = full.data() + flat * place(layer + lift) + place(row * wide + column);
            const std::uint8_t *from = one.sprite->solid.data() + layer * kFlat;
            for (int y = 0; y < kCellBlocks; y++, to += wide, from += kCellBlocks) {
                for (int x = 0; x < kCellBlocks; x++) to[x] = static_cast<std::uint8_t>(std::min(64, to[x] + from[x]));
            }
        }
    }

    // The light comes from above: what is solid keeps it, and with every
    // layer the rest falls it spreads to all sides. So what is high has a
    // wide soft shade at its foot, and what is low a narrow one.
    std::vector<std::uint16_t> sky(flat, kBright);
    std::vector<std::uint16_t> past(flat, kBright);
    std::vector<std::uint16_t> line(flat, 4 * kBright);
    for (int layer = kLayers; layer-- > 0;) {
        const std::uint8_t *over = layer + 1 < kLayers ? full.data() + flat * place(layer + 1) : nullptr;
        if (over != nullptr) {
            for (std::size_t i = 0; i < flat; i++) past[i] = static_cast<std::uint16_t>(sky[i] * (64 - over[i]) >> 6);
            for (std::size_t i = 1; i + 1 < flat; i++) line[i] = static_cast<std::uint16_t>(past[i - 1] + 2 * past[i] + past[i + 1]);
            for (std::size_t i = place(wide); i + place(wide) < flat; i++) sky[i] = static_cast<std::uint16_t>((line[i - place(wide)] + 2 * line[i] + line[i + place(wide)]) >> 4);
        }
        for (auto &[first, shade] : shades_) {
            std::size_t corner = place((first.second - top) * wide + first.first - left);
            for (int spot = 0; spot < kFlat; spot++) {
                std::size_t at = corner + place(spot / kCellBlocks * wide + spot % kCellBlocks);
                // Only what has air over it: a wall keeps its bricks.
                int open = over == nullptr || over[at] < 24 ? kDim + ((16 - kDim) * sky[at] + kBright / 2) / kBright : 16;
                shade.open[place(layer * kFlat + spot)] = static_cast<std::uint8_t>(open * 16 - 1);
            }
        }
    }

    // Of every cell of the level, whether it is a memory, and whether it is known.
    int across = 0;
    int down = 0;
    for (const Placed &thing : scene.things) {
        across = std::max(across, thing.x + 1);
        down = std::max(down, thing.y + 1);
    }
    Cells<std::array<float, 3>> known{across, down};
    for (const Placed &thing : scene.things) {
        if (thing.z <= -kUnder && known.inside({thing.x, thing.y})) known.at(thing.x, thing.y) = {thing.look == Look::kMemory ? 1.0F : 0.0F, 1.0F, 0.0F};
    }

    std::vector<Lit> lamps;
    for (const Lamp &lamp : scene.lamps) {
        const int reach = static_cast<int>(std::ceil(lamp.light.radius));
        const Point at{lamp.light.at.x * kCellBlocks - left, lamp.light.at.y * kCellBlocks - top};
        if (at.x < -reach * kCellBlocks || at.y < -reach * kCellBlocks || at.x > wide + reach * kCellBlocks || at.y > high + reach * kCellBlocks) continue;
        lamps.push_back({&lamp, fieldOfView(scene.opaque, lamp.light.at, reach)});
    }
    std::vector<std::pair<const std::pair<int, int>, Shade> *> places;
    for (auto &one : shades_) places.push_back(&one);
    crew_.share(static_cast<int>(places.size()), [&](int i) {
        auto &[first, shade] = *places[place(i)];
        for (int spot = 0; spot < kFlat; spot++) {
            const std::array<double, 3> about = between(known, first, spot);
            std::uint16_t &past = shade.past[place(spot)];
            past = static_cast<std::uint16_t>(about[1] > 0 ? std::min(256.0, std::round(512 * about[0] / about[1])) : 0);
            shade.sum = mixed(shade.sum, past);
            std::array<double, 3> sum = between(scene.light, first, spot);
            double most = std::max({sum[0], sum[1], sum[2]});
            // How bright it is goes in steps, so that the light too is on
            // the grid; its hue does not, or the steps would be motley.
            double step = most > 0 ? std::round(most * 12) / 12 / most : 0;
            for (std::size_t c = 0; c < 3; c++) {
                shade.light[static_cast<std::size_t>(spot)][c] = static_cast<std::uint16_t>(std::clamp(std::round(sum[c] * step * 256), 0.0, 1024.0));
            }
        }
        shine(lamps, first, shade);
        for (const auto &light : shade.light) shade.sum = mixed(shade.sum, (static_cast<std::uint64_t>(light[0]) << 32) | (static_cast<std::uint64_t>(light[1]) << 16) | light[2]);
        for (std::size_t i = 0; i < shade.open.size(); i += 8) {
            std::uint64_t eight = 0;
            std::memcpy(&eight, shade.open.data() + i, 8);
            shade.sum = mixed(shade.sum, eight);
        }
    });
}

// How much of the light on the blocks of a place comes from each lamp and gets to
// each face of a voxel there: the less, the more aslant it falls on a side, and
// none to one that looks away from it; and more than all of it to a rim, which
// glints.
void Painter::shine(const std::vector<Lit> &lamps, const std::pair<int, int> &first, Shade &shade) {
    const Point cell{rounds(first.first + kCellBlocks / 2, kCellBlocks), rounds(first.second + kCellBlocks / 2, kCellBlocks)};
    std::array<double, kFlat> all{};
    all.fill(kStray);
    std::vector<std::array<double, kFlat>> bright;
    auto way = [&](const Lamp &lamp, int spot) {
        // (Whatever is under it is lit as if it stood there.)
        const auto [column, row] = isUnder(lamp, first) ? below(lamp) : first;
        const Point at{column + spot % kCellBlocks, row + spot / kCellBlocks};
        return std::pair{lamp.x - (at.x + 0.5) * kBlockVoxels, lamp.y - (at.y + 0.5) * kBlockVoxels};
    };
    for (const auto &[lit, cells] : lamps) {
        if (!cells.inside(cell) || cells.at(cell) == 0) continue;
        const Lamp &lamp = *lit;
        const double full = brightness(lamp.light.color.r, lamp.light.color.g, lamp.light.color.b) / 255.0;
        shade.beams.push_back({&lamp});
        std::array<double, kFlat> &from = bright.emplace_back();
        for (int spot = 0; spot < kFlat; spot++) {
            const auto [dx, dy] = way(lamp, spot);
            from[place(spot)] = full * lamp.light.strength(std::sqrt(dx * dx + dy * dy) / kCellVoxels);
            all[place(spot)] += from[place(spot)];
        }
        for (std::uint64_t part : {std::bit_cast<std::uint64_t>(lamp.x), std::bit_cast<std::uint64_t>(lamp.y), std::bit_cast<std::uint64_t>(lamp.light.radius), std::bit_cast<std::uint64_t>(full)}) {
            shade.sum = mixed(shade.sum, part);
        }
    }
    for (auto &face : shade.falls) face.fill(256);
    for (std::size_t i = 0; i < shade.beams.size(); i++) {
        Beam &beam = shade.beams[i];
        // (What is right under it is lit from all about, but not what looks out of the
        // cell.)
        const bool under = isUnder(*beam.lamp, first);
        for (int spot = 0; spot < kFlat; spot++) {
            const std::size_t at = place(spot);
            const auto [dx, dy] = way(*beam.lamp, spot);
            const double far = std::sqrt(dx * dx + dy * dy + kHangs * kHangs);
            const double part = kDeep * bright[i][at] / all[at];
            auto side = [&](double toward) {
                if (under && toward > -kBehind) return 1.0;
                return toward > 0 ? std::min(1.0, 0.3 + 1.1 * toward / far) : 0;
            };
            const double shares[4] = {1, side(dy), side(dx), kGlint};
            for (std::size_t face = 0; face < 4; face++) {
                beam.falls[face][at] = static_cast<std::uint16_t>(std::lround(part * shares[face]));
                shade.falls[face][at] = static_cast<std::uint16_t>(shade.falls[face][at] + beam.falls[face][at] - beam.falls[0][at]);
            }
        }
    }
}

Place Painter::Standing::place() const { return {static_cast<double>(thing->x * kCellVoxels + thing->dx), static_cast<double>(thing->y * kCellVoxels + thing->dy), static_cast<double>(thing->z)}; }

// Finds what of those that are lit a lamp does not get to, as something of all
// stands before it: what is not known from before is worked out, voxel by voxel.
void Painter::cast(const Scene &scene, const std::vector<Standing> &all, std::vector<Standing> &lit) {
    std::vector<const Standing *> casters;
    for (const Standing &one : all) {
        const Placed &thing = *one.thing;
        if (thing.model >= 0 && scene.models[place(thing.model)].casts && thing.look != Look::kFelt) casters.push_back(&one);
    }
    // Those of them that cast a shade in the light of a lamp, found once it is asked.
    // (Not whoever is right under it.)
    std::unordered_map<const Lamp *, std::vector<Before>> about;
    auto near = [&](const Lamp &lamp) -> const std::vector<Before> & {
        const auto [found, fresh] = about.try_emplace(&lamp);
        const double reach = (lamp.light.radius + 1) * kCellVoxels;
        const Box around{{lamp.x - reach, lamp.y - reach, 0}, {lamp.x + reach, lamp.y + reach, kHangs}};
        for (std::size_t i = 0; fresh && i < casters.size(); i++) {
            const auto part = shades(casters[i]->sprite->body, casters[i]->place(), {lamp.x, lamp.y, kHangs}, around);
            if (part && !isUnder(lamp, block(*casters[i]->thing))) found->second.push_back({casters[i], *part});
        }
        return found->second;
    };
    auto told = [](std::uint64_t sum, const Standing &one) {
        const Placed &thing = *one.thing;
        return mixed(mixed(mixed(mixed(sum, one.sprite->key), paired(thing.x, thing.y)), paired(thing.dx, thing.dy)), static_cast<std::uint32_t>(thing.z));
    };
    struct Missing {
        const Standing *one;
        const Lamp *lamp;
        std::vector<Before> before;
        std::vector<bool> *facets;
    };
    std::vector<Missing> missing;
    for (Standing &one : lit) {
        const Placed &thing = *one.thing;
        if (thing.look != Look::kLit) continue;
        // (All places that its voxels are asked at.)
        Box box{one.place(), one.place()};
        for (std::size_t i = 0; i < 3; i++) {
            box.from[i] += one.sprite->body.from[i];
            box.to[i] += one.sprite->body.to[i] + kBefore;
        }
        for (Place *end : {&box.from, &box.to}) (*end)[2] = std::max((*end)[2], kBefore);
        for (const Beam &beam : shades_.at(block(thing)).beams) {
            const Lamp &lamp = *beam.lamp;
            std::vector<Before> before;
            std::uint64_t sum = mixed(mixed(told(0, one), std::bit_cast<std::uint64_t>(lamp.x)), std::bit_cast<std::uint64_t>(lamp.y));
            for (const auto &[other, all] : near(lamp)) {
                // (Nothing on a cell takes light from someone or something there.)
                if (!all.meets(box) || (thing.z > -kUnder && thing.x == other->thing->x && thing.y == other->thing->y)) continue;
                const auto part = shades(other->sprite->body, other->place(), {lamp.x, lamp.y, kHangs}, box);
                if (!part) continue;
                before.push_back({other, *part});
                sum = told(sum, *other);
            }
            if (before.empty()) continue;
            auto [found, fresh] = darks_.try_emplace(sum);
            found->second.shown = paints_;
            if (fresh) missing.push_back({&one, &lamp, std::move(before), &found->second.facets});
            one.casts.push_back({&beam, &found->second.facets, sum});
        }
    }
    crew_.share(static_cast<int>(missing.size()), [&](int i) {
        const Missing &dark = missing[place(i)];
        *dark.facets = behind(*dark.one, *dark.lamp, dark.before);
    });
}

// Which facets of a thing are behind others, as a lamp shines.
std::vector<bool> Painter::behind(const Standing &one, const Lamp &lamp, const std::vector<Before> &before) {
    const Place corner = one.place();
    std::vector<bool> dark;
    dark.reserve(one.sprite->facets.size());
    for (const Facet &facet : one.sprite->facets) {
        // From right before its top, or before its sides if that does not show; and what
        // is under the ground from right over that, where its light comes in.
        Place from{corner[0] + facet.x + 0.5, corner[1] + facet.y + 0.5, corner[2] + facet.high + 0.5};
        for (std::size_t face = 0; face < 3; face++) {
            const bool asks = (facet.faces >> face & 1) != 0 && (face == 0 || (facet.faces & 1) == 0);
            for (std::size_t i = 0; asks && i < 3; i++) from[i] += (0.5 + kBefore) * kToward[face][i];
        }
        from[2] = std::max(from[2], kBefore);
        dark.push_back(std::any_of(before.begin(), before.end(), [&](const Before &other) {
            if (!other.part.meets({from, from})) return false;
            const Place at = other.one->place();
            return stops(other.one->sprite->body, {from[0] - at[0], from[1] - at[1], from[2] - at[2]}, {lamp.x - at[0], lamp.y - at[1], kHangs - at[2]});
        }));
    }
    return dark;
}

}  // namespace lucerna
