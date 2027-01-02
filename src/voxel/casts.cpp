#include "casts.hpp"

#include <algorithm>
#include <bit>
#include <utility>

#include "parts.hpp"

namespace lucerna {

Casts::Casts(const std::vector<Lamp> &lamps, const std::vector<Caster> &all) {
    for (const Lamp &lamp : lamps) {
        std::vector<Before> &near = lamps_.emplace_back(lamp, std::vector<Before>{}).second;
        const double reach = (lamp.light.radius + 1) * kCellVoxels;
        const Box around{{lamp.x - reach, lamp.y - reach, lamp.z - kHangs - reach}, {lamp.x + reach, lamp.y + reach, lamp.z}};
        for (const Caster &one : all) {
            if (isUnder(lamp, block(static_cast<int>(one.at[0]), static_cast<int>(one.at[1])))) continue;
            if (const auto part = shades(*one.body, one.at, {lamp.x, lamp.y, lamp.z}, around)) near.push_back({one, *part});
        }
    }
}

std::vector<Before> Casts::before(const Lamp &lamp, const Box &box) const {
    std::vector<Before> all;
    const auto found = std::find_if(lamps_.begin(), lamps_.end(), [&](const auto &one) { return one.first == lamp; });
    if (found == lamps_.end()) return all;
    for (const auto &[one, near] : found->second) {
        if (!near.meets(box)) continue;
        if (const auto part = shades(*one.body, one.at, {lamp.x, lamp.y, lamp.z}, box)) all.push_back({one, *part});
    }
    return all;
}

bool Before::takes(const Lamp &lamp, const Place &from) const {
    const Place &at = one.at;
    return part.meets({from, from}) && stops(*one.body, {from[0] - at[0], from[1] - at[1], from[2] - at[2]}, {lamp.x - at[0], lamp.y - at[1], lamp.z - at[2]});
}

Place Painter::Standing::place() const { return {static_cast<double>(thing->x * kCellVoxels + thing->dx), static_cast<double>(thing->y * kCellVoxels + thing->dy), static_cast<double>(thing->z)}; }

std::uint64_t Painter::Standing::told() const {
    const std::uint64_t sum = mixed(mixed(0, sprite->key), paired(thing->x, thing->y));
    return mixed(mixed(sum, paired(thing->dx, thing->dy)), static_cast<std::uint32_t>(thing->z));
}

// What of all that stands there casts a shade.
std::vector<Caster> Painter::casters(const Scene &scene, const std::vector<Standing> &all) {
    std::vector<Caster> casters;
    for (const Standing &one : all) {
        const Placed &thing = *one.thing;
        if (thing.model >= 0 && scene.models[place(thing.model)].casts && thing.look != Look::kFelt) casters.push_back({&one.sprite->body, {thing.x, thing.y}, one.place(), one.told()});
    }
    return casters;
}

// Finds what of those that are lit a lamp does not get to, as something stands before it:
// what is not known from before is worked out, voxel by voxel.
void Painter::cast(const Casts &casts, std::vector<Standing> &lit) {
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
        for (Place *end : {&box.from, &box.to}) (*end)[2] = std::max((*end)[2], thing.ground + kBefore);
        for (const Beam &beam : shades_.at(block(thing)).beams) {
            const Lamp &lamp = beam.lamp;
            std::vector<Before> before = casts.before(lamp, box);
            // (Nothing on a cell takes light from someone or something there.)
            if (!thing.isGround()) std::erase_if(before, [&](const Before &other) { return other.one.cell == Point{thing.x, thing.y}; });
            if (before.empty()) continue;
            std::uint64_t sum = mixed(mixed(one.told(), std::bit_cast<std::uint64_t>(lamp.x)), std::bit_cast<std::uint64_t>(lamp.y));
            for (const Before &other : before) sum = mixed(sum, other.one.key);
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
        from[2] = std::max(from[2], one.thing->ground + kBefore);
        dark.push_back(std::any_of(before.begin(), before.end(), [&](const Before &other) { return other.takes(lamp, from); }));
    }
    return dark;
}

}  // namespace lucerna
