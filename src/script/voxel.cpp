#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <tuple>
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
    int value = nox_check_integer(vm, arg);
    if (!nox_has_error(vm) && (value < -most || value > most)) nox_error_kind(vm, "argument", "argument %d is out of range", arg);
    return value;
}

// A place along a side of the level, no farther than kFar: the cell
// nearest to it and how many voxels beside that, or an error.
std::pair<int, int> beside(NoxVM *vm, int arg) {
    double value = nox_check_number(vm, arg);
    if (nox_has_error(vm)) return {0, 0};
    if (!(value >= -kFar && value <= kFar)) {
        nox_error_kind(vm, "argument", "argument %d is out of range", arg);
        return {0, 0};
    }
    int cell = static_cast<int>(std::lround(value));
    return {cell, static_cast<int>(std::lround((value - cell) * kCellVoxels))};
}

// The number of a model there is, or an error.
int modelArg(NoxVM *vm, const Scene &scene, int arg = 1) {
    int model = nox_check_integer(vm, arg);
    if (!nox_has_error(vm) && (model < 0 || static_cast<std::size_t>(model) >= scene.models.size())) {
        nox_error_kind(vm, "argument", "no model %d: voxel.model gives their numbers", model);
    }
    return model;
}

}  // namespace

// The voxel module: a picture of a level built of small cubes, under the
// grid (src/voxel). The script says which models stand where and in what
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
            std::filesystem::path path = script.root_ / name;
            std::string bytes;
            std::string error;
            if (path.extension() != ".vox") return nox_error_kind(vm, "argument", "a model must be a .vox file");
            if (!script.read(path, bytes)) return nox_error_kind(vm, "argument", "no model file %s", name.c_str());
            std::optional<Model> model = Model::read(bytes, error);
            if (!model) return nox_error_kind(vm, "argument", "cannot read the model %s: %s", name.c_str(), error.c_str());
            script.scene_.models.push_back(std::move(*model));
            known = script.models_.emplace(name, static_cast<int>(script.scene_.models.size()) - 1).first;
        }
        Model &model = script.scene_.models[static_cast<std::size_t>(known->second)];
        if (given(vm, 2) && nox_to_bool(vm, 2)) model.casts = true;
        if (given(vm, 3) && nox_to_bool(vm, 3)) model.firm = true;
        nox_push_number(vm, known->second);
        return 1;
    }

    // Pushes the number of a model that is made of another, the same whenever it is
    // asked for by this name.
    static int made(NoxVM *vm, int model, const std::string &name, const std::function<Model(const Model &)> &make) {
        Script &script = of(vm);
        std::vector<Model> &models = script.scene_.models;
        const auto [known, missing] = script.models_.try_emplace(std::to_string(model) + "/" + name, static_cast<int>(models.size()));
        if (missing) models.push_back(make(models[static_cast<std::size_t>(model)]));
        nox_push_number(vm, known->second);
        return 1;
    }

    // Pushes the number of a model that is made of the first argument by the second,
    // which is turned as the third says; `how` is the name of the way.
    static int madeBy(NoxVM *vm, const char *how, const std::function<Model(const Model &, const Model &, int)> &make) {
        const std::vector<Model> &models = of(vm).scene_.models;
        const int model = modelArg(vm, of(vm).scene_);
        const int other = modelArg(vm, of(vm).scene_, 2);
        const int turn = nox_opt_integer(vm, 3, 0) & 7;
        if (nox_has_error(vm)) return 0;
        return made(vm, model, how + std::to_string(other) + "/" + std::to_string(turn),
                    [&](const Model &whole) { return make(whole, models[static_cast<std::size_t>(other)], turn); });
    }

    // voxel.part(model, corners): the number of a model that is only some
    // quarters of another, the same whenever it is asked for: those at these
    // corners of the cell, 0 toward x and y, the next ones on from x to y.
    static int part(NoxVM *vm, int) {
        const int model = modelArg(vm, of(vm).scene_);
        if (nox_has_error(vm)) return 0;
        unsigned corners = 0;
        const bool fine = nox_is_list(vm, 2) && readList(vm, 2, [&](int i, int) {
            int corner = 0;
            if (!numberItem(vm, 2, i, corner) || corner < 0 || corner > 3) return false;
            corners |= 1U << corner;
            return true;
        });
        if (!fine) return nox_error_kind(vm, "argument", "argument 2 must be a list of corners, from 0 to 3");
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
        const int turn = nox_opt_integer(vm, 3, 0) & 7;
        if (nox_has_error(vm)) return 0;
        if (z < 0 || z >= kMostHigh) return nox_error_kind(vm, "argument", "argument 2 is out of range");
        const Rows places = scene.models[static_cast<std::size_t>(model)].places(turn);
        const std::size_t first = static_cast<std::size_t>(z) * kCellVoxels;
        std::vector<Point> found;
        for (int y = 0; y < kCellVoxels; y++) {
            for (int x = 0; x < kCellVoxels; x++) {
                if ((places[first + static_cast<std::size_t>(y)] >> x & 1U) != 0) found.push_back({x, y});
            }
        }
        return pushPoints(vm, found);
    }

    // voxel.ticks(model): how many ticks the round of a model has, 1 for one
    // that does not move.
    static int ticks(NoxVM *vm, int) {
        int model = modelArg(vm, of(vm).scene_);
        if (nox_has_error(vm)) return 0;
        nox_push_number(vm, of(vm).scene_.models[static_cast<std::size_t>(model)].round());
        return 1;
    }

    // voxel.count(): how many models stand on the level.
    static int count(NoxVM *vm, int) {
        nox_push_number(vm, static_cast<double>(of(vm).scene_.things.size()));
        return 1;
    }

    // voxel.clear(count?): only the first so many that were put still stand, or
    // none, if left out.
    static int clear(NoxVM *vm, int) {
        Scene &scene = of(vm).scene_;
        int count = nox_opt_integer(vm, 1, 0);
        if (nox_has_error(vm)) return 0;
        if (count < 0 || static_cast<std::size_t>(count) > scene.things.size()) return nox_error_kind(vm, "argument", "there are not so many models to keep");
        scene.things.resize(static_cast<std::size_t>(count));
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
        Scene &scene = of(vm).scene_;
        Placed thing;
        thing.model = modelArg(vm, scene);
        std::tie(thing.x, thing.dx) = beside(vm, 2);
        std::tie(thing.y, thing.dy) = beside(vm, 3);
        if (given(vm, 4)) thing.z = within(vm, 4, 64);
        thing.turn = nox_opt_integer(vm, 5, 0) & 7;
        if (given(vm, 6)) {
            std::string look(textArg(vm, 6));
            if (nox_has_error(vm)) return 0;
            if (look == "memory") {
                thing.look = Look::kMemory;
            } else if (look == "felt") {
                thing.look = Look::kFelt;
            } else if (look == "struck") {
                thing.look = Look::kStruck;
            } else if (look.starts_with('#')) {
                thing.tint = colorArg(vm, 6);
            } else if (look != "lit") {
                return nox_error_kind(vm, "argument", "a thing is \"lit\", a \"memory\", \"felt\", \"struck\" or of a colour, not \"%s\"", look.c_str());
            }
        }
        if (given(vm, 7)) thing.late = within(vm, 7, kFar);
        if (given(vm, 8)) thing.still = std::max(0, within(vm, 8, kFar));
        if (nox_has_error(vm)) return 0;
        scene.things.push_back(thing);
        scene.changes++;
        return 0;
    }

    // voxel.ground(x, y): how high the ground is under whoever stands on a cell of the
    // level, or beside it as voxel.put says: how many voxels above 0 a foot there finds
    // something firm of all that was put so far; 0 where there is none.
    static int ground(NoxVM *vm, int) {
        const auto [x, dx] = beside(vm, 1);
        const auto [y, dy] = beside(vm, 2);
        if (nox_has_error(vm)) return 0;
        nox_push_number(vm, of(vm).scene_.ground({x, y}, {dx, dy}));
        return 1;
    }

    // voxel.stain(model, x, y, turn?): the colours of a flat model lie on what was
    // put on this cell so far, turned as voxel.put says: on its highest voxels
    // seen from above, whatever their heights are.
    static int stain(NoxVM *vm, int) {
        Scene &scene = of(vm).scene_;
        int model = modelArg(vm, scene);
        int x = within(vm, 2, kFar);
        int y = within(vm, 3, kFar);
        int turn = nox_opt_integer(vm, 4, 0) & 7;
        if (nox_has_error(vm)) return 0;
        for (Placed &thing : scene.things) {
            if (thing.x != x || thing.y != y) continue;
            thing.stain = model;
            thing.stainTurn = turn;
        }
        scene.changes++;
        return 0;
    }

    // voxel.mark(x, y, color): a cell of the level stands out in a colour, until
    // the picture is shown the next time.
    static int mark(NoxVM *vm, int) {
        int x = within(vm, 1, kFar);
        int y = within(vm, 2, kFar);
        std::optional<Color> color = colorArg(vm, 3);
        if (nox_has_error(vm)) return 0;
        if (!color) return nox_error_kind(vm, "argument", "a mark has a colour");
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
        scene.light = {light->front()->width(), light->front()->height(), shines(kNone)};
        for (int y = 0; y < scene.light.height(); y++) {
            for (int x = 0; x < scene.light.width(); x++) {
                std::array<double, 3> value{};
                for (std::size_t i = 0; i < 3; i++) value[i] = std::max(0.0, (*light)[i]->at(x, y));
                if (value != kNone) scene.light.at(x, y) = shines(value);
            }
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
        for (const Light &light : *lights) scene.lamps.push_back(hung(*opaque, light));
        scene.changes++;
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
        ByNumber<Through> colours(vm, 2, "a colour for every kind of water", [&](int index) {
            std::optional<Color> color = colorAt(vm, index);
            return color ? std::optional(Through{color->r / 255.0F, color->g / 255.0F, color->b / 255.0F, 1}) : std::nullopt;
        });
        if (nox_has_error(vm)) return 0;
        Cells<Through> own{kinds->width(), kinds->height()};
        Scene &scene = of(vm).scene_;
        scene.water = {kinds->width(), kinds->height(), {1, 1, 1}};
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
    // did: each is [x, y, strength, late?, every?, from?], from the middle of a cell
    // or beside it, 1 for the strongest, from the tick `late` on, after so many ticks
    // again and again if `every` is more than 0, and `from` voxels out at first.
    static int rings(NoxVM *vm, int) {
        std::vector<Ring> all;
        const bool fine = nox_is_list(vm, 1) && readList(vm, 1, [&](int, int at) {
            if (!nox_is_list(vm, at)) return false;
            Ring ring;
            const int count = nox_len(vm, at);
            const bool whole = count >= 3 && count <= 6 && numberItem(vm, at, 0, ring.x) && numberItem(vm, at, 1, ring.y) && numberItem(vm, at, 2, ring.strength) &&
                               (count < 4 || numberItem(vm, at, 3, ring.late)) && (count < 5 || numberItem(vm, at, 4, ring.every)) &&
                               (count < 6 || numberItem(vm, at, 5, ring.from));
            if (!whole || !(std::abs(ring.x) <= kFar && std::abs(ring.y) <= kFar && ring.strength > 0 && ring.strength <= 1 && ring.every >= 0 && ring.from >= 0)) return false;
            all.push_back(ring);
            return true;
        });
        if (!fine) return nox_error_kind(vm, "argument", "rings are a list, each [x, y, strength, late?, every?, from?] and no stronger than 1");
        Scene &scene = of(vm).scene_;
        scene.rings = std::move(all);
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
        auto [cellX, besideX] = beside(vm, 5);
        auto [cellY, besideY] = beside(vm, 6);
        double zoom = nox_check_number(vm, 7);
        if (nox_has_error(vm)) return 0;
        if (!(zoom >= 0.01 && zoom <= 1000)) return nox_error_kind(vm, "argument", "a cell of the level is 0.01 to 1000 cells of the grid wide");
        Script &script = of(vm);
        Scene &scene = script.scene_;
        scene.left = left;
        scene.top = top;
        scene.width = std::max(0, width);
        scene.height = std::max(0, height);
        scene.eyeX = cellX + static_cast<double>(besideX) / kCellVoxels;
        scene.eyeY = cellY + static_cast<double>(besideY) / kCellVoxels;
        scene.zoom = zoom;
        scene.marks.clear();
        script.grid_.open(left, top, width, height);
        return 0;
    }

    // voxel.shown(x, y): the cell of the grid a cell of the level shows on, as
    // [column, row], and voxel.under(column, row): the cell of the level under a
    // cell of the grid, as [x, y]; nil outside the picture.
    static int shown(NoxVM *vm, int) {
        int x = within(vm, 1, kFar);
        int y = within(vm, 2, kFar);
        if (nox_has_error(vm)) return 0;
        return pushPoint(vm, of(vm).scene_.shown(x, y));
    }

    static int under(NoxVM *vm, int) {
        int column = within(vm, 1, kFar);
        int row = within(vm, 2, kFar);
        if (nox_has_error(vm)) return 0;
        return pushPoint(vm, of(vm).scene_.under(column, row));
    }

    // voxel.seen(column, row): what shows in a cell of the grid, that of which
    // the most does first: each as [x, y, which], the cell of the level it is
    // on, or nearest to, and how many were put before it.
    static int seen(NoxVM *vm, int) {
        int column = within(vm, 1, kFar);
        int row = within(vm, 2, kFar);
        if (nox_has_error(vm)) return 0;
        const Scene &scene = of(vm).scene_;
        nox_new_list(vm);
        for (int which : scene.seen(column, row)) {
            const Placed &thing = scene.things[static_cast<std::size_t>(which)];
            pushPoint(vm, Point{thing.x, thing.y});
            nox_push_number(vm, which);
            nox_append(vm, -2);
            if (!nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
        }
        return 1;
    }

    // voxel.cells(field): the cells that are not 0 in a field of the level and
    // of which anything can be in the picture, now or once the eye has moved by a
    // cell, each as [x, y], row by row: what stands elsewhere need not be put.
    static int cells(NoxVM *vm, int) {
        const Scene &scene = of(vm).scene_;
        const Field *field = fieldArg(vm, 1);
        if (nox_has_error(vm)) return 0;
        // (Along a side of the level it is no farther than across and down.)
        int far = static_cast<int>((scene.width + 2.0 * scene.height) / scene.zoom) + 4;
        int eyeX = static_cast<int>(scene.eyeX);
        int eyeY = static_cast<int>(scene.eyeY);
        std::vector<Point> found;
        for (int y = std::max(0, eyeY - far); y < std::min(field->height(), eyeY + far + 1); y++) {
            for (int x = std::max(0, eyeX - far); x < std::min(field->width(), eyeX + far + 1); x++) {
                if (field->at(x, y) != 0 && scene.reaches(x, y)) found.push_back({x, y});
            }
        }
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
    {"clear", Voxel::clear, 0, 1},
    {"count", Voxel::count, 0, 0},
    {"put", Voxel::put, 3, 8},
    {"ground", Voxel::ground, 2, 2},
    {"stain", Voxel::stain, 3, 4},
    {"mark", Voxel::mark, 3, 3},
    {"light", Voxel::light, 1, 2},
    {"lamps", Voxel::lamps, 2, 2},
    {"water", Voxel::water, 2, 3},
    {"rings", Voxel::rings, 1, 1},
    {"show", Voxel::show, 7, 7},
    {"shown", Voxel::shown, 2, 2},
    {"under", Voxel::under, 2, 2},
    {"seen", Voxel::seen, 2, 2},
    {"cells", Voxel::cells, 1, 1},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
