// What the voxel view shows: which models lie and stand where, in what light, and
// where the eye is. Plain data that a script fills (the voxel module), so
// that whatever draws it needs to know no game.
//
// The eye looks down from the corner of the level where x and y are
// largest, with no perspective: a cell is a diamond twice as wide as it is
// high, and every voxel is drawn in whole pixels.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "../core/cells.hpp"
#include "../core/color.hpp"
#include "../core/sight.hpp"
#include "model.hpp"
#include "rays.hpp"

namespace lucerna {

// How a thing shows: in the light that falls on it; as a memory, cold,
// dim and still; only felt, a figure of violet light; or struck, blazing
// pale for a moment.
enum class Look : std::uint8_t { kLit,
                                 kMemory,
                                 kFelt,
                                 kStruck };

// What reaches so many voxels under the ground is the ground itself; and deeper than so many
// there is only earth.
inline constexpr int kUnder = 12;
inline constexpr int kEarth = 2 * kCellVoxels;

struct Placed {
    int model = 0;
    int x = 0, y = 0;  // The cell of the level.
    int z = 0;         // How many voxels up its foot is.
    int turn = 0;      // By how many quarters it is turned, from x to y; from 4 on its mirror image is.
    int late = 0;      // By how many ticks it moves after the others.
    Look look = Look::kLit;
    int still = -1;                            // The tick of its round it is held at, below 0 if it moves.
    int dx = 0, dy = 0;                        // How many voxels beside its cell it stands.
    std::optional<Color> tint = std::nullopt;  // What colours it, each part as bright as it is.
    int stain = -1;                            // The model whose colours lie on it, seen from above, below 0 for none,
    int stainTurn = 0;                         // and how that is turned.
    double rings = 0;                          // How strong a ring it makes each time its round begins, 0 for none (Ring).
    int ground = 0;                            // How many voxels up the ground of its cell is.

    bool isGround() const { return z - ground <= -kUnder; }
    // How many voxels nearer to the eye it shows than it stands: what is only felt
    // shows through all that is before it.
    int nearer() const { return look == Look::kFelt ? 1 << 18 : 0; }
};

// A cell of the level that stands out in a colour.
struct Mark {
    int x = 0, y = 0;
    Color color;

    friend bool operator==(const Mark &, const Mark &) = default;
};

// A ring that runs out on the water from the middle of a cell, or beside it: how
// strong it is, 1 at the most, from which tick on it runs, after how many it does
// so again, 0 for never, and how many voxels out it begins.
struct Ring {
    double x = 0, y = 0;
    double strength = 1;
    long late = 0;
    long every = 0;
    double from = 0;

    Point cell() const;
};

// How many voxels over the ground a lamp hangs.
inline constexpr double kHangs = 48;
// A light that hangs over the level: where, in voxels from the corner of that.
struct Lamp {
    Light light;
    double x = 0, y = 0, z = kHangs;

    friend bool operator==(const Lamp &, const Lamp &) = default;
};
// One as it hangs where some cells are opaque: over the middle of its own, or, if
// that is one of them, right before the only side of it that is open.
Lamp hung(const Field &opaque, const Light &light);

// An eye among the voxels, which sees them as they are near and far: where it is, in
// voxels from the corner of the level and over the ground; the way it looks, as angles:
// from x to y, and up; how much it sees from top to bottom; and how many pixels of the
// screen one of its picture is wide.
struct Eye {
    double x = 0, y = 0, z = 0;
    double turn = 0, up = 0;
    double high = 1;
    int grain = 1;

    // The cell of the level that it is over.
    Point cell() const;
    // The ways ahead of it, to its right and above it, each a voxel long; and how high, so far
    // ahead, is one of so many rows of its picture.
    std::array<Place, 3> ways() const;
    double row(int rows) const;
    friend bool operator==(const Eye &, const Eye &) = default;
};

// So many cells far it sees, each way.
inline constexpr int kFarthest = 32;

class Scene {
   public:
    // The models, by their numbers. A new set of them (`set` counts these)
    // may give the same numbers to others.
    std::vector<Model> models;
    std::uint64_t set = 0;
    std::vector<Mark> marks;

    // The level: what lies on each cell of it, from the ground up, until something else
    // does; and which of them are in sight, those that are not 0, or all where it is no field of
    // the level: what lies on any other is a memory.
    Cells<std::vector<Placed>> piles{0, 0};
    Field sight{0, 0};
    // How many voxels up the ground of each cell is, whole blocks, or 0 where none is said: what
    // lies there is told from that, and all else from 0.
    Cells<int> heights{0, 0};
    int high(Point cell) const { return heights.inside(cell) ? heights.at(cell) : 0; }
    // What is on it besides, and the rings that run there.
    std::vector<Placed> put;
    std::vector<Ring> stirred;
    // All of that which can be in the picture, as gather() last found it: first what lies, so
    // many, row by row, and then all that was put.
    std::vector<Placed> things;
    std::size_t lying = 0;
    std::vector<Ring> rings;
    void gather();

    // The light on the cells of the level: red, green and blue of each, 1
    // for the colours as they are, as they show while there is none here.
    Cells<std::array<float, 3>> light{0, 0};
    // The lamps it is of, and what stops them, 1 for a cell that does: each lights
    // but the sides that look to it, and what no other thing stands before.
    std::vector<Lamp> lamps;
    Field opaque{0, 0};
    // How much of red, green and blue the water on a cell lets through, 1 for
    // all of it, as it does while none is said here.
    Cells<std::array<float, 3>> water{0, 0};
    // The colour of what no light falls on, and of what is remembered.
    Color dark{138, 150, 188};
    // How much of the day is gone, 0 at midnight and 0.5 at noon, where there is a sky (air.hpp).
    std::optional<double> time;

    // The part of the grid the picture is in, in cells of the grid, the
    // cell of the level in its middle, and how many cells of the grid a
    // cell of the level is wide.
    int left = 0, top = 0, width = 0, height = 0;
    double eyeX = 0, eyeY = 0;
    double zoom = 4;
    std::optional<Eye> eye;  // One that is among them instead, if there is one.

    // Counts the changes but those of the marks, so that a picture is
    // painted again only then (the Dirty Flag pattern).
    std::uint64_t changes = 0;

    // Everything as it was at first, for a set of models of another game.
    void renew();

    // The cell of the grid under which the middle of a level's cell lies, or what is so
    // many voxels over that, and the level's cell whose ground is under the middle of a cell
    // of the grid; nothing outside the picture.
    std::optional<Point> shown(int x, int y, int z = 0) const;
    std::optional<Point> under(int column, int row) const;

    // What shows in a cell of the grid, as the places of it in `things`: first
    // that of which the most does. What is seen through does not count, and
    // what moves is taken as it is at first. For an eye among them it is what is before it in
    // the middle of that cell, the nearest first, until something that lies there and rests.
    std::vector<int> seen(int column, int row) const;

    // How high the ground is under a foot in the middle of a cell, or beside that
    // by so many voxels: so high that a quarter of it at the least stands on what is
    // firm of all that lies there, at rest. Where less of it does it is that of the cell.
    int ground(Point cell, Point beside) const;

    // Whether anything on a cell can be in the picture, however high it is, as
    // the eye is or once it has moved by a cell at the most, both ways; and all such cells
    // of a map of the level, row by row.
    bool reaches(Point at) const;
    template <typename Value>
    std::vector<Point> reached(const Cells<Value> &level) const {
        // (Along a side of the level it is no farther than across and down.)
        const int far = eye ? kFarthest : static_cast<int>((width + 2.0 * height) / zoom) + 4;
        std::vector<Point> all;
        for (Point at : level.about(eye ? eye->cell() : Point{static_cast<int>(eyeX), static_cast<int>(eyeY)}, far)) {
            if (reaches(at)) all.push_back(at);
        }
        return all;
    }

   private:
    // Whether the picture is in a cell of the grid.
    bool holds(double column, double row) const;
    // The way from the eye among the voxels to what shows in the middle of one, and what it goes
    // through, one thing after another.
    Place toward(int column, int row) const;
    std::vector<int> before(int column, int row) const;

    std::array<double, 6> gathered_{};  // What gather() last went by.
};

}  // namespace lucerna
