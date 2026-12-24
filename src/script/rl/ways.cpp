#include "../../core/ways.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <vector>

#include "../args.hpp"
#include "../rl.hpp"
#include "parts.hpp"

namespace lucerna {

// rl.dijkstra(cost, goals): goals is a list of [x, y] or [x, y, value], or
// a field of start values (infinite where a cell is no goal).
int dijkstraMap(NoxVM *vm, int) {
    Field *cost = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (Field *starts = toField(vm, 2)) {
        push(vm, dijkstra(*cost, *starts));
        return 1;
    }
    if (!nox_is_list(vm, 2)) return nox_error_kind(vm, "argument", "rl.dijkstra takes a list of goals or a field");
    std::vector<Goal> goals;
    bool fine = readList(vm, 2, [&](int i, int at) {
        int parts = nox_is_list(vm, at) ? nox_len(vm, at) : 0;
        Goal goal;
        bool ok = (parts == 2 || parts == 3) && intItem(vm, at, 0, goal.at.x) && intItem(vm, at, 1, goal.at.y);
        if (ok && parts == 3) {
            nox_push_number(vm, 2);
            nox_get_index(vm, at);
            ok = nox_is_number(vm, -1);
            goal.value = nox_to_number(vm, -1);
        }
        if (!ok) nox_error_kind(vm, "argument", "goal %d is not [x, y] or [x, y, value]", i);
        goals.push_back(goal);
        return ok;
    });
    if (!fine) return 0;
    push(vm, dijkstra(*cost, goals));
    return 1;
}

// rl.chokes(cost): a field of how much blocking each cell cuts off.
int chokeMap(NoxVM *vm, int) {
    Field *cost = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    push(vm, chokes(*cost));
    return 1;
}

// rl.downhill(distances, x, y): [x, y] of the next step, or nil.
int downhillStep(NoxVM *vm, int) {
    Field *distances = fieldArg(vm, 1);
    int x = nox_check_integer(vm, 2);
    int y = nox_check_integer(vm, 3);
    if (nox_has_error(vm)) return 0;
    std::optional<Point> next = downhill(*distances, {x, y});
    if (!next) return 0;
    pushPoint(vm, *next);
    return 1;
}

// rl.path(cost, x1, y1, x2, y2): a list of [x, y], nil if there is no path.
int findPath(NoxVM *vm, int) {
    Field *cost = fieldArg(vm, 1);
    Point from{nox_check_integer(vm, 2), nox_check_integer(vm, 3)};
    Point to{nox_check_integer(vm, 4), nox_check_integer(vm, 5)};
    if (nox_has_error(vm)) return 0;
    std::vector<Point> steps = path(*cost, from, to);
    if (steps.empty() && from != to) return 0;
    return pushPoints(vm, steps);
}

// rl.line(x1, y1, x2, y2): a list of [x, y], both ends included.
int straightLine(NoxVM *vm, int) {
    Point from{nox_check_integer(vm, 1), nox_check_integer(vm, 2)};
    Point to{nox_check_integer(vm, 3), nox_check_integer(vm, 4)};
    if (nox_has_error(vm)) return 0;
    if (std::abs(static_cast<long long>(to.x) - from.x) > kMaxCells ||
        std::abs(static_cast<long long>(to.y) - from.y) > kMaxCells) {
        return nox_error_kind(vm, "argument", "the line is too long");
    }
    return pushPoints(vm, line(from, to));
}

// rl.steps(x1, y1, x2, y2): how many steps one cell is from another, with
// nothing in the way.
int stepsBetween(NoxVM *vm, int) {
    double across = nox_check_number(vm, 3) - nox_check_number(vm, 1);
    double down = nox_check_number(vm, 4) - nox_check_number(vm, 2);
    if (nox_has_error(vm)) return 0;
    nox_push_number(vm, std::max(std::abs(across), std::abs(down)));
    return 1;
}

}  // namespace lucerna
