// A map as the roguelike algorithms see it: a value for every cell.
#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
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
    // The smallest that has both.
    Area with(const Area &other) const {
        const int left = std::min(x, other.x);
        const int top = std::min(y, other.y);
        return {left, top, std::max(x + width, other.x + other.width) - left, std::max(y + height, other.y + other.height) - top};
    }
    friend bool operator==(const Area &, const Area &) = default;
};

// A value for every cell of a map, or of a part of it: from the cell 0, 0 on, if that is not said.
template <typename Value>
class Cells {
   public:
    Cells(int width, int height, const Value &value = {}) : Cells(Area{0, 0, width, height}, value) {}
    explicit Cells(Area area, const Value &value = {})
        : area_{area.x, area.y, std::max(area.width, 0), std::max(area.height, 0)}, values_(static_cast<std::size_t>(area_.width) * area_.height, value) {}

    int width() const { return area_.width; }
    int height() const { return area_.height; }
    bool fits(const Cells &other) const { return area_ == other.area_; }
    bool inside(Point p) const { return area_.has(p); }
    bool inside(int x, int y) const { return inside({x, y}); }
    const Value &at(Point p) const { return values_[place(p)]; }
    Value &at(Point p) { return values_[place(p)]; }
    const Value &at(int x, int y) const { return at({x, y}); }
    Value &at(int x, int y) { return at({x, y}); }
    // What every cell holds, row by row, and the number of a cell among them.
    std::span<Value> all() { return values_; }
    std::span<const Value> all() const { return values_; }
    int index(Point p) const { return static_cast<int>(place(p)); }
    Point cell(int index) const { return {area_.x + index % area_.width, area_.y + index / area_.width}; }

    // Every cell; those of a rectangle that are inside; and those within
    // [reach] of one, itself among them. (Wide numbers, so that nothing is
    // too much for them.)
    Area area() const { return area_; }
    Area part(long long x, long long y, long long width, long long height) const {
        auto cut = [](long long at, long long first, int many) { return static_cast<int>(std::clamp(at, first, first + many)); };
        int left = cut(x, area_.x, area_.width);
        int top = cut(y, area_.y, area_.height);
        return {left, top, cut(x + width, area_.x, area_.width) - left, cut(y + height, area_.y, area_.height) - top};
    }
    Area part(const Area &other) const { return part(other.x, other.y, other.width, other.height); }
    Area about(Point at, long long reach) const { return part(at.x - reach, at.y - reach, 2 * reach + 1, 2 * reach + 1); }

    void fill(Value value) { std::fill(values_.begin(), values_.end(), value); }
    // Every cell gets what becomes(value) gives for the value in another map,
    // or in this one, if it gives any.
    template <typename Becomes>
    void fill(const Cells &other, Becomes becomes) {
        for (Point p : part(other.area_)) {
            if (std::optional<Value> value = becomes(other.at(p))) at(p) = *value;
        }
    }

    // It is another part of the map from now on, as large, from that cell on: what it has of
    // that already stays, and every other cell of it gets a value.
    void slide(Point first, const Value &value = {}) {
        if (first == Point{area_.x, area_.y}) return;
        Cells next({first.x, first.y, area_.width, area_.height}, value);
        for (Point p : next.part(area_)) next.at(p) = std::move(at(p));
        *this = std::move(next);
    }

   private:
    std::size_t place(Point p) const { return static_cast<std::size_t>(p.y - area_.y) * area_.width + (p.x - area_.x); }

    Area area_;
    std::vector<Value> values_;
};

// What scripts hold: a number for every cell.
using Field = Cells<double>;

// The eight neighbours of a cell, and those of them that are straight on from it,
// which come first.
inline constexpr Point kNeighbours[8] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}};
inline constexpr std::span<const Point, 4> kStraight(kNeighbours, 4);

}  // namespace lucerna
