# Writing a game

A game is a folder with a `main.nox` in it, and whatever that imports and
draws with beside it. The engine runs the script once, from top to bottom:
it opens the screen, sets up its world, and hands the engine the functions
to call from then on. Everything the game is, its rules and its turns and
what it shows, is that script; the engine gives it a grid to draw on, the
keys and the pointer, and the algorithms that would be slow in a script.

```
import screen;
import rl;

screen.open([cols = 40, rows = 20, title = "Lantern"]);

var walls = rl.field(40, 20);
for x in range(40) { walls->set(x, 0, 1); walls->set(x, 19, 1); }
for y in range(20) { walls->set(0, y, 1); walls->set(39, y, 1); }
for y in range(4, 16) { walls->set(20, y, 1); }

var hero = [x = 5, y = 10];
def STEPS = [up = [0, -1], down = [0, 1], left = [-1, 0], right = [1, 0]];

screen.run([
  key = fun(name) {
    if name == "escape" { screen.quit(); }
    var step = STEPS[name];
    if step != nil and walls->get(hero.x + step[0], hero.y + step[1]) == 0 {
      hero.x += step[0];
      hero.y += step[1];
    }
  },
  draw = fun() {
    screen.clear();
    var seen = rl.fov(walls, hero.x, hero.y, 8);
    for y in range(20) {
      for x in range(40) {
        if seen->get(x, y) == 1 {
          screen.put(x, y, if walls->get(x, y) == 1 { "#" } else { "." }, "#998a71");
        }
      }
    }
    screen.put(hero.x, hero.y, "@", "#ffd579");
  }
]);
```

That is a whole game (`tests/smoke/lantern.nox`): a room with a wall
across it, and a hero who sees as far as the walls let it.

## The modules

| Module | What it gives |
| --- | --- |
| [screen](screen.md) | The grid: opening it, drawing into it, the keys, the pointer and the controller, fonts, tiles and sheets. |
| [rl](rl.md) | The algorithms of a roguelike: fields, field of view, light, Dijkstra maps, paths, levels, random numbers. |
| [turn](turn.md) | A turn-based game loop: actors, actions, energy and effects. |
| [store](store.md) | The game's own files, such as a saved game. |
| [sound](sound.md) | Short sounds from WAV files. |
| [games](package.md#the-games-there-are) | The games there are beside this one, and running one of them: what the engine's own first screen is made with. |

Nox's own modules (`math`, `string`, `list`, `map`, `json`, `serial`,
`time` and the rest of its [standard library](https://github.com/Aerobird98/nox/blob/master/docs/stdlib.md))
are there too, and so is the whole [language](https://github.com/Aerobird98/nox/blob/master/docs/language.md).

## Modules of its own

`import name;` loads `name.nox` beside the main script, and
`import folder.name;` loads `folder/name.nox`. A module is a script that
ends in `return [...]`, a map of what it gives:

```
// dice.nox
import rl;
var dice = rl.rng();
fun roll(sides) { return dice->int(1, sides); }
return [roll = roll];
```

The engine's modules written in Nox, such as `turn`, are used when the
game has no module of that name. So a game can bring its own `turn.nox`
in their place.

## While it runs

- F5 loads the scripts again, so a change shows without restarting, and
  so does saving a script of a game run from its folder. The game's
  `close` callback is called first: what it returns, the scripts loaded
  anew find in `screen.kept()`, to go on where they were (see
  [the screen module](screen.md)). Without one the game starts over.
- `lucerna check GAME` finds mistakes without running the game (see
  [tools](tools.md#checking-a-game)).
- When a script fails, the window shows the error until the next F5,
  and a [proof](proofs.md) of the run is kept that plays it again, on a
  phone as on a computer.
- A callback that runs for too long (about a hundred million loop turns
  and calls) is stopped with an error, so a script stuck in a loop cannot
  freeze the window.
- The window can be resized: the cells grow and shrink with it, in whole
  multiples of the font's pixels, and stay square.

## How to divide a game

Lucerna keeps to one rule, and its example game with it: C++ holds the
algorithms, which are fast, dependable and know nothing of any game; Nox
holds the game, its rules, formulas and behaviour; and what there is in
the game (its monsters, items, rooms and numbers) is data in the scripts,
to change and add to without touching the rules. [Avernus](../games/avernus/README.md)
is a whole game built that way, to read and to take from.
