// A map as the roguelike algorithms see it: a value for every cell.
#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <vector>

namespace lucerna {

struct Point {
    int x = 0;
    int y = 0;
    friend bool operator==(const Point &, const Point &) = default;
    friend Point operator+(Point a, Point b) { return {a.x + b.x, a.y + b.y}; }
    friend Point operator-(Point a, Point b) { return {a.x - b.x, a.y - b.y}; }
};

// The cells of a rectangle, row by row: for (Point at : Area{x, y, 3, 3}).
struct Area {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    struct Iterator {
        Point at;
        int left;
        int right;
        int bottom;
        Point operator*() const { return at; }
        Iterator &operator++() {
            if (++at.x == right) at = {left, at.y + 1};
            return *this;
        }
        bool operator==(std::default_sentinel_t) const { return at.y >= bottom; }
    };
    Iterator begin() const { return {{x, width > 0 ? y : y + height}, x, x + width, y + height}; }
    std::default_sentinel_t end() const { return {}; }
    bool has(Point p) const { return p.x >= x && p.y >= y && p.x < x + width && p.y < y + height; }
};

// A value for every cell of a width by height map.
template <typename Value>
class Cells {
   public:
    Cells(int width, int height, Value value = {})
        : width_(std::max(width, 0)), height_(std::max(height, 0)), values_(static_cast<std::size_t>(width_) * height_, value) {}

    int width() const { return width_; }
    int height() const { return height_; }
    bool fits(const Cells &other) const { return width_ == other.width_ && height_ == other.height_; }
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < width_ && y < height_; }
    bool inside(Point p) const { return inside(p.x, p.y); }
    const Value &at(int x, int y) const { return values_[static_cast<std::size_t>(y) * width_ + x]; }
    Value &at(int x, int y) { return values_[static_cast<std::size_t>(y) * width_ + x]; }
    const Value &at(Point p) const { return at(p.x, p.y); }
    Value &at(Point p) { return at(p.x, p.y); }
    // What every cell holds, row by row.
    std::span<Value> all() { return values_; }
    std::span<const Value> all() const { return values_; }

    // Every cell; those of a rectangle that are inside; and those within
    // [reach] of one, itself among them. (Wide numbers, so that nothing is
    // too much for them.)
    Area area() const { return {0, 0, width_, height_}; }
    Area part(long long x, long long y, long long width, long long height) const {
        auto cut = [](long long at, int most) { return static_cast<int>(std::clamp(at, 0LL, static_cast<long long>(most))); };
        int left = cut(x, width_);
        int top = cut(y, height_);
        return {left, top, cut(x + width, width_) - left, cut(y + height, height_) - top};
    }
    Area about(Point at, long long reach) const { return part(at.x - reach, at.y - reach, 2 * reach + 1, 2 * reach + 1); }

    void fill(Value value) { std::fill(values_.begin(), values_.end(), value); }
    // Every cell gets what becomes(value) gives for the value in another map,
    // or in this one, if it gives any.
    template <typename Becomes>
    void fill(const Cells &other, Becomes becomes) {
        for (Point p : part(0, 0, other.width_, other.height_)) {
            if (std::optional<Value> value = becomes(other.at(p))) at(p) = *value;
        }
    }

   private:
    int width_;
    int height_;
    std::vector<Value> values_;
};

// What scripts hold: a number for every cell.
using Field = Cells<double>;

// The eight neighbours of a cell, and those of them that are straight on from it,
// which come first.
inline constexpr Point kNeighbours[8] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}};
inline constexpr std::span<const Point, 4> kStraight(kNeighbours, 4);

}  // namespace lucerna
