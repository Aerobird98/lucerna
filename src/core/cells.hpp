// A map as the roguelike algorithms see it: a value for every cell.
#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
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
    // Every cell gets what becomes(value) gives for the value in another map,
    // or in this one, if it gives any.
    template <typename Becomes>
    void fill(const Cells &other, Becomes becomes) {
        for (int y = 0; y < std::min(height_, other.height_); y++) {
            for (int x = 0; x < std::min(width_, other.width_); x++) {
                if (std::optional<Value> value = becomes(other.at(x, y))) at(x, y) = *value;
            }
        }
    }
    // The cells of the map within [reach] of one, itself among them: visit(it),
    // what it holds. (Wide numbers, so that no reach is too much for them.)
    template <typename Visit>
    void about(Point at, long long reach, Visit visit) {
        for (long long y = std::max(0LL, at.y - reach); y <= std::min(height_ - 1LL, at.y + reach); y++) {
            for (long long x = std::max(0LL, at.x - reach); x <= std::min(width_ - 1LL, at.x + reach); x++) visit(values_[static_cast<std::size_t>(y * width_ + x)]);
        }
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
