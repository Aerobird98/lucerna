#include "sight.hpp"

#include <algorithm>
#include <cmath>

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

class Shadowcast {
   public:
    Shadowcast(const Field &opaque, Point from, int radius, const Field &brightness, double least, double darkvision,
               Field &seen)
        : opaque_(opaque), from_(from), radius_(radius), brightness_(brightness), least_(least), darkvision_(darkvision), seen_(seen) {}

    void run() {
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
        return !opaque_.inside(p.x, p.y) || opaque_.at(p.x, p.y) != 0;
    }
    bool within(Point p, double radius) const {
        double dx = p.x - from_.x;
        double dy = p.y - from_.y;
        return dx * dx + dy * dy <= radius * radius + radius;
    }
    bool lit(Point p) const { return brightness_.inside(p) && brightness_.at(p) >= least_; }
    // A cell comes into view, and with it the walls that stand along it, as
    // what one sees of a wall is its face; and where two of them meet, their
    // corner. So there is no hole in a wall, however it slants.
    void reveal(Point p) {
        if (!within(p, radius_) || (!within(p, darkvision_) && !lit(p))) return;
        seen_.at(p) = 1;
        bool walls[4];
        for (int i = 0; i < 4; i++) walls[i] = face(p, kNeighbours[i]);
        for (int i = 0; i < 4; i++) {
            if (walls[i] && walls[(i + 1) % 4]) face(p, kNeighbours[4 + i]);
        }
    }
    // If it is a wall that is beside a cell, it is seen; gives whether it is.
    bool face(Point p, Point side) {
        Point beside{p.x + side.x, p.y + side.y};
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
    const Field &brightness_;
    double least_;
    double darkvision_;
    Field &seen_;
    int quadrant_ = 0;
};

}  // namespace

Field fieldOfView(const Field &opaque, Point from, int radius) {
    // To eyes that need no light, how bright it is does not matter.
    return fieldOfView(opaque, from, radius, Field(0, 0), 0, radius);
}

Field fieldOfView(const Field &opaque, Point from, int radius, const Field &brightness, double least,
                  double darkvision) {
    Field seen(opaque.width(), opaque.height(), 0);
    if (opaque.inside(from) && radius >= 0) Shadowcast(opaque, from, radius, brightness, least, darkvision, seen).run();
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

}  // namespace lucerna
