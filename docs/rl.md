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

Moves go to all eight neighbours.
A diagonal step costs as much as a straight one, but never cuts the corner of a blocked cell.
Both cells beside a diagonal step must be open.
Of a few steps downhill as good as each other, `rl.downhill` takes the one by `dx` and `dy`, or else a straight one.
Give it the step before, and one goes straight on.

| Function | What it does |
| --- | --- |
| `rl.field(width, height, value?, x?, y?)` | A field: a number for every cell (`value`, 0 if left out), from the cell `x`, `y` on. |
| `rl.fov(opaque, x, y, radius, brightness?, least?, darkvision?)` | What can be seen from a cell within `radius`: a field of 1 (seen) and 0. |
| `rl.light(opaque, lights, ambient?)` | Coloured light from a list of lights: a field each for red, green, blue and brightness. |
| `rl.dijkstra(cost, goals)` | A Dijkstra map: for every cell, the cheapest cost of walking to the nearest goal. |
| `rl.chokes(cost)` | The chokepoints of a map, as a field: how many cells blocking each open cell would cut off. |
| `rl.downhill(distances, x, y, dx?, dy?)` | One step downhill on a Dijkstra map: the `[x, y]` of the lowest neighbour lower than the cell itself, or `nil`. |
| `rl.path(cost, x1, y1, x2, y2, straight?)` | The cheapest path (A*): the cells after the start up to the goal, or `nil` when there is none. |
| `rl.line(x1, y1, x2, y2)` | The cells of a straight line, both ends included. |
| `rl.around(x, y, reach, own?)` | The cells within `reach` steps of one, row by row, itself among them unless `own` is `false`. |
| `rl.steps(x1, y1, x2, y2)` | How many steps one cell is from another, with nothing in the way. |
| `rl.dungeon(width, height, rng, options?)` | A level of rooms and corridors by Bob Nystrom's Rooms and Mazes, or of caves: its tiles and its rooms. |
| `rl.blob(width, height, rng)` | A blob for a lake, a chasm or a cave, as Brogue makes them: a field with 1 inside and 0 outside. |
| `rl.rng(seed?)` | A random number generator (PCG32): the same seed, a number or a string, gives the same numbers. |

## The functions in detail

### rl.field

`f->get(x, y)` gives the number of a cell (`nil` outside), and `f->set(x, y, value)` sets it (nothing outside).

`f->cells(value)` lists the cells that hold the value, each as `[x, y]`, row by row, and `f->cells()` those that hold anything but 0.
`f->cells(value, x, y, width, height)` lists those of a rectangle alone; a value of `nil` is anything but 0 there too.
`f->changed(before)` lists the cells whose number is not the one in `before`, a field of the same cells.
`f->changed(before, reach)` lists all within `reach` of such a cell, each once.
`f->count(x, y, reach, value)` is how many cells hold the value within `reach` of a cell, itself among them.

`f->fill(value)` sets every cell, and `f->fill(value, other, held)` those where the field `other` holds `held`: `cost->fill(1, known, 0)` opens what is not known.
`f->fill(values, other)` sets those for whose number in `other` the map `values` has one: `cost->fill([(WATER) = 3, (MUD) = 2], tiles)`.
`f->fill(other)` takes over what another field holds, on the cells that both have.
`f->times(factor)` makes every number so many times what it was, except infinite ones, and gives the field.

`f->noise(seed, size, most)` adds a number by chance to every one, from `-most` to `most` (1 if left out), and gives the field.
It runs softly from cell to cell, over squares of `size` cells: hills, or where a wood ends.
It goes by the seed and the cell alone, so all parts of an endless map fit together.

A field has `f.width` by `f.height` cells, and the first is `f.x`, `f.y`: 0, 0 unless it was made to begin elsewhere.
`f->copy()` gives another like it, and `f->blank(value)` one of the same cells with that number in all (0 if left out).
What is worked out from a field, such as what is seen, is one of the same cells.
Nox's `clone` copies a field and `serial` writes it, infinities included.

A map without an end is held as a field of what is near.
`f->slide(x, y, value)` lets a field begin at another cell, as large as it is.
The cells that it had already keep their numbers, and the others get the value (0 if left out).

### rl.fov

What is seen is a circle, and symmetric: if A sees B, B sees A.
A cell of `opaque` other than 0 is a wall, which blocks the view.
A wall is seen where the open cell along it is, and a corner with the two walls that meet there.

With a field of `brightness` (from `rl.light`), an open cell farther than `darkvision` is seen only if it is at least `least` bright.
`darkvision` is 0 if left out, and a circle too; `least` is 0.5 if left out.

### rl.light

Each light is `[x, y, radius, colour]`.
It shines from its cell as far as `radius`, full in the middle and fading towards the edge, and stops where the view does.
The result is `[red = field, green = field, blue = field, brightness = field]`: how much of each colour falls on each cell.
The lights are added up on top of `ambient` (black if left out), 1 being a colour at full.
`brightness` is the most of the three.

`ambient` may also be the light of others on the same map, as `rl.light` gave it.
So what stays is worked out once, and what moves is added to it.

### rl.dijkstra

A goal is `[x, y]` or `[x, y, value]`, the value it starts at (0 if left out).
A cell's cost is what entering it costs; 0 or less (or `math.inf`) is a wall.
Walls and cells no goal reaches are `math.inf`.
`goals` may also be a field of start values: every cell below `math.inf` is a goal starting at its value.
Brogue's safety maps rescan a scaled map this way.

### rl.chokes

For every open cell, the field says how many cells blocking it would cut off from the largest piece left of what it can reach.
It is 0 where it cuts nothing off.
The doorway of a dead-end room is worth the room's size: the places for a locked door, a guard or an ambush.
It moves as `rl.dijkstra` does: eight ways, no corner cut.

### rl.path

The path includes the goal.
It is `[]` when the start and the goal are the same.
With `straight`, `true`, it takes no diagonal step: the way for a bridge, where the cells beside it stay closed.

### rl.dungeon

The method is Bob Nystrom's [Rooms and Mazes](https://journal.stuffwithstuff.com/2014/12/21/rooms-and-mazes/).
The result is `[tiles = field, rooms = [[x, y, width, height, shape], ...]]`, with tiles 0 wall, 1 floor, 2 door.
Every floor cell is reachable and no corridor is a dead end.
With [quarters](#quarters) it has a field of them too.

| Option | If left out | Meaning |
| --- | --- | --- |
| `roomTries` | 200 | How many rooms are tried; most do not fit. |
| `roomSize` | 3 | Larger gives bigger rooms. |
| `winding` | 0.4 | How often corridors turn. |
| `extraDoors` | 0.05 | The chance of a second door that makes a loop. |
| `caves` | 0 | The chance that a room 5 or more a side is a `"cave"` instead of a `"rectangle"`. |
| `plans`, `planned`, `solid` | | Rooms drawn by hand; see [below](#rooms-drawn-by-hand). |
| `cavern` | | One cave in place of rooms and corridors; see [Caverns](#caverns). |
| `quarters` | | The parts it is cut into, each built its own way; see [Quarters](#quarters). |
| `loopLength` | 0 | Above 0, loops are made by measure instead of `extraDoors`: a door wherever the way round is longer than that many steps. |

Brogue and Hauberk make their loops by measure.

### rl.blob

Noise is smoothed five times by a cellular automaton and the largest piece that hangs together is kept.
It grows in the ellipse that the field holds, so it has no straight side and keeps off the edge.
A small one may come out empty.

### rl.rng

Without a seed it is seeded by chance.
The engine draws that seed once for each run and writes it into its [proof](proofs.md), so a proof plays the same numbers again.
Nox's `clone` copies a generator and `serial` writes it.

| On a generator `r` | Gives |
| --- | --- |
| `r->int(low, high)` | A whole number, both ends included. |
| `r->float()` | A number from 0 up to 1. |
| `r->chance(p)` | True with the chance `p`. |
| `r->pick(list)` | An item of the list. |
| `r->weighted(weights)` | A key of a list or map of weights, in proportion to them; `nil` if none is above 0. |
| `r->shuffle(list)` | The list in a new order. |
| `r->save()`, `r->restore(state)` | Its state, for a saved game. |

## Rooms drawn by hand

`rl.dungeon` makes rectangles and caves by itself; any other room is drawn, as data, and given to it as a plan:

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
for room in made.rooms if room.shape == "plan" {
  for [x, y, sign] in room.marks { print(room.plan, x, y, sign); }
}
```

In the rows `.` is floor, `#` is rock, and any other character is a mark: floor, or rock if it is one of `solid`.
The engine gives a mark no meaning.
It puts the plan down turned and mirrored any of the eight ways.
It reports where each mark came to lie (`room.marks`, `[x, y, character]`) and which plan the room is (`room.plan`, its place in the list).
So the game can make a torch, water or a treasure of it.

`weight` (1) says how often a plan is picked next to the others.
Each time it has been, it is half as likely, so that the others come too.
A plan that is `sure` is laid once, before all other rooms, and never picked again: none is there only where it fits nowhere.

A plan has an odd width and height, from 3 to 63.
Its floor must be of one piece, with the middle of the plan a part of it.
It must reach each of the four sides at an even row or column counted from 0: that is where doors can lead on.

A plan that does not is an error that names it.
Nothing of a plan is filled in as a dead end.
[games/avernus/core/rooms.nox](../games/avernus/core/rooms.nox) is such a list.

## Caverns

`rl.dungeon` digs one cave from end to end if it is given `cavern`, a map that may be empty:

```
var made = rl.dungeon(81, 41, dice, [cavern = [open = 0.47]]);
```

No corridor runs there.
The cave grows from the noise of `rl.blob`, smoothed the same way, but every piece of 12 cells or more stays.
Each is joined to the largest by the shortest tunnel.

With `planned` and `plans`, rooms drawn by hand lie in it: the cave grows on to them, whatever their edge.
Its other rooms are its chambers: squares wholly open, found where the cave is wide, with the shape `"cave"`.
The widest are found first, a cell apart at the least.

| Option | If left out | Meaning |
| --- | --- | --- |
| `open` | 0.5 | How much of the noise is open: about 0.44 is narrow and winding, 0.5 wide. |
| `chamber` | 9 | The most cells a side of a chamber. |
| `least` | 3 | The fewest. |

## Quarters

A level need not be built one way all over.
`quarters` is a list of ways to build, each a map of what is otherwise there:

```
var made = rl.dungeon(81, 41, dice, [=
  roomSize = 3, planned = 0.3, plans,
  quarters = [
    [roomSize = 1, winding = 0.9, planned = 0.1],
    [roomSize = 5, caves = 0.5, group = "hall"]
  ]
]);
print(made.quarters->get(5, 5));  // 0 or 1: the quarter of a cell.
```

The level is cut into as many parts, seldom one more than twice as large as another.
Each grows from a place of its own until they meet, so their borders wind and lie any way.
`made.quarters` is a field with the quarter of every cell, by its place in the list.

A room is of the quarter that its middle lies in (`room.quarter`), and reaches over the border as it comes.
A corridor stays in its own quarter, so doors lead from one to the next, and tunnels where no door does.
The level is still of one piece.

A quarter may set `roomSize`, `caves`, `planned`, `winding` (of the corridors in it) and `cavern`; what it leaves out is as the level has it.
One that is a cavern has rock all round it.
Doors by `loopLength` lead there through no more than 6 cells of that rock.

A quarter with a `group` draws only the plans of that `group` (a string a plan may have) and those with none.
In a cavern only those of its group are drawn.
