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

#include "color.hpp"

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
// The same, but in the dark only as far as [darkvision] (a circle, as
// [radius] is): a cell farther away is seen only when its [brightness]
// (see lighting) is at least [least].
Field fieldOfView(const Field &opaque, Point from, int radius, const Field &brightness, double least,
                  double darkvision);

// A light: a colour that shines from a cell as far as [radius], at full in
// the middle and fading towards the edge, and that what blocks the view
// stops.
struct Light {
    Point at;
    double radius = 0;
    Color color;
};
// How much light falls on every cell, in each colour: the lights added up
// on top of [ambient]. 1 is a colour at full, as a white light gives in
// its middle; more lights may make more. brightness is the most of the
// three.
struct Lighting {
    Field red, green, blue, brightness;
};
Lighting lighting(const Field &opaque, const std::vector<Light> &lights, Color ambient = kBlack);

struct Goal {
    Point at;
    double value = 0;
};

// A Dijkstra map: for each cell, the cheapest cost of walking from it to a
// goal (the goal's value plus the cost of every cell entered on the way).
// Unreachable and blocked cells are infinite.
Field dijkstra(const Field &cost, const std::vector<Goal> &goals);
// The same with a start value for every cell: a finite one makes the cell
// a goal that starts there. Rescanning a map multiplied by -1.2 this way
// gives a map to flee by that does not end in corners.
Field dijkstra(const Field &cost, const Field &starts);

// The chokepoints of a map: for each open cell, how many cells blocking it
// would cut off from the largest piece left of what it can reach (0 where
// blocking it cuts nothing off). A doorway to a dead-end room is worth
// the room's size: where to put what has to be gone through or locked up.
// Steps are those of dijkstra.
Field chokes(const Field &cost);

// The neighbour of [from] with the lowest value of [distances], if it is
// lower than from's own: one step downhill on a Dijkstra map.
std::optional<Point> downhill(const Field &distances, Point from);

// The cheapest path from [from] to [to] over [cost], with A*: the cells
// after from, up to and including to. Empty if there is none (or from is
// to).
std::vector<Point> path(const Field &cost, Point from, Point to);

// The cells of a straight line, both ends included (Bresenham).
std::vector<Point> line(Point from, Point to);

// A dungeon by Bob Nystrom's "Rooms and Mazes"
// (journal.stuffwithstuff.com/2014/12/21/rooms-and-mazes): rooms placed at
// random, winding corridors in the rock between them, every region joined
// by doors along a spanning tree plus a few more for loops, and the dead
// ends filled in. Three things on top of the article, all off unless
// asked for: caves, rooms drawn by hand (plans), and loops by measure (as
// Brogue and Hauberk make them): a door is opened only where it shortens
// the way between its two sides by enough.
//
// A plan is a room as rows of text, of an odd width and height: '.' is
// floor, '#' is rock, and any other character is a mark, that the caller
// gets back with its place and gives a meaning to. A mark is floor,
// unless it is one of DungeonOptions::solid, which are rock. A plan is
// put down turned and mirrored any of the eight ways.
struct DungeonPlan {
    std::vector<std::string> rows;
    double weight = 1;  // How often it is picked, next to the others.
    std::string group;  // Where it belongs, if anywhere (see DungeonQuarter).
};
// What is wrong with a plan, or nothing: its floor has to hang together
// (by the four directions), be open at the middle, and reach each side of
// its rectangle at an even row or column counted from 0, where a door can
// lead on.
std::string planProblem(const DungeonPlan &plan, const std::string &solid);

struct Dungeon {
    // The tiles.
    static constexpr double kWall = 0;
    static constexpr double kFloor = 1;
    static constexpr double kDoor = 2;
    Field tiles;
    // A room's rectangle; a cave or a plan is open in only a part of it,
    // and always at its middle.
    enum class Shape { Rectangle,
                       Cave,
                       Plan };
    struct Mark {
        int x, y;
        char mark;
    };
    struct Room {
        int x, y, width, height;
        Shape shape = Shape::Rectangle;
        int plan = -1;            // Which of DungeonOptions::plans.
        int quarter = -1;         // Which of DungeonOptions::quarters it lies in.
        std::vector<Mark> marks;  // Of a plan, where they came to lie.
    };
    std::vector<Room> rooms;
};
// A part of the level built another way than the rest: a rectangle, and
// what is otherwise there (a number below 0, or an empty group: as the
// level has it). A room lies wholly in one quarter; in one with a group,
// only the plans of that group and those of none are drawn.
struct DungeonQuarter {
    int x = 0, y = 0, width = 0, height = 0;
    int roomSize = -1;
    double winding = -1;
    double caves = -1;
    double planned = -1;
    std::string group;
};
struct DungeonOptions {
    int roomTries = 200;                   // Rooms tried; most do not fit.
    int roomSize = 3;                      // Rooms are 3 to 3 + 2 * roomSize cells a side.
    double winding = 0.4;                  // How often a corridor turns, 0 to 1.
    double extraDoors = 0.05;              // The chance of a door that makes a loop.
    double caves = 0;                      // The chance of a room 5 or more a side being
                                           // a cave, not a rectangle.
    std::vector<DungeonPlan> plans;        // Rooms drawn by hand, each without
                                           // a problem (see planProblem),
    double planned = 0;                    // the chance of a room being one of them,
    std::string solid = "#";               // and the characters that are rock in them.
    std::vector<DungeonQuarter> quarters;  // With any, every room is tried in one of
                                           // them, picked by its size; they should
                                           // cover the level between them.
    int loopLength = 0;                    // Above 0, loops are made by measure instead
                                           // of extraDoors: a door where the way round
                                           // is longer than this many steps.
};
// The rooms and corridors sit on odd cells, so an even width or height
// leaves one more row or column of wall.
Dungeon dungeon(int width, int height, Rng &rng, const DungeonOptions &options);

// A blob for a lake or a cave, as Brogue makes them: noise smoothed five
// times by a cellular automaton, of which the largest piece that hangs
// together (by the four directions) is kept: 1 inside, 0 outside. It
// keeps off the edge of the field, and may be empty when small.
Field blob(int width, int height, Rng &rng);

// A level that is one cave: a blob over the whole field (see blob), of
// which `open` is how much of the noise it grows from is open, 0 to 1
// (0.55 as a blob has it; less leaves more rock and narrower ways). There
// are no doors and no corridors; the rooms of the result are chambers,
// rectangles wholly open, found where the cave is wide (the widest
// first, none overlapping another), for what a game puts into rooms.
struct CavernOptions {
    double open = 0.5;
    int chamber = 9;    // A chamber is at most this many cells a side,
    int least = 3;      // and at least this many.
    int chambers = 40;  // At most this many are found.
};
Dungeon cavern(int width, int height, Rng &rng, const CavernOptions &options);

}  // namespace lucerna
