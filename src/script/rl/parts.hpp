// The parts of the `rl` module, a file for each subject, and how a field, a
// generator and a cell go to a script and come back.
#pragma once

#include <span>
#include <utility>
#include <vector>

#include "../../core/cells.hpp"
#include "../../core/rng.hpp"
#include "nox.h"

namespace lucerna {

inline constexpr int kMaxCells = 1 << 24;

// A value of the engine's as a userdata of a script, which owns it: the
// userdata holds where it is.
template <typename T>
T *pushOwned(NoxVM *vm, const char *tag, T value) {
    T *owned = new T(std::move(value));
    void *slot = nox_new_userdata(vm, sizeof(void *), tag, [](void *data) { delete static_cast<T *>(*static_cast<void **>(data)); });
    *static_cast<void **>(slot) = owned;
    return owned;
}
// The value a userdata holds; null for none ([slot] is null).
template <typename T>
T *owned(void *slot) {
    return slot != nullptr ? static_cast<T *>(*static_cast<void **>(slot)) : nullptr;
}

// Leaves one on the stack, the script's from now on.
Field *push(NoxVM *vm, Field field);
Rng *push(NoxVM *vm, Rng rng);
// Leaves the cells there as a list of [x, y].
int pushPoints(NoxVM *vm, const std::vector<Point> &points);
void pushPoint(NoxVM *vm, Point p);
// Argument [arg], which must be one: null with the error raised.
Field *fieldArg(NoxVM *vm, int arg);
Rng *rngArg(NoxVM *vm, int arg);

// The methods and the fields of the two (field.cpp, rng.cpp).
struct Method {
    const char *name;
    NoxCFunction function;
    int min;
    int max;
};
void setMethods(NoxVM *vm, const char *tag, std::span<const Method> methods);
void setFieldMethods(NoxVM *vm);
void setRngMethods(NoxVM *vm);

// The functions of the module.
int newField(NoxVM *vm, int argc);  // field.cpp
int newRng(NoxVM *vm, int argc);    // rng.cpp
int fov(NoxVM *vm, int argc);       // sight.cpp
int light(NoxVM *vm, int argc);
int dijkstraMap(NoxVM *vm, int argc);  // ways.cpp
int chokeMap(NoxVM *vm, int argc);
int downhillStep(NoxVM *vm, int argc);
int findPath(NoxVM *vm, int argc);
int straightLine(NoxVM *vm, int argc);
int stepsBetween(NoxVM *vm, int argc);
int newBlob(NoxVM *vm, int argc);  // dungeon.cpp
int newDungeon(NoxVM *vm, int argc);
int newCavern(NoxVM *vm, int argc);

}  // namespace lucerna
