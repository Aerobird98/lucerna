#include "../../core/ways.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#include "../args.hpp"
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
        bool ok = (parts == 2 || parts == 3) && numberItem(vm, at, 0, goal.at.x) && numberItem(vm, at, 1, goal.at.y) &&
                  (parts == 2 || numberItem(vm, at, 2, goal.value));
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

// rl.downhill(distances, x, y, dx?, dy?): [x, y] of the next step, or nil.
int downhillStep(NoxVM *vm, int) {
    Field *distances = fieldArg(vm, 1);
    Point from{nox_check_integer(vm, 2), nox_check_integer(vm, 3)};
    Point on;
    if (given(vm, 4)) on = {nox_check_integer(vm, 4), nox_check_integer(vm, 5)};
    if (nox_has_error(vm)) return 0;
    return pushPoint(vm, downhill(*distances, from, on));
}

// rl.path(cost, x1, y1, x2, y2, straight?): a list of [x, y], nil if there
// is no path.
int findPath(NoxVM *vm, int) {
    Field *cost = fieldArg(vm, 1);
    Point from{nox_check_integer(vm, 2), nox_check_integer(vm, 3)};
    Point to{nox_check_integer(vm, 4), nox_check_integer(vm, 5)};
    if (nox_has_error(vm)) return 0;
    std::vector<Point> steps = path(*cost, from, to, nox_to_bool(vm, 6));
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

// rl.around(x, y, reach, own?): the cells within so many steps of one, row by
// row, itself among them unless `own` is false.
int cellsAround(NoxVM *vm, int) {
    Point at{nox_check_integer(vm, 1), nox_check_integer(vm, 2)};
    int reach = nox_check_integer(vm, 3);
    bool own = nox_get_top(vm) < 4 || nox_to_bool(vm, 4);
    if (nox_has_error(vm)) return 0;
    if (std::max({std::abs(1LL * at.x), std::abs(1LL * at.y), 4LL * reach * reach}) > kMaxCells) return nox_error_kind(vm, "argument", "the cells are too many or too far");
    std::vector<Point> cells;
    for (Point cell : Area{at.x - reach, at.y - reach, 2 * reach + 1, 2 * reach + 1}) {
        if (own || cell != at) cells.push_back(cell);
    }
    return pushPoints(vm, cells);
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
