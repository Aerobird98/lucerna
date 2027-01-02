// The parts of the `rl` module, a file for each subject, and how a field and
// a generator go to a script and come back.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <utility>

#include "../../core/cells.hpp"
#include "../../core/rng.hpp"
#include "../rl.hpp"
#include "nox.h"

namespace lucerna {

inline constexpr int kMaxCells = 1 << 24;
// Whether there may be a field so large, of so many cells a side at the least.
inline bool canHold(Point size, int least = 1) {
    return size.x >= least && size.y >= least && static_cast<long long>(size.x) * size.y <= kMaxCells;
}
// And whether it may begin at a cell.
inline bool canBegin(Point first) { return std::max(std::abs(1LL * first.x), std::abs(1LL * first.y)) <= kMaxCells; }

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

// Leaves one on the stack, the script's from now on; or in a field of the map
// at the top.
Field *push(NoxVM *vm, Field field);
Rng *push(NoxVM *vm, Rng rng);
inline void setField(NoxVM *vm, const char *name, Field field) {
    push(vm, std::move(field));
    nox_set_field(vm, -2, name);
}
// The field at [index] of the stack, if a field is there.
Field *toField(NoxVM *vm, int index);
// Argument [arg], which must be a generator: null with the error raised.
Rng *rngArg(NoxVM *vm, int arg);
// Argument [arg], which says by a number or a string what comes by chance: always the same for the
// same one.
std::uint64_t seedArg(NoxVM *vm, int arg);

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
int cellsAround(NoxVM *vm, int argc);
int stepsBetween(NoxVM *vm, int argc);
int newBlob(NoxVM *vm, int argc);  // dungeon.cpp
int newDungeon(NoxVM *vm, int argc);

}  // namespace lucerna
