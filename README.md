# Lucerna

> A work is done not when there is nothing left to add, but when there is nothing left to take away.
> (after Antoine de Saint-Exupéry)

Lucerna is a small roguelike engine: a grid of glyphs and tiles drawn with SDL3, with the game itself written in [Nox][].

- **The game is a script.** – Rules, turns, monsters, screens: all of it is Nox, loaded again with F5 while the window stays open.
  The engine has no game mechanics in it.

- **The engine is the fast part.** – Field of view, coloured light, Dijkstra maps, paths, level generation and seeded random numbers are C++.
  The script only calls them.

- **One grid, one atlas.** – Square cells and a pixel font that stays sharp at any size.
  The tiles are in the same picture as the font, animated or not.
  Text and pictures are drawn alike.

- **Keys, mouse, finger, controller.** – One pointer for a mouse and a finger, keys by name, and a controller that presses keys too.
  So a game is played with whatever is at hand.

- **It comes with a whole game.** – [Avernus](games/avernus/README.md), a roguelike after Brogue and Hauberk, is there to play, to read and to take from.

Windows and Linux are the targets. macOS builds, but nobody tests it, and Android builds as a package of one game.

## A taste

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

A room with a wall across it, and a hero who sees as far as the walls let it: a whole game in one file.

## Getting started

Lucerna lives on [GitHub][].
It needs CMake 3.24 or newer and a C++20 compiler; SDL3 is used from the system when CMake finds it, and downloaded and built otherwise.

```
git clone --recurse-submodules https://github.com/Aerobird98/lucerna
cd lucerna
cmake -B build
cmake --build build
build/lucerna games/avernus/main.nox    # plays the example game
build/lucerna path/to/main.nox          # runs a game of your own
ctest --test-dir build                  # runs the tests
```

Windows and Android are in [Building](docs/building.md), and the options in [The lucerna command](docs/cli.md).
The newest master is built for you in the [latest][] prerelease.
It holds the engine by itself for Windows, Linux and Android, and Avernus as a [package](docs/package.md) any engine runs.
It also holds Avernus as a program of its own for Windows, Linux and Android.

## Documentation

Start here:

- [Your first roguelike](docs/tutorial.md) – a small game built step by step, each step a whole game and what it shows.
- [Writing a game](docs/game.md) – what a game is made of, its modules, and what the engine does while it runs.
- [Avernus](games/avernus/README.md) – the example game: how to play it, what is in it, how it is laid out, tuned and measured.

The modules, a page each:

- [screen](docs/screen.md) – the grid, the keys, the pointer and the controller, fonts, tiles and sheets.
- [rl](docs/rl.md) – fields, field of view, light, Dijkstra maps, paths, levels, rooms drawn by hand, random numbers.
- [turn](docs/turn.md) – the turn-based game loop: actors, actions, energy, effects.
- [stage](docs/stage.md) – effects that play over the grid for a moment: a flash, a missile, a curtain.
- [voxel](docs/voxel.md) – a picture of the level built of small cubes, under the grid.
- [world](docs/world.md) – what a game says to its outputs and hears from its inputs: state, events, commands.
- [store](docs/store.md) – the game's own files.
- [terminal](docs/terminal.md) – the lines of a game in words.
- [sound](docs/sound.md) – short sounds from WAV files.
- [The Nox language](https://github.com/Aerobird98/nox/blob/master/docs/language.md) and its [standard library](https://github.com/Aerobird98/nox/blob/master/docs/stdlib.md) – what the scripts are written in.

Working on a game, and on the engine:

- [Checking and testing a game](docs/tools.md) – checking a game, the editor, a game in words, tests.
- [Profiling and debugging a game](docs/debugging.md) – the debugger, the profile and coverage.
- [Proofs](docs/proofs.md) – what a failure leaves behind to play it again, and how it becomes a test.
- [Packages](docs/package.md) – a game in one file, and a game as a program of its own.
- [Building](docs/building.md) – building on Linux, Windows and Android, with no window, and the releases.
- [The lucerna command](docs/cli.md) – what the program is started with.
- [Inside Lucerna](docs/internals.md) – the tests and the source tree.
- [Changelog](CHANGELOG.md) – what changed in each version.

## Avernus

The example game is a roguelike of eight levels.

- Monsters hunt in packs, flee and come back, pick things up and use them.
- Potions, scrolls, staffs and wands are not known until tried.
- Moves are learned by watching.
- Gas, fire and water spread, and there is light and dark.

The hero and the monsters live by the same rules, and an auto pilot can play for the hero, as in Brogue.

It is played with keys, a mouse, a finger or a controller.
It is all data and script: a new monster is an entry in a list.
[Its own README](games/avernus/README.md) has the rest.

## Origin

Lucerna is Latin for a lamp.
It started in 2026 as a way to put [Nox][] to work on the kind of game its author likes best.
[Brogue][] is the one it looks up to.

It owes its shape to [Bob Nystrom][].
The levels are his [Rooms and Mazes][] and the turns are the game loop of [Hauberk][].
The way a game is put together follows [Game Programming Patterns][].
Lakes, machines, runics, safety maps and the pilots come from [Brogue][] by Brian Walker.

## Contributing

Issues and pull requests are welcome.
How commits, code, colours and tests are written is in [CONTRIBUTING.md](CONTRIBUTING.md).

## License

Lucerna is distributed under the [MIT license][].

[nox]: https://github.com/Aerobird98/nox
[github]: https://github.com/Aerobird98/lucerna
[latest]: https://github.com/Aerobird98/lucerna/releases/tag/latest
[brogue]: https://sites.google.com/site/broguegame/
[bob nystrom]: https://github.com/munificent
[rooms and mazes]: https://journal.stuffwithstuff.com/2014/12/21/rooms-and-mazes/
[hauberk]: https://github.com/munificent/hauberk
[game programming patterns]: https://gameprogrammingpatterns.com
[mit license]: LICENSE.txt
