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

}  // namespace lucerna
