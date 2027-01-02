# Writing a game

A game is a folder with a `main.nox` in it, and whatever that imports and draws with beside it.
The engine runs the script once, from top to bottom.
The script opens the screen, sets up its world, and hands the engine the functions to call from then on.
Everything the game is, its rules and its turns and what it shows, is that script.
The engine gives it a grid to draw on, the keys and the pointer, and the algorithms that would be slow in a script.

[Your first roguelike](tutorial.md) builds such a game step by step.
It starts from a window with an `@` in it and ends with a dungeon with torches, a rat and a saved game.
The [README](../README.md#a-taste) shows a whole game in one file (`tests/smoke/lantern.nox`).

## The modules

| Module | What it gives |
| --- | --- |
| [screen](screen.md) | The grid: opening it, drawing into it, the keys, the pointer and the controller, fonts, tiles and sheets. |
| [rl](rl.md) | The algorithms of a roguelike: fields, field of view, light, Dijkstra maps, paths, levels, random numbers. |
| [turn](turn.md) | A turn-based game loop: actors, actions, energy and effects. |
| [stage](stage.md) | Effects that play over the grid for a moment, which a turn-based game waits for. |
| [voxel](voxel.md) | A picture of the level built of small cubes, under the grid: from afar, or as an [eye among them](eye.md) sees it. |
| [world](world.md) | What a game says to whatever shows it and hears from whoever plays it: state, events and commands. |
| [store](store.md) | The game's own files, such as a saved game. |
| [sound](sound.md) | Short sounds from WAV files. |
| [games](package.md#the-games-there-are) | The games there are beside this one, and running one of them: what the engine's own first screen is made with. |

Nox's own modules (`math`, `string`, `list`, `map`, `json`, `serial`, `time` and the rest of its [standard library](https://github.com/Aerobird98/nox/blob/master/docs/stdlib.md)) are there too, and so is the whole [language](https://github.com/Aerobird98/nox/blob/master/docs/language.md).

## Modules of its own

`import name;` loads `name.nox` beside the main script, and `import folder.name;` loads `folder/name.nox`.
A module is a script that ends in `return [= ...]`, a map of what it gives, each by its own name:

```
// dice.nox
import rl;
var dice = rl.rng();
fun roll(sides) { dice->int(1, sides) }
return [= roll];
```

The engine's modules written in Nox, such as `turn`, are used when the game has no module of that name.
So a game can bring its own `turn.nox` in their place.

## While it runs

- F5 loads the scripts again, so a change shows without restarting, and so does saving a script of a game run from its folder.
  The game's `close` callback is called first: what it returns, the scripts loaded anew find in `screen.kept()`, to go on where they were (see [the screen module](screen.md)).
  Without one the game starts over.
- `lucerna check GAME` finds mistakes without running the game (see [tools](tools.md#checking-a-game)).
- When a script fails, the window shows the error until the next F5.
  A [proof](proofs.md) of the run is kept that plays it again, on a phone as on a computer.
- A callback that runs for too long (about a hundred million loop turns and calls) is stopped with an error.
  So a script stuck in a loop cannot freeze the window.
- The window can be resized: the cells grow and shrink with it, in whole multiples of the font's pixels, and stay square.

## How to divide a game

Lucerna keeps to one rule, and its example game with it.
C++ holds the algorithms, which are fast, dependable and know nothing of any game.
Nox holds the game, its rules, formulas and behaviour.

What there is in the game (its monsters, items, rooms and numbers) is data in the scripts.
It can be changed and added to without touching the rules.
[Avernus](../games/avernus/README.md) is a whole game built that way, to read and to take from.
