#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iterator>
#include <utility>

#include "../core/cells.hpp"
#include "args.hpp"
#include "nox.h"
#include "rl.hpp"
#include "script.hpp"

namespace lucerna {

namespace {

// How bright a colour shows in the strongest light. A lamp hardly off white
// is still to look warm, so its hue tells more than its numbers do; and none
// is so pure that the other colours vanish in it.
constexpr double kBrightest = 1.28;
constexpr double kPurest = 0.5;

// No cell of a level is farther from 0 than this.
constexpr int kFar = 1 << 20;

// A whole number no farther from 0 than [most], or an error.
int within(NoxVM *vm, int arg, int most) {
    const int value = nox_check_integer(vm, arg);
    if (value < -most || value > most) nox_error_argument(vm, arg, "%d is out of range", value);
    return value;
}

// Arguments [arg] and the next: a cell of the level, or of the grid.
Point cellNear(NoxVM *vm, int arg) { return {within(vm, arg, kFar), within(vm, arg + 1, kFar)}; }

// Arguments [arg] and the next: a place on the level, as the cell nearest to it
// and how many voxels beside the middle of that.
struct Spot {
    Point cell;
    Point beside;
};
Spot spotArg(NoxVM *vm, int arg) {
    Spot spot;
    auto along = [&](int side, int &cell, int &beside) {
        const double value = nox_check_number(vm, side);
        if (!(value >= -kFar && value <= kFar)) {
            nox_error_argument(vm, side, "%.14g is out of range", value);
            return;
        }
        cell = static_cast<int>(std::lround(value));
        beside = static_cast<int>(std::lround((value - cell) * kCellVoxels));
    };
    along(arg, spot.cell.x, spot.beside.x);
    along(arg + 1, spot.cell.y, spot.beside.y);
    return spot;
}

// The number of a model there is, or an error.
int modelArg(NoxVM *vm, const Scene &scene, int arg = 1) {
    const int model = nox_check_integer(vm, arg);
    if (model < 0 || static_cast<std::size_t>(model) >= scene.models.size()) {
        nox_error_argument(vm, arg, "no model %d: voxel.model gives their numbers", model);
    }
    return model;
}
// By how many quarters a model is turned, 0 if that is left out.
int turnArg(NoxVM *vm, int arg) { return nox_opt_integer(vm, arg, 0) & 7; }

// Arguments [arg] and the next: a cell that the level has, or an error.
std::optional<Point> levelArg(NoxVM *vm, const Scene &scene, int arg) {
    const Point at = cellArg(vm, arg);
    const Area level = scene.piles.area();
    if (!level.has(at)) nox_error_argument(vm, arg, "no cell %d, %d on a level of %d by %d from %d, %d on", at.x, at.y, level.width, level.height, level.x, level.y);
    return nox_has_error(vm) ? std::nullopt : std::optional(at);
}

}  // namespace

// The voxel module: a picture of a level built of small cubes, under the
// grid (src/voxel). The script says which models lie and stand where and in what
// light, and shows the picture in a part of the grid; the host paints it.
struct Script::Voxel {
    // voxel.model(file, casts?, firm?): the number of the model of a .vox file beside
    // the main script, read the first time it is asked for; whether it `casts` a shade
    // in the light of voxel.lamps, and whether it is `firm`: ground for voxel.ground.
    static int model(NoxVM *vm, int) {
        Script &script = of(vm);
        std::string name(textArg(vm, 1));
        if (nox_has_error(vm)) return 0;
        auto known = script.models_.find(name);
        if (known == script.models_.end()) {
            std::string bytes;
            std::string error;
            if (script.fileArg(1, name, ".vox", bytes).empty()) return 0;
            std::optional<Model> model = Model::read(bytes, error);
            if (!model) return nox_error_argument(vm, 1, "cannot read %s: %s", name.c_str(), error.c_str());
            script.scene_.models.push_back(std::move(*model));
            known = script.models_.emplace(name, static_cast<int>(script.scene_.models.size()) - 1).first;
        }
        Model &model = script.scene_.models[static_cast<std::size_t>(known->second)];
        model.casts = model.casts || nox_to_bool(vm, 2);
        model.firm = model.firm || nox_to_bool(vm, 3);
        pushValue(vm, known->second);
        return 1;
    }

    // Pushes the number of a model that is made of another, the same whenever it is
    // asked for by this name.
    static int made(NoxVM *vm, int model, const std::string &name, const std::function<Model(const Model &)> &make) {
        Script &script = of(vm);
        std::vector<Model> &models = script.scene_.models;
        const auto [known, missing] = script.models_.try_emplace(std::to_string(model) + "/" + name, static_cast<int>(models.size()));
        if (missing) models.push_back(make(models[static_cast<std::size_t>(model)]));
        pushValue(vm, known->second);
        return 1;
    }

    // Pushes the number of a model that is made of the first argument by the second,
    // which is turned as the third says; `how` is the name of the way.
    static int madeBy(NoxVM *vm, const char *how, const std::function<Model(const Model &, const Model &, int)> &make) {
        const std::vector<Model> &models = of(vm).scene_.models;
        const int model = modelArg(vm, of(vm).scene_);
        const int other = modelArg(vm, of(vm).scene_, 2);
        const int turn = turnArg(vm, 3);
        if (nox_has_error(vm)) return 0;
        return made(vm, model, how + std::to_string(other) + "/" + std::to_string(turn),
                    [&](const Model &whole) { return make(whole, models[static_cast<std::size_t>(other)], turn); });
    }

    // voxel.part(model, corners): the number of a model that is only some
    // quarters of another, the same whenever it is asked for: those at these
    // corners of the cell, 0 toward x and y, the next ones on from x to y.
    static int part(NoxVM *vm, int) {
        const int model = modelArg(vm, of(vm).scene_);
        unsigned corners = 0;
        const bool fine = listArg(vm, 2, "a corner, 0 to 3", [&](int at) {
            const int corner = valueAt<int>(vm, at).value_or(-1);
            if (corner < 0 || corner > 3) return false;
            corners |= 1U << corner;
            return true;
        });
        if (!fine || nox_has_error(vm)) return 0;
        return made(vm, model, std::to_string(corners), [&](const Model &whole) { return whole.part(quarters(corners)); });
    }

    // voxel.fitted(model, other, turn?): the number of a model that is only what
    // of a model lies where another, turned as voxel.put says, has a voxel at
    // rest, the same whenever it is asked for.
    static int fitted(NoxVM *vm, int) {
        return madeBy(vm, "in ", [](const Model &model, const Model &other, int turn) { return model.part(other.places(turn)); });
    }

    // voxel.atop(model, other, turn?): the number of a model that is a model as it
    // stands on another, turned as voxel.put says: raised, or let down, until it
    // touches that at rest and no frame of it is in it.
    static int atop(NoxVM *vm, int) {
        return madeBy(vm, "on ", [](const Model &model, const Model &other, int turn) { return model.atop(other, turn); });
    }

    // voxel.layer(model, z, turn?): where a model, turned as voxel.put says, has a
    // voxel so high at rest, each as [x, y].
    static int layer(NoxVM *vm, int) {
        const Scene &scene = of(vm).scene_;
        const int model = modelArg(vm, scene);
        const int z = nox_check_integer(vm, 2);
        const int turn = turnArg(vm, 3);
        if (z < 0 || z >= kMostHigh) nox_error_argument(vm, 2, "%d is out of range", z);
        if (nox_has_error(vm)) return 0;
        const Rows places = scene.models[static_cast<std::size_t>(model)].places(turn);
        const std::size_t first = static_cast<std::size_t>(z) * kCellVoxels;
        std::vector<Point> found;
        for (Point at : Area{0, 0, kCellVoxels, kCellVoxels}) {
            if ((places[first + static_cast<std::size_t>(at.y)] >> at.x & 1U) != 0) found.push_back(at);
        }
        return pushPoints(vm, found);
    }

    // voxel.ticks(model): how many ticks the round of a model has, 1 for one
    // that does not move.
    static int ticks(NoxVM *vm, int) {
        const int model = modelArg(vm, of(vm).scene_);
        if (nox_has_error(vm)) return 0;
        pushValue(vm, of(vm).scene_.models[static_cast<std::size_t>(model)].round());
        return 1;
    }

    // voxel.level(width, height, x?, y?): a level of so many cells begins, from the cell x, y on
    // (0, 0 if that is left out): nothing lies or stands on it yet, and all of it is in sight.
    static int level(NoxVM *vm, int) {
        const auto [width, height] = sizeArg(vm);
        const Point first = given(vm, 3) ? cellNear(vm, 3) : Point{};
        if (nox_has_error(vm)) return 0;
        Scene &scene = of(vm).scene_;
        scene.piles = Cells<std::vector<Placed>>(Area{first.x, first.y, width, height});
        scene.heights = {0, 0};
        scene.sight = Field{0, 0};
        scene.stirred.clear();
        of(vm).ground_ = {};
        return clear(vm, 0);
    }

    // voxel.slide(x, y): the level begins at another cell from now on, as large as it is: what
    // lies on the cells that it had already stays there, and nothing lies on the others yet.
    static int slide(NoxVM *vm, int) {
        const Point first = cellNear(vm, 1);
        if (nox_has_error(vm)) return 0;
        Scene &scene = of(vm).scene_;
        scene.piles.slide(first);
        scene.changes++;
        return 0;
    }

    // voxel.heights(field): how many voxels up the ground of each cell of the level is, in
    // whole blocks of 4, instead of 0. All that is said of a cell is told from there (what lies
    // on it, its stain and mark, and where it is shown), and every other height from 0.
    static int heights(NoxVM *vm, int) {
        const Field *field = fieldArg(vm, 1);
        if (nox_has_error(vm)) return 0;
        Scene &scene = of(vm).scene_;
        Cells<int> heights(field->area());
        for (Point at : field->area()) {
            const double high = field->at(at);
            if (!(std::abs(high) <= kFar) || std::fmod(high, kBlockVoxels) != 0) {
                return nox_error_argument(vm, 1, "%.14g at %d, %d is no height of whole blocks of %d voxels", high, at.x, at.y, kBlockVoxels);
            }
            heights.at(at) = static_cast<int>(high);
        }
        scene.heights = std::move(heights);
        scene.changes++;
        return 0;
    }

    // voxel.lay(x, y, models): these lie on a cell of the level, in place of all that did,
    // from the ground up, until something else does: each is [model, z?, turn?, late?, rings?],
    // as voxel.put says it, and makes a ring on the water (voxel.rings) that is so strong each time
    // its round begins.
    static int lay(NoxVM *vm, int) {
        Scene &scene = of(vm).scene_;
        const std::optional<Point> at = levelArg(vm, scene, 1);
        if (!at) return 0;
        std::vector<Placed> all;
        const bool fine = listArg(vm, 3, "[model, z?, turn?, late?, rings?] of a model there is", [&](int item) {
            Placed &thing = all.emplace_back(Placed{-1, at->x, at->y});
            const bool read = itemsAt(vm, item, 1, thing.model, thing.z, thing.turn, thing.late, thing.rings);
            thing.turn &= 7;
            return read && thing.model >= 0 && static_cast<std::size_t>(thing.model) < scene.models.size() && std::abs(thing.z) <= 2 * kMostHigh &&
                   std::abs(thing.late) <= kFar && thing.rings >= 0 && thing.rings <= 1;
        });
        if (!fine) return 0;
        scene.piles.at(*at) = std::move(all);
        scene.changes++;
        return 0;
    }

    // voxel.sight(field?): the cells of the level that are in sight, those that are not 0 in
    // a field of it, or all: what lies on any other shows as a "memory".
    static int sight(NoxVM *vm, int) {
        const Field *field = given(vm, 1) ? fieldArg(vm, 1) : nullptr;
        if (nox_has_error(vm)) return 0;
        Scene &scene = of(vm).scene_;
        scene.sight = field == nullptr ? Field{0, 0} : *field;
        scene.changes++;
        return 0;
    }

    // voxel.count(): how many models were put on the level.
    static int count(NoxVM *vm, int) {
        pushValue(vm, of(vm).scene_.put.size());
        return 1;
    }

    // voxel.clear(): nothing that was put is there any more, but what lies.
    static int clear(NoxVM *vm, int) {
        Scene &scene = of(vm).scene_;
        scene.put.clear();
        scene.changes++;
        return 0;
    }

    // voxel.put(model, x, y, z?, turn?, look?, late?, still?): a model on a cell of the
    // level, or beside it by the voxels that a fraction of x or y comes to; its
    // foot z voxels above the ground (0 if left out), turned by so many quarters
    // from x to y, from 4 to 7 as seen in a mirror (x and y changed) and then
    // turned by 4 fewer. It shows in the light on the cell ("lit"), as a "memory", as
    // one only "felt" or as one "struck", or in the light and tinted in a colour
    // ("#rrggbb"); and moves `late` ticks after others,
    // or is held at the tick `still` of its round.
    static int put(NoxVM *vm, int) {
        static constexpr std::pair<std::string_view, Look> kLooks[] = {
            {"lit", Look::kLit}, {"memory", Look::kMemory}, {"felt", Look::kFelt}, {"struck", Look::kStruck}};
        Scene &scene = of(vm).scene_;
        const int model = modelArg(vm, scene);
        const Spot spot = spotArg(vm, 2);
        Placed thing{model, spot.cell.x, spot.cell.y};
        thing.dx = spot.beside.x;
        thing.dy = spot.beside.y;
        if (given(vm, 4)) thing.z = within(vm, 4, kFar);
        thing.turn = turnArg(vm, 5);
        if (given(vm, 6)) {
            const std::string_view look = textArg(vm, 6);
            const auto *known = std::find_if(std::begin(kLooks), std::end(kLooks), [&](const auto &one) { return one.first == look; });
            if (known != std::end(kLooks)) {
                thing.look = known->second;
            } else if (look.starts_with('#')) {
                thing.tint = colorArg(vm, 6);
            } else {
                nox_error_argument(vm, 6, "\"lit\", \"memory\", \"felt\", \"struck\" or a colour expected");
            }
        }
        if (given(vm, 7)) thing.late = within(vm, 7, kFar);
        if (given(vm, 8)) thing.still = std::max(0, within(vm, 8, kFar));
        if (nox_has_error(vm)) return 0;
        scene.put.push_back(thing);
        scene.changes++;
        return 0;
    }

    // voxel.ground(x, y): how high the ground is under whoever stands on a cell of the
    // level, or beside it as voxel.put says: how many voxels above 0 a foot there finds
    // something firm of all that lies there; 0 where there is none.
    static int ground(NoxVM *vm, int) {
        const Spot spot = spotArg(vm, 1);
        if (nox_has_error(vm)) return 0;
        pushValue(vm, of(vm).scene_.ground(spot.cell, spot.beside));
        return 1;
    }

    // voxel.stain(model, x, y, turn?): the colours of a flat model lie on the ground that
    // lies on this cell now (what reaches as deep as that does), turned as voxel.put says: on its
    // highest voxels seen from above, whatever their heights are.
    static int stain(NoxVM *vm, int) {
        Scene &scene = of(vm).scene_;
        const int model = modelArg(vm, scene);
        const int turn = turnArg(vm, 4);
        const std::optional<Point> at = levelArg(vm, scene, 2);
        if (!at) return 0;
        for (Placed &thing : scene.piles.at(*at)) {
            if (thing.z > -kUnder) continue;
            thing.stain = model;
            thing.stainTurn = turn;
        }
        scene.changes++;
        return 0;
    }

    // voxel.mark(x, y, color): a cell of the level stands out in a colour, until
    // the picture is shown the next time.
    static int mark(NoxVM *vm, int) {
        const auto [x, y] = cellNear(vm, 1);
        const std::optional<Color> color = colorArg(vm, 3);
        if (!color) nox_error_argument(vm, 3, "a colour expected");
        if (nox_has_error(vm)) return 0;
        of(vm).scene_.marks.push_back({x, y, *color});
        return 0;
    }

    // voxel.light(light, dark?): the light on the cells of the level, as
    // rl.light gives it (fields red, green and blue), and the colour everything
    // has where none falls.
    static int light(NoxVM *vm, int) {
        std::optional<LitFields> light = lightArg(vm, 1);
        std::optional<Color> said = colorArg(vm, 2);
        if (nox_has_error(vm)) return 0;
        const Color dark = said.value_or(kBlack);
        // Light takes the place of the dark, the more the stronger it is. Many
        // lights add up to more than full: the brighter, the less more of it
        // tells, and its hue stays.
        const double least[3] = {dark.r / 255.0, dark.g / 255.0, dark.b / 255.0};
        auto shines = [&](const std::array<double, 3> &value) {
            double most = std::max({value[0], value[1], value[2], 0.001});
            double strength = 1 - std::exp(-most * 1.4);
            std::array<float, 3> shine{};
            for (std::size_t i = 0; i < 3; i++) {
                double part = value[i] / most;
                double full = kBrightest * (kPurest + (1 - kPurest) * part * part * std::sqrt(part));
                shine[i] = static_cast<float>(least[i] + (full - least[i]) * strength);
            }
            return shine;
        };
        // (Most cells of a level have none, and are all alike.)
        constexpr std::array<double, 3> kNone{};
        Scene &scene = of(vm).scene_;
        scene.dark = said.value_or(Scene{}.dark);
        scene.light = Cells<std::array<float, 3>>(light->front()->area(), shines(kNone));
        for (Point at : scene.light.area()) {
            std::array<double, 3> value{};
            for (std::size_t i = 0; i < 3; i++) value[i] = std::max(0.0, (*light)[i]->at(at));
            if (value != kNone) scene.light.at(at) = shines(value);
        }
        scene.changes++;
        return 0;
    }

    // voxel.lamps(opaque, lights): the lights whose light that is, and what stops
    // them, as rl.light takes both. Each hangs over its cell, or before a wall that
    // is open at one side: the sides that look away from it are darker, edges glint,
    // and what stands in its light casts a shade.
    static int lamps(NoxVM *vm, int) {
        const Field *opaque = fieldArg(vm, 1);
        if (nox_has_error(vm)) return 0;
        const std::optional<std::vector<Light>> lights = lightsArg(vm, 2);
        if (!lights) return 0;
        Scene &scene = of(vm).scene_;
        scene.opaque = *opaque;
        scene.lamps.clear();
        for (const Light &light : *lights) {
            scene.lamps.push_back(hung(*opaque, light));
            scene.lamps.back().z += scene.high(light.at);
        }
        scene.changes++;
        return 0;
    }

    // voxel.sky(time?): there is a sky over it all, for an eye among the voxels, as it is when so
    // much of the day is gone: at 0 it is midnight, and at 0.5 noon. Left out, there is none.
    static int sky(NoxVM *vm, int) {
        std::optional<double> time;
        if (given(vm, 1)) time = nox_check_number(vm, 1);
        if (nox_has_error(vm)) return 0;
        if (time && !std::isfinite(*time)) return nox_error_argument(vm, 1, "%.14g is no time of a day", *time);
        of(vm).scene_.time = time;
        return 0;
    }

    // voxel.water(kinds, colours, reach?): the water on a cell of the level lets
    // so much of red, green and blue through as the colour says that a map has for
    // its number in the field `kinds`; or as those of all within `reach` of it do
    // together, so that one kind of water runs into the next.
    static int water(NoxVM *vm, int) {
        const Field *kinds = fieldArg(vm, 1);
        int reach = given(vm, 3) ? within(vm, 3, kFar) : 0;
        if (nox_has_error(vm)) return 0;
        // What each cell lets through, and 1 for one of which that is told.
        using Through = std::array<float, 4>;
        ByNumber<Through> colours(vm, 2, "colours", [&](int index) {
            std::optional<Color> color = colorAt(vm, index);
            return color ? std::optional(Through{color->r / 255.0F, color->g / 255.0F, color->b / 255.0F, 1}) : std::nullopt;
        });
        if (nox_has_error(vm)) return 0;
        Cells<Through> own(kinds->area());
        Scene &scene = of(vm).scene_;
        scene.water = Cells<std::array<float, 3>>(kinds->area(), {1, 1, 1});
        for (Point at : own.area()) {
            if (const Through *through = colours.find(kinds->at(at))) own.at(at) = *through;
        }
        for (Point at : own.area()) {
            Through sum{};
            for (Point near : own.about(at, reach)) {
                for (std::size_t i = 0; i < 4; i++) sum[i] += own.at(near)[i];
            }
            if (sum[3] > 0) scene.water.at(at) = {sum[0] / sum[3], sum[1] / sum[3], sum[2] / sum[3]};
        }
        scene.changes++;
        return 0;
    }

    // voxel.rings(rings): these rings run out on the water, instead of those that
    // did, but for what makes some where it lies (voxel.lay): each is [x, y, strength, late?,
    // from?], from the middle of a cell or beside it, 1 for the strongest, from the tick `late`
    // on, and `from` voxels out at first.
    static int rings(NoxVM *vm, int) {
        std::vector<Ring> all;
        const bool fine = listArg(vm, 1, "[x, y, strength, late?, from?] of a strength up to 1", [&](int at) {
            Ring &ring = all.emplace_back();
            return itemsAt(vm, at, 3, ring.x, ring.y, ring.strength, ring.late, ring.from) && std::abs(ring.x) <= kFar &&
                   std::abs(ring.y) <= kFar && ring.strength > 0 && ring.strength <= 1 && ring.from >= 0;
        });
        if (!fine) return 0;
        Scene &scene = of(vm).scene_;
        scene.stirred = std::move(all);
        scene.changes++;
        return 0;
    }

    // voxel.show(left, top, width, height, x, y, wide): the picture is in this
    // part of the grid until it is cleared or drawn over, the cell x, y of the
    // level (or a voxel beside its middle) in its middle and a cell of the level `wide` cells of the grid wide.
    static int show(NoxVM *vm, int) {
        int left = within(vm, 1, 1000);
        int top = within(vm, 2, 1000);
        int width = within(vm, 3, 1000);
        int height = within(vm, 4, 1000);
        // (The eye is over a voxel, never between two.)
        const Spot eye = spotArg(vm, 5);
        const double zoom = nox_check_number(vm, 7);
        if (!(zoom >= 0.01 && zoom <= 1000)) nox_error_argument(vm, 7, "%.14g is out of range", zoom);
        if (nox_has_error(vm)) return 0;
        Script &script = of(vm);
        Scene &scene = script.scene_;
        scene.left = left;
        scene.top = top;
        scene.width = std::max(0, width);
        scene.height = std::max(0, height);
        scene.eyeX = eye.cell.x + static_cast<double>(eye.beside.x) / kCellVoxels;
        scene.eyeY = eye.cell.y + static_cast<double>(eye.beside.y) / kCellVoxels;
        scene.zoom = zoom;
        scene.eye.reset();
        scene.marks.clear();
        script.grid_.open(left, top, width, height);
        return 0;
    }

    // voxel.look(left, top, width, height, x, y, z, turn, up, high?, grain?): the same
    // as an eye among the voxels sees it, near and far: at x, y of the level, by any part
    // of a cell, z voxels over the ground. It looks `turn` from x to y and `up`, and sees
    // an angle `high` from the top of the picture to its foot, all in radians; a pixel
    // of that is `grain` pixels of the screen wide.
    static int look(NoxVM *vm, int) {
        int left = within(vm, 1, 1000);
        int top = within(vm, 2, 1000);
        int width = within(vm, 3, 1000);
        int height = within(vm, 4, 1000);
        auto number = [&](int arg, double least, double most) {
            const double value = nox_check_number(vm, arg);
            if (!(value >= least && value <= most)) nox_error_argument(vm, arg, "%.14g is out of range", value);
            return value;
        };
        Eye eye;
        eye.x = (number(5, -kFar, kFar) + 0.5) * kCellVoxels;
        eye.y = (number(6, -kFar, kFar) + 0.5) * kCellVoxels;
        eye.z = number(7, -kFar, kFar);
        eye.turn = number(8, -kFar, kFar);
        eye.up = number(9, -kFar, kFar);
        if (given(vm, 10)) eye.high = number(10, 0.01, 3);
        if (given(vm, 11)) eye.grain = std::max(1, within(vm, 11, 64));
        if (nox_has_error(vm)) return 0;
        Script &script = of(vm);
        Scene &scene = script.scene_;
        scene.left = left;
        scene.top = top;
        scene.width = std::max(0, width);
        scene.height = std::max(0, height);
        scene.eye = eye;
        scene.marks.clear();
        script.grid_.open(left, top, width, height);
        return 0;
    }

    // voxel.fits(x, y, z, wide, high): whether a body so many voxels wide and high is all
    // in the air that stands in the middle of a cell, or beside it, z voxels over the
    // ground, or in something that lies there and rests.
    static int fits(NoxVM *vm, int) {
        const Spot spot = spotArg(vm, 1);
        const int z = within(vm, 3, kFar);
        const int wide = within(vm, 4, kCellVoxels);
        const int high = within(vm, 5, kMostHigh);
        if (nox_has_error(vm)) return 0;
        Script &script = of(vm);
        const int first = (kCellVoxels - wide) / 2;
        pushValue(vm, script.ground_.fits(script.scene_, {spot.cell.x * kCellVoxels + spot.beside.x + first, spot.cell.y * kCellVoxels + spot.beside.y + first, z}, wide, high));
        return 1;
    }

    // voxel.free(x, y, z, toX, toY, toZ): how much of the way from one place of the level
    // to another is free, until something that lies there and rests is in it: 1 for all of it.
    static int free(NoxVM *vm, int) {
        Place ends[2];
        for (int end = 0; end < 2; end++) {
            for (int i = 0; i < 3; i++) {
                const double value = nox_check_number(vm, 1 + 3 * end + i);
                if (!(value >= -kFar && value <= kFar)) nox_error_argument(vm, 1 + 3 * end + i, "%.14g is out of range", value);
                ends[end][static_cast<std::size_t>(i)] = i < 2 ? (value + 0.5) * kCellVoxels : value;
            }
        }
        if (nox_has_error(vm)) return 0;
        Script &script = of(vm);
        pushValue(vm, script.ground_.free(script.scene_, ends[0], ends[1]));
        return 1;
    }

    // voxel.shown(x, y, z?): the cell of the grid a cell of the level shows on, or what is z
    // voxels over its ground, as [column, row], and voxel.under(column, row): the cell of the
    // level whose ground is under a cell of the grid, as [x, y]; nil outside the picture.
    static int shown(NoxVM *vm, int) {
        const auto [x, y] = cellNear(vm, 1);
        const int z = given(vm, 3) ? within(vm, 3, kFar) : 0;
        if (nox_has_error(vm)) return 0;
        return pushPoint(vm, of(vm).scene_.shown(x, y, z));
    }

    static int under(NoxVM *vm, int) {
        const auto [column, row] = cellNear(vm, 1);
        if (nox_has_error(vm)) return 0;
        return pushPoint(vm, of(vm).scene_.under(column, row));
    }

    // voxel.seen(column, row): what shows in a cell of the grid, that of which
    // the most does first (or what is the nearest in its middle, for an eye among the voxels):
    // each as [x, y, which], the cell of the level it is on, or nearest to, and how many were
    // put before it, nil for what lies there.
    static int seen(NoxVM *vm, int) {
        const auto [column, row] = cellNear(vm, 1);
        if (nox_has_error(vm)) return 0;
        Scene &scene = of(vm).scene_;
        scene.gather();
        nox_new_list(vm);
        for (int which : scene.seen(column, row)) {
            const Placed &thing = scene.things[static_cast<std::size_t>(which)];
            const int before = which - static_cast<int>(scene.lying);
            pushPoint(vm, Point{thing.x, thing.y});
            before < 0 ? addItem(vm, std::monostate{}) : addItem(vm, before);
            nox_append(vm, -2);
        }
        return 1;
    }

    // voxel.cells(field): the cells that are not 0 in a field of the level and
    // of which anything can be in the picture, now or once the eye has moved by a
    // cell, each as [x, y], row by row: what lies elsewhere need not be told.
    static int cells(NoxVM *vm, int) {
        const Field *field = fieldArg(vm, 1);
        if (nox_has_error(vm)) return 0;
        std::vector<Point> found = of(vm).scene_.reached(*field);
        std::erase_if(found, [&](Point at) { return field->at(at) == 0; });
        return pushPoints(vm, found);
    }
};

const NoxFunction Script::kVoxel[] = {
    {"model", Voxel::model, 1, 3},
    {"part", Voxel::part, 2, 2},
    {"fitted", Voxel::fitted, 2, 3},
    {"atop", Voxel::atop, 2, 3},
    {"layer", Voxel::layer, 2, 3},
    {"ticks", Voxel::ticks, 1, 1},
    {"level", Voxel::level, 2, 4},
    {"slide", Voxel::slide, 2, 2},
    {"heights", Voxel::heights, 1, 1},
    {"lay", Voxel::lay, 3, 3},
    {"sight", Voxel::sight, 0, 1},
    {"clear", Voxel::clear, 0, 0},
    {"count", Voxel::count, 0, 0},
    {"put", Voxel::put, 3, 8},
    {"ground", Voxel::ground, 2, 2},
    {"stain", Voxel::stain, 3, 4},
    {"mark", Voxel::mark, 3, 3},
    {"light", Voxel::light, 1, 2},
    {"lamps", Voxel::lamps, 2, 2},
    {"sky", Voxel::sky, 0, 1},
    {"water", Voxel::water, 2, 3},
    {"rings", Voxel::rings, 1, 1},
    {"show", Voxel::show, 7, 7},
    {"look", Voxel::look, 9, 11},
    {"fits", Voxel::fits, 5, 5},
    {"free", Voxel::free, 6, 6},
    {"shown", Voxel::shown, 2, 3},
    {"under", Voxel::under, 2, 2},
    {"seen", Voxel::seen, 2, 2},
    {"cells", Voxel::cells, 1, 1},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
