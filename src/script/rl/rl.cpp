#include "../rl.hpp"

#include "parts.hpp"

namespace lucerna {

void setMethods(NoxVM *vm, const char *tag, std::span<const Method> methods) {
    nox_new_map(vm);
    for (const Method &method : methods) {
        nox_push_cfunction(vm, method.function, method.name);
        nox_set_arity(vm, -1, method.min, method.max);
        nox_set_field(vm, -2, method.name);
    }
    nox_set_userdata_fields(vm, tag);
}

int pushPoint(NoxVM *vm, std::optional<Point> point) {
    if (!point) return 0;
    nox_new_list(vm);
    for (int side : {point->x, point->y}) {
        nox_push_number(vm, side);
        nox_append(vm, -2);
    }
    return 1;
}

int pushPoints(NoxVM *vm, const std::vector<Point> &points) {
    nox_new_list(vm);
    for (Point point : points) {
        pushPoint(vm, point);
        if (!nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
    }
    return 1;
}

void openRl(NoxVM *vm) {
    setFieldMethods(vm);
    setRngMethods(vm);
    static const NoxFunction functions[] = {
        {"field", newField, 2, 3},
        {"rng", newRng, 0, 1},
        {"fov", fov, 4, 7},
        {"light", light, 2, 3},
        {"dijkstra", dijkstraMap, 2, 2},
        {"chokes", chokeMap, 1, 1},
        {"downhill", downhillStep, 3, 5},
        {"path", findPath, 5, 6},
        {"line", straightLine, 4, 4},
        {"around", cellsAround, 3, 4},
        {"steps", stepsBetween, 4, 4},
        {"dungeon", newDungeon, 3, 4},
        {"blob", newBlob, 3, 3},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm, "rl", functions);
    nox_register_module(vm, "rl");
}

}  // namespace lucerna
