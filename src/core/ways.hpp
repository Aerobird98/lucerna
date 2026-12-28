// Ways over a map: Dijkstra maps, chokepoints, A* paths and lines.
//
// Moves go to all eight neighbours, a diagonal one costing as much as a
// straight one, but never around the corner of a blocked cell: a diagonal
// step needs both cells beside it to be open.
#pragma once

#include <optional>
#include <vector>

#include "cells.hpp"

namespace lucerna {

// A cell of a cost field is open when its cost is above 0 and finite.
bool open(const Field &cost, Point at);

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
// lower than from's own: one step downhill on a Dijkstra map. Of those as low
// it is the one [on] from there, if that is one, or else a straight one.
std::optional<Point> downhill(const Field &distances, Point from, Point on = {});

// The cheapest path from [from] to [to] over [cost], with A*: the cells
// after from, up to and including to. Empty if there is none (or from is
// to). A [straight] one takes no diagonal step.
std::vector<Point> path(const Field &cost, Point from, Point to, bool straight = false);

// The cells of a straight line, both ends included (Bresenham).
std::vector<Point> line(Point from, Point to);

}  // namespace lucerna
