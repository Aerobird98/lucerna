#include "rl.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <queue>

namespace lucerna {

// Rng

Rng::Rng(std::uint64_t seed, std::uint64_t stream) {
    increment_ = (stream << 1u) | 1u;
    next();
    state_ += seed;
    next();
}

std::uint32_t Rng::next() {
    std::uint64_t old = state_;
    state_ = old * 6364136223846793005ULL + increment_;
    auto xorshifted = static_cast<std::uint32_t>(((old >> 18u) ^ old) >> 27u);
    auto rotation = static_cast<std::uint32_t>(old >> 59u);
    return (xorshifted >> rotation) | (xorshifted << ((-rotation) & 31u));
}

std::int64_t Rng::between(std::int64_t low, std::int64_t high) {
    if (high <= low) return low;
    auto span = static_cast<std::uint64_t>(high - low) + 1;
    auto draw = [&] { return (static_cast<std::uint64_t>(next()) << 32) | next(); };
    if (span == 0) return low + static_cast<std::int64_t>(draw());  // The whole 64-bit range.
    // Draws below a multiple of span, so that every value is as likely.
    std::uint64_t limit = std::numeric_limits<std::uint64_t>::max() - std::numeric_limits<std::uint64_t>::max() % span;
    std::uint64_t value = draw();
    while (value >= limit) value = draw();
    return low + static_cast<std::int64_t>(value % span);
}

double Rng::unit() {
    std::uint64_t bits = (static_cast<std::uint64_t>(next()) << 21) ^ next();
    return static_cast<double>(bits & ((1ULL << 53) - 1)) / 9007199254740992.0;
}

std::string Rng::save() const {
    char text[33];
    std::snprintf(text, sizeof text, "%016llx%016llx", static_cast<unsigned long long>(state_),
                  static_cast<unsigned long long>(increment_));
    return text;
}

bool Rng::restore(std::string_view text) {
    if (text.size() != 32) return false;
    std::uint64_t parts[2] = {0, 0};
    for (std::size_t i = 0; i < 32; i++) {
        char c = text[i];
        int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
                                                                          : -1;
        if (digit < 0) return false;
        parts[i / 16] = parts[i / 16] << 4 | static_cast<std::uint64_t>(digit);
    }
    if ((parts[1] & 1) == 0) return false;
    state_ = parts[0];
    increment_ = parts[1];
    return true;
}

// Field

Field::Field(int width, int height, double value)
    : width_(std::max(width, 0)), height_(std::max(height, 0)), values_(static_cast<std::size_t>(width_) * height_, value) {}

void Field::fill(double value) { std::fill(values_.begin(), values_.end(), value); }

bool open(const Field &cost, int x, int y) {
    if (!cost.inside(x, y)) return false;
    double value = cost.at(x, y);
    return value > 0 && std::isfinite(value);
}

// Field of view: symmetric shadowcasting, after Albert Ford's reference
// code, with slopes as exact fractions.

namespace {

struct Slope {
    long long num;
    long long den;  // Always above 0.
};

long long floorDiv(long long a, long long b) {
    long long q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
    return q;
}

class Shadowcast {
   public:
    Shadowcast(const Field &opaque, Point from, int radius, Field &seen)
        : opaque_(opaque), from_(from), radius_(radius), seen_(seen) {}

    void run() {
        reveal(from_.x, from_.y);
        for (quadrant_ = 0; quadrant_ < 4; quadrant_++) scan(1, {-1, 1}, {1, 1});
    }

   private:
    Point cell(int depth, int column) const {
        switch (quadrant_) {
            case 0:
                return {from_.x + column, from_.y - depth};  // North.
            case 1:
                return {from_.x + column, from_.y + depth};  // South.
            case 2:
                return {from_.x + depth, from_.y + column};  // East.
            default:
                return {from_.x - depth, from_.y + column};  // West.
        }
    }
    // Outside the map counts as a wall.
    bool wall(int depth, int column) const {
        Point p = cell(depth, column);
        return !opaque_.inside(p.x, p.y) || opaque_.at(p.x, p.y) != 0;
    }
    void reveal(int x, int y) {
        int dx = x - from_.x;
        int dy = y - from_.y;
        if (seen_.inside(x, y) && dx * dx + dy * dy <= radius_ * radius_ + radius_) seen_.at(x, y) = 1;
    }

    void scan(int depth, Slope start, Slope end) {
        if (depth > radius_) return;
        // Columns from round_ties_up(depth * start) to round_ties_down(depth * end).
        long long first = floorDiv(2 * depth * start.num + start.den, 2 * start.den);
        long long last = -floorDiv(-(2 * depth * end.num - end.den), 2 * end.den);
        bool havePrevious = false;
        bool previousWall = false;
        for (long long column = first; column <= last; column++) {
            int c = static_cast<int>(column);
            bool isWall = wall(depth, c);
            // Symmetric: the centre of the cell lies within the slopes.
            bool symmetric = column * start.den >= depth * start.num && column * end.den <= depth * end.num;
            if (isWall || symmetric) {
                Point p = cell(depth, c);
                reveal(p.x, p.y);
            }
            Slope slope{2 * column - 1, 2LL * depth};
            if (havePrevious && previousWall && !isWall) start = slope;
            if (havePrevious && !previousWall && isWall) scan(depth + 1, start, slope);
            havePrevious = true;
            previousWall = isWall;
        }
        if (havePrevious && !previousWall) scan(depth + 1, start, end);
    }

    const Field &opaque_;
    Point from_;
    int radius_;
    Field &seen_;
    int quadrant_ = 0;
};

constexpr Point kNeighbours[8] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}};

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

}  // namespace

Field fieldOfView(const Field &opaque, Point from, int radius) {
    Field seen(opaque.width(), opaque.height(), 0);
    if (!opaque.inside(from.x, from.y) || radius < 0) return seen;
    Shadowcast(opaque, from, radius, seen).run();
    return seen;
}

Field fieldOfView(const Field &opaque, Point from, int radius, const Field &brightness, double least,
                  double darkvision) {
    Field seen = fieldOfView(opaque, from, radius);
    for (int y = 0; y < seen.height(); y++) {
        for (int x = 0; x < seen.width(); x++) {
            if (seen.at(x, y) == 0) continue;
            double dx = x - from.x;
            double dy = y - from.y;
            bool lit = brightness.inside(x, y) && brightness.at(x, y) >= least;
            if (!lit && dx * dx + dy * dy > darkvision * darkvision + darkvision) seen.at(x, y) = 0;
        }
    }
    return seen;
}

Lighting lighting(const Field &opaque, const std::vector<Light> &lights, Color ambient) {
    int width = opaque.width();
    int height = opaque.height();
    Lighting out{Field(width, height, ambient.r / 255.0), Field(width, height, ambient.g / 255.0),
                 Field(width, height, ambient.b / 255.0), Field(width, height)};
    for (const Light &light : lights) {
        if (light.radius <= 0) continue;
        int reach = static_cast<int>(std::ceil(light.radius));
        Field lit = fieldOfView(opaque, light.at, reach);
        // Fades with the square of the distance, so that the middle of
        // the circle is bright and its edge still lit a little.
        double edge = light.radius + 1;
        for (int y = std::max(0, light.at.y - reach); y <= std::min(height - 1, light.at.y + reach); y++) {
            for (int x = std::max(0, light.at.x - reach); x <= std::min(width - 1, light.at.x + reach); x++) {
                if (lit.at(x, y) == 0) continue;
                double dx = x - light.at.x;
                double dy = y - light.at.y;
                double d = std::sqrt(dx * dx + dy * dy);
                if (d > light.radius) continue;
                double strength = 1 - (d / edge) * (d / edge);
                out.red.at(x, y) += strength * light.color.r / 255.0;
                out.green.at(x, y) += strength * light.color.g / 255.0;
                out.blue.at(x, y) += strength * light.color.b / 255.0;
            }
        }
    }
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            out.brightness.at(x, y) = std::max({out.red.at(x, y), out.green.at(x, y), out.blue.at(x, y)});
        }
    }
    return out;
}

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
    auto isOpen = [&](int x, int y) { return open(cost, x, y); };
    while (!queue.empty()) {
        Entry entry = queue.top();
        queue.pop();
        Point at{entry.index % width, entry.index / width};
        if (entry.priority > distances.at(at.x, at.y)) continue;
        for (Point d : kNeighbours) {
            if (!canStep(isOpen, at, d)) continue;
            Point next{at.x + d.x, at.y + d.y};
            double value = entry.priority + cost.at(next.x, next.y);
            if (value < distances.at(next.x, next.y)) {
                distances.at(next.x, next.y) = value;
                queue.push({value, next.y * width + next.x});
            }
        }
    }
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
    std::size_t cells = static_cast<std::size_t>(width) * cost.height();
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
    auto isOpen = [&](int x, int y) { return open(cost, x, y); };

    std::vector<double> spent(cells, std::numeric_limits<double>::infinity());
    std::vector<int> cameFrom(cells, -1);
    Queue queue;
    int start = from.y * width + from.x;
    int goal = to.y * width + to.x;
    spent[start] = 0;
    queue.push({estimate(from), start});
    while (!queue.empty()) {
        Entry entry = queue.top();
        queue.pop();
        if (entry.index == goal) break;
        Point at{entry.index % width, entry.index / width};
        if (entry.priority > spent[entry.index] + estimate(at)) continue;
        for (Point d : kNeighbours) {
            if (!canStep(isOpen, at, d)) continue;
            Point next{at.x + d.x, at.y + d.y};
            int index = next.y * width + next.x;
            double value = spent[entry.index] + cost.at(next.x, next.y);
            if (value < spent[index]) {
                spent[index] = value;
                cameFrom[index] = entry.index;
                queue.push({value + estimate(next), index});
            }
        }
    }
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

// Rooms and mazes

namespace {

// The four directions a corridor runs in and a piece hangs together by.
constexpr Point kStraight[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

// A whole number for every cell, for working on a level.
class Cells {
   public:
    Cells(int width, int height, int value)
        : width_(std::max(width, 0)), height_(std::max(height, 0)), values_(static_cast<std::size_t>(width_) * height_, value) {}

    int width() const { return width_; }
    int height() const { return height_; }
    bool inside(Point p) const { return p.x >= 0 && p.y >= 0 && p.x < width_ && p.y < height_; }
    int at(Point p) const { return values_[static_cast<std::size_t>(p.y) * width_ + p.x]; }
    int &at(Point p) { return values_[static_cast<std::size_t>(p.y) * width_ + p.x]; }
    void fill(int value) { std::fill(values_.begin(), values_.end(), value); }

   private:
    int width_;
    int height_;
    std::vector<int> values_;
};

// Brogue's cave: noise, of which [fill] is open (1), smoothed five times
// by a cellular automaton. It keeps [edge] cells off the sides.
Cells caveNoise(int width, int height, int edge, double fill, Rng &rng) {
    Cells open(width, height, 0);
    for (int y = edge; y < height - edge; y++) {
        for (int x = edge; x < width - edge; x++) open.at({x, y}) = rng.unit() < fill ? 1 : 0;
    }
    for (int round = 0; round < 5; round++) {
        const Cells before = open;
        for (int y = edge; y < height - edge; y++) {
            for (int x = edge; x < width - edge; x++) {
                int around = 0;
                for (Point d : kNeighbours) {
                    Point next{x + d.x, y + d.y};
                    if (before.inside(next)) around += before.at(next);
                }
                open.at({x, y}) = around >= (before.at({x, y}) != 0 ? 4 : 5) ? 1 : 0;
            }
        }
    }
    return open;
}

// The piece of cells marked [as] (1: open) that hangs together with
// [from], each now marked with [mark].
std::vector<Point> piece(Cells &cells, Point from, int mark, int as = 1) {
    std::vector<Point> found{from};
    cells.at(from) = mark;
    for (std::size_t head = 0; head < found.size(); head++) {
        for (Point d : kStraight) {
            Point next{found[head].x + d.x, found[head].y + d.y};
            if (!cells.inside(next) || cells.at(next) != as) continue;
            cells.at(next) = mark;
            found.push_back(next);
        }
    }
    return found;
}

// Marks every piece with a number of its own, from 2 up; one of fewer
// than [least] cells is filled in (0). Gives the number of the largest,
// or 0 for none.
int numberPieces(Cells &cells, std::size_t least) {
    int largest = 0;
    std::size_t most = 0;
    int mark = 2;
    for (int y = 0; y < cells.height(); y++) {
        for (int x = 0; x < cells.width(); x++) {
            if (cells.at({x, y}) != 1) continue;
            std::vector<Point> found = piece(cells, {x, y}, mark);
            if (found.size() < least) {
                for (Point p : found) cells.at(p) = 0;
                continue;
            }
            if (found.size() > most) {
                most = found.size();
                largest = mark;
            }
            mark++;
        }
    }
    return largest;
}

// 1 where a cell has that mark, 0 elsewhere; a mark of 0 is no piece.
Field marked(const Cells &cells, int mark) {
    Field out(cells.width(), cells.height(), 0);
    for (int y = 0; y < cells.height(); y++) {
        for (int x = 0; x < cells.width(); x++) out.at(x, y) = mark != 0 && cells.at({x, y}) == mark ? 1 : 0;
    }
    return out;
}

// The open cells of a rectangle or a cave (a plan's are its rows).
// Whatever its shape, a room is open at its middle and reaches each side
// of its rectangle at an odd row or column, where a door can lead on (see
// Digger).
std::vector<Point> roomCells(const Dungeon::Room &room, Rng &rng) {
    int w = room.width;
    int h = room.height;
    Cells open = room.shape == Dungeon::Shape::Cave ? caveNoise(w, h, 0, 0.55, rng) : Cells(w, h, 1);
    // The odd column and row nearest the middle; the room's own corner is
    // on odd cells, so these are even offsets.
    Point middle{w / 2, h / 2};
    Point odd{middle.x & ~1, middle.y & ~1};
    // The middle, and a way from each side to it: thin passages into a
    // cave.
    open.at(middle) = 1;
    open.at({odd.x, middle.y}) = 1;
    for (int y = 0; y < h; y++) open.at({odd.x, y}) = 1;
    for (int x = 0; x < w; x++) open.at({x, odd.y}) = 1;
    // Only what the middle reaches.
    std::vector<Point> cells = piece(open, middle, 2);
    for (Point &cell : cells) cell = {room.x + cell.x, room.y + cell.y};
    return cells;
}

// A plan's rows turned a quarter [way & 3] times and, from 4 up, mirrored.
std::vector<std::string> turned(const std::vector<std::string> &rows, int way) {
    std::vector<std::string> out = rows;
    if (way >= 4) {
        for (std::string &row : out) std::reverse(row.begin(), row.end());
    }
    for (int i = 0; i < (way & 3); i++) {
        std::size_t h = out.size();
        std::size_t w = out[0].size();
        std::vector<std::string> next(w, std::string(h, '#'));
        for (std::size_t y = 0; y < h; y++) {
            for (std::size_t x = 0; x < w; x++) next[x][h - 1 - y] = out[y][x];
        }
        out = std::move(next);
    }
    return out;
}

}  // namespace

std::string planProblem(const DungeonPlan &plan, const std::string &solid) {
    const std::vector<std::string> &rows = plan.rows;
    int h = static_cast<int>(rows.size());
    int w = h > 0 ? static_cast<int>(rows[0].size()) : 0;
    if (w < 3 || h < 3 || w > 63 || h > 63 || w % 2 == 0 || h % 2 == 0) {
        return "its width and height must be odd, from 3 to 63";
    }
    for (const std::string &row : rows) {
        if (static_cast<int>(row.size()) != w) return "its rows must be of one length";
        for (char c : row) {
            if (c < 32 || c > 126) return "it must be drawn with ASCII characters";
        }
    }
    if (!(plan.weight > 0)) return "its weight must be above 0";
    auto open = [&](int x, int y) { return solid.find(rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)]) == std::string::npos; };
    if (!open(w / 2, h / 2)) return "its middle must be floor";
    bool top = false, bottom = false, left = false, right = false;
    for (int x = 0; x < w; x += 2) {
        top = top || open(x, 0);
        bottom = bottom || open(x, h - 1);
    }
    for (int y = 0; y < h; y += 2) {
        left = left || open(0, y);
        right = right || open(w - 1, y);
    }
    if (!top || !bottom || !left || !right) {
        return "its floor must reach each side at an even row or column, counted from 0";
    }
    Cells floor(w, h, 0);
    int cells = 0;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            floor.at({x, y}) = open(x, y) ? 1 : 0;
            cells += floor.at({x, y});
        }
    }
    if (static_cast<int>(piece(floor, {w / 2, h / 2}, 2).size()) != cells) return "its floor must be of one piece";
    return "";
}

namespace {

// Digs a level of rooms and corridors, a stage after another: rooms,
// mazes between them, doors that join it all, dead ends filled in, loops.
class Digger {
   public:
    Digger(int width, int height, Rng &rng, const DungeonOptions &options)
        : rng_(rng),
          options_(options),
          width_(width),
          height_(height),
          right_((width - 2) % 2 == 1 ? width - 2 : width - 3),
          bottom_((height - 2) % 2 == 1 ? height - 2 : height - 3),
          out_{Field(width, height, Dungeon::kWall), {}},
          regions_(width, height, -1),
          kept_(width, height, kFree) {
        for (const DungeonQuarter &quarter : options.quarters) areas_ += areaOf(quarter);
    }

    Dungeon dig() {
        if (width_ >= 5 && height_ >= 5) {
            for (int i = 0; i < options_.roomTries; i++) room();
            mazes();
            join();
            fillDeadEnds();
            if (options_.loopLength > 0) loops();
        }
        return std::move(out_);
    }

   private:
    // What a cell is kept for: no corridor runs where a room's rectangle
    // is, open or not; of those some are never filled in as a dead end,
    // and the rock of a plan never becomes a door.
    enum Kept { kFree,
                kRoom,
                kLasting,
                kRock };

    // A room to be: its size, and the plan it is of (-1: none), with the
    // rows of that as they are turned.
    struct Draft {
        int width = 0;
        int height = 0;
        int plan = -1;
        std::vector<std::string> rows;
    };

    // Rock between two or more regions, where a door would join them.
    struct Connector {
        Point at;
        std::vector<int> regions;
    };

    static long long areaOf(const DungeonQuarter &quarter) {
        return static_cast<long long>(std::max(quarter.width, 0)) * std::max(quarter.height, 0);
    }
    // What a quarter has of its own, or the level's.
    template <typename T>
    static T ownOr(T own, T level) {
        return own >= 0 ? own : level;
    }

    bool isOpen(Point p) const { return out_.tiles.at(p.x, p.y) != Dungeon::kWall; }

    void newRegion() { regionCount_++; }
    void carve(Point p) {
        out_.tiles.at(p.x, p.y) = Dungeon::kFloor;
        regions_.at(p) = regionCount_ - 1;
    }
    void door(Point p) { out_.tiles.at(p.x, p.y) = Dungeon::kDoor; }
    bool doorNear(Point p) const {
        for (Point d : kStraight) {
            if (out_.tiles.inside(p.x + d.x, p.y + d.y) && out_.tiles.at(p.x + d.x, p.y + d.y) == Dungeon::kDoor) return true;
        }
        return false;
    }

    // Which quarter the next room is tried in, each as likely as it is
    // large; -1 with none.
    int pickQuarter() {
        if (areas_ <= 0) return -1;
        long long pick = rng_.between(0, areas_ - 1);
        int last = static_cast<int>(options_.quarters.size()) - 1;
        for (int i = 0; i < last; i++) {
            pick -= areaOf(options_.quarters[static_cast<std::size_t>(i)]);
            if (pick < 0) return i;
        }
        return last;
    }

    // A plan for a room, by the weights of those that fit the quarter; -1
    // for none. (No die is thrown where none could come of it.)
    int pickPlan(const DungeonQuarter &quarter) {
        auto fits = [&](const DungeonPlan &plan) {
            return quarter.group.empty() || plan.group.empty() || plan.group == quarter.group;
        };
        double fitting = 0;
        for (const DungeonPlan &plan : options_.plans) fitting += fits(plan) ? plan.weight : 0;
        double planned = ownOr(quarter.planned, options_.planned);
        if (fitting <= 0 || planned <= 0 || rng_.unit() >= planned) return -1;
        double pick = rng_.unit() * fitting;
        int last = -1;
        for (std::size_t i = 0; i < options_.plans.size() && pick >= 0; i++) {
            if (!fits(options_.plans[i])) continue;
            last = static_cast<int>(i);
            pick -= options_.plans[i].weight;
        }
        return last;
    }

    Draft draft(const DungeonQuarter &quarter) {
        Draft made;
        made.plan = pickPlan(quarter);
        if (made.plan >= 0) {
            made.rows = turned(options_.plans[static_cast<std::size_t>(made.plan)].rows, static_cast<int>(rng_.between(0, 7)));
            made.width = static_cast<int>(made.rows[0].size());
            made.height = static_cast<int>(made.rows.size());
            return made;
        }
        int most = std::max(ownOr(quarter.roomSize, options_.roomSize), 0);
        int size = static_cast<int>(rng_.between(1, 1 + most)) * 2 + 1;
        int stretch = static_cast<int>(rng_.between(0, 1 + size / 2)) * 2;
        bool wide = rng_.between(0, 1) == 0;
        made.width = size + (wide ? stretch : 0);
        made.height = size + (wide ? 0 : stretch);
        return made;
    }

    // An odd number from [low] to [high]: rooms lie at odd places.
    int oddBetween(int low, int high) { return low + static_cast<int>(rng_.between(0, (high - low) / 2)) * 2; }

    // Tries one room: of an odd size at an odd place, touching no other.
    void room() {
        static const DungeonQuarter kAnywhere;
        int index = pickQuarter();
        const DungeonQuarter &quarter = index >= 0 ? options_.quarters[static_cast<std::size_t>(index)] : kAnywhere;
        Draft made = draft(quarter);
        if (made.width > right_ || made.height > bottom_) return;
        // The odd places it fits at.
        int left = index >= 0 ? std::max(1, quarter.x) | 1 : 1;
        int top = index >= 0 ? std::max(1, quarter.y) | 1 : 1;
        int farX = (index >= 0 ? std::min(right_, quarter.x + quarter.width - 1) : right_) - made.width + 1;
        int farY = (index >= 0 ? std::min(bottom_, quarter.y + quarter.height - 1) : bottom_) - made.height + 1;
        if (farX < left || farY < top) return;
        int x = oddBetween(left, farX);
        int y = oddBetween(top, farY);
        for (const Dungeon::Room &other : out_.rooms) {
            if (x <= other.x + other.width && other.x <= x + made.width && y <= other.y + other.height &&
                other.y <= y + made.height) {
                return;
            }
        }
        Dungeon::Room room{x, y, made.width, made.height, Dungeon::Shape::Rectangle, made.plan, index, {}};
        double caves = ownOr(quarter.caves, options_.caves);
        newRegion();
        if (made.plan >= 0) {
            room.shape = Dungeon::Shape::Plan;
            digPlan(room, made.rows);
        } else {
            if (caves > 0 && room.width >= 5 && room.height >= 5 && rng_.unit() < caves) room.shape = Dungeon::Shape::Cave;
            for (int dy = 0; dy < room.height; dy++) {
                for (int dx = 0; dx < room.width; dx++) kept_.at({x + dx, y + dy}) = kRoom;
            }
            for (Point p : roomCells(room, rng_)) carve(p);
        }
        out_.rooms.push_back(std::move(room));
    }

    void digPlan(Dungeon::Room &room, const std::vector<std::string> &rows) {
        for (int dy = 0; dy < room.height; dy++) {
            for (int dx = 0; dx < room.width; dx++) {
                Point p{room.x + dx, room.y + dy};
                char c = rows[static_cast<std::size_t>(dy)][static_cast<std::size_t>(dx)];
                bool rock = options_.solid.find(c) != std::string::npos;
                if (c != '.' && c != '#') room.marks.push_back({p.x, p.y, c});
                kept_.at(p) = rock ? kRock : kLasting;
                if (!rock) carve(p);
            }
        }
    }

    // A winding corridor grown into every stretch of rock left.
    void mazes() {
        for (int y = 1; y <= bottom_; y += 2) {
            for (int x = 1; x <= right_; x += 2) {
                if (!isOpen({x, y}) && kept_.at({x, y}) == kFree) maze({x, y});
            }
        }
    }

    // How often a corridor turns at a cell.
    double windingAt(Point p) const {
        for (const DungeonQuarter &quarter : options_.quarters) {
            if (p.x >= quarter.x && p.y >= quarter.y && p.x < quarter.x + quarter.width && p.y < quarter.y + quarter.height) {
                return ownOr(quarter.winding, options_.winding);
            }
        }
        return options_.winding;
    }

    void maze(Point start) {
        auto canCarve = [&](Point p, Point d) {
            Point to{p.x + d.x * 2, p.y + d.y * 2};
            return to.x >= 1 && to.y >= 1 && to.x <= right_ && to.y <= bottom_ && !isOpen(to) && kept_.at(to) == kFree;
        };
        newRegion();
        carve(start);
        std::vector<Point> cells{start};
        int last = -1;
        while (!cells.empty()) {
            Point cell = cells.back();
            std::vector<int> ways;
            for (int d = 0; d < 4; d++) {
                if (canCarve(cell, kStraight[d])) ways.push_back(d);
            }
            if (ways.empty()) {
                cells.pop_back();
                last = -1;
                continue;
            }
            bool on = last >= 0 && std::find(ways.begin(), ways.end(), last) != ways.end() && rng_.unit() >= windingAt(cell);
            if (!on) last = ways[static_cast<std::size_t>(rng_.between(0, static_cast<std::int64_t>(ways.size()) - 1))];
            Point d = kStraight[last];
            carve({cell.x + d.x, cell.y + d.y});
            carve({cell.x + d.x * 2, cell.y + d.y * 2});
            cells.push_back({cell.x + d.x * 2, cell.y + d.y * 2});
        }
    }

    std::vector<Connector> connectors() const {
        std::vector<Connector> found;
        for (int y = 1; y < height_ - 1; y++) {
            for (int x = 1; x < width_ - 1; x++) {
                if (isOpen({x, y})) continue;
                std::vector<int> touching;
                for (Point d : kStraight) {
                    int region = regions_.at({x + d.x, y + d.y});
                    if (region >= 0) addNew(touching, region);
                }
                if (touching.size() >= 2) found.push_back({{x, y}, std::move(touching)});
            }
        }
        return found;
    }

    static void addNew(std::vector<int> &list, int value) {
        if (std::find(list.begin(), list.end(), value) == list.end()) list.push_back(value);
    }

    // Joins every region into one: opens a connector at random, merges
    // what it joins, drops the connectors that now join nothing new, but
    // keeps a few of them as extra doors.
    void join() {
        // What each region has become a part of.
        std::vector<int> merged(static_cast<std::size_t>(regionCount_));
        for (int i = 0; i < regionCount_; i++) merged[static_cast<std::size_t>(i)] = i;
        auto joinedBy = [&](const Connector &connector) {
            std::vector<int> joined;
            for (int region : connector.regions) addNew(joined, merged[static_cast<std::size_t>(region)]);
            return joined;
        };
        std::vector<Connector> left = connectors();
        int apart = regionCount_;
        while (apart > 1 && !left.empty()) {
            auto pick = static_cast<std::size_t>(rng_.between(0, static_cast<std::int64_t>(left.size()) - 1));
            Point opened = left[pick].at;
            std::vector<int> joined = joinedBy(left[pick]);
            door(opened);
            for (int &region : merged) {
                if (std::find(joined.begin(), joined.end(), region) != joined.end()) region = joined.front();
            }
            apart -= static_cast<int>(joined.size()) - 1;
            std::vector<Connector> still;
            for (Connector &other : left) {
                if (other.at == opened) continue;
                if (joinedBy(other).size() > 1) {
                    still.push_back(std::move(other));
                } else if (options_.loopLength <= 0 && !doorNear(other.at) && rng_.unit() < options_.extraDoors) {
                    door(other.at);
                }
            }
            left = std::move(still);
        }
    }

    // Fills in the dead ends, until every corridor leads somewhere; the
    // same trims the nooks of a cave, but never its middle, and nothing
    // of a plan.
    void fillDeadEnds() {
        for (const Dungeon::Room &room : out_.rooms) kept_.at({room.x + room.width / 2, room.y + room.height / 2}) = kLasting;
        for (bool changed = true; changed;) {
            changed = false;
            for (int y = 1; y < height_ - 1; y++) {
                for (int x = 1; x < width_ - 1; x++) {
                    if (!isOpen({x, y}) || kept_.at({x, y}) == kLasting) continue;
                    int exits = 0;
                    for (Point d : kStraight) exits += isOpen({x + d.x, y + d.y}) ? 1 : 0;
                    if (exits > 1) continue;
                    out_.tiles.at(x, y) = Dungeon::kWall;
                    changed = true;
                }
            }
        }
    }

    // Loops by measure: a wall with open cells on two opposite sides and
    // rock on the other two becomes a door if the way round is longer than
    // loopLength.
    void loops() {
        std::vector<Point> walls;
        for (int y = 1; y < height_ - 1; y++) {
            for (int x = 1; x < width_ - 1; x++) {
                if (!isOpen({x, y})) walls.push_back({x, y});
            }
        }
        for (std::size_t i = walls.size(); i > 1; i--) {
            std::swap(walls[i - 1], walls[static_cast<std::size_t>(rng_.between(0, static_cast<std::int64_t>(i) - 1))]);
        }
        Cells steps(width_, height_, -1);
        for (Point wall : walls) {
            Point left{wall.x - 1, wall.y}, right{wall.x + 1, wall.y}, up{wall.x, wall.y - 1}, down{wall.x, wall.y + 1};
            bool across = isOpen(left) && isOpen(right) && !isOpen(up) && !isOpen(down);
            bool upright = isOpen(up) && isOpen(down) && !isOpen(left) && !isOpen(right);
            if ((!across && !upright) || doorNear(wall) || kept_.at(wall) == kRock) continue;
            if (!isNear(across ? left : up, across ? right : down, steps)) door(wall);
        }
    }

    // Whether one open cell is within loopLength steps of another along
    // the four directions. [steps] is room to work in.
    bool isNear(Point from, Point to, Cells &steps) const {
        steps.fill(-1);
        steps.at(from) = 0;
        std::vector<Point> frontier{from};
        for (std::size_t head = 0; head < frontier.size(); head++) {
            Point at = frontier[head];
            int taken = steps.at(at);
            if (taken >= options_.loopLength) return false;
            for (Point d : kStraight) {
                Point next{at.x + d.x, at.y + d.y};
                if (!isOpen(next) || steps.at(next) >= 0) continue;
                if (next == to) return true;
                steps.at(next) = taken + 1;
                frontier.push_back(next);
            }
        }
        return false;
    }

    Rng &rng_;
    const DungeonOptions &options_;
    int width_;
    int height_;
    int right_;  // The last odd column and row that can be open.
    int bottom_;
    Dungeon out_;
    Cells regions_;  // The region of every open cell, -1 for rock.
    int regionCount_ = 0;
    Cells kept_;           // See Kept.
    long long areas_ = 0;  // Of all the quarters.
};

// Joins every other piece of a cave to the main one by a tunnel: the
// shortest way through the rock from all that is joined so far to the
// nearest piece that is not, again and again.
void tunnel(Cells &open, int main) {
    int w = open.width();
    int h = open.height();
    Cells from(w, h, -1);  // Where the look came from, as y * w + x.
    for (;;) {
        from.fill(-1);
        std::vector<Point> cells;
        for (int y = 1; y < h - 1; y++) {
            for (int x = 1; x < w - 1; x++) {
                if (open.at({x, y}) != main) continue;
                from.at({x, y}) = y * w + x;
                cells.push_back({x, y});
            }
        }
        std::optional<Point> found;
        for (std::size_t head = 0; head < cells.size() && !found; head++) {
            Point at = cells[head];
            for (Point d : kStraight) {
                Point to{at.x + d.x, at.y + d.y};
                if (to.x < 1 || to.y < 1 || to.x >= w - 1 || to.y >= h - 1 || from.at(to) >= 0) continue;
                from.at(to) = at.y * w + at.x;
                if (open.at(to) != 0) {
                    found = to;
                    break;
                }
                cells.push_back(to);
            }
        }
        if (!found) return;
        // The piece found becomes part of the main one, and so does the
        // way to it.
        piece(open, *found, main, open.at(*found));
        for (Point at = *found;;) {
            int back = from.at(at);
            at = {back % w, back / w};
            if (open.at(at) == main) break;
            open.at(at) = main;
        }
    }
}

}  // namespace

Dungeon dungeon(int width, int height, Rng &rng, const DungeonOptions &options) {
    return Digger(width, height, rng, options).dig();
}

Field blob(int width, int height, Rng &rng) {
    Cells open = caveNoise(width, height, 1, 0.55, rng);
    return marked(open, numberPieces(open, 1));
}

Dungeon cavern(int width, int height, Rng &rng, const CavernOptions &options) {
    Dungeon out{Field(width, height, 0), {}};
    int w = out.tiles.width();
    int h = out.tiles.height();
    if (w < 5 || h < 5) return out;
    // Grown as a blob, but every piece large enough to be a place stays.
    Cells open = caveNoise(w, h, 1, std::clamp(options.open, 0.0, 1.0), rng);
    int main = numberPieces(open, 12);
    if (main != 0) tunnel(open, main);
    out.tiles = marked(open, main);
    // Chambers: the largest squares first, then smaller, each wholly open
    // and a cell away from every other.
    std::vector<char> taken(static_cast<std::size_t>(w) * h, 0);
    int least = std::max(1, options.least);
    for (int side = std::max(least, options.chamber); side >= least; side -= 2) {
        for (int y = 1; y + side < h; y++) {
            for (int x = 1; x + side < w; x++) {
                if (static_cast<int>(out.rooms.size()) >= options.chambers) return out;
                bool fits = true;
                for (int dy = -1; dy <= side && fits; dy++) {
                    for (int dx = -1; dx <= side && fits; dx++) {
                        bool inside = dx >= 0 && dy >= 0 && dx < side && dy < side;
                        std::size_t i = static_cast<std::size_t>(y + dy) * w + (x + dx);
                        if (taken[i] != 0 || (inside && out.tiles.at(x + dx, y + dy) != Dungeon::kFloor)) fits = false;
                    }
                }
                if (!fits) continue;
                for (int dy = 0; dy < side; dy++) {
                    for (int dx = 0; dx < side; dx++) taken[static_cast<std::size_t>(y + dy) * w + (x + dx)] = 1;
                }
                out.rooms.push_back({x, y, side, side, Dungeon::Shape::Cave, -1, -1, {}});
            }
        }
    }
    return out;
}

}  // namespace lucerna
