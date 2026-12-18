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

// The open cells of a room. Whatever its shape, it is open at its middle
// and reaches each side of its rectangle at an odd row or column, where a
// door can lead on (see dungeon below).
std::vector<Point> roomCells(const Dungeon::Room &room, Rng &rng) {
    int w = room.width;
    int h = room.height;
    std::vector<char> open(static_cast<std::size_t>(w) * h, 0);
    auto at = [&](int x, int y) -> char & { return open[static_cast<std::size_t>(y) * w + x]; };
    int mx = w / 2;
    int my = h / 2;
    // The odd column and row nearest the middle; the room's own corner is
    // on odd cells, so these are even offsets.
    int ox = mx % 2 == 0 ? mx : mx - 1;
    int oy = my % 2 == 0 ? my : my - 1;
    switch (room.shape) {
        case Dungeon::Shape::Rectangle:
            std::fill(open.begin(), open.end(), 1);
            break;
        case Dungeon::Shape::Cave: {
            // Brogue's cave: noise, smoothed five times by a cellular
            // automaton.
            for (char &cell : open) cell = rng.unit() < 0.55 ? 1 : 0;
            for (int round = 0; round < 5; round++) {
                std::vector<char> before = open;
                for (int y = 0; y < h; y++) {
                    for (int x = 0; x < w; x++) {
                        int around = 0;
                        for (int dy = -1; dy <= 1; dy++) {
                            for (int dx = -1; dx <= 1; dx++) {
                                if ((dx != 0 || dy != 0) && x + dx >= 0 && y + dy >= 0 && x + dx < w && y + dy < h) {
                                    around += before[static_cast<std::size_t>(y + dy) * w + (x + dx)];
                                }
                            }
                        }
                        bool was = before[static_cast<std::size_t>(y) * w + x] != 0;
                        at(x, y) = (was ? around >= 4 : around >= 5) ? 1 : 0;
                    }
                }
            }
            break;
        }
        case Dungeon::Shape::Plan:
            break;  // Its cells are its rows (see planCells).
    }
    // The middle, and a way from each side to it: thin passages into a
    // cave.
    at(mx, my) = 1;
    at(ox, my) = 1;
    at(ox, oy) = 1;
    for (int y = 0; y < h; y++) at(ox, y) = 1;
    for (int x = 0; x < w; x++) at(x, oy) = 1;
    // Only what the middle reaches, along the four directions.
    std::vector<char> reached(open.size(), 0);
    std::vector<Point> cells{{mx, my}};
    reached[static_cast<std::size_t>(my) * w + mx] = 1;
    constexpr Point kSteps[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    for (std::size_t head = 0; head < cells.size(); head++) {
        for (Point d : kSteps) {
            Point next{cells[head].x + d.x, cells[head].y + d.y};
            if (next.x < 0 || next.y < 0 || next.x >= w || next.y >= h) continue;
            auto index = static_cast<std::size_t>(next.y) * w + next.x;
            if (open[index] == 0 || reached[index] != 0) continue;
            reached[index] = 1;
            cells.push_back(next);
        }
    }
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
    std::vector<char> reached(static_cast<std::size_t>(w) * h, 0);
    std::vector<Point> todo{{w / 2, h / 2}};
    reached[static_cast<std::size_t>(h / 2) * w + w / 2] = 1;
    while (!todo.empty()) {
        Point p = todo.back();
        todo.pop_back();
        for (Point d : {Point{1, 0}, Point{-1, 0}, Point{0, 1}, Point{0, -1}}) {
            Point n{p.x + d.x, p.y + d.y};
            if (n.x < 0 || n.y < 0 || n.x >= w || n.y >= h || !open(n.x, n.y)) continue;
            auto index = static_cast<std::size_t>(n.y) * w + n.x;
            if (reached[index] != 0) continue;
            reached[index] = 1;
            todo.push_back(n);
        }
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (open(x, y) && reached[static_cast<std::size_t>(y) * w + x] == 0) return "its floor must be of one piece";
        }
    }
    return "";
}

Dungeon dungeon(int width, int height, Rng &rng, const DungeonOptions &options) {
    Dungeon result{Field(width, height, Dungeon::kWall), {}};
    Field &tiles = result.tiles;
    // The region of every open cell, -1 for rock.
    std::vector<int> regions(static_cast<std::size_t>(std::max(width, 0)) * std::max(height, 0), -1);
    int regionCount = 0;
    auto region = [&](Point p) -> int & { return regions[static_cast<std::size_t>(p.y) * width + p.x]; };
    auto carve = [&](Point p, double tile = Dungeon::kFloor) {
        tiles.at(p.x, p.y) = tile;
        region(p) = regionCount - 1;
    };
    if (width < 5 || height < 5) return result;
    // The cells of the rooms' rectangles: no corridor runs there, open or
    // not. 2 for a cell that is never filled in as a dead end, 3 for the
    // rock of a plan, that never becomes a door.
    std::vector<char> reserved(regions.size(), 0);
    double weights = 0;
    for (const DungeonPlan &plan : options.plans) weights += plan.weight;
    // The quarters, each as likely for a room as it is large.
    long long areas = 0;
    for (const DungeonQuarter &quarter : options.quarters) {
        areas += static_cast<long long>(std::max(quarter.width, 0)) * std::max(quarter.height, 0);
    }
    auto quarterAt = [&](int x, int y) -> const DungeonQuarter * {
        for (const DungeonQuarter &quarter : options.quarters) {
            if (x >= quarter.x && y >= quarter.y && x < quarter.x + quarter.width && y < quarter.y + quarter.height) {
                return &quarter;
            }
        }
        return nullptr;
    };
    // The last odd row and column that can be open.
    int right = (width - 2) % 2 == 1 ? width - 2 : width - 3;
    int bottom = (height - 2) % 2 == 1 ? height - 2 : height - 3;

    // Rooms: odd sizes at odd places, never touching.
    for (int i = 0; i < options.roomTries; i++) {
        int w = 0;
        int h = 0;
        int planIndex = -1;
        std::vector<std::string> rows;
        // Where it is tried: anywhere, or in a quarter and as that has it.
        const DungeonQuarter *quarter = nullptr;
        int quarterIndex = -1;
        if (areas > 0) {
            long long pick = rng.between(0, areas - 1);
            for (quarterIndex = 0; quarterIndex + 1 < static_cast<int>(options.quarters.size()); quarterIndex++) {
                const DungeonQuarter &one = options.quarters[static_cast<std::size_t>(quarterIndex)];
                pick -= static_cast<long long>(std::max(one.width, 0)) * std::max(one.height, 0);
                if (pick < 0) break;
            }
            quarter = &options.quarters[static_cast<std::size_t>(quarterIndex)];
        }
        int roomSize = quarter != nullptr && quarter->roomSize >= 0 ? quarter->roomSize : options.roomSize;
        double caves = quarter != nullptr && quarter->caves >= 0 ? quarter->caves : options.caves;
        double planned = quarter != nullptr && quarter->planned >= 0 ? quarter->planned : options.planned;
        auto fits = [&](const DungeonPlan &plan) {
            return quarter == nullptr || quarter->group.empty() || plan.group.empty() || plan.group == quarter->group;
        };
        double fitting = weights;
        if (quarter != nullptr && !quarter->group.empty()) {
            fitting = 0;
            for (const DungeonPlan &plan : options.plans) fitting += fits(plan) ? plan.weight : 0;
        }
        if (fitting > 0 && planned > 0 && rng.unit() < planned) {
            double pick = rng.unit() * fitting;
            int last = -1;
            for (planIndex = 0; planIndex < static_cast<int>(options.plans.size()); planIndex++) {
                const DungeonPlan &plan = options.plans[static_cast<std::size_t>(planIndex)];
                if (!fits(plan)) continue;
                last = planIndex;
                pick -= plan.weight;
                if (pick < 0) break;
            }
            if (planIndex >= static_cast<int>(options.plans.size())) planIndex = last;
            rows = turned(options.plans[static_cast<std::size_t>(planIndex)].rows, static_cast<int>(rng.between(0, 7)));
            w = static_cast<int>(rows[0].size());
            h = static_cast<int>(rows.size());
        } else {
            int size = static_cast<int>(rng.between(1, 1 + std::max(roomSize, 0))) * 2 + 1;
            int stretch = static_cast<int>(rng.between(0, 1 + size / 2)) * 2;
            w = size;
            h = size;
            if (rng.between(0, 1) == 0) {
                w += stretch;
            } else {
                h += stretch;
            }
        }
        if (w > right || h > bottom) continue;
        int x = 0;
        int y = 0;
        if (quarter == nullptr) {
            x = static_cast<int>(rng.between(0, (right - w) / 2)) * 2 + 1;
            y = static_cast<int>(rng.between(0, (bottom - h) / 2)) * 2 + 1;
        } else {
            // The odd places of the quarter the room fits at.
            int left = std::max(1, quarter->x) | 1;
            int top = std::max(1, quarter->y) | 1;
            int farX = std::min(right, quarter->x + quarter->width - 1) - w + 1;
            int farY = std::min(bottom, quarter->y + quarter->height - 1) - h + 1;
            if (farX < left || farY < top) continue;
            x = left + static_cast<int>(rng.between(0, (farX - left) / 2)) * 2;
            y = top + static_cast<int>(rng.between(0, (farY - top) / 2)) * 2;
        }
        bool overlaps = false;
        for (const Dungeon::Room &room : result.rooms) {
            overlaps = overlaps || (x <= room.x + room.width && room.x <= x + w && y <= room.y + room.height &&
                                    room.y <= y + h);
        }
        if (overlaps) continue;
        Dungeon::Room room{x, y, w, h, Dungeon::Shape::Rectangle, planIndex, quarterIndex, {}};
        if (planIndex >= 0) {
            room.shape = Dungeon::Shape::Plan;
        } else if (caves > 0 && w >= 5 && h >= 5 && rng.unit() < caves) {
            room.shape = Dungeon::Shape::Cave;
        }
        regionCount++;
        for (int cy = y; cy < y + h; cy++) {
            for (int cx = x; cx < x + w; cx++) {
                reserved[static_cast<std::size_t>(cy) * width + cx] = 1;
            }
        }
        if (planIndex >= 0) {
            for (int cy = 0; cy < h; cy++) {
                for (int cx = 0; cx < w; cx++) {
                    char c = rows[static_cast<std::size_t>(cy)][static_cast<std::size_t>(cx)];
                    bool rock = options.solid.find(c) != std::string::npos;
                    if (c != '.' && c != '#') room.marks.push_back({x + cx, y + cy, c});
                    reserved[static_cast<std::size_t>(y + cy) * width + (x + cx)] = rock ? 3 : 2;
                    if (!rock) carve({x + cx, y + cy});
                }
            }
        } else {
            for (Point p : roomCells(room, rng)) carve(p);
        }
        result.rooms.push_back(std::move(room));
    }

    // Mazes: a winding corridor grown into every stretch of rock left.
    constexpr Point kDirections[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    auto canCarve = [&](Point p, Point d) {
        Point to{p.x + d.x * 2, p.y + d.y * 2};
        return to.x >= 1 && to.y >= 1 && to.x <= right && to.y <= bottom && tiles.at(to.x, to.y) == Dungeon::kWall &&
               reserved[static_cast<std::size_t>(to.y) * width + to.x] == 0;
    };
    for (int y = 1; y <= bottom; y += 2) {
        for (int x = 1; x <= right; x += 2) {
            if (tiles.at(x, y) != Dungeon::kWall || reserved[static_cast<std::size_t>(y) * width + x] != 0) continue;
            regionCount++;
            carve({x, y});
            std::vector<Point> cells{{x, y}};
            int last = -1;
            while (!cells.empty()) {
                Point cell = cells.back();
                std::vector<int> ways;
                for (int d = 0; d < 4; d++) {
                    if (canCarve(cell, kDirections[d])) ways.push_back(d);
                }
                if (ways.empty()) {
                    cells.pop_back();
                    last = -1;
                    continue;
                }
                int d = 0;
                const DungeonQuarter *here = options.quarters.empty() ? nullptr : quarterAt(cell.x, cell.y);
                double winding = here != nullptr && here->winding >= 0 ? here->winding : options.winding;
                if (last >= 0 && std::find(ways.begin(), ways.end(), last) != ways.end() && rng.unit() >= winding) {
                    d = last;
                } else {
                    d = ways[static_cast<std::size_t>(rng.between(0, static_cast<std::int64_t>(ways.size()) - 1))];
                }
                Point dir = kDirections[d];
                carve({cell.x + dir.x, cell.y + dir.y});
                carve({cell.x + dir.x * 2, cell.y + dir.y * 2});
                cells.push_back({cell.x + dir.x * 2, cell.y + dir.y * 2});
                last = d;
            }
        }
    }

    // Connectors: rock between two different regions.
    struct Connector {
        Point at;
        std::vector<int> regions;
    };
    std::vector<Connector> connectors;
    for (int y = 1; y < height - 1; y++) {
        for (int x = 1; x < width - 1; x++) {
            if (tiles.at(x, y) != Dungeon::kWall) continue;
            std::vector<int> touching;
            for (Point d : kDirections) {
                int r = region({x + d.x, y + d.y});
                if (r >= 0 && std::find(touching.begin(), touching.end(), r) == touching.end()) touching.push_back(r);
            }
            if (touching.size() >= 2) connectors.push_back({{x, y}, touching});
        }
    }

    // Join every region into one: open a connector at random, merge what it
    // joins, drop the connectors that now join nothing new, but keep a few
    // of them as extra doors.
    std::vector<int> merged(static_cast<std::size_t>(regionCount));
    for (int i = 0; i < regionCount; i++) merged[static_cast<std::size_t>(i)] = i;
    auto doorNear = [&](Point p) {
        for (Point d : kDirections) {
            if (tiles.inside(p.x + d.x, p.y + d.y) && tiles.at(p.x + d.x, p.y + d.y) == Dungeon::kDoor) return true;
        }
        return false;
    };
    int open = regionCount;
    while (open > 1 && !connectors.empty()) {
        auto pick = static_cast<std::size_t>(rng.between(0, static_cast<std::int64_t>(connectors.size()) - 1));
        Connector connector = connectors[pick];
        tiles.at(connector.at.x, connector.at.y) = Dungeon::kDoor;
        std::vector<int> joined;
        for (int r : connector.regions) {
            int m = merged[static_cast<std::size_t>(r)];
            if (std::find(joined.begin(), joined.end(), m) == joined.end()) joined.push_back(m);
        }
        int into = joined.front();
        for (int &m : merged) {
            if (std::find(joined.begin() + 1, joined.end(), m) != joined.end()) m = into;
        }
        open -= static_cast<int>(joined.size()) - 1;
        std::vector<Connector> kept;
        for (const Connector &other : connectors) {
            if (other.at == connector.at) continue;
            std::vector<int> joins;
            for (int r : other.regions) {
                int m = merged[static_cast<std::size_t>(r)];
                if (std::find(joins.begin(), joins.end(), m) == joins.end()) joins.push_back(m);
            }
            if (joins.size() > 1) {
                kept.push_back(other);
            } else if (options.loopLength <= 0 && !doorNear(other.at) && rng.unit() < options.extraDoors) {
                tiles.at(other.at.x, other.at.y) = Dungeon::kDoor;
            }
        }
        connectors = std::move(kept);
    }

    // Fill in the dead ends, until every corridor leads somewhere; the
    // same trims the nooks of a cave, but never its middle, and nothing
    // of a plan.
    for (const Dungeon::Room &room : result.rooms) {
        reserved[static_cast<std::size_t>(room.y + room.height / 2) * width + (room.x + room.width / 2)] = 2;
    }
    for (bool changed = true; changed;) {
        changed = false;
        for (int y = 1; y < height - 1; y++) {
            for (int x = 1; x < width - 1; x++) {
                if (tiles.at(x, y) == Dungeon::kWall || reserved[static_cast<std::size_t>(y) * width + x] == 2) continue;
                int exits = 0;
                for (Point d : kDirections) exits += tiles.at(x + d.x, y + d.y) != Dungeon::kWall ? 1 : 0;
                if (exits <= 1) {
                    tiles.at(x, y) = Dungeon::kWall;
                    changed = true;
                }
            }
        }
    }

    // Loops by measure: a wall with open cells on two opposite sides and
    // rock on the other two becomes a door if the way round, in steps
    // along the four directions, is longer than loopLength.
    if (options.loopLength > 0) {
        std::vector<Point> walls;
        for (int y = 1; y < height - 1; y++) {
            for (int x = 1; x < width - 1; x++) {
                if (tiles.at(x, y) == Dungeon::kWall) walls.push_back({x, y});
            }
        }
        for (std::size_t i = walls.size(); i > 1; i--) {
            std::swap(walls[i - 1], walls[static_cast<std::size_t>(rng.between(0, static_cast<std::int64_t>(i) - 1))]);
        }
        auto isOpen = [&](Point p) { return tiles.at(p.x, p.y) != Dungeon::kWall; };
        std::vector<int> steps(regions.size());
        for (Point wall : walls) {
            bool across = isOpen({wall.x - 1, wall.y}) && isOpen({wall.x + 1, wall.y}) &&
                          !isOpen({wall.x, wall.y - 1}) && !isOpen({wall.x, wall.y + 1});
            bool down = isOpen({wall.x, wall.y - 1}) && isOpen({wall.x, wall.y + 1}) &&
                        !isOpen({wall.x - 1, wall.y}) && !isOpen({wall.x + 1, wall.y});
            if ((!across && !down) || doorNear(wall)) continue;
            if (reserved[static_cast<std::size_t>(wall.y) * width + wall.x] == 3) continue;
            Point from = across ? Point{wall.x - 1, wall.y} : Point{wall.x, wall.y - 1};
            Point to = across ? Point{wall.x + 1, wall.y} : Point{wall.x, wall.y + 1};
            // Breadth first from one side, as far as loopLength steps.
            std::fill(steps.begin(), steps.end(), -1);
            std::vector<Point> frontier{from};
            steps[static_cast<std::size_t>(from.y) * width + from.x] = 0;
            bool near = false;
            for (std::size_t head = 0; head < frontier.size() && !near; head++) {
                Point at = frontier[head];
                int taken = steps[static_cast<std::size_t>(at.y) * width + at.x];
                if (taken >= options.loopLength) break;
                for (Point d : kDirections) {
                    Point next{at.x + d.x, at.y + d.y};
                    auto index = static_cast<std::size_t>(next.y) * width + next.x;
                    if (!isOpen(next) || steps[index] >= 0) continue;
                    steps[index] = taken + 1;
                    if (next == to) near = true;
                    frontier.push_back(next);
                }
            }
            if (!near) tiles.at(wall.x, wall.y) = Dungeon::kDoor;
        }
    }
    return result;
}

namespace {
Field grow(int width, int height, Rng &rng, double fill);
}  // namespace

Field blob(int width, int height, Rng &rng) { return grow(width, height, rng, 0.55); }

Dungeon cavern(int width, int height, Rng &rng, const CavernOptions &options) {
    Dungeon out{Field(width, height, 0), {}};
    {
        int w = out.tiles.width();
        int h = out.tiles.height();
        if (w < 5 || h < 5) return out;
        auto index = [&](int x, int y) { return static_cast<std::size_t>(y) * w + x; };
        // The same noise and smoothing as a blob, but every piece stays.
        std::vector<int> open(static_cast<std::size_t>(w) * h, 0);
        double fill = std::clamp(options.open, 0.0, 1.0);
        for (int y = 1; y < h - 1; y++) {
            for (int x = 1; x < w - 1; x++) open[index(x, y)] = rng.unit() < fill ? 1 : 0;
        }
        for (int round = 0; round < 5; round++) {
            std::vector<int> before = open;
            for (int y = 1; y < h - 1; y++) {
                for (int x = 1; x < w - 1; x++) {
                    int around = 0;
                    for (int dy = -1; dy <= 1; dy++) {
                        for (int dx = -1; dx <= 1; dx++) {
                            if (dx != 0 || dy != 0) around += before[index(x + dx, y + dy)];
                        }
                    }
                    open[index(x, y)] = (before[index(x, y)] != 0 ? around >= 4 : around >= 5) ? 1 : 0;
                }
            }
        }
        // The pieces, numbered from 2; one too small to be a place is
        // filled in again.
        constexpr Point kSteps[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        constexpr std::size_t kSmall = 12;
        int main = 0;
        std::size_t mainSize = 0;
        int next = 2;
        std::vector<Point> cells;
        for (int y = 1; y < h - 1; y++) {
            for (int x = 1; x < w - 1; x++) {
                if (open[index(x, y)] != 1) continue;
                cells.assign(1, Point{x, y});
                open[index(x, y)] = next;
                for (std::size_t head = 0; head < cells.size(); head++) {
                    for (Point d : kSteps) {
                        Point to{cells[head].x + d.x, cells[head].y + d.y};
                        if (open[index(to.x, to.y)] != 1) continue;
                        open[index(to.x, to.y)] = next;
                        cells.push_back(to);
                    }
                }
                if (cells.size() < kSmall) {
                    for (Point cell : cells) open[index(cell.x, cell.y)] = 0;
                    continue;
                }
                if (cells.size() > mainSize) {
                    mainSize = cells.size();
                    main = next;
                }
                next++;
            }
        }
        // Every other piece is joined to the main one by a tunnel: the
        // shortest way through the rock from all that is joined so far to
        // the nearest piece that is not, again and again.
        std::vector<int> from(open.size());
        while (main != 0) {
            std::fill(from.begin(), from.end(), -1);
            cells.clear();
            for (int y = 1; y < h - 1; y++) {
                for (int x = 1; x < w - 1; x++) {
                    if (open[index(x, y)] == main) {
                        from[index(x, y)] = static_cast<int>(index(x, y));
                        cells.push_back({x, y});
                    }
                }
            }
            int found = -1;
            for (std::size_t head = 0; head < cells.size() && found < 0; head++) {
                for (Point d : kSteps) {
                    Point to{cells[head].x + d.x, cells[head].y + d.y};
                    if (to.x < 1 || to.y < 1 || to.x >= w - 1 || to.y >= h - 1 || from[index(to.x, to.y)] >= 0) continue;
                    from[index(to.x, to.y)] = static_cast<int>(index(cells[head].x, cells[head].y));
                    if (open[index(to.x, to.y)] != 0) {
                        found = static_cast<int>(index(to.x, to.y));
                        break;
                    }
                    cells.push_back(to);
                }
            }
            if (found < 0) break;
            // The piece found becomes part of the main one, and so does
            // the way to it.
            int other = open[static_cast<std::size_t>(found)];
            for (int &cell : open) {
                if (cell == other) cell = main;
            }
            for (int at = from[static_cast<std::size_t>(found)]; open[static_cast<std::size_t>(at)] != main;
                 at = from[static_cast<std::size_t>(at)]) {
                open[static_cast<std::size_t>(at)] = main;
            }
        }
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) out.tiles.at(x, y) = main != 0 && open[index(x, y)] == main ? 1 : 0;
        }
    }
    int w = out.tiles.width();
    int h = out.tiles.height();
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

namespace {

Field grow(int width, int height, Rng &rng, double fill) {
    Field out(width, height, 0);
    int w = out.width();
    int h = out.height();
    if (w < 3 || h < 3) return out;
    std::vector<char> open(static_cast<std::size_t>(w) * h, 0);
    auto at = [&](std::vector<char> &cells, int x, int y) -> char & { return cells[static_cast<std::size_t>(y) * w + x]; };
    for (int y = 1; y < h - 1; y++) {
        for (int x = 1; x < w - 1; x++) at(open, x, y) = rng.unit() < fill ? 1 : 0;
    }
    for (int round = 0; round < 5; round++) {
        std::vector<char> before = open;
        for (int y = 1; y < h - 1; y++) {
            for (int x = 1; x < w - 1; x++) {
                int around = 0;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dx != 0 || dy != 0) around += at(before, x + dx, y + dy);
                    }
                }
                at(open, x, y) = (at(before, x, y) != 0 ? around >= 4 : around >= 5) ? 1 : 0;
            }
        }
    }
    // The largest piece: each is flooded once and numbered from 2.
    constexpr Point kSteps[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    char best = 0;
    std::size_t bestSize = 0;
    char next = 2;
    std::vector<Point> cells;
    for (int y = 1; y < h - 1 && next < 127; y++) {
        for (int x = 1; x < w - 1 && next < 127; x++) {
            if (at(open, x, y) != 1) continue;
            cells.assign(1, Point{x, y});
            at(open, x, y) = next;
            for (std::size_t head = 0; head < cells.size(); head++) {
                for (Point d : kSteps) {
                    Point to{cells[head].x + d.x, cells[head].y + d.y};
                    if (at(open, to.x, to.y) != 1) continue;
                    at(open, to.x, to.y) = next;
                    cells.push_back(to);
                }
            }
            if (cells.size() > bestSize) {
                bestSize = cells.size();
                best = next;
            }
            next++;
        }
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) out.at(x, y) = best != 0 && at(open, x, y) == best ? 1 : 0;
    }
    return out;
}

}  // namespace

}  // namespace lucerna
