#include "ways.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>

namespace lucerna {

bool open(const Field &cost, int x, int y) {
    if (!cost.inside(x, y)) return false;
    double value = cost.at(x, y);
    return value > 0 && std::isfinite(value);
}

namespace {

// Whether a step from [from] by [d] may be taken: the cell is open, and a
// diagonal step does not cut a blocked corner.
template <typename Open>
bool canStep(Open isOpen, Point from, Point d) {
    if (!isOpen(from.x + d.x, from.y + d.y)) return false;
    if (d.x != 0 && d.y != 0) return isOpen(from.x + d.x, from.y) && isOpen(from.x, from.y + d.y);
    return true;
}

// Of two entries of the same priority, the one of the lower cell comes
// first: the order is the same on every system (how a heap orders equal
// entries is the standard library's own, and libc++ differs from the others).
struct Entry {
    double priority;
    int index;
    bool operator>(const Entry &other) const {
        return priority != other.priority ? priority > other.priority : index > other.index;
    }
};
using Queue = std::priority_queue<Entry, std::vector<Entry>, std::greater<>>;

// The cheapest ways out from the cells in [queue], which [spent] has the
// cost of: A* with an [estimate] of what is left to go from a cell, and
// Dijkstra's algorithm with none. [came](to, from) hears of every step
// that is the cheapest so far. Ends at the cell [goal], or, with -1, when
// there is nowhere left to go.
template <typename Estimate, typename Came>
void spread(const Field &cost, Field &spent, Queue &queue, int goal, Estimate estimate, Came came) {
    int width = cost.width();
    auto isOpen = [&](int x, int y) { return open(cost, x, y); };
    while (!queue.empty()) {
        Entry entry = queue.top();
        queue.pop();
        if (entry.index == goal) break;
        Point at{entry.index % width, entry.index / width};
        double here = spent.at(at);
        if (entry.priority > here + estimate(at)) continue;  // Reached for less since.
        for (Point d : kNeighbours) {
            if (!canStep(isOpen, at, d)) continue;
            Point next{at.x + d.x, at.y + d.y};
            double value = here + cost.at(next);
            if (value >= spent.at(next)) continue;
            spent.at(next) = value;
            int index = next.y * width + next.x;
            came(index, entry.index);
            queue.push({value + estimate(next), index});
        }
    }
}

}  // namespace

Field dijkstra(const Field &cost, const std::vector<Goal> &goals) {
    Field starts(cost.width(), cost.height(), std::numeric_limits<double>::infinity());
    for (const Goal &goal : goals) {
        if (starts.inside(goal.at.x, goal.at.y)) {
            starts.at(goal.at.x, goal.at.y) = std::min(starts.at(goal.at.x, goal.at.y), goal.value);
        }
    }
    return dijkstra(cost, starts);
}

Field dijkstra(const Field &cost, const Field &starts) {
    constexpr double kInf = std::numeric_limits<double>::infinity();
    int width = cost.width();
    Field distances(width, cost.height(), kInf);
    Queue queue;
    for (int y = 0; y < cost.height(); y++) {
        for (int x = 0; x < width; x++) {
            double start = starts.inside(x, y) ? starts.at(x, y) : kInf;
            if (!std::isfinite(start) || !open(cost, x, y)) continue;
            distances.at(x, y) = start;
            queue.push({start, y * width + x});
        }
    }
    spread(cost, distances, queue, -1, [](Point) { return 0.0; }, [](int, int) {});
    return distances;
}

// The cut vertices of the graph of steps, by a depth-first search (Tarjan)
// that keeps its own stack, and counts the cells below each cell of the
// search tree: blocking a cell sets free the subtrees that reach no
// higher than it.
Field chokes(const Field &cost) {
    int width = cost.width();
    std::size_t count = static_cast<std::size_t>(width) * cost.height();
    Field out(width, cost.height(), 0);
    std::vector<int> found(count, -1), low(count, 0), size(count, 0), parent(count, -1);
    std::vector<int> cut(count, 0), largest(count, 0), members;
    struct Frame {
        int index;
        int next;
    };
    std::vector<Frame> stack;
    auto isOpen = [&](int x, int y) { return open(cost, x, y); };
    int clock = 0;
    for (std::size_t start = 0; start < count; start++) {
        int first = static_cast<int>(start);
        if (found[start] != -1 || !open(cost, first % width, first / width)) continue;
        members.clear();
        found[start] = low[start] = clock++;
        size[start] = 1;
        stack.push_back({first, 0});
        while (!stack.empty()) {
            int at = stack.back().index;
            if (stack.back().next < 8) {
                Point d = kNeighbours[stack.back().next++];
                Point from{at % width, at / width};
                if (!canStep(isOpen, from, d)) continue;
                int to = (from.y + d.y) * width + from.x + d.x;
                if (found[to] == -1) {
                    parent[to] = at;
                    found[to] = low[to] = clock++;
                    size[to] = 1;
                    stack.push_back({to, 0});
                } else if (to != parent[at]) {
                    low[at] = std::min(low[at], found[to]);
                }
                continue;
            }
            stack.pop_back();
            members.push_back(at);
            int up = parent[at];
            if (up < 0) continue;
            size[up] += size[at];
            low[up] = std::min(low[up], low[at]);
            if (low[at] >= found[up]) {
                cut[up] += size[at];
                largest[up] = std::max(largest[up], size[at]);
            }
        }
        int total = static_cast<int>(members.size());
        for (int cell : members) {
            int rest = total - 1 - cut[cell];  // What stays with the cells above.
            out.at(cell % width, cell / width) = total - 1 - std::max(largest[cell], rest);
        }
    }
    return out;
}

std::optional<Point> downhill(const Field &distances, Point from) {
    if (!distances.inside(from.x, from.y)) return std::nullopt;
    auto isOpen = [&](int x, int y) { return distances.inside(x, y) && std::isfinite(distances.at(x, y)); };
    std::optional<Point> best;
    double lowest = distances.at(from.x, from.y);
    for (Point d : kNeighbours) {
        if (!canStep(isOpen, from, d)) continue;
        double value = distances.at(from.x + d.x, from.y + d.y);
        if (value < lowest) {
            lowest = value;
            best = Point{from.x + d.x, from.y + d.y};
        }
    }
    return best;
}

std::vector<Point> path(const Field &cost, Point from, Point to) {
    if (from == to || !cost.inside(from.x, from.y) || !open(cost, to.x, to.y)) return {};
    int width = cost.width();
    // The cheapest cost of any cell keeps the estimate from overshooting.
    double cheapest = std::numeric_limits<double>::infinity();
    for (int y = 0; y < cost.height(); y++) {
        for (int x = 0; x < width; x++) {
            if (open(cost, x, y)) cheapest = std::min(cheapest, cost.at(x, y));
        }
    }
    // Among paths that cost the same, a hair's preference for the cells
    // nearest the straight line keeps the path from zigzagging.
    auto estimate = [&](Point p) {
        double dx = p.x - to.x;
        double dy = p.y - to.y;
        return cheapest * (std::max(std::abs(dx), std::abs(dy)) + 1e-6 * std::sqrt(dx * dx + dy * dy));
    };
    Field spent(width, cost.height(), std::numeric_limits<double>::infinity());
    std::vector<int> cameFrom(static_cast<std::size_t>(width) * cost.height(), -1);
    Queue queue;
    int start = from.y * width + from.x;
    int goal = to.y * width + to.x;
    spent.at(from) = 0;
    queue.push({estimate(from), start});
    spread(cost, spent, queue, goal, estimate, [&](int next, int at) { cameFrom[next] = at; });
    if (cameFrom[goal] < 0) return {};
    std::vector<Point> steps;
    for (int index = goal; index != start; index = cameFrom[index]) steps.push_back({index % width, index / width});
    std::reverse(steps.begin(), steps.end());
    return steps;
}

std::vector<Point> line(Point from, Point to) {
    std::vector<Point> cells;
    int dx = std::abs(to.x - from.x);
    int dy = -std::abs(to.y - from.y);
    int sx = from.x < to.x ? 1 : -1;
    int sy = from.y < to.y ? 1 : -1;
    int error = dx + dy;
    Point at = from;
    for (;;) {
        cells.push_back(at);
        if (at == to) break;
        int twice = 2 * error;
        if (twice >= dy) {
            error += dy;
            at.x += sx;
        }
        if (twice <= dx) {
            error += dx;
            at.y += sy;
        }
    }
    return cells;
}

}  // namespace lucerna
