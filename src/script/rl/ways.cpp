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
    std::vector<Goal> goals;
    const bool fine = listArg(vm, 2, "[x, y, value?]", [&](int at) {
        Goal &goal = goals.emplace_back();
        return itemsAt(vm, at, 2, goal.at.x, goal.at.y, goal.value);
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
    const Point from = cellArg(vm, 2);
    const Point on = given(vm, 4) ? cellArg(vm, 4) : Point{};
    if (nox_has_error(vm)) return 0;
    return pushPoint(vm, downhill(*distances, from, on));
}

// rl.path(cost, x1, y1, x2, y2, straight?): a list of [x, y], nil if there
// is no path.
int findPath(NoxVM *vm, int) {
    Field *cost = fieldArg(vm, 1);
    const Point from = cellArg(vm, 2);
    const Point to = cellArg(vm, 4);
    if (nox_has_error(vm)) return 0;
    std::vector<Point> steps = path(*cost, from, to, nox_to_bool(vm, 6));
    if (steps.empty() && from != to) return 0;
    return pushPoints(vm, steps);
}

// rl.line(x1, y1, x2, y2): a list of [x, y], both ends included.
int straightLine(NoxVM *vm, int) {
    const Point from = cellArg(vm, 1);
    const Point to = cellArg(vm, 3);
    if (std::max(std::abs(1LL * to.x - from.x), std::abs(1LL * to.y - from.y)) > kMaxCells) nox_error_argument(vm, 3, "the line is too long");
    if (nox_has_error(vm)) return 0;
    return pushPoints(vm, line(from, to));
}

// rl.around(x, y, reach, own?): the cells within so many steps of one, row by
// row, itself among them unless `own` is false.
int cellsAround(NoxVM *vm, int) {
    const Point at = cellArg(vm, 1);
    const int reach = nox_check_integer(vm, 3);
    const bool own = nox_get_top(vm) < 4 || nox_to_bool(vm, 4);
    if (std::max({std::abs(1LL * at.x), std::abs(1LL * at.y), 4LL * reach * reach}) > kMaxCells) nox_error_argument(vm, 3, "the cells are too many or too far");
    if (nox_has_error(vm)) return 0;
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
    pushValue(vm, std::max(std::abs(across), std::abs(down)));
    return 1;
}

}  // namespace lucerna
