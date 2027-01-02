#include "../rl.hpp"

#include <string>

#include "../args.hpp"
#include "parts.hpp"

namespace lucerna {

void setMethods(NoxVM *vm, const char *tag, std::span<const Method> methods) {
    // An error names one as "field.get", for "rl.field".
    const std::string prefix = std::string(tag).substr(std::string_view(tag).find('.') + 1) + ".";
    nox_new_map(vm);
    for (const Method &method : methods) {
        nox_push_cfunction(vm, method.function, (prefix + method.name).c_str());
        nox_set_arity(vm, -1, method.min, method.max);
        nox_set_field(vm, -2, method.name);
    }
    nox_set_userdata_fields(vm, tag);
}

Point sizeArg(NoxVM *vm, int least) {
    const Point size = cellArg(vm, 1);
    if (!canHold(size, least)) nox_error_argument(vm, 1, "at least %d by %d and at most %d cells expected, got %d by %d", least, least, kMaxCells, size.x, size.y);
    return size;
}

Point firstArg(NoxVM *vm, int arg) {
    if (!given(vm, arg)) return {};
    const Point first = cellArg(vm, arg);
    if (!canBegin(first)) nox_error_argument(vm, arg, "%d, %d is too far", first.x, first.y);
    return first;
}

int pushPoint(NoxVM *vm, std::optional<Point> point) {
    if (!point) return 0;
    nox_new_list(vm);
    addItem(vm, point->x);
    addItem(vm, point->y);
    return 1;
}

int pushPoints(NoxVM *vm, const std::vector<Point> &points) {
    nox_new_list(vm);
    for (Point point : points) {
        pushPoint(vm, point);
        if (!nox_append(vm, -2)) return 0;
    }
    return 1;
}

void openRl(NoxVM *vm) {
    setFieldMethods(vm);
    setRngMethods(vm);
    static const NoxFunction functions[] = {
        {"field", newField, 2, 5},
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
