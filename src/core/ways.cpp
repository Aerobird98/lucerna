#include "ways.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>

namespace lucerna {

bool open(const Field &cost, Point at) { return cost.inside(at) && cost.at(at) > 0 && std::isfinite(cost.at(at)); }

namespace {

// The steps that may be taken from a cell, a bit for each of kNeighbours: to
// an open cell, and a diagonal one only past two open ones.
template <typename Open>
unsigned stepsFrom(Point from, Open isOpen) {
    unsigned steps = 0;
    for (unsigned i = 0; i < 4; i++) steps |= isOpen(from + kNeighbours[i]) ? 1U << i : 0U;
    for (unsigned i = 0; i < 4; i++) {
        unsigned beside = 1U << i | 1U << (i + 1) % 4;
        if ((steps & beside) == beside && isOpen(from + kNeighbours[4 + i])) steps |= 16U << i;
    }
    return steps;
}
constexpr unsigned kStraightOnly = 0xf;
constexpr unsigned kAll = 0xff;

// The first of some steps, which is not one of them any more.
Point take(unsigned &steps) {
    Point first = kNeighbours[std::countr_zero(steps)];
    steps &= steps - 1;
    return first;
}

struct Entry {
    double priority;
    int index;
    bool operator>(const Entry &other) const {
        return priority != other.priority ? priority > other.priority : index > other.index;
    }
};

// Cells that wait to be gone on from, the one of the lowest priority
// first. Of two of the same priority, the lower cell comes first: the
// order is the same on every system (how a heap orders equal entries is the
// standard library's own, and libc++ differs from the others).
class Heap {
   public:
    void push(Entry entry) { heap_.push(entry); }
    std::optional<Entry> pop() {
        if (heap_.empty()) return std::nullopt;
        Entry first = heap_.top();
        heap_.pop();
        return first;
    }

   private:
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> heap_;
};

// The same for where the order of equals makes no difference: cells that
// come one after another with the same priority wait as one run. Nearly
// every step of a level costs the same, so there are few of them.
class Runs {
   public:
    void push(Entry entry) {
        if (entry.priority != last_) {
            last_ = entry.priority;
            runs_.push({last_, static_cast<int>(begins_.size())});
            begins_.push_back(cells_.size());
        }
        cells_.push_back(entry.index);
    }
    std::optional<Entry> pop() {
        if (next_ == end_) {
            std::optional<Entry> run = runs_.pop();
            if (!run) return std::nullopt;
            std::size_t after = static_cast<std::size_t>(run->index) + 1;
            now_ = run->priority;
            next_ = begins_[after - 1];
            end_ = after < begins_.size() ? begins_[after] : cells_.size();
            last_ = kNone;  // Nothing more joins it.
        }
        return Entry{now_, cells_[next_++]};
    }

   private:
    static constexpr double kNone = std::numeric_limits<double>::quiet_NaN();
    Heap runs_;                        // By their number.
    std::vector<int> cells_;           // One run after another.
    std::vector<std::size_t> begins_;  // Where each run does.
    double last_ = kNone;              // The priority of the last run, if more may join it.
    double now_ = 0;                   // The run that is being gone through:
    std::size_t next_ = 0;             // its priority, what is left of it.
    std::size_t end_ = 0;
};

// The cheapest ways out from the cells in [queue], which [spent] has the
// cost of: A* with an [estimate] of what is left to go from a cell, and
// Dijkstra's algorithm with none. [came](to, from) hears of every step
// that is the cheapest so far. Ends at the cell [goal], or, with -1, when
// there is nowhere left to go. Only steps of [moves] are taken.
template <typename Queue, typename Estimate, typename Came>
void spread(const Field &cost, Field &spent, unsigned moves, Queue &queue, int goal, Estimate estimate, Came came) {
    int width = cost.width();
    while (std::optional<Entry> entry = queue.pop()) {
        if (entry->index == goal) break;
        Point at{entry->index % width, entry->index / width};
        double here = spent.at(at);
        if (entry->priority > here + estimate(at)) continue;  // Reached for less since.
        for (unsigned steps = stepsFrom(at, [&](Point p) { return open(cost, p); }) & moves; steps != 0;) {
            Point next = at + take(steps);
            double value = here + cost.at(next);
            if (value >= spent.at(next)) continue;
            spent.at(next) = value;
            int index = next.y * width + next.x;
            came(index, entry->index);
            queue.push({value + estimate(next), index});
        }
    }
}

}  // namespace

Field dijkstra(const Field &cost, const std::vector<Goal> &goals) {
    Field starts(cost.width(), cost.height(), std::numeric_limits<double>::infinity());
    for (const Goal &goal : goals) {
        if (starts.inside(goal.at)) starts.at(goal.at) = std::min(starts.at(goal.at), goal.value);
    }
    return dijkstra(cost, starts);
}

Field dijkstra(const Field &cost, const Field &starts) {
    constexpr double kInf = std::numeric_limits<double>::infinity();
    int width = cost.width();
    Field distances(width, cost.height(), kInf);
    Runs queue;
    for (Point at : cost.part(0, 0, starts.width(), starts.height())) {
        double start = starts.at(at);
        if (!std::isfinite(start) || !open(cost, at)) continue;
        distances.at(at) = start;
        queue.push({start, at.y * width + at.x});
    }
    spread(cost, distances, kAll, queue, -1, [](Point) { return 0.0; }, [](int, int) {});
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
        unsigned steps;  // Those not taken yet.
    };
    std::vector<Frame> stack;
    int clock = 0;
    auto enter = [&](int index) {
        found[index] = low[index] = clock++;
        size[index] = 1;
        stack.push_back({index, stepsFrom({index % width, index / width}, [&](Point p) { return open(cost, p); })});
    };
    for (Point start : cost.area()) {
        int first = start.y * width + start.x;
        if (found[first] != -1 || !open(cost, start)) continue;
        members.clear();
        enter(first);
        while (!stack.empty()) {
            int at = stack.back().index;
            if (stack.back().steps != 0) {
                Point d = take(stack.back().steps);
                int to = at + d.y * width + d.x;
                if (found[to] == -1) {
                    parent[to] = at;
                    enter(to);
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

std::optional<Point> downhill(const Field &distances, Point from, Point on) {
    if (!distances.inside(from)) return std::nullopt;
    std::optional<Point> best;
    double lowest = distances.at(from);
    for (unsigned steps = stepsFrom(from, [&](Point p) { return distances.inside(p) && std::isfinite(distances.at(p)); }); steps != 0;) {
        Point step = take(steps);
        Point next = from + step;
        if (distances.at(next) < lowest || (best && step == on && distances.at(next) == lowest)) {
            lowest = distances.at(next);
            best = next;
        }
    }
    return best;
}

std::vector<Point> path(const Field &cost, Point from, Point to, bool straight) {
    if (from == to || !cost.inside(from) || !open(cost, to)) return {};
    int width = cost.width();
    // The cheapest cost of any cell keeps the estimate from overshooting.
    double cheapest = std::numeric_limits<double>::infinity();
    for (double price : cost.all()) {
        if (price > 0) cheapest = std::min(cheapest, price);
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
    Heap queue;
    int start = from.y * width + from.x;
    int goal = to.y * width + to.x;
    spent.at(from) = 0;
    queue.push({estimate(from), start});
    spread(cost, spent, straight ? kStraightOnly : kAll, queue, goal, estimate, [&](int next, int at) { cameFrom[next] = at; });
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
