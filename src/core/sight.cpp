#include "sight.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace lucerna {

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

// Whether a cell lies in the circle of that radius about another.
bool within(Point at, Point middle, double radius) {
    double dx = at.x - middle.x;
    double dy = at.y - middle.y;
    return dx * dx + dy * dy <= radius * radius + radius;
}

// Marks what can be seen from a cell with 1 in [seen]: of the open cells in
// its line of sight those that [shows] tells to be, and the walls along them.
template <typename Shows>
class Shadowcast {
   public:
    Shadowcast(const Field &opaque, Point from, int radius, Shows shows, Field &seen)
        : opaque_(opaque), from_(from), radius_(radius), shows_(shows), seen_(seen) {}

    void run() {
        if (!opaque_.inside(from_) || radius_ < 0) return;
        reveal(from_);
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
        return !opaque_.inside(p) || opaque_.at(p) != 0;
    }
    // A cell comes into view, and with it the walls that stand along it, as
    // what one sees of a wall is its face; and where two of them meet, their
    // corner. So there is no hole in a wall, however it slants.
    void reveal(Point p) {
        if (!shows_(p)) return;
        seen_.at(p) = 1;
        bool walls[4];
        for (int i = 0; i < 4; i++) walls[i] = face(p, kNeighbours[i]);
        for (int i = 0; i < 4; i++) {
            if (walls[i] && walls[(i + 1) % 4]) face(p, kNeighbours[4 + i]);
        }
    }
    // If it is a wall that is beside a cell, it is seen; gives whether it is.
    bool face(Point p, Point side) {
        Point beside = p + side;
        if (!opaque_.inside(beside) || opaque_.at(beside) == 0) return false;
        seen_.at(beside) = 1;
        return true;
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
            if (!isWall && symmetric) reveal(cell(depth, c));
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
    Shows shows_;
    Field &seen_;
    int quadrant_ = 0;
};

}  // namespace

Field fieldOfView(const Field &opaque, Point from, int radius) {
    Field seen(opaque.width(), opaque.height(), 0);
    Shadowcast(opaque, from, radius, [&](Point p) { return within(p, from, radius); }, seen).run();
    return seen;
}

Field fieldOfView(const Field &opaque, Point from, int radius, const Field &brightness, double least,
                  double darkvision) {
    Field seen(opaque.width(), opaque.height(), 0);
    auto lit = [&](Point p) { return brightness.inside(p) && brightness.at(p) >= least; };
    Shadowcast(opaque, from, radius, [&](Point p) { return within(p, from, radius) && (within(p, from, darkvision) || lit(p)); }, seen).run();
    return seen;
}

Lighting lighting(const Field &opaque, const std::vector<Light> &lights, Color ambient) {
    auto everywhere = [&](std::uint8_t part) { return Field(opaque.width(), opaque.height(), part / 255.0); };
    return lighting(opaque, lights, Lighting{everywhere(ambient.r), everywhere(ambient.g), everywhere(ambient.b)});
}

Lighting lighting(const Field &opaque, const std::vector<Light> &lights, Lighting ambient) {
    Lighting sum = std::move(ambient);
    Field lit(opaque.width(), opaque.height(), 0);
    for (const Light &light : lights) {
        if (light.radius <= 0) continue;
        int reach = static_cast<int>(std::ceil(light.radius));
        Shadowcast(opaque, light.at, reach, [&](Point p) { return within(p, light.at, reach); }, lit).run();
        // (The walls it shines on are one cell farther at the most.)
        for (Point at : lit.about(light.at, reach + 1LL)) {
            if (std::exchange(lit.at(at), 0) == 0) continue;
            double dx = at.x - light.at.x;
            double dy = at.y - light.at.y;
            double d = std::sqrt(dx * dx + dy * dy);
            if (d > light.radius) continue;
            double strength = light.strength(d);
            sum.red.at(at) += strength * light.color.r / 255.0;
            sum.green.at(at) += strength * light.color.g / 255.0;
            sum.blue.at(at) += strength * light.color.b / 255.0;
        }
    }
    sum.brightness = sum.red;
    for (Point at : sum.brightness.area()) sum.brightness.at(at) = std::max({sum.red.at(at), sum.green.at(at), sum.blue.at(at)});
    return sum;
}

}  // namespace lucerna
