# Lucerna

A small roguelike engine: a grid of glyphs and tiles drawn with SDL3,
with the game itself written in [Nox](https://github.com/Aerobird98/nox).

The engine owns the window, the frame loop and the grid. The game, its
rules, its turns and what it draws, lives in Nox scripts. Windows and Linux
are the targets; macOS builds, but nobody tests it, and Android builds as
a package of one game ([below](#android)).

The grid is drawn in a pixel font: SDL's built-in 8x8 ASCII font, or one
the game brings as a PNG picture. Cells are square, each glyph in the
middle of its cell, and every pixel of the font is drawn as a whole square
of screen pixels, so the font stays sharp at any size. A game may also
bring tiles, pictures a cell in size, animated or not; they go into the
same atlas as the font, so text and pictures are drawn alike.

## Building

You need CMake 3.24 or newer and a C++20 compiler. SDL3 (3.4 or newer) is
used from the system when CMake finds it, and downloaded and built
otherwise (on Linux SDL needs [its build dependencies](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)).

```
git clone --recurse-submodules https://github.com/Aerobird98/lucerna
cd lucerna
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
build/lucerna games/avernus/main.nox
```

On Windows with MSYS2 (UCRT64), install `mingw-w64-ucrt-x86_64-gcc`,
`mingw-w64-ucrt-x86_64-cmake`, `mingw-w64-ucrt-x86_64-ninja`,
and `mingw-w64-ucrt-x86_64-sdl3`, then build with `cmake -B build -G Ninja`.

### Android

`android/` is SDL's Android project, set up to build the engine with the
CMakeLists.txt here and to carry one game of `games/` (Avernus unless
told otherwise). With the Android SDK, the NDK it names and Gradle:

```
cd android
gradle assembleRelease                 # or -Pgame=<another folder of games/>
adb install app/build/outputs/apk/release/app-release.apk
```

CI builds the Avernus package on every push; it is the run's
`lucerna-avernus-apk` artifact, and each master build also replaces
`lucerna-avernus.apk` in the
[android-latest](https://github.com/Aerobird98/lucerna/releases/tag/android-latest)
prerelease, which a phone can download directly. The package is signed with the debug key,
so it installs as it is (allow installing from that source when asked).
It runs in landscape; a tap is a left click and a long press a hold,
Android's back button is escape, and the grid is scaled by whole steps to
fit the screen, clear of its rounded corners and the camera. The
game's files come from the package (the engine reads them through SDL),
and its saved games go to the app's own folder.

## Running a game

```
lucerna path/to/main.nox [--frames N] [--store DIR]
```

`--frames N` quits after N frames (for tests), and `--store DIR` keeps the
game's files (see [the store module](#the-store-module)) in DIR instead of
the user's folder.

`import name;` in a game's scripts loads `name.nox` beside the main
script, and `import folder.name;` loads `folder/name.nox`. The engine's
own modules written in Nox (`lib/*.nox`, built into the program, such as
`turn`) are found when the game has no module of that name.

The window can be resized: the cells grow and shrink with it, in whole
multiples of the font's pixels, and stay square. F5 loads the scripts again, so a change shows without restarting; the
game starts over. When a script fails, the window shows the error until
the next F5.

## The screen module

```
import screen;

screen.open([cols = 40, rows = 20, scale = 2, font = "font.png", title = "My game"]);

screen.run([
  key = fun(name) { ... },          // a key was pressed: "a", "up", "enter", "shift+left"
  update = fun(seconds) { ... },    // every frame, with the time since the last one
  draw = fun() { ... },             // every frame, after update
  click = fun(x, y, button) { ... },// a click on a cell: "left", "right", "middle"
  hover = fun(x, y) { ... },        // the pointer moved onto another cell; nil, nil: off the grid
  hold = fun(x, y) { ... },         // a long press on a cell
  drag = fun(fromX, fromY, x, y) { ... },  // moved to another cell while pressed
  resize = fun() { ... }            // screen.display() changed
]);
```

| Function | What it does |
| --- | --- |
| `screen.open(options?)` | Sets the grid size (`cols`, `rows`, 60 by 34 if left out), how many points a pixel of the font takes (`scale`, 1 to 16, 2 if left out), the `font` (a PNG file beside the main script; SDL's built-in one if left out), the `tiles` (a PNG file, see [Tiles](#tiles)) and their side in pixels (`tile`, the font's if left out), or a `sheet` in place of both (one PNG file with the font and the tiles, see [Sheets](#sheets)), and the window `title`, and clears the grid. |
| `screen.run(callbacks)` | Sets the functions the engine calls; any can be left out. |
| `screen.quit()` | Closes the window after this frame. |
| `screen.cols()`, `screen.rows()` | The size of the grid. |
| `screen.clear(bg?)` | Every cell becomes a space on `bg` (black if left out). |
| `screen.put(x, y, glyph, fg?, bg?)` | Writes one character; a `nil` glyph keeps the cell's own, to colour it. |
| `screen.print(x, y, text, fg?, bg?)` | Writes text to the right, one character a cell; gives the number of cells written. |
| `screen.fill(x, y, width, height, glyph, fg?, bg?)` | Writes the character into every cell of the rectangle. |
| `screen.get(x, y)` | The character of a cell, `nil` outside the grid. |
| `screen.tile(n)` | The character that stands for tile `n` (from 0) of the tiles: put it into a cell like any other. |
| `screen.animate(glyph, frames, seconds, scatter?)` | From now on, a cell with `glyph` shows it and the `frames - 1` characters after it in turn, each for `seconds`; with `scatter`, cells start at different frames, so a room of them does not flicker in step. `frames` 1 makes it still again. |
| `screen.display()` | Where the grid is shown: `[width, height, density, touch, platform]`. The room for the grid in pixels (less what the rounded corners and the camera of a phone cut out), how many pixels a point is (1 is about 160 an inch, so `width / density / 160` is the width in inches), whether there is a touch screen, and the system (`"windows"`, `"linux"`, `"macos"`, `"android"`). A game can choose its grid by it, and call `screen.open` again from `resize` when it changes. |
| `screen.shade(x, y, width, height, light, lx, ly, mask?, least?)` | Tints the colours of a rectangle of cells by a light from `rl.light`, whose cell `lx, ly` falls on `x, y`: red, green and blue each times the light's, but never less than `least` times (0 if left out). With a field `mask`, only cells where it is not 0. |

Cells are counted from 0, from the top left. A glyph the font does not
have is drawn as `?`. What falls outside the grid
is cut off. A colour is `"#rrggbb"`, `"#rgb"` or a number `0xrrggbb`; a
colour left out (or `nil`) keeps the one the cell has, so a glyph can be
put on a background painted before.

A mouse and a finger are one pointer. The left button, or a finger,
clicks when it is let go on the cell it went down on. Kept down there for
0.4 seconds it is a `hold` instead, and moved to another cell while down
it is a `drag`, once for every cell it comes to; neither clicks when it
is let go. The other buttons click as they go down. A finger that is
lifted leaves the grid: `hover(nil, nil)`.

Key names are SDL's in lower case, with spaces as underscores: `a`, `up`,
`escape`, `space`, `keypad_8`, `f1`, and `enter` for Return. `ctrl+`,
`alt+` and `shift+` come first while those keys are held.

A game controller presses keys too, named as on an Xbox controller, which
SDL makes of the others. A button is a key as it goes down: `pad_a`,
`pad_b`, `pad_x`, `pad_y`, `pad_lb`, `pad_rb`, `pad_start`, `pad_view`,
`pad_ls` and `pad_rs` (the sticks pressed); a trigger pulled past half is
`pad_lt` or `pad_rt`. The left stick and the D-pad are one of eight
directions, `pad_up`, `pad_upright`, `pad_right`, `pad_downright`,
`pad_down`, `pad_downleft`, `pad_left`, `pad_upleft`: once when taken, and
again and again while kept, as a key kept down repeats. The right stick is
the same as `pad2_up` and so on. What the keys do is the game's.

Before the first key of a controller, and whenever one of another kind
takes over, comes a key that says what its buttons are marked with:
`pad_kind_xbox`, `pad_kind_playstation` or `pad_kind_nintendo` (any other
kind counts as Xbox). The names of the buttons stay those of their places:
`pad_a` is the lower button of the four on every controller.

A callback that runs for too long (about a hundred million loop turns and
calls) is stopped with an error, so a script stuck in a loop cannot freeze
the window.

## The rl module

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
| `rl.chokes(cost)` | The chokepoints of a map, as a field: for every open cell, how many cells blocking it would cut off from the largest piece left of what it can reach, and 0 where it cuts nothing off. The doorway of a dead-end room is worth the room's size: the places for a locked door, a guard or an ambush. Steps are those of `rl.dijkstra`. |
| `rl.downhill(distances, x, y)` | One step downhill on a Dijkstra map: the `[x, y]` of the lowest neighbour lower than the cell itself, or `nil`. |
| `rl.path(cost, x1, y1, x2, y2)` | The cheapest path (A*): the cells after the start up to and including the goal, `[]` when they are the same, `nil` when there is none. |
| `rl.line(x1, y1, x2, y2)` | The cells of a straight line, both ends included. |
| `rl.dungeon(width, height, rng, options?)` | A level by Bob Nystrom's [Rooms and Mazes](https://journal.stuffwithstuff.com/2014/12/21/rooms-and-mazes/): `[tiles = field, rooms = [[x, y, width, height, shape], ...]]`, tiles 0 wall, 1 floor, 2 door. Every floor cell is reachable and no corridor is a dead end. Options: `roomTries` (200), `roomSize` (3, larger gives bigger rooms), `winding` (0.4, how often corridors turn), `extraDoors` (0.05, chance of a second door that makes a loop), `caves` (0, the chance that a room 5 or more a side is a `"cave"` instead of a `"rectangle"`), `plans`, `planned` and `solid` (rooms drawn by hand, see below), `loopLength` (0; above it, loops are made by measure instead of `extraDoors`, as in Brogue and Hauberk: a door wherever the way round is longer than that many steps). |
| `rl.blob(width, height, rng)` | A blob for a lake, a chasm or a cave, as Brogue makes them: a field with 1 inside and 0 outside. Noise is smoothed five times by a cellular automaton and the largest piece that hangs together is kept; it keeps off the field's edge. A small one may come out empty. |
| `rl.rng(seed?)` | A random number generator (PCG32). The same seed, a number or a string, gives the same numbers; without one it is seeded by chance. `r->int(low, high)` (both included), `r->float()` (0 up to 1), `r->chance(p)`, `r->pick(list)`, `r->shuffle(list)`, and `r->save()` / `r->restore(state)` for a saved game. Nox's `clone` copies a generator and `serial` writes it. |

### Rooms drawn by hand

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
plan is filled in as a dead end. [games/avernus/rooms.nox](games/avernus/rooms.nox)
is such a list.

## The turn module

The turn-based game loop of Bob Nystrom's roguelike Hauberk ([A
Turn-Based Game Loop](https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/)),
written in Nox ([lib/turn.nox](lib/turn.nox)); `games/avernus` uses it.

```
import turn;

class Rat is turn.Actor {
  fun nextAction(self, game) { return Walk(...); }   // nil: wait
}

var loop = turn.Loop(game);   // game goes to every nextAction and perform
loop.player = hero;           // its failed actions cost no time
loop->add(hero);
loop->add(Rat());

screen.run([
  update = fun(seconds) { loop->update(seconds); },
  draw = fun() { ...; loop->draw(); }
]);
```

- An action is an object with `perform(game, actor)`, which gives back
  `turn.succeed()`, `turn.fail(why)` or `turn.instead(other)`: another
  action to do in its place, so that walking into a monster can attack it.
- An actor (a `turn.Actor`) has `energy` and `speed`; it earns its speed in
  energy every round and acts when it has `turn.COST` (12). `turn.NORMAL`
  (12) is one action a round. Its `alive()` going false takes it out of the
  loop; when that is `loop.player`, the loop ends. Its `nextAction(game)`
  gives `nil` to wait: the loop stops there and asks again on the next
  frame, which is how the hero waits for a key.
- `loop->show(effect)` plays an effect, an object with `update(seconds)`
  (false once it is over) and `draw()`. The loop stops after the action
  that showed it and goes on when every effect is over, so the rules never
  depend on the frame rate. `turn.Flash(x, y, colour, seconds)` colours a
  cell's background for a moment. `loop->busy()` tells whether effects are
  playing, `loop->waiting()` whether the loop waits for an action.
- `loop.onFail`, a `fun(actor, why)`, hears about failed actions, and
  `loop.onAct`, a `fun(actor)`, about every turn spent (for what happens
  once a turn, such as healing).
- `loop->stop()` ends the loop after the action going on, for a new level.
- A snapshot of a game (Nox's `clone` or `serial`) cannot hold the fiber
  the turns run in, nor functions: `loop->detach()` lets go of them in the
  copy, and `loop->restart()` goes on from the actor whose turn it was
  (`loop.current`). Give the restarted loop its `onFail` and `onAct`
  again.

## Fonts

A font is a PNG picture of 16 by 16 glyphs in the order of [code page
437](https://en.wikipedia.org/wiki/Code_page_437), the layout of most
roguelike tilesets: ASCII sits in its usual place, and the rest of the
picture gives the code page's other characters (`☺`, `♥`, `░`, `═`, ...).
The glyphs can be any size, as long as the picture divides into 16 by 16
of them; a glyph that is not square sits in the middle of a square cell.

In a picture with transparency, a glyph is its pixels' alpha; in one
without, their brightness, with magenta (`#ff00ff`) counted as empty. The
`fg` colour of a cell tints the glyph, so draw it in white. An empty glyph
is one the font does not have (the space aside), and is drawn as `?`.

## The store module

A game's own files, such as a saved game, kept in the user's folder for
the game (`SDL_GetPrefPath("Lucerna", <the game's folder name>)`, or the
folder given with `--store DIR`). A name is letters, digits, `_`, `-` and
`.`, so a file stays in that folder.

| Function | What it does |
| --- | --- |
| `store.write(name, text)` | Writes the file (to a new file first, then in place of the old one), `true` if it worked. |
| `store.read(name)` | The text of the file, `nil` if there is none. |
| `store.remove(name)` | Removes the file, `true` if there was one. |

## Tiles

Tiles are a PNG picture of square tiles, left to right and then top to
bottom, numbered from 0; `screen.tile(n)` gives the character of tile `n`
(`0xE000 + n`, in Unicode's private use area). A tile keeps its own colours,
which the `fg` colour of its cell multiplies: white shows it as drawn, and
`screen.shade` lights tiles as it lights glyphs. Transparent pixels show the
cell's background.

Cells are as big as the larger of a glyph and a tile, so one must be a whole
multiple of the other: tiles of 16 pixels with an 8x8 font draw the font
twice as big. The frames of an animation are tiles side by side;
`screen.animate` says how many and how fast:

```
screen.open([tiles = "tiles.png"]);
screen.animate(screen.tile(5), 3, 0.15, true);   // a torch: tiles 5, 6, 7
screen.put(x, y, screen.tile(5), "#ffffff");
```

### Sheets

A sheet is the font and the tiles in one picture, so that all a game draws
with is in one place: 16 square cells wide, its first 16 rows the glyphs of
a font and every row after them tiles, numbered from 0 (the sheet's first
row of tiles is tiles 0 to 15). `screen.open([sheet = "sheet.png"])` takes
it in place of `font` and `tiles`. To start one from the built-in font,

```
lucerna --font-picture font.png
```

writes that font as a picture, white on transparent, to draw over and to
put the tiles under.

The example game `games/avernus` draws with one sheet, `sheet.png`: the
font, the tiles of its level (shown after F2, or from its menu, escape)
and the pictures on its buttons. `art/tiles.py` makes it from
`art/font.png` and the tiles it draws; edit the font there, or the whole
sheet by hand.

## Layouts

Avernus lays its screen out by data (`LAYOUTS` in `games/avernus/ui.nox`):
a desk, for keys and a mouse, and a hand, for a phone held sideways and
played with a finger. The hand has fewer and so larger cells, a column of
big buttons with pictures right of the map, lines in its screens that are
three rows tall, and screens that take the whole window. On Android its
grid grows to fill the screen, by `screen.display()`. F3, or the line of
the menu, changes between the two anywhere, and the choice is kept.

A controller plays all of it. On the map the left stick and the D-pad
walk, the right stick looks around, and the commands have their buttons
(`pad` in `ui.COMMANDS`: A acts, X explores, Y is the pack, LB and RB the
next monster, LT and RT the moves kept ready, Start the menu, View the
messages); in the screens the buttons stand for keys (`ui.PAD`: A takes a
line, B goes back). The help lists every command as a line to choose, so
those without a button are two presses away. The hints beside the lines
follow what was used last: the key, the picture of the controller's
button (tiles of the sheet, `ui.GLYPHS`), or nothing after a tap.

## Tuning

The numbers the rules of Avernus count with are in one file,
`games/avernus/rules.nox`, by what they are about (the hero, combat,
senses, load, how long things last, fire and gas, the levels, monsters,
the pilots, items, pace), each with a line on what it sets. What there is
in the dungeon stays data of its own module (`BREEDS`, `KINDS`, `MOVES`,
`CONDITIONS`, `BLUEPRINTS`, `PLANS`, ...). Change a number and press F5 to
play on with it.

A file `avernus.start` in the game's store (see [The store
module](#the-store-module); `--store DIR` picks the folder) begins every
new game another way, to try things out:

```
{"seed": 7, "depth": 3, "items": ["healing", "sword", "firebolt"]}
```

Any of the three can be left out: the same dungeon every time, a deeper
level to start on, and things in the pack (keys of `items.KINDS`). A game
begun so is saved and played again like any other.

A file `avernus.sim` has the game play by itself and count, without a
window to watch:

```
{"games": 40, "seed": 1, "turns": 20000}
```

It plays that many games with the auto pilot, on the seeds from `seed`
up, each for at most `turns` turns of the hero (`start` may give what
`avernus.start` would), about a thousand turns a second. Then it writes
`avernus.report` (JSON) and `avernus.report.txt` to the store, prints the
text and quits: how the games ended, how deep they got and where they
ended, what killed the hero (or what the pilot was about in a game that
ran out of turns), and how often everything happened (what each breed
used, threw and made, the conditions it was put under, the runics that
worked, searches and secret doors found, traps sprung, what died, which
rooms the levels had). The JSON lists every game with its seed too.
The same seeds give the same report, so a number changed in `rules.nox`
shows in it:

```
SDL_VIDEO_DRIVER=dummy build/lucerna games/avernus/main.nox --store DIR
```

Two pilots play for the hero. Explore (`x`) only explores: it walks to
what has not been seen and stops when something comes into view, a thing
on the floor, the stairs, a locked door, a monster. Auto (`A`) plays: it
fights (more than one enemy from a narrow place, if one is near; it lets
those that run away run), keeps out of gas and fire, rests, gathers, uses
the hero's things and goes down. How readily it tries what
it does not know, whether it takes a thing from a vault or a key from an
altar, and how long it
searches for a hidden door when the stairs or a key are missing is the
hero's curiosity, a number like a monster's (`rules.hero.curiosity`, 0
never does; a potion or a ring raises it).

## Tests

`ctest` runs the core's tests and every script in `tests/scripts`: each
`name.nox` runs as a game, gets the keys in `name.keys` one frame (of 1/60
of a second) at a time (`click x y button` and `hover x y` lines are the mouse), and its grid must then match `name.grid` (and its error
`name.error`, if there is one).

## License

MIT, see [LICENSE.txt](LICENSE.txt).
