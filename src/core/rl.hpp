// The roguelike algorithms the scripts call through the `rl` module: a
// seedable random number generator, number fields over the map, field of
// view, Dijkstra maps, A* paths and lines. Nothing here knows Nox or SDL.
//
// Moves go to all eight neighbours, a diagonal one costing as much as a
// straight one, but never around the corner of a blocked cell: a diagonal
// step needs both cells beside it to be open.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lucerna {

struct Point {
    int x = 0;
    int y = 0;
    friend bool operator==(const Point &, const Point &) = default;
};

// PCG32 (pcg-random.org): small, fast, and its whole state fits a string,
// so a game can save it.
class Rng {
   public:
    explicit Rng(std::uint64_t seed = 0, std::uint64_t stream = 0x5851f42d4c957f2dULL);

    std::uint32_t next();
    // A whole number from [low] to [high], both included, each as likely.
    std::int64_t between(std::int64_t low, std::int64_t high);
    // A number from 0 up to but not including 1.
    double unit();

    // 32 hex digits; restore() takes them back, false for anything else.
    std::string save() const;
    bool restore(std::string_view text);

   private:
    std::uint64_t state_ = 0;
    std::uint64_t increment_ = 1;
};

// A number for every cell of a width by height map.
class Field {
   public:
    Field(int width, int height, double value = 0);

    int width() const { return width_; }
    int height() const { return height_; }
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < width_ && y < height_; }
    double at(int x, int y) const { return values_[static_cast<std::size_t>(y) * width_ + x]; }
    double &at(int x, int y) { return values_[static_cast<std::size_t>(y) * width_ + x]; }
    void fill(double value);

   private:
    int width_;
    int height_;
    std::vector<double> values_;
};

// A cell of a cost field is open when its cost is above 0 and finite.
bool open(const Field &cost, int x, int y);

// What can be seen from [from] within [radius] (a circle): 1 for a seen
// cell, 0 for the rest. A cell of [opaque] other than 0 blocks the view
// but is seen itself. Symmetric shadowcasting
// (albertford.com/shadowcasting): if A sees B, B sees A.
Field fieldOfView(const Field &opaque, Point from, int radius);

struct Goal {
    Point at;
    double value = 0;
};

// A Dijkstra map: for each cell, the cheapest cost of walking from it to a
// goal (the goal's value plus the cost of every cell entered on the way).
// Unreachable and blocked cells are infinite.
Field dijkstra(const Field &cost, const std::vector<Goal> &goals);

// The neighbour of [from] with the lowest value of [distances], if it is
// lower than from's own: one step downhill on a Dijkstra map.
std::optional<Point> downhill(const Field &distances, Point from);

// The cheapest path from [from] to [to] over [cost], with A*: the cells
// after from, up to and including to. Empty if there is none (or from is
// to).
std::vector<Point> path(const Field &cost, Point from, Point to);

// The cells of a straight line, both ends included (Bresenham).
std::vector<Point> line(Point from, Point to);

}  // namespace lucerna
