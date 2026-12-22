# Your first roguelike

This page builds a small roguelike one step at a time.
It has a hero in a dungeon, a rat that hunts it, a fight, torchlight and a saved game.
Each step is a whole game in one file, and under it is what the screen shows after a few keys.
The steps are in [tests/tutorial](../tests/tutorial), and the tests play every one with those keys, so what you see here is what Lucerna does.

You need the `lucerna` program: build it (see [Building](building.md)), or take it from the [latest](https://github.com/Aerobird98/lucerna/releases/tag/latest) prerelease.
The scripts are written in [Nox](https://github.com/Aerobird98/nox); its own [first hour](https://github.com/Aerobird98/nox/blob/master/docs/tutorial.md) teaches the language.

Run a step with `lucerna tests/tutorial/1_hello.nox`.
Better still, copy it into a folder of your own as `main.nox` and run `lucerna` there.
While it runs, save the file and the game loads again: change a colour, save, and see it at once.

## 1. A window and a hero

A game is a script.
It opens the screen, then hands the engine the functions to call from then on.
`draw` is called every frame.

```nox
// tests/tutorial/1_hello.nox
import screen;

screen.open([cols = 20, rows = 5, title = "Lantern"]);

screen.run([
  draw = fun() {
    screen.clear();
    screen.print(1, 1, "Hello, darkness.", "#998a71");
    screen.put(4, 3, "@", "#ffd579");
  }
]);
```

The screen is a grid of cells, counted from 0 at the top left.
`put` writes one character, `print` a line of them, each in a colour.

```

 Hello, darkness.

    @
```

## 2. Moving

`key` is called with the name of each key pressed: `"up"`, `"a"`, `"enter"`.
A map turns the arrows into steps.

```nox
// tests/tutorial/2_moving.nox
import screen;

screen.open([cols = 20, rows = 5, title = "Lantern"]);

var hero = [x = 4, y = 2];
def STEPS = [up = [0, -1], down = [0, 1], left = [-1, 0], right = [1, 0]];

screen.run([
  key = fun(name) {
    if name == "escape" { screen.quit(); }
    var step = STEPS[name];
    if step != nil {
      hero.x += step[0];
      hero.y += step[1];
    }
  },
  draw = fun() {
    screen.clear();
    screen.put(hero.x, hero.y, "@", "#ffd579");
  }
]);
```

After right, right, right and down:

```



       @
```

## 3. Walls and sight

The `rl` module holds the algorithms a roguelike needs, written in C++.
A field is a number for every cell: here 1 for a wall.
`rl.fov` gives the field of what can be seen from a cell.
Only that is drawn.

```nox
// tests/tutorial/3_sight.nox
import screen;
import rl;

screen.open([cols = 20, rows = 9, title = "Lantern"]);

var walls = rl.field(20, 9);
for x in range(20) {
  walls->set(x, 0, 1);
  walls->set(x, 8, 1);
}
for y in range(9) {
  walls->set(0, y, 1);
  walls->set(19, y, 1);
}
for y in range(2, 7) { walls->set(10, y, 1); }

var hero = [x = 4, y = 4];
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
    for y in range(9) {
      for x in range(20) {
        if seen->get(x, y) == 1 {
          screen.put(x, y, if walls->get(x, y) == 1 { "#" } else { "." }, "#998a71");
        }
      }
    }
    screen.put(hero.x, hero.y, "@", "#ffd579");
  }
]);
```

After three steps right, the wall across the room hides what is behind it:

```
#############
#..........
#.........#
#.........#
#......@..#
#.........#
#.........#
#..........
#############
```

## 4. A dungeon

`rl.dungeon` makes a level of rooms and corridors.
The same seed always makes the same level, so this one is the same every time it runs.
A second field, `known`, remembers what the hero has seen: it stays on the map, darker.

```nox
// tests/tutorial/4_dungeon.nox
import screen;
import rl;

def COLS = 41;
def ROWS = 17;
screen.open([cols = COLS, rows = ROWS, title = "Lantern"]);

// Rooms and corridors: tiles 0 are rock, 1 floor and 2 doors.
var level = rl.dungeon(COLS, ROWS, rl.rng("wick"));
var walls = rl.field(COLS, ROWS);
for y in range(ROWS) {
  for x in range(COLS) {
    if level.tiles->get(x, y) == 0 { walls->set(x, y, 1); }
  }
}
// What the hero has seen once stays on the map, dimmer.
var known = rl.field(COLS, ROWS);

var room = level.rooms[0];
var hero = [x = room.x + room.width \ 2, y = room.y + room.height \ 2];
def STEPS = [up = [0, -1], down = [0, 1], left = [-1, 0], right = [1, 0]];
def GLYPHS = ["#", ".", "+"];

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
    for y in range(ROWS) {
      for x in range(COLS) {
        if seen->get(x, y) == 1 { known->set(x, y, 1); }
        if known->get(x, y) == 1 {
          def colour = if seen->get(x, y) == 1 { "#998a71" } else { "#4a443a" };
          screen.put(x, y, GLYPHS[level.tiles->get(x, y)], colour);
        }
      }
    }
    screen.put(hero.x, hero.y, "@", "#ffd579");
  }
]);
```

After a walk out of the first room:

```
            ###########
              +.......#
              #.......#
              #.......#
              #.......#
              #.......#
              #.......#
              #.......#
          #####+#######
       ...+....@........
          # ###########
```

## 5. A rat, and turns

Now the dungeon gets a rat, and with it time.
The `turn` module runs the turns: every creature is a `turn.Actor` that earns its `speed` in energy and acts when it has enough.
Its `nextAction` gives an action, an object with `perform`.
The hero gives the player's orders and waits for a key; the rat walks down a Dijkstra map towards the hero.
Its speed is half the hero's, so it moves every second turn.

```nox
// tests/tutorial/5_turns.nox
import screen;
import rl;
import turn;

def COLS = 41;
def ROWS = 17;
screen.open([cols = COLS, rows = ROWS, title = "Lantern"]);

var level = rl.dungeon(COLS, ROWS, rl.rng("wick"));
var walls = rl.field(COLS, ROWS);
var cost = rl.field(COLS, ROWS, 1);  // What a step into a cell costs; 0 is a wall.
for y in range(ROWS) {
  for x in range(COLS) {
    if level.tiles->get(x, y) == 0 {
      walls->set(x, y, 1);
      cost->set(x, y, 0);
    }
  }
}
var known = rl.field(COLS, ROWS);
def GLYPHS = ["#", ".", "+"];

// Whatever takes turns: the hero and the monsters alike.
class Creature is turn.Actor {
  var x, y, glyph, colour;

  fun init(self, x, y, glyph, colour) {
    self.x = x;
    self.y = y;
    self.glyph = glyph;
    self.colour = colour;
  }
}

// The hero's actions are the player's orders: it waits for a key.
class Hero is Creature {
  var order;

  fun ordered(self) { return true; }

  fun nextAction(self, game) {
    def action = self.order;
    self.order = nil;
    return action;
  }
}

// A rat is slow, and comes down the Dijkstra map towards the hero.
class Rat is Creature {
  fun init(self, x, y) {
    Creature.init(self, x, y, "r", "#b08a6a");
    self.speed = turn.NORMAL \ 2;
  }

  fun nextAction(self, game) {
    var toHero = rl.dijkstra(cost, [[game.hero.x, game.hero.y]]);
    var step = rl.downhill(toHero, self.x, self.y);
    if step == nil { return nil; }
    return Walk(step[0] - self.x, step[1] - self.y);
  }
}

// One step, for anyone.
class Walk {
  var dx, dy;

  fun init(self, dx, dy) {
    self.dx = dx;
    self.dy = dy;
  }

  fun perform(self, game, actor) {
    var x = actor.x + self.dx;
    var y = actor.y + self.dy;
    if walls->get(x, y) != 0 { return turn.fail("a wall"); }
    if game->at(x, y) != nil { return turn.fail("someone is there"); }
    actor.x = x;
    actor.y = y;
    return turn.succeed();
  }
}

class Game {
  var hero, creatures;

  fun init(self, hero, creatures) {
    self.hero = hero;
    self.creatures = creatures;
  }

  fun at(self, x, y) {
    for creature in self.creatures {
      if creature.x == x and creature.y == y { return creature; }
    }
    return nil;
  }
}

fun middle(room) { return [room.x + room.width \ 2, room.y + room.height \ 2]; }

def start = middle(level.rooms[0]);
def lair = middle(level.rooms[1]);
var hero = Hero(start[0], start[1], "@", "#ffd579");
var game = Game(hero, [hero, Rat(lair[0], lair[1])]);
var loop = turn.Loop(game);
for creature in game.creatures { loop->add(creature); }

def STEPS = [up = [0, -1], down = [0, 1], left = [-1, 0], right = [1, 0]];

screen.run([
  key = fun(name) {
    if name == "escape" { screen.quit(); }
    var step = STEPS[name];
    if step != nil { hero.order = Walk(step[0], step[1]); }
  },
  update = fun(seconds) { loop->update(seconds); },
  draw = fun() {
    screen.clear();
    var seen = rl.fov(walls, hero.x, hero.y, 8);
    for y in range(ROWS) {
      for x in range(COLS) {
        if seen->get(x, y) == 1 { known->set(x, y, 1); }
        if known->get(x, y) == 1 {
          def colour = if seen->get(x, y) == 1 { "#998a71" } else { "#4a443a" };
          screen.put(x, y, GLYPHS[level.tiles->get(x, y)], colour);
        }
      }
    }
    for creature in game.creatures {
      if seen->get(creature.x, creature.y) == 1 {
        screen.put(creature.x, creature.y, creature.glyph, creature.colour);
      }
    }
  }
]);
```

Hero and rat move by the same `Walk`.
That is the shape of a roguelike in Lucerna: one set of rules for everyone, and a loop that asks each creature in turn.
After ten steps the rat has come to meet the hero:

```
            ###########
              +.......#
              #.......#
              #.......#
              #.......#
              #.......#
              #.......#
              #.......#
     ...  #####+#######
     .....r..@..........
     ...  #.###########
```

## 6. Fighting

Walking into someone attacks it: `Walk` gives back `turn.instead`, and the loop performs the `Attack` in its place.
Creatures get `hp`, and `alive()` takes a dead one out of the loop.
A line under the map tells what happened.

```nox
// tests/tutorial/6_fighting.nox, in part
// One step, for anyone.
class Walk {
  var dx, dy;

  fun init(self, dx, dy) {
    self.dx = dx;
    self.dy = dy;
  }

  fun perform(self, game, actor) {
    var x = actor.x + self.dx;
    var y = actor.y + self.dy;
    if walls->get(x, y) != 0 { return turn.fail("a wall"); }
    var other = game->at(x, y);
    if other != nil { return turn.instead(Attack(other)); }
    actor.x = x;
    actor.y = y;
    return turn.succeed();
  }
}
```

```nox
// tests/tutorial/6_fighting.nox, in part
// Walking into someone attacks it.
class Attack {
  var target;

  fun init(self, target) { self.target = target; }

  fun perform(self, game, actor) {
    self.target.hp -= 1;
    var verb = "hit";
    if not self.target->alive() {
      verb = "killed";
      game.creatures->remove(game.creatures->find(self.target));
    }
    game->tell("%(actor.name) %(verb) %(self.target.name).");
    return turn.succeed();
  }
}
```

The game keeps the news, with a capital at the start:

```nox
// tests/tutorial/6_fighting.nox, in part
class Game {
  var hero, creatures;
  var news = "";

  fun init(self, hero, creatures) {
    self.hero = hero;
    self.creatures = creatures;
  }

  // A line of news, starting with a capital.
  fun tell(self, text) { self.news = text[0]->upper() .. text[1:]; }

  fun at(self, x, y) {
    for creature in self.creatures {
      if creature.x == x and creature.y == y { return creature; }
    }
    return nil;
  }
}
```

The whole step is [6_fighting.nox](../tests/tutorial/6_fighting.nox).
Six steps more, and the rat is gone:

```
            ###########
              +.......#
              #.......#
              #.......#
    ####      #.......#
   ......     #.......#
   ......     #.......#
  ........    #.......#
  ........#####+#######
  ........@.............
  ........#.###########
  ........#..
   ##+### ###.#
              #
              #


You killed the rat.
```

## 7. Light

A torch hangs over every room, and the hero carries a lamp.
`rl.light` spreads coloured light from each, stopped by walls.
`rl.fov` with that light sees far only what is lit.
`screen.shade` then tints every cell by the light that falls on it.
Drawing has grown, so it moves into a function of its own.

```nox
// tests/tutorial/7_light.nox, in part
// A torch on the wall above the middle of every room.
var torches = for room in level.rooms { [room.x + room.width \ 2, room.y - 1, 6, "#ff9840"] };
```

```nox
// tests/tutorial/7_light.nox, in part
// Draws what the hero sees and remembers, in the light there is.
fun draw() {
  screen.clear();
  // The torches and the hero's own lamp. Far off, the hero sees only
  // what is lit; the cell next to it, always.
  var lamp = [hero.x, hero.y, 4, "#ffe8c8"];
  var light = rl.light(walls, torches->copy()->push(lamp));
  var seen = rl.fov(walls, hero.x, hero.y, 20, light.brightness, 0.3, 1);
  for y in range(ROWS) {
    for x in range(COLS) {
      if seen->get(x, y) == 1 { known->set(x, y, 1); }
      if known->get(x, y) == 1 {
        def colour = if seen->get(x, y) == 1 { "#998a71" } else { "#4a443a" };
        screen.put(x, y, GLYPHS[level.tiles->get(x, y)], colour);
      }
    }
  }
  for torch in torches {
    if seen->get(torch[0], torch[1]) == 1 { screen.put(torch[0], torch[1], "*", "#ffffff"); }
  }
  screen.shade(0, 0, COLS, ROWS, light, 0, 0, seen);
  for creature in game.creatures {
    if seen->get(creature.x, creature.y) == 1 {
      screen.put(creature.x, creature.y, creature.glyph, creature.colour);
    }
  }
  screen.print(0, ROWS, game.news, "#d8d0c0");

}
```

Dark corners now stay dark, and torches show from afar ([7_light.nox](../tests/tutorial/7_light.nox)):

```
            ##   ###
              + .....
              #.......#
              #.......#
    #*#       #.......#
   .....      #.......#
 ........     #.......#
#.........    #.......#
 .........#####+####### #
#.........@............
 .........#.########*#
   .......#..
    #*# # ###

  #


You killed the rat.
```

## 8. Saving

The `store` module keeps the game's own files.
`s` writes where the hero is, as JSON, and `l` reads it back.
`close` is called when the game is left or loaded again with F5.
What it returns, `screen.kept()` gives to the scripts loaded anew, so that a change to a script does not throw the game away.

```nox
// tests/tutorial/8_saving.nox, in part
// What is kept of a game: plain data, which JSON can hold.
fun saved() { return [x = hero.x, y = hero.y, hp = hero.hp]; }

fun restore(data) {
  hero.x = data.x;
  hero.y = data.y;
  hero.hp = data.hp;
}

// After F5 the scripts start again from the top: go on where they were.
var kept = screen.kept();
if kept != nil { restore(kept); }

def STEPS = [up = [0, -1], down = [0, 1], left = [-1, 0], right = [1, 0]];
```

```nox
// tests/tutorial/8_saving.nox, in part
// A key: an arrow is a step; s saves, l loads.
fun pressed(name) {
  if name == "escape" { screen.quit(); }
  if name == "s" {
    store.write("lantern.save", json.encode(saved()));
    game->tell("Saved.");
  }
  if name == "l" {
    var text = store.read("lantern.save");
    if text != nil {
      restore(json.decode(text));
      game->tell("Loaded.");
    }
  }
  var step = STEPS[name];
  if step != nil { hero.order = Walk(step[0], step[1]); }
}
```

```nox
// tests/tutorial/8_saving.nox, in part
screen.run([
  key = pressed,
  update = fun(seconds) { loop->update(seconds); },
  close = fun() { return saved(); },
  draw = draw
]);
```

After saving, three steps right, and loading ([8_saving.nox](../tests/tutorial/8_saving.nox)):

```
            ##   ###
              + .....
              #.......#
              #.......#
    #*#       #.......#
   .....      #.......#
 ........     #.......#
#.........    #.......#
 .........#####+####### #
#.........@............
 .........#.########*#
   .......#..
    #*# # ###

  #


Loaded.
```

A real game keeps all of itself: Nox's `serial` module writes a whole game, objects and all, and `clone` copies one.

## 9. Giving it away

A game is a folder with `main.nox` in it.
`lucerna pack` makes it one file that any Lucerna runs, on a computer or on a phone, and `lucerna fuse` makes it a program of its own:

```
lucerna pack lantern               # writes lantern.lucerna
lucerna lantern.lucerna            # plays it
lucerna fuse lantern.lucerna game  # a program that is the game
```

On Android, open `lantern.lucerna` with the Lucerna app (`lucerna-android.apk` of the [latest](https://github.com/Aerobird98/lucerna/releases/tag/latest) prerelease).
[Packages](package.md) has the rest.

## Where to go next

- [Writing a game](game.md) says what a game is made of and how to divide it: algorithms in C++, rules in Nox, content as data.
- The module pages ([screen](screen.md), [rl](rl.md), [turn](turn.md), [stage](stage.md), [world](world.md), [store](store.md), [sound](sound.md)) list everything they give.
- [Checking and testing a game](tools.md) checks a game before it runs and tests it.
- [Profiling and debugging a game](debugging.md) debugs it and tells where its time goes.
- [Avernus](../games/avernus/README.md) is a whole game built this way, to play, to read and to take from.
