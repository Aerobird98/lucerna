#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

#include "../core/cells.hpp"
#include "nox.h"
#include "rl.hpp"
#include "script.hpp"

namespace lucerna {

// The voxel module: a picture of a level built of small cubes, under the
// grid (src/voxel). The script says which models stand where and in what
// light, and shows the picture in a part of the grid; the host paints it.

namespace {

// How bright a colour shows in the strongest light. A lamp hardly off white
// is still to look warm, so its hue tells more than its numbers do; and none
// is so pure that the other colours vanish in it.
constexpr double kBrightest = 1.28;
constexpr double kHue = 2.5;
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

// The number of a model there is, the first argument, or an error.
int modelArg(NoxVM *vm, const Scene &scene) {
    int model = nox_check_integer(vm, 1);
    if (!nox_has_error(vm) && (model < 0 || static_cast<std::size_t>(model) >= scene.models.size())) {
        nox_error_kind(vm, "argument", "no model %d: voxel.model gives their numbers", model);
    }
    return model;
}

int pushCell(NoxVM *vm, const std::optional<std::pair<int, int>> &cell) {
    if (!cell) return 0;
    nox_new_list(vm);
    for (int side : {cell->first, cell->second}) {
        nox_push_number(vm, side);
        nox_append(vm, -2);
    }
    return 1;
}

}  // namespace

// voxel.model(file): the number of the model of a .vox file beside the
// main script, read the first time it is asked for.
int Script::voxelModel(NoxVM *vm, int) {
    Script &script = of(vm);
    size_t length = 0;
    const char *text = nox_check_string(vm, 1, &length);
    if (nox_has_error(vm)) return 0;
    std::string name(text, length);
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
    nox_push_number(vm, known->second);
    return 1;
}

// voxel.ticks(model): how many ticks the round of a model has, 1 for one
// that does not move.
int Script::voxelTicks(NoxVM *vm, int) {
    int model = modelArg(vm, of(vm).scene_);
    if (nox_has_error(vm)) return 0;
    nox_push_number(vm, of(vm).scene_.models[static_cast<std::size_t>(model)].round());
    return 1;
}

// voxel.count(): how many models stand on the level.
int Script::voxelCount(NoxVM *vm, int) {
    nox_push_number(vm, static_cast<double>(of(vm).scene_.things.size()));
    return 1;
}

// voxel.clear(count?): only the first so many that were put still stand, or
// none, if left out.
int Script::voxelClear(NoxVM *vm, int argc) {
    Scene &scene = of(vm).scene_;
    int count = argc >= 1 && !nox_is_nil(vm, 1) ? nox_check_integer(vm, 1) : 0;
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
int Script::voxelPut(NoxVM *vm, int argc) {
    Scene &scene = of(vm).scene_;
    Placed thing;
    thing.model = modelArg(vm, scene);
    std::tie(thing.x, thing.dx) = beside(vm, 2);
    std::tie(thing.y, thing.dy) = beside(vm, 3);
    if (argc >= 4 && !nox_is_nil(vm, 4)) thing.z = within(vm, 4, 64);
    if (argc >= 5 && !nox_is_nil(vm, 5)) thing.turn = within(vm, 5, kFar) & 7;
    if (argc >= 6 && !nox_is_nil(vm, 6)) {
        size_t length = 0;
        const char *text = nox_check_string(vm, 6, &length);
        if (nox_has_error(vm)) return 0;
        std::string_view look(text, length);
        if (look == "memory") {
            thing.look = Look::kMemory;
        } else if (look == "felt") {
            thing.look = Look::kFelt;
        } else if (look == "struck") {
            thing.look = Look::kStruck;
        } else if (look.starts_with('#')) {
            thing.tint = colorArg(vm, 6, argc);
        } else if (look != "lit") {
            return nox_error_kind(vm, "argument", "a thing is \"lit\", a \"memory\", \"felt\", \"struck\" or of a colour, not \"%s\"", text);
        }
    }
    if (argc >= 7 && !nox_is_nil(vm, 7)) thing.late = within(vm, 7, kFar);
    if (argc >= 8 && !nox_is_nil(vm, 8)) thing.still = std::max(0, within(vm, 8, kFar));
    if (nox_has_error(vm)) return 0;
    scene.things.push_back(thing);
    scene.changes++;
    return 0;
}

// voxel.stain(model, x, y, turn?): the colours of a flat model lie on what was
// put on this cell so far, turned as voxel.put says: on its highest voxels
// seen from above, whatever their heights are.
int Script::voxelStain(NoxVM *vm, int argc) {
    Scene &scene = of(vm).scene_;
    int model = modelArg(vm, scene);
    int x = within(vm, 2, kFar);
    int y = within(vm, 3, kFar);
    int turn = argc >= 4 && !nox_is_nil(vm, 4) ? nox_check_integer(vm, 4) & 7 : 0;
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
int Script::voxelMark(NoxVM *vm, int argc) {
    int x = within(vm, 1, kFar);
    int y = within(vm, 2, kFar);
    std::optional<Color> color = colorArg(vm, 3, argc);
    if (nox_has_error(vm)) return 0;
    if (!color) return nox_error_kind(vm, "argument", "a mark has a colour");
    of(vm).scene_.marks.push_back({x, y, *color});
    return 0;
}

// voxel.light(light, dark?): the light on the cells of the level, as
// rl.light gives it (fields red, green and blue), and the colour everything
// has where none falls.
int Script::voxelLight(NoxVM *vm, int argc) {
    Color dark = colorArg(vm, 2, argc).value_or(kBlack);
    if (nox_has_error(vm)) return 0;
    Field *channels[3] = {nullptr, nullptr, nullptr};
    const char *names[3] = {"red", "green", "blue"};
    if (nox_is_map(vm, 1)) {
        for (int i = 0; i < 3; i++) {
            nox_get_field(vm, 1, names[i]);
            channels[i] = toField(vm, -1);
            nox_pop(vm, 1);
        }
    }
    if (channels[0] == nullptr || channels[1] == nullptr || channels[2] == nullptr) {
        return nox_error_kind(vm, "argument", "argument 1 is not a light that rl.light gave");
    }
    // Light takes the place of the dark, the more the stronger it is. Many
    // lights add up to more than full: the brighter, the less more of it
    // tells, and its hue stays.
    const double least[3] = {dark.r / 255.0, dark.g / 255.0, dark.b / 255.0};
    auto shines = [&](const std::array<double, 3> &value) {
        double most = std::max({value[0], value[1], value[2], 0.001});
        double strength = 1 - std::exp(-most * 1.4);
        std::array<float, 3> shine{};
        for (std::size_t i = 0; i < 3; i++) {
            double full = kBrightest * (kPurest + (1 - kPurest) * std::pow(value[i] / most, kHue));
            shine[i] = static_cast<float>(least[i] + (full - least[i]) * strength);
        }
        return shine;
    };
    Scene &scene = of(vm).scene_;
    scene.lightX = scene.lightY = 0;
    scene.lightWidth = channels[0]->width();
    scene.lightHeight = channels[0]->height();
    // (Most cells of a level have none, and are all alike.)
    constexpr std::array<double, 3> kNone{};
    scene.light.assign(static_cast<std::size_t>(scene.lightWidth) * scene.lightHeight, shines(kNone));
    for (int y = 0; y < scene.lightHeight; y++) {
        for (int x = 0; x < scene.lightWidth; x++) {
            std::array<double, 3> value{};
            for (std::size_t i = 0; i < 3; i++) value[i] = channels[i]->inside(x, y) ? std::max(0.0, channels[i]->at(x, y)) : 0;
            if (value != kNone) scene.light[static_cast<std::size_t>(y) * scene.lightWidth + x] = shines(value);
        }
    }
    scene.changes++;
    return 0;
}

// voxel.show(left, top, width, height, x, y, wide): the picture is in this
// part of the grid until it is cleared or drawn over, the cell x, y of the
// level (or a voxel beside its middle) in its middle and a cell of the level `wide` cells of the grid wide.
int Script::voxelShow(NoxVM *vm, int) {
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
int Script::voxelShown(NoxVM *vm, int) {
    int x = within(vm, 1, kFar);
    int y = within(vm, 2, kFar);
    if (nox_has_error(vm)) return 0;
    return pushCell(vm, of(vm).scene_.shown(x, y));
}

int Script::voxelUnder(NoxVM *vm, int) {
    int column = within(vm, 1, kFar);
    int row = within(vm, 2, kFar);
    if (nox_has_error(vm)) return 0;
    return pushCell(vm, of(vm).scene_.under(column, row));
}

// voxel.cells(field): the cells that are not 0 in a field of the level and of
// which anything can be in the picture, now or once the eye has moved by a cell,
// each as [x, y], row by row: what stands elsewhere need not be put.
int Script::voxelCells(NoxVM *vm, int) {
    const Scene &scene = of(vm).scene_;
    const Field *field = toField(vm, 1);
    if (field == nullptr) return nox_error_kind(vm, "argument", "argument 1 is not a field");
    // (Along a side of the level it is no farther than across and down.)
    int far = static_cast<int>((scene.width + 2.0 * scene.height) / scene.zoom) + 4;
    int eyeX = static_cast<int>(scene.eyeX);
    int eyeY = static_cast<int>(scene.eyeY);
    nox_new_list(vm);
    for (int y = std::max(0, eyeY - far); y < std::min(field->height(), eyeY + far + 1); y++) {
        for (int x = std::max(0, eyeX - far); x < std::min(field->width(), eyeX + far + 1); x++) {
            if (field->at(x, y) == 0 || !scene.reaches(x, y)) continue;
            pushCell(vm, std::make_pair(x, y));
            nox_append(vm, -2);
        }
    }
    return 1;
}

void Script::openVoxel() {
    static const NoxFunction functions[] = {
        {"model", voxelModel, 1, 1},
        {"ticks", voxelTicks, 1, 1},
        {"clear", voxelClear, 0, 1},
        {"count", voxelCount, 0, 0},
        {"put", voxelPut, 3, 8},
        {"stain", voxelStain, 3, 4},
        {"mark", voxelMark, 3, 3},
        {"light", voxelLight, 1, 2},
        {"show", voxelShow, 7, 7},
        {"shown", voxelShown, 2, 2},
        {"under", voxelUnder, 2, 2},
        {"cells", voxelCells, 1, 1},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "voxel", functions);
    nox_register_module(vm_, "voxel");
    // The scripts begin anew, and so do their models.
    models_.clear();
    std::uint64_t changes = scene_.changes + 1;
    std::uint64_t set = scene_.set + 1;
    scene_ = Scene{};
    scene_.changes = changes;
    scene_.set = set;
}

}  // namespace lucerna
