// Levels made at random: rooms and corridors, caves, and blobs for lakes.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "cells.hpp"
#include "rng.hpp"

namespace lucerna {

// A dungeon by Bob Nystrom's "Rooms and Mazes"
// (journal.stuffwithstuff.com/2014/12/21/rooms-and-mazes): rooms placed at
// random, winding corridors in the rock between them, every region joined
// by doors along a spanning tree plus a few more for loops, and the dead
// ends filled in. Four things on top of the article, all off unless asked
// for: rooms that are caves, stretches that are one cave from end to end
// (caverns), rooms drawn by hand (plans), and loops by measure (as Brogue
// and Hauberk make them): a door is opened only where it shortens the way
// between its two sides by enough.
//
// A plan is a room as rows of text, of an odd width and height: '.' is
// floor, '#' is rock, and any other character is a mark, that the caller
// gets back with its place and gives a meaning to. A mark is floor,
// unless it is one of DungeonOptions::solid, which are rock. A plan is
// put down turned and mirrored any of the eight ways.
struct DungeonPlan {
    std::vector<std::string> rows;
    double weight = 1;       // How often it is picked, next to the others: half as
                             // often each time it has been.
    std::string group = {};  // Where it belongs, if anywhere (see DungeonQuarter).
    bool sure = false;       // There is one of it, laid before all other rooms, and no
                             // more: none only where it fits nowhere.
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
    // The number of the quarter that each cell is of (see DungeonQuarter).
    // Rock and a door are of the quarter of the floor beside them.
    Field quarters;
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
        int quarter = -1;         // Which of DungeonOptions::quarters it is of.
        std::vector<Mark> marks;  // Of a plan, where they came to lie.
    };
    std::vector<Room> rooms;
};
// One cave in place of rooms and corridors, grown as a blob is (see blob),
// but every piece of it that is large enough to be a place stays, joined to
// the rest by a tunnel. Rooms drawn by hand for its quarter may lie in it
// (`planned`): it grows on to them, so they are a part of it. The other
// rooms found there are its chambers: squares wholly open, where the cave
// is wide, the widest first and a cell apart at the least, for what a game
// puts into rooms. Rock is left all round it: a tunnel leads on to the next
// quarter, and by loopLength doors with a short way in.
struct DungeonCavern {
    double open = 0.5;  // How much of the noise it grows from is open, 0 to 1
                        // (0.55 for a blob): less leaves narrower ways.
    int chamber = 9;    // A chamber is at most this many cells a side,
    int least = 3;      // and at least this many.
};
// A part of the level built another way than the rest: what is otherwise
// there (a number below 0, an empty group or no cavern: as the level has
// it). A level is cut into as many parts as it has quarters, seldom one more
// than twice as large as another, with borders that wind. A room is of the
// quarter that its middle lies in, and reaches over the border as it comes;
// a corridor stays in its own, so doors and tunnels lead from one to the
// next. In a quarter with a group only the plans of that group and those of
// none are drawn, in a cavern only those of its group.
struct DungeonQuarter {
    int roomSize = -1;
    double winding = -1;
    double caves = -1;
    double planned = -1;
    std::string group;
    std::optional<DungeonCavern> cavern;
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
    std::optional<DungeonCavern> cavern;   // The level is one cave.
    std::vector<DungeonQuarter> quarters;  // The parts it is cut into, if any.
    int loopLength = 0;                    // Above 0, loops are made by measure instead
                                           // of extraDoors: a door where the way round
                                           // is longer than this many steps.
};
// The rooms and corridors sit on odd cells, so an even width or height
// leaves one more row or column of wall.
Dungeon dungeon(int width, int height, Rng &rng, const DungeonOptions &options);

// A blob for a lake or a chasm, as Brogue makes them: noise smoothed five
// times by a cellular automaton, of which the largest piece that hangs
// together (by the four directions) is kept: 1 inside, 0 outside. It grows
// in the ellipse that the field holds, so it has no straight side, and may
// be empty when small.
Field blob(int width, int height, Rng &rng);

}  // namespace lucerna
