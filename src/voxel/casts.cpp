#include <algorithm>
#include <bit>
#include <utility>

#include "parts.hpp"

namespace lucerna {

namespace {

// How far before a voxel the light of a lamp is asked for.
constexpr double kBefore = 0.25;

}  // namespace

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
    std::vector<std::pair<Lamp, std::vector<Before>>> about;
    auto near = [&](const Lamp &lamp) -> const std::vector<Before> & {
        const auto found = std::find_if(about.begin(), about.end(), [&](const auto &one) { return one.first == lamp; });
        if (found != about.end()) return found->second;
        std::vector<Before> &all = about.emplace_back(lamp, std::vector<Before>{}).second;
        const double reach = (lamp.light.radius + 1) * kCellVoxels;
        const Box around{{lamp.x - reach, lamp.y - reach, 0}, {lamp.x + reach, lamp.y + reach, kHangs}};
        for (const Standing *one : casters) {
            const auto part = shades(one->sprite->body, one->place(), {lamp.x, lamp.y, kHangs}, around);
            if (part && !isUnder(lamp, block(*one->thing))) all.push_back({one, *part});
        }
        return all;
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
            const Lamp &lamp = beam.lamp;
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
