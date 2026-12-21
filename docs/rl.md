# The rl module

The algorithms a roguelike needs, written in C++ and called from Nox.

```
import rl;

var cost = rl.field(40, 18, 1);      // 1 to walk into a cell; 0 for a wall
var opaque = rl.field(40, 18);       // not 0 where a cell blocks sight
var seen = rl.fov(opaque, hero.x, hero.y, 9);
if seen->get(x, y) == 1 { ... }

// Torches and the hero's lamp; seen far only where it is lit.
var light = rl.light(opaque, [[3, 4, 7, "#ff9840"], [hero.x, hero.y, 5, "#ffe8c8"]]);
var lit = rl.fov(opaque, hero.x, hero.y, 20, light.brightness, 0.3, 1);

var path = rl.path(cost, hero.x, hero.y, x, y);   // [[x, y], ...] or nil
var toHero = rl.dijkstra(cost, [[hero.x, hero.y]]);
var step = rl.downhill(toHero, monster.x, monster.y);  // [x, y] or nil

var dice = rl.rng(1234);
dice->int(1, 6);
```

Moves go to all eight neighbours, and a diagonal step costs as much as a
straight one, but never cuts the corner of a blocked cell: both cells
beside a diagonal step must be open.

| Function | What it does |
| --- | --- |
| `rl.field(width, height, value?)` | A number for every cell (`value`, 0 if left out). `f->get(x, y)` (`nil` outside), `f->set(x, y, value)` (nothing outside), `f->fill(value)`, `f->copy()`, `f.width`, `f.height`. Nox's `clone` copies a field and `serial` writes it, infinities included. |
| `rl.fov(opaque, x, y, radius, brightness?, least?, darkvision?)` | What can be seen from a cell within `radius`, a circle: a field of 1 (seen) and 0. A cell of `opaque` other than 0 blocks the view but is seen itself. It is symmetric: if A sees B, B sees A. With a field of `brightness` (from `rl.light`), a cell farther than `darkvision` (0 if left out, a circle too) is seen only if it is at least `least` bright (0.5 if left out). |
| `rl.light(opaque, lights, ambient?)` | Coloured light: each light `[x, y, radius, colour]` shines from its cell as far as `radius`, full in the middle and fading towards the edge, and stops where the view does. Gives `[red = field, green = field, blue = field, brightness = field]`: how much of each colour falls on each cell, the lights added up on top of `ambient` (black if left out), 1 being a colour at full; `brightness` is the most of the three. |
| `rl.dijkstra(cost, goals)` | A Dijkstra map: for every cell, the cheapest cost of walking to the nearest goal. A goal is `[x, y]` or `[x, y, value]`, the value it starts at (0 if left out). A cell's cost is what entering it costs; 0 or less (or `math.inf`) is a wall. Walls and cells no goal reaches are `math.inf`. `goals` may also be a field of start values: every cell below `math.inf` is a goal starting at its value (Brogue's safety maps rescan a scaled map this way). |
| `rl.chokes(cost)` | The chokepoints of a map, as a field: for every open cell, how many cells blocking it would cut off from the largest piece left of what it can reach, and 0 where it cuts nothing off. The doorway of a dead-end room is worth the room's size: the places for a locked door, a guard or an ambush. It moves as `rl.dijkstra` does: eight ways, no corner cut. |
| `rl.downhill(distances, x, y)` | One step downhill on a Dijkstra map: the `[x, y]` of the lowest neighbour lower than the cell itself, or `nil`. |
| `rl.path(cost, x1, y1, x2, y2)` | The cheapest path (A*): the cells after the start up to and including the goal, `[]` when they are the same, `nil` when there is none. |
| `rl.line(x1, y1, x2, y2)` | The cells of a straight line, both ends included. |
| `rl.dungeon(width, height, rng, options?)` | A level by Bob Nystrom's [Rooms and Mazes](https://journal.stuffwithstuff.com/2014/12/21/rooms-and-mazes/): `[tiles = field, rooms = [[x, y, width, height, shape], ...]]`, tiles 0 wall, 1 floor, 2 door. Every floor cell is reachable and no corridor is a dead end. Options: `roomTries` (200), `roomSize` (3, larger gives bigger rooms), `winding` (0.4, how often corridors turn), `extraDoors` (0.05, chance of a second door that makes a loop), `caves` (0, the chance that a room 5 or more a side is a `"cave"` instead of a `"rectangle"`), `plans`, `planned` and `solid` (rooms drawn by hand, see below), `quarters` (parts of the level built another way, see below), `loopLength` (0; above it, loops are made by measure instead of `extraDoors`, as in Brogue and Hauberk: a door wherever the way round is longer than that many steps). |
| `rl.cavern(width, height, rng, options?)` | A level that is one cave, in the shape of `rl.dungeon`'s result: `tiles` 0 rock and 1 floor (no doors), all of one piece and off the edge, and `rooms` its chambers: squares wholly open, found where the cave is wide (the widest first, a cell apart at the least), with the shape `"cave"`. The noise of `rl.blob` is smoothed the same way, but every piece of 12 cells or more stays, joined to the largest by the shortest tunnel. Options: `open` (0.5, how much of the noise is open: about 0.44 is narrow and winding, 0.5 wide), `chamber` (9, the most cells a side of a chamber), `least` (3, the fewest), `chambers` (40, how many at the most). |
| `rl.blob(width, height, rng)` | A blob for a lake, a chasm or a cave, as Brogue makes them: a field with 1 inside and 0 outside. Noise is smoothed five times by a cellular automaton and the largest piece that hangs together is kept; it keeps off the field's edge. A small one may come out empty. |
| `rl.rng(seed?)` | A random number generator (PCG32). The same seed, a number or a string, gives the same numbers; without one it is seeded by chance (by a seed the engine draws once for each run and writes into its [proof](proofs.md), so a proof plays the same numbers again). `r->int(low, high)` (both included), `r->float()` (0 up to 1), `r->chance(p)`, `r->pick(list)`, `r->weighted(weights)` (a key of a list or map of weights, in proportion to them; nil if none is above 0), `r->shuffle(list)`, and `r->save()` / `r->restore(state)` for a saved game. Nox's `clone` copies a generator and `serial` writes it. |

## Rooms drawn by hand

`rl.dungeon` makes rectangles and caves by itself; any other room is
drawn, as data, and given to it as a plan:

```
var made = rl.dungeon(81, 41, dice, [
  planned = 0.3,          // Three rooms in ten are one of the plans.
  solid = "T",            // The marks that are rock, besides '#'.
  plans = [
    [weight = 2, rows = [
      "##...##",
      "#..T..#",
      ".......",
      "...~...",
      ".......",
      "#.....#",
      "##...##"
    ]]
  ]
]);
for room in made.rooms {
  if room.shape == "plan" {
    for mark in room.marks { print(room.plan, mark[0], mark[1], mark[2]); }
  }
}
```

In the rows `.` is floor, `#` is rock, and any other character is a mark:
floor, or rock if it is one of `solid`. The engine gives a mark no
meaning; it puts the plan down turned and mirrored any of the eight ways
and reports where each mark came to lie (`room.marks`, `[x, y,
character]`) and which plan the room is (`room.plan`, its place in the
list), so that the game can make a torch, water or a treasure of it.
`weight` (1) says how often a plan is picked next to the others.

A plan has an odd width and height, from 3 to 63. Its floor must be of one
piece, with the middle of the plan a part of it, and reach each of the
four sides at an even row or column counted from 0: that is where doors
can lead on. A plan that does not is an error that names it. Nothing of a
plan is filled in as a dead end. [games/avernus/core/rooms.nox](../games/avernus/core/rooms.nox)
is such a list.

## Quarters

A level need not be built one way all over. `quarters` is a list of
rectangles, each with what is otherwise there:

```
var made = rl.dungeon(81, 41, dice, [
  roomSize = 3, planned = 0.3, plans = plans,
  quarters = [
    [x = 0, y = 0, width = 40, height = 41, roomSize = 1, winding = 0.9, planned = 0.1],
    [x = 40, y = 0, width = 41, height = 41, roomSize = 5, caves = 0.5, group = "hall"]
  ]
]);
```

With any quarters, every room is tried in one of them (the larger the
quarter, the more of the tries) and lies wholly in it; `room.quarter` is
its place in the list. A quarter may set `roomSize`, `caves`, `planned`
and `winding` (the corridors that run in it); what it leaves out is as
the level has it. A quarter with a `group` draws only the plans of that
`group` (a string a plan may have) and those with none. Corridors and
doors join the quarters as they join rooms, so the level is still of one
piece. The quarters should cover the level between them: where none
lies, no room is tried.
