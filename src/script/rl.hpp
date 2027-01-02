// The `rl` module: the roguelike algorithms of src/core for scripts, and what
// it has for the other modules: how a field, a light and a cell come from a
// script and go to it.
#pragma once

#include <array>
#include <optional>
#include <vector>

#include "../core/cells.hpp"
#include "../core/sight.hpp"

struct NoxVM;

namespace lucerna {

// Argument [arg], which must be a field: null with the error raised.
Field *fieldArg(NoxVM *vm, int arg);
// Arguments 1 and 2, the width and the height of one to make, of so many cells a side at
// the least.
Point sizeArg(NoxVM *vm, int least = 1);
// Arguments [arg] and the next, the cell one begins at: 0, 0 if they are left out.
Point firstArg(NoxVM *vm, int arg);

// Argument [arg], which must be a light as rl.light gives it: how much red,
// green and blue there is on every cell, three fields of one size; nothing
// with the error raised.
using LitFields = std::array<const Field *, 3>;
std::optional<LitFields> lightArg(NoxVM *vm, int arg);
// Argument [arg], which must be a list of lights, each [x, y, radius, colour];
// nothing with the error raised.
std::optional<std::vector<Light>> lightsArg(NoxVM *vm, int arg);

// Leaves the cells there as a list of [x, y], or the one, and gives how many
// results that is of a function: none for no cell.
int pushPoints(NoxVM *vm, const std::vector<Point> &points);
int pushPoint(NoxVM *vm, std::optional<Point> point);

// Registers the module, so that `import rl;` finds it.
void openRl(NoxVM *vm);

}  // namespace lucerna
