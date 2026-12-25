// A map as the roguelike algorithms see it: a value for every cell.
#pragma once

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

namespace lucerna {

struct Point {
    int x = 0;
    int y = 0;
    friend bool operator==(const Point &, const Point &) = default;
};

// A value for every cell of a width by height map.
template <typename Value>
class Cells {
   public:
    Cells(int width, int height, Value value = {})
        : width_(std::max(width, 0)), height_(std::max(height, 0)), values_(static_cast<std::size_t>(width_) * height_, value) {}

    int width() const { return width_; }
    int height() const { return height_; }
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < width_ && y < height_; }
    bool inside(Point p) const { return inside(p.x, p.y); }
    Value at(int x, int y) const { return values_[static_cast<std::size_t>(y) * width_ + x]; }
    Value &at(int x, int y) { return values_[static_cast<std::size_t>(y) * width_ + x]; }
    Value at(Point p) const { return at(p.x, p.y); }
    Value &at(Point p) { return at(p.x, p.y); }
    // Every cell, row by row.
    std::span<Value> all() { return values_; }
    std::span<const Value> all() const { return values_; }
    void fill(Value value) { std::fill(values_.begin(), values_.end(), value); }
    // Only the cells where another map, or this one, holds [held].
    void fill(Value value, const Cells &other, Value held) {
        for (int y = 0; y < std::min(height_, other.height_); y++) {
            for (int x = 0; x < std::min(width_, other.width_); x++) {
                if (other.at(x, y) == held) at(x, y) = value;
            }
        }
    }
    // How many cells hold [held] within [reach] of one, itself among them;
    // what is outside the map holds nothing. (Wide numbers, so that no
    // reach is too much for them.)
    int count(Point at, long long reach, Value held) const {
        int found = 0;
        for (long long y = std::max(0LL, at.y - reach); y <= std::min(height_ - 1LL, at.y + reach); y++) {
            for (long long x = std::max(0LL, at.x - reach); x <= std::min(width_ - 1LL, at.x + reach); x++) {
                if (values_[static_cast<std::size_t>(y * width_ + x)] == held) found++;
            }
        }
        return found;
    }

   private:
    int width_;
    int height_;
    std::vector<Value> values_;
};

// What scripts hold: a number for every cell.
using Field = Cells<double>;

// The eight neighbours of a cell, the straight ones first.
inline constexpr Point kNeighbours[8] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}};

}  // namespace lucerna
