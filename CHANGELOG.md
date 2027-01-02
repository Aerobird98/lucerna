# Changelog

What changed in each version of Lucerna, newest first.
A version is the one in `project()` of `CMakeLists.txt`; what its three numbers mean is in [CONTRIBUTING.md](CONTRIBUTING.md#version-numbers).
Every commit that changes the version adds its entry here.
What changed in Avernus after 0.199.0 is in [its own changelog](games/avernus/CHANGELOG.md); up to 0.199.0 it is here.

## 0.305.0 (2027-01-02)

- `turn.Clock` is the turn loop in real time: the same actors do the same actions, by ticks of a 60th of a second.
- `loop->noted` and `loop->due` write an order down and give it again, so that a record makes the same game by turns and by the clock.
- `loop->rest` takes the seconds that what it waits for needs, and `loop->resting` says whether an action rests.

## 0.304.0 (2027-01-02)

- What lies on a cell of the voxel view stays there: `voxel.level` begins a level, and `voxel.lay` says anew only what lies on a cell that changed.
- `voxel.sight` says which cells are in sight, and what lies on the others shows as a memory.
- `voxel.clear` takes away only what was put, all of it, where it took a count of what to keep.
- `voxel.ground`, `voxel.stain` and `voxel.seen` go by what lies on a cell.
- What lies can make a ring on the water each time its round begins, and `voxel.rings` takes only those that run once.

## 0.303.2 (2027-01-02)

- In the voxel view the light on a cell is worked out again only when something near it changes, so a picture takes about a fifth less time to paint.

## 0.298.0 (2026-12-31)

### Lucerna since the release 0.266.0

- `screen.dim` makes a rectangle of cells darker, with the voxels that show under them.
- A room drawn by hand for `rl.dungeon` may be `sure`, and lies then on every level that has a place for it.
- `--monkey` presses the buttons of a controller as well.

## 0.293.0 (2026-12-30)

- A room drawn by hand for `rl.dungeon` may be `sure`: it is laid before all others, once, and lies on every level that has a place for it.

## 0.290.0 (2026-12-30)

- `--monkey` presses the buttons of a controller as well, so it draws the pictures of them that a game shows.

## 0.268.0 (2026-12-29)

- `screen.dim` makes a rectangle of cells darker, with the voxels that show under them, for a game that draws a box over what goes on behind it.

## 0.266.0 (2026-12-28)

### Lucerna since the release 0.233.0

- In the voxel view every voxel is lit by itself, what stands casts a hard shade from its foot, and water mirrors what stands about it.
- New for whoever draws in voxels are `voxel.water`, `rings`, `ground`, `atop`, `fitted`, `part` and `layer`.
- `rl.dungeon` and `rl.light` take half the time that they took, and `screen.lay` draws a whole map in one call.
- The window goes on drawing when its graphics device is reset or lost, where it stayed black.
- Scripts run in Nox 0.119.0, with shorter forms such as `for [x, y] in cells` and `f(..list)`.
- What a script may have to change is in the [changelog](https://github.com/Aerobird98/lucerna/blob/master/CHANGELOG.md) under 0.256.0 and 0.260.0.

## 0.265.1 (2026-12-28)

- The window goes on drawing when its graphics device is reset or lost, as by a new driver or a phone that took it back, where it stayed black.
- Without a graphics driver every letter and tile is drawn to the pixel, where some lay a pixel off.

## 0.265.0 (2026-12-28)

- Scripts run in Nox 0.119.0, where a class can start a field that it inherits as something else, `speed = 6;`, with no `init` ([its changelog](https://github.com/Aerobird98/nox/blob/master/CHANGELOG.md)).

## 0.262.0 (2026-12-28)

- Scripts run in Nox 0.118.0, where `list.first`, `list.least` and `list.most` find one of a list ([its changelog](https://github.com/Aerobird98/nox/blob/master/CHANGELOG.md)).

## 0.260.0 (2026-12-28)

- An error of the engine's functions names the function and the argument, as Nox's own do: `Bad argument #3 to 'screen.put' (not one character)`.
- What is wrong in a map of options is told by its place in it, such as `quarters[1].cavern.open must be a number from 0 to 1`.
- `screen.put` and `rng->shuffle` take about a tenth less work.
- Scripts run in Nox 0.117.0, which finds the methods of an object faster ([its changelog](https://github.com/Aerobird98/nox/blob/master/CHANGELOG.md)).
- What a script may have to change: the name of a type in a variable is compared, `type(x) == name`, as `is` takes one in quotes only.

## 0.257.0 (2026-12-28)

- `rl.downhill` goes straight on where that is as low as any other step, if it is given the step before.

## 0.256.0 (2026-12-28)

- Scripts run in Nox 0.114.1, which has shorter forms such as `for [x, y] in cells`, `[= x, y]` and `f(..list)` ([its changelog](https://github.com/Aerobird98/nox/blob/master/CHANGELOG.md)).
- What a script may have to change: an assignment is a statement of its own, `a == b == c` and `not a == b` are errors, and what lists hold is compared with `same(a, b)`.
- The tutorial and the examples of the documentation are written in the shorter forms.

## 0.254.0 (2026-12-28)

- `voxel.ground` tells how high a foot stands at a place of a scene, by the models that are `firm` (`voxel.model`).

## 0.253.0 (2026-12-28)

- `loop->rest()` lets an action wait in the midst of it until nothing holds the loop, so what comes of a flight comes when the missile is there.
- `loop->acting()` gives the actor whose action rests so.
- The loop goes on in the very update in which it is let go, where it lost a frame.

## 0.252.0 (2026-12-28)

- `field->cells` lists those of a rectangle alone, if it is given one.

## 0.251.1 (2026-12-28)

- In the voxel view whoever takes a lamp along casts no shade in its light half way of a step aslant either: it flashed up there.
- What is only `"felt"` shows through walls and water, where they hid it.
- A ring on water that is only remembered takes no light from whoever stands in it.

## 0.251.0 (2026-12-28)

- `screen.lay` draws a map's field of numbers over a rectangle of cells, each number by the look that a map has for it, in one call.
- `rl.light` adds lights to a light that it gave before, so what stands still is worked out once.
- `rl.around` gives the cells within so many steps of one.
- `rl.dungeon` takes half the time that it took, and `rl.light` less than half, for the same levels and the same light.
- `--frames` or `--monkey` with no number after it shows the usage, where it counted as 0.

## 0.250.0 (2026-12-28)

- In the voxel view a side of a tile that looks out of a lamp's own cell is as dark as those beside it: it shone.

## 0.249.0 (2026-12-28)

- In the voxel view what is seen through, as a gas or the dark line about a figure, lies over water as over stone: it hid the water there.
- The painter keeps what lies behind what only for the patches it paints: 16 bytes a pixel less memory, and up to a tenth less time.

## 0.248.0 (2026-12-28)

- In the voxel view a pool that lies higher mirrors all that is over its face: its own bed no longer hides parts of that.
- Where a pool stands in another on a cell, a ring of `voxel.rings` runs on the upper.

## 0.247.0 (2026-12-28)

- Nox 0.104.0: `serial.decode` reads, when told to, objects written when their class had other fields, so a game can go on with a save of its older version.

## 0.246.0 (2026-12-28)

- A ring of `voxel.rings` stays on the water that it began on, and on what is as high beside that.

## 0.245.0 (2026-12-28)

- `voxel.atop` gives a model as it stands right on another, however high that is.
- A ring of `voxel.rings` can begin some voxels out, from beyond the feet of whoever makes it.
- In the voxel view what is in the shade of another is so in its image in the water too.

## 0.244.0 (2026-12-27)

- In the voxel view `voxel.lamps` lights every voxel by itself: sides that look away from a lamp are darker, and rims glint.
- What `voxel.model` was told `casts` a shade does so from its foot, with a hard edge, voxel by voxel.

## 0.243.0 (2026-12-27)

- In the voxel view water mirrors what stands about it, each pool from its own face.
- `voxel.rings` lets rings run out on it, under which the image in the water falls into rows.

## 0.242.0 (2026-12-27)

- `voxel.layer` tells where a model has a voxel at some height, so that a game can test that its tiles meet.

## 0.241.0 (2026-12-27)

- `voxel.fitted` gives a model that is only what of it lies where another has a voxel.

## 0.240.0 (2026-12-27)

- `voxel.part` gives a model that is only some quarters of another, as solid as it is in the whole.
- In the voxel view what turned as its frame changed could keep its old picture, and is now painted anew.

## 0.239.0 (2026-12-27)

- In the voxel view sight ends softly: lit ground goes over into how it is remembered toward a cell that is only a memory.

## 0.237.0 (2026-12-27)

- `voxel.water` gives the water of each cell a colour, which runs into the next one's and lies on all that is seen through it.
- What lies deep in water shows less than what is near its face, where both showed as much.

## 0.236.0 (2026-12-27)

- In the voxel view what is remembered has the hue of the `dark` that `voxel.light` is given, where it was always blue.

## 0.233.0 (2026-12-26)

- `rl.dungeon` takes `cavern`, for the level or for a quarter of it: one cave in place of rooms and corridors.
- `rl.cavern` is gone: that is `rl.dungeon` with `cavern`, which has as many chambers as there is room for.
- Rooms drawn by hand may lie in a cavern, which grows on to them.
- The `quarters` of `rl.dungeon` are ways to build and no rectangles: it cuts the level itself, by borders that wind, and says whose each cell is.
- A plan is half as likely each time it has been picked, so a level has more of them.
- `rl.blob` has no straight side: it grows in the ellipse of its field.
- With no room and no cave in it, a level of `rl.dungeon` is all rock, where it was all open.
- `rl.fov` and `rl.light` show a wall where they show the open cell along it, so one that slants has no holes in it.
- An Android app built without the released key is a trial, that a phone holds beside the released one.

## 0.229.0 (2026-12-25)

- `dragging(fromX, fromY, x, y)` tells of a swipe or a drag on its way, so a game can show what will come of it.
- A drag taken back to where it began, and let go there, is none.
- With a second finger down the first one points at nothing any more: `hover(nil, nil)`.

## 0.228.0 (2026-12-25)

- `voxel.seen(column, row)` lists what shows in a cell of the grid, so a click can be for a figure and not for the ground behind it.
- `loop->waiting()` is true of a loop that has yet to begin, too.
- The game no longer ends when something lit stands just outside the picture of the voxel view and reaches into it.

## 0.227.0 (2026-12-25)

- `rl.dungeon` leads a tunnel to a cave that no door can join to the rest: about one level in a thousand was in two pieces.

## 0.226.0 (2026-12-25)

- `sound.play` and `sound.loop` take a pitch: how many times as high, and as fast, the file plays; a loop glides to a new one.

## 0.225.0 (2026-12-25)

- `rl.path(cost, x1, y1, x2, y2, true)` takes no diagonal step: the way for a bridge.

## 0.224.0 (2026-12-25)

- The voxel view is painted by all cores of the processor: what takes longest takes less than half the time.
- `f->fill(values, other)` sets a field by a map of numbers, in one pass where each number took one.
- `f->cells()` lists the cells of a field that are not 0, and `f->changed(before, reach)` all that are within reach of a change.
- Inside: `LUCERNA_SANITIZE` names the sanitizers to build with, and the checks run the engine's tests with ThreadSanitizer.

## 0.223.0 (2026-12-25)

- `f->count(x, y, reach, value)` is how many cells of a field hold a value around a cell.
- `rl.dijkstra` takes three fifths of the time it took.

## 0.222.1 (2026-12-25)

- Nox is 0.103.5: the same language, bytecode and speed from less code.

## 0.221.0 (2026-12-25)

- A picture that is as it was is not shown again, so a game that waits for its player costs next to nothing, without saying so itself.
- `screen.shade` and the light of the voxel view refuse a light whose three fields differ in size; `screen.shade` read outside them.
- Inside: files are read and written in one place, and each module of the scripts is one struct with its own list of functions.

## 0.219.0 (2026-12-25)

- `voxel.cells(field)` lists the cells that are not 0 in a field, where it took a width and a height and listed all.
- The voxel view is faster, most of all on a phone: what shows stays in its place when the view moves, and only what changed goes to the graphics card.
- A computer with no graphics card draws the voxel view in half the time.

## 0.218.0 (2026-12-25)

- `voxel.mark` shows on a cell with no ground too, on dark glass.
- What stands beside its cell in the voxel view is in the light and shade of where it is, so the shade goes with whoever makes a step.

## 0.214.0 (2026-12-25)

- `voxel.put` and `voxel.stain` take a `turn` from 4 to 7, which lays the model as in a mirror.
- `f->changed(before)` lists the cells of a field that no longer hold what they did.
- What is remembered in the voxel view keeps a third of its hue, so that grass, water and stone are told apart there.

## 0.213.0 (2026-12-25)

- `field->fill(value, other, held)` fills only the cells where another map holds a value.
- `loop->update(seconds)` of `turn` gives back whether anything was done.

## 0.212.0 (2026-12-25)

- `f->times(factor)` multiplies every number of a field, as a map that leads away from something needs.

## 0.210.0 (2026-12-24)

- The voxel view has a soft, cool shade where less light comes down, about corners and under what stands, and is no slower for it.
- In the voxel view, what stands on the ground stands out: its upper edges are lit and a thin film of shade is around it.

## 0.209.0 (2026-12-24)

- `rl.steps(x1, y1, x2, y2)` tells how many steps one cell is from another.
- The dialogs of the system and the record of what the frames showed have files of their own.

## 0.205.4 (2026-12-24)

- `voxel.count()` tells how many models stand, and `voxel.clear(count)` keeps the first so many, so that only what moves is put again.

## 0.205.3 (2026-12-24)

- `screen.display()` tells how many pixels a `cell` is wide.
- What moves by itself goes by the time of the frames, so a proof shows the same picture every time.
- The voxel view lets go of what has not shown for long, and the mouse, the fingers and the wheel are told apart in one place.

## 0.205.1 (2026-12-24)

- `voxel.model` refuses a model of more than 4096 frames, and the calls of `voxel` refuse cells and a width that are out of all range.

## 0.205.0 (2026-12-24)

- The `voxel` module shows a level built of small cubes under the grid, from `.vox` models that move and in the level's light.
- `--picture FILE.png` writes the last frame of a run as a picture.
- `slide(dx, dy)` tells a game that a mouse or two fingers move what is under them, and the wheel, or two fingers apart, is the key `mouse_wheel_up`.

## 0.203.6 (2026-12-24)

- The window and the text mode keep the black box of a run by one class, a proof is read in parts, and Nox is 0.103.4.

## 0.203.5 (2026-12-24)

- `rl.dungeon` and `rl.cavern` refuse a fraction for an option that is a whole number, and Nox is 0.103.3; the engine's code is in smaller files.

## 0.203.4 (2026-12-24)

- A field lists the cells that hold a value: `field->cells(value)`.

## 0.203.3 (2026-12-24)

- The Linux program made on GitHub plays sound: it is built with ALSA and PulseAudio, and the CI checks that it is.

## 0.203.2 (2026-12-24)

- What the window tells of, the pictures a screen is drawn with and the options of `rl` are each read in one place, and Nox is 0.103.2; nothing else changes.

## 0.200.15 (2026-12-23)

- The text options of screen.open are read in one way, and a few repetitions and misplaced comments of Avernus are gone; the play is the same.

## 0.200.12 (2026-12-23)

- Nox is 0.103.1: a parameter may have a default value, and the check tells a method call of a name that nothing has.

## 0.200.7 (2026-12-24)

- The Android apps are signed with a permanent key and their version code grows with the version, so a new one installs over the last.

## 0.200.5 (2026-12-23)

- `lucerna check` tells a mistake in a module once, not again for every test script that uses it.

## 0.200.4 (2026-12-23)

- A level of rooms and corridors is dug stage by stage, and all caves grow from the same noise; every seed makes the level it made before.

## 0.200.3 (2026-12-23)

- Each module the engine gives a script (`screen`, `store`, `terminal`, `games`, `sound`) is in a source file of its own.

## 0.200.2 (2026-12-23)

- The window's loop is three small parts: the window, one game's run in it, and the record of its screens.

## 0.200.1 (2026-12-23)

- The callbacks a script gives `screen.run` are listed once in the engine, and all are called one way.

## 0.200.0 (2026-12-23)

- A game in words (`--text`) has a black box as one in the window has: the lines typed are recorded, and a script that fails leaves a proof.
- `--text --proof PROOF` and `--text --replay PROOF` say a proof's lines again.
- A script in words that never asks for the next line is stopped, as one that never ends a frame is.
- The error of a script in words is said once, not twice.
- What the modes set of a script the same way, and where proofs are kept, is written once (`src/app/proofs.cpp`).

## 0.199.0 (2026-12-22)

- Avernus: a walk the player sends the hero on (to a cell, to the stairs, exploring) never steps on a trap it has found or on a pod.
- It goes round them, and where the only way leads over one it stops and says so, as with gas and fire: that step is the player's.
- The auto pilot still takes such a step where it must.
- Avernus in words: `look` names the creatures and the eight nearest of the other things, and says how many more are farther off.
- `look all` names every one, and each keeps its number either way.

## 0.198.2 (2026-12-22)

- Avernus in words: a game that is taken up no longer says the welcome of a new game again before "Welcome back.".

## 0.198.1 (2026-12-22)

- The program with a window reads a game's files and finds the user's folder through SDL again on every system, as it did before 0.197.0. Only the program built with no SDL (`LUCERNA_TEXT_ONLY`) does so by itself, in the same places.

## 0.198.0 (2026-12-22)

- Avernus in words: where a thing lies on none of the eight ways, both parts of its way are said ("A smoke trap, 5 north and 2 east."), so that it is known which steps get there. It was said by the nearest way alone ("5 north").
- Avernus in words: a way is said free only up to a trap the hero knows, as it is up to a creature.

## 0.197.0 (2026-12-22)

- The program can be built with no SDL in it: `-DLUCERNA_TEXT_ONLY=ON` (docs/building.md). It opens no window and plays no sound; it plays a game in words (`--text`) and checks, tests, packs and fuses one, and asks the system only for its C library. In Termux it needs neither `x11-repo` nor `sdl3`. Its `ctest` runs the tests that need no window, and CI jobs build and test it on Linux, macOS and Windows.
- On a desktop the program reads a game's files and finds the user's folder by itself, the same with a window and without (SDL reads only the files of the Android package). The folder is where it was.

## 0.196.0 (2026-12-22)

- Avernus in words: a game can be watched again, as on the screens. In a game `replay` plays it again from its start; at the title it lists the game that was left and those gone by, and `replay 1` watches one. A replay is told a few lines at a time: `on` or an empty line goes on with it, `deeper` goes to the next depth, `back` to the start of this one, `start` and `end` to its ends, and `title` leaves it. The view's words that tell (look, pack, sheet, log) answer in it as in a game.

## 0.195.0 (2026-12-22)

- Avernus in words: a way out of the room that the hero knows to be a door is called the door it is ("A closed door, 5 east."), in sight or not. Out of sight it was "a way out".

## 0.194.0 (2026-12-22)

- Avernus in words: a room with more than four ways out is said to be open in so many places ("A room 3 wide and 3 deep, open in 7 places."), its ways out no longer numbered one by one: in a cave or a ruin they were a list longer than all else. The doors in sight keep their numbers.

## 0.193.0 (2026-12-22)

- Avernus in words: how far the ways are free is a sentence ("The way is free north for 4, south for 2. It is free west for 6 and on into the unknown.": the ways that lead on into what is not known are a sentence of their own, said once), no longer a label and a list.

## 0.192.0 (2026-12-21)

- Avernus, a rule of its texts in both languages: a description is whole sentences with what it describes in them, and a colon stands only between a label and its value. What explained a sentence after a colon is a sentence of its own or follows a comma ("You leave the mace. It would slow you down."); the names with a colon and an explanation are sentences ("You are in a cave of rough rooms hung with webs.", "This short blade is weak, but it seldom misses.", "It is keen, so it hits more often."). 120 English and 125 Hungarian texts are written anew, the same on the screens and in words. `texts.md` has the rule and `tools/texts.py` holds every text of every language to it. The frames of the checks are written anew.

## 0.191.0 (2026-12-21)

- Avernus: a walk the hero is sent on (`travel`, a click on a far cell, `stairs`) keeps out of the gas and the fire it knows, as its exploring does: it goes around them, and where the only way leads through them it says so and leaves the steps to the player. One that stands in them already walks out. A walk under way stops before gas or fire come into it since. The rule is one, `terrain.way`, for the game and for the way shown on the screens (`autopilot.wary` moved to `terrain.wary`).
- Avernus in words: what was just said is not said again as what is around: on coming to a level its air was told twice, as the game's line and as the first of the look. What a level is like and how it is built are lines of their own.
- Avernus in words: one step said with its number (`ne 1`) is the step itself, so it goes into a chasm or at whatever stands there as the way alone does (it was refused as a walk with no free step).

## 0.190.0 (2026-12-21)

- Avernus in words: a way is free only up to a creature in sight (a rat one step north-east no longer leaves "north-east 1" among the free ways); a creature that comes and goes in a way is no news of the ways, a look says them anew.
- Avernus in words: `fight` with no one named goes at the first there is to go at, as the key that acts picks it on the screens (those awake before those asleep, the nearer first: one order, `wording.foes`, for both views).

## 0.189.0 (2026-12-21)

- A game in words is typed in the line editor of Nox, the one its REPL has, where a person types at a terminal: the arrows, Home and End move in the line, a word or the line is taken away (Ctrl+W, Ctrl+U), the up and down arrows bring earlier lines back, and Tab completes the word half typed. It is Nox's own `cli/line.c`, built into the program as it is. `terminal.hear(prompt, words)` takes the words a Tab completes among. Ctrl+C and Ctrl+D on an empty line end the input. Lines piped in are read as before. `tools/typed.py` types at a small game on a pseudo-terminal (ctest `typed`).
- Avernus in words has the prompt of Nox, `×> `, and completes the words of the language spoken: the commands, the ways, what the view is asked.
- The editor writes only what a key changes (a typed letter alone), since a screen reader speaks whatever is written; `tools/typed.py` compares the bytes written for each key. `--plain` beside `--text` leaves the lines to the terminal, with no editor, for a reader the editor does not suit.
- Nox 0.101.4: the prompt of the REPL is `×> `, its line editor says whether an input was left with Ctrl+C, and it changes a plain row in place.

## 0.188.0 (2026-12-21)

- Avernus in words: a thing keeps its number for as long as it is there (a creature in sight, a thing lying about, a place), and what is new takes the least number that is free. After a command only what is new and the creatures that are elsewhere now are said, where the whole list was said again whenever one thing of it came or went. A door keeps its number when it opens, and a way out when its door comes into sight. `look` lists the creatures first, then the rest, each by its number.
- Avernus in words says what is on the hero when it is another thing, not each turn it lasts one less (`look` says how long).
- Avernus: a creature in sight is known again by the hero while it stays on the level (`id` of a creature in the world of what the hero knows), which is what lets it keep its number.

## 0.187.0 (2026-12-21)

- Avernus: a controller waits a turn with a press of the left stick on the map (the stick that walks), as the keys do with `x`; the button can be another, like the rest. The focus on the buttons of the screen, which that press gave, is now on the press of the right stick.

## 0.186.0 (2026-12-21)

- Avernus in words lists what is around shorter, the name first: "The rat, 2 east (6 of 6 life)." and "A shadewort, its leaves drinking the light, 3 south." (it read "… the light is 3 south."); what the hero stands on is "Here: an open door."
- Fixed in Avernus in words: what is on a creature for good was said with an unfilled count ("floating {turns}"). One function words a condition for the screens and for the words.
- Avernus in words says why a way is gone a step at a time ("One step only: you can see the rat."), where the screens show who is in sight. A throw may be said as a use is: `throw javelin at 1`.
- Avernus in words calls a thing what the screens call it: `rest` (`pihen`) is the rest of the screens' button (a search of five turns, then rest until healed or disturbed; it was `recover`), a single turn spent is `wait` (`vár`). No line asks for a search of a strength of its own, as no screen does: it was stronger than the rest's.

## 0.185.0 (2026-12-21)

- Avernus in words, from playing it through with no screen: a thing of the pack is named by its number or by a word of its name (`use staff`, `throw bow 1`; two things of that name are asked apart, by their numbers); a place or a number that names nothing says so; what is aimed is not spent on nothing (with no one in sight `use` asks where to); `known` lists the kinds known and how many more there are, `known all` every kind.
- Fixed in Avernus in words: after the autopilot, a fight, a walk or exploring typed was left at its first quiet step, so the line seemed to do nothing. Only the autopilot rests to be read; what has an end of its own is done in one line.
- Avernus in words tells the end of a game in whole sentences ("You die on depth 6, killed by a goblin after 12368 turns."; a deed with what it is on one line), says no more of what is around once the game has ended (it said "There is no one to be."), and tells the ending again when asked to look. A place in the pack is "place 3" in a line of the log, where the number alone read as how many.
- Avernus says why a command is not taken where it said nothing: there is no one there to fight, no way is known there, a move is not kept ready.

## 0.184.0 (2026-12-21)

- Avernus: every game counts among all, however it ends. One given up for a new game is one more of the games ended ("Given up" on the numbers screen), with all it had come to; it used to leave no number behind. A game that waits to be gone on with counts among all at the title as it does while it is played, so the two show the same. For that a saved game keeps its numbers with it (`tally`, `depth` in `avernus.save`; one saved before has none and counts from its next save).
- Avernus in words: `new` gives up the game that was left as the screens do (it is kept to watch again and counted); it used to drop it.

## 0.183.0 (2026-12-21)

- The engine has a `terminal` module for a game in words: `terminal.say(text, style)` prints a line, in a style ("bold", "dim", "red", "green", "yellow", "cyan") where a person reads it at a terminal and plain anywhere else (a pipe, a test, `NO_COLOR` set), and `terminal.hear(prompt)` gives the next line typed, or nil at the end, showing the prompt where a person types.
- Avernus in words sets its lines apart at a terminal: a prompt before each line typed, how the hero is in bold, danger in red and good news in green as the log of the screens colours them, a deed in yellow, what there is to say of the place dimmed, the free ways in cyan. Every line the view says has a tone (`words.play` gives it with the line; `Prose.sight` and `Prose.voiced`); what a program reads of it is as plain as it was.
- Fixed in Avernus in words: a hero playing by itself (`auto`) that had stopped to be read was set going anew by the next line, with nothing of what it had in mind, and could go round and round on a level. Now it rests while there is something to read and the same line again goes on with it; any other line stops it first, as a press does on the screens.

## 0.182.0 (2026-12-21)

- Avernus: a press or a click while the hero goes by itself (exploring, the autopilot, a walk, a fight) stops it and does no more. It used to stop it and then do what the press says as well, so the key of the autopilot set it going again at once, and a way pressed to stop took a step. The screens of the monkey's runs are written anew.

## 0.181.0 (2026-12-21)

- Avernus in words: a hero that plays by itself (`auto`) gives the word back as soon as what was said has gone quiet (a fight is over, a door opened, a creature came into sight) in place of playing on for hundreds of lines; an empty line goes on with it. The rules and the screens are as they were (`Session.through` takes how many lines wait to be read).

## 0.180.0 (2026-12-21)

- Avernus in words: a way is typed as it is said (`south`, in Hungarian `dél`) as well as by its short name, and a way with its steps is a walk that far (`south 3`), refused with how far the way is free where it is not free that far. `help` begins with how a game is played, by example: a step, going to and fighting what a look numbered, exploring and the stairs. In Hungarian the ways are said as they are typed ("5 lépésre van kelet felé", "Szabad út: kelet 5").
- Avernus in words says what the screens only show and sound: a door that opens. What the hero stands on is said with no number, since it is no place to go to, and a command after which nothing is new says so.

## 0.179.0 (2026-12-21)

- Avernus in words begins at the title, as the screens do, in place of taking the saved game up at once: `continue` goes on with the game that was left, `new` begins one, the deeds and the numbers of all games can be asked for there, and `title` comes back to it from a game, which is kept.
- A game taken up again waits for the player: one saved while the hero went by itself (the autopilot, a walk) went on by itself when it was continued, in words and on the screens. A game left in words stands still before it is kept.

## 0.178.0 (2026-12-21)

- Avernus in words: a look says the room the hero stands in by its size, or that it is a passage, and numbers the room's ways out; `what` says of a cell what a throw or a bolt at it would do as well (it gets there, it is stopped, it is too far, or whom it meets first); `help` is four short lines.
- The world of Avernus says the room the hero stands in (`facts.place.room`: how wide, how tall, the ways out it knows), and the way of a shot is one rule (`wording.shot`) that the tile view colours and the words say.

## 0.177.0 (2026-12-21)

- Avernus in words has the rest of what the screens show: `known`, `deeds` and `numbers` list what those screens list and open one of their lines by its number, `log` is all that was said, and a look says what the place is like and what is heard near. A game that has ended is told as the ending screen tells it (how, its numbers, the deeds done in it) and the view goes on answering; `new` begins another game, `new 123` the dungeon of that seed.
- The wording of the deeds, the kinds known, the log's lines and the ending is in `outputs/wording.nox` with the rest: the screens look as they did.

## 0.176.0 (2026-12-21)

- Avernus in words says what the pack's, the moves' and the hero's screens say: `pack` ends in the load and `pack 2` is one thing of it (what it is, what is in its place now, the line that uses it), `moves` lists those kept ready, known and only seen and `moves lunge` is one of them, `sheet` is where the hero is, what it has on it and what is on it.
- What those screens say is put together in one place, `outputs/wording.nox`, for the tile view to draw and the game in words to write: the screens look as they did.

## 0.175.0 (2026-12-21)

- Avernus in words: a creature's line says its life, whether it flees and what is on it; and of every kind of thing in sight that is not everywhere the nearest has a number as well: fire, a gas, a trap found, deep water, a chasm, a barrel, what grows.
- A step by hand into harm that is known is asked about once whoever sends it: the rule is the session's now (`Session.warns`), so a game in words has it, and so has a step taken by a click on the cell next to the hero.

## 0.174.0 (2026-12-21)

- Avernus in words is played with no picture, so it says and takes no numbers of cells any more. A look says how deep the hero is and what is on it, numbers what there is to go to (the creatures in sight, the things known to lie about, the stairs once known, and the doors, chests and altars in sight) and says how far each way is free, and where it goes on into the unknown. A cell is typed as such a number or as a way and its steps (`travel e 6`, `open n`); two numbers are no cell now. A way alone is a step, an empty line the last command again; `what` tells of a cell and `moves` lists the moves known. After a command only what is not as it was last told is written.
- The world of Avernus has the layer `shut`: where the tile known takes no step.

## 0.173.4 (2026-12-21)

- The program builds in Termux, on the phone itself: `CMakeLists.txt` took every Android system for the app's build and made `libmain.so` there, with no `lucerna` to run. The app's build is told by `LUCERNA_APK` now, which Gradle sets (in the code too, in place of the platform's own mark), and Termux builds the program as a desktop does, with its SDL3 package ([building](docs/building.md#in-termux)). A check builds it in Termux's container, for both kinds of processor, and plays a game in words there.
- Avernus in words: `language` goes on to the next language and keeps the choice; in Hungarian the word is `nyelv`.

## 0.173.3 (2026-12-21)

- Avernus: no screen has titles of groups among its lines any more. The two that had them are a list first, a line for each group, and a line chosen opens the list of that group, as the pack opens a thing: the numbers (games, fights, things, the dungeon, the monsters killed: `menu.group`) and the keys and buttons (walking, on the map, in a screen, aiming, in a replay: `menu.context`); back leads to the list again.
- Avernus: the numbers read the same on every grid. A name stands at the left and its numbers in columns at the right edge of the screen; a name too long for the room left of them goes on under itself, a cell in. Before, the numbers stood first and a row that did not fit was broken through its name, which on a phone held upright left the columns unreadable. A test holds the columns on every grid, for both inputs, in every language. `tests/screens.txt` is written anew.

## 0.173.2 (2026-12-21)

- Avernus: the interface is four files, each over the ones before it: `outputs/layout.nox` (how the screen is shared out: `INPUTS`, `COMMANDS`, `FRAME`, `lay`, `room`, the device), `outputs/widgets.nox` (hints, lines to choose, the mouse and the focus, `box`, `list`, `card`), `outputs/side.nox` (the parts around the map and the commands) and `outputs/ui.nox` (the screens, 464 lines of 1449). What pointing at the map does (`go`, `aim`, `look`, `throwAt`, `useMove`) is `play/pointing.nox`: it plays by the session it is given and keeps nothing, so `throwAt` says whether the aiming is over and `useMove` gives the aiming it opens. Nothing plays or looks otherwise.

## 0.173.1 (2026-12-21)

- Avernus: the hero, its control and the commands it may be given (`COMMANDS`, `PILOTS`, `order`, `commandOf`) are `core/player.nox`; `core/play.nox` is the game alone. Nothing plays otherwise; a saved game is taken up as before (by its actions).

## 0.173.0 (2026-12-21)

- `lucerna pack` leaves out the folder `art` at a game's top too: what its pictures and sounds are made with is no part of the game. The notice of Avernus's font goes with the game still: it is `games/avernus/font.COPYRIGHT` now, beside the sheet.
- Avernus, names: the game in words is `play/words.nox` (was `telling.nox`); what the game is played with is `ui.device()` and `ui.setDevice(what)` (were `played`, `used`), and the language in use `texts.language()` (was `used`), as the sounds name theirs; `items.carried` (was `load`, which elsewhere reads a saved thing); `ui.hasRoom` (was `fits`, which of items says what works on what); `ui.areaAt` (was `hit`, a blow elsewhere); `terrain.engulf` (was `touch`, a letter from `touched`). Nothing plays otherwise.

## 0.172.3 (2026-12-21)

- Avernus, fixed: since 0.167.0 seven signs were drawn as accented letters, in every language: old bones showed as "ü", a nettle as "é", a pick, a mace, knives, spears and javelins and leather armour as "ó", "ú", "á", "í" and "ö", and the throw command's picture as "á". Those signs stood in the font's cells of these letters, and the screen was told to draw the letters there. Now a letter the code page has a cell for is drawn into that cell and needs no telling, the signs have cells of their own (`art/tiles.py` `MOVED`), and only the letters with no cell (ő, ű and the capitals) are told to the screen. A test holds it: no sign of the looks or of a command is a letter that a language writes with. `tests/screens.txt` is written anew (the signs have other characters).

## 0.172.2 (2026-12-21)

- Avernus in Hungarian: exploring is "feltár" everywhere, not only on the button of the hand: in the help, as the word typed in the game in words, and in what the game says when nothing is left to explore. One word for one thing.

## 0.172.1 (2026-12-21)

- Avernus in Hungarian: the button of the hand for exploring says "feltár" ("felfedez" was a letter longer than the column beside the map of a phone held on its side, and was cut), and the language calls itself "Magyar" with a capital, as English does. A test holds every language to it: the short name of every command of the hand fits its narrowest button.
- Engine: a test (`lucerna --test`) and a run counted in frames (`--frames N`) leave nothing to chance: a generator given no seed gets the same numbers every time, as under `--monkey`. A game begun by chance in a test, and the game behind Avernus's title in a check, ran other lines of the scripts each time, so the measure of the lines run moved by itself and failed a pull request that changed none of them.

## 0.172.0 (2026-12-21)

- Engine: a game has a root, the folder of its `main.nox`, and its modules, pictures and sounds are found from there. A test in the game's `tests` folder runs with that root, so it imports the game's modules as `main.nox` does (`lucerna --test games/avernus/tests/level_test.nox`); `lucerna check` looks at the tests there too. `lucerna pack` leaves out `tools` and `tests` (a game's proofs and saved games of tests are in `tests` now).
- Avernus: a layer is a folder. `core/` is the game itself, `languages/` its texts, `outputs/` what shows, sounds and keeps it, `inputs/` what a press is for, `play/` what plays a game through its session; `main.nox` and `text.nox` stay at the top. The tests, with `screens.txt`, `text.txt`, the proofs and the saved games, are in `tests/`. `tools/layers.py` reads the layer of a module from its folder. Only files moved and imports follow: the game plays the same, frame for frame.

## 0.171.3 (2026-12-21)

- Avernus: English is a module as Hungarian is (`english.nox`: its texts and its grammar), and `texts.nox` is what finds a text and puts it into words, 260 lines in place of 1580. A language is one line of `texts.LANGUAGES` (its module, with its `texts` and its `grammar`); `texts.GRAMMARS` is gone. Nothing reads otherwise.

## 0.171.2 (2026-12-21)

- Engine: the program's own source is a file for each thing it does, in place of one of 1400 lines, with nothing done otherwise: `main.cpp` reads what was asked and chooses; `options` (the arguments), `source` (where a game is read from), `input` (SDL's keys and controllers by the engine's names), `fault` (the screen of a script that failed), `commands` (pack, fuse, check, the game in words), `play` (the game in its window) and `editor` (the debugger and the tests an editor runs).

## 0.171.1 (2026-12-21)

- The repository in order, with nothing played otherwise. What is run by hand or by the checks is in `tools/` (`monkey.sh`, `android_monkey.sh`, `coverage.nox` with `coverage.txt`, `mutate.nox`, `tutorial.py`), what CMake runs for a test in `cmake/`, and `tests/` holds tests alone: the engine's own in `tests/engine` (the C++ tests and their `scripts`). What the tests of Avernus go by is with the game (`games/avernus/tests`: `screens.txt`, `text.txt`).
- Avernus: of the saved games of older versions the tests start from, one is kept (`saves/older`) in place of ten: each was turned down the same way, by its version. A file of Python left in the repository by mistake is gone.
- `lucerna pack` leaves a game's folder `tests` out of its package, as it does `tools`.

## 0.171.0 (2026-12-21)

- Avernus: Hungarian. The game reads in a second language, chosen in its menu (F7) and kept with the other choices: every text of it (`hungarian.nox`, 1364 texts), the words typed in the text view too.
- Avernus: Hungarian brings its grammar: the endings of a name (`acc`, `ins`, `dat`, `on`, `onto`, `into`, `inside`, `from`, `off`), its article by how the name (or the number before it) is read, and the forms of a verb. The rules go by the vowels of the word; what goes otherwise is listed as data.
- Avernus: a blow is said in three shapes (`you`, `yours`, `it`), chosen where the game tells of it (`Game.tell`), since another language says each its own way. The English sentences are the same.
- Avernus: a word typed in the text view is taken without its accents as well (`texts.bare`): "lep" is "lép".
- Avernus: tests play the same game in both languages and want the same lines said with nothing left unsaid or in English, check that the font has a cell for every letter, and draw every screen on every grid in each language.
- Nothing reads otherwise in English but the menu, which has the line of the language. The monkey presses it too, so its runs are partly in Hungarian now (`tests/screens.txt` is written anew); the counts of 24 games are the same.

## 0.170.0 (2026-12-21)

- Engine: `lucerna GAME --text` plays a game in words. It opens no window and runs the game's `text.nox` in place of `main.nox`; the script reads the lines typed (`read`) and prints, until it ends. The console is in UTF-8 on Windows too, and a line printed is seen at once by a program that reads them. `lucerna check` looks at `text.nox` as well.
- Avernus: it can be played so (`text.nox`, `telling.nox`): the saved game is taken up, a line is a command of the game, and after it what was said and what is around is written. `help`, `pack`, `look` and `quit` are the view's own words.
- Avernus: a look numbers the things seen, and a line may say a cell by the number of the thing on it (`fight 1`, `travel 2`, `throw 0 1`, `use 3 at 1`). Two numbers are still a cell as the map counts them, which is what the tests say.
- Avernus: the words typed are texts of the language (`prose.command`, `prose.short` for the ways, `prose.word`, `prose.ask`), and so is how a command is shown to take its values (`walk way`, not `walk dx dy careful`).
- Avernus: `Session.through` plays the game until it waits for the player again (what the hero does by itself is done in one): a frame of a player that shows none. The tests of the game in words use it in place of a loop of their own. `Session.world` is the world before any game is.

## 0.169.0 (2026-12-21)

- Avernus: what the game knows carries no words of any language. The facts and the things of its world (names, what a thing is about, what was said, what is on a cell, what ended the game) are lines: the key of a text with its values. A reader puts them into words when it reads: the interface once for each state of the world and each language (`texts.words`, kept by `World.read`), the text view as its own sentences ask. Before, sixteen fields held ready English and a cache of them beside. The world says the same in every language now, so its hash does too, and a language changed in the middle of a game rewords all there is to read.
- `lib/world.nox`: `read(name, make)` keeps what a reader makes of the state until the state is made anew.
- Avernus: what a thing, a creature, a move and the ground are described by is a line too (`Item.describe`, `Monster.describe`, `moves.about`, `terrain.describe`, `Percept.describe`); what is over or on the ground is a text (`describe.over`, `describe.on`), not English words put between two names.
- Avernus: a thing of immunity says which breed cannot hurt its wearer. It never did: the breed was written into the text by looking for the words "one kind of monster", which begin that sentence with a capital. The breed is a value of the text now (`{kind}`).
- Nothing else reads otherwise (`tests/screens.txt` and the counts of 24 games are the same).

## 0.168.0 (2026-12-21)

- Avernus: a language brings its grammar (`texts.GRAMMARS`): what each form does to a text of it. The forms the game names (`a`, `the`, `many`, `does`) were English functions in the middle of the texts' own code; now they are English's rules, and a language is free in what a form does (one it has no rule for leaves the text as it is).
- Avernus: a text may name the form a value takes, with the forms before the name: `{a Name}`, and for a language with cases something like `{the accusative target}`. So a text of another language chooses the forms its own sentence needs, where the code cannot know them. A text is filled in one pass.
- Nothing reads otherwise in English (`tests/screens.txt` and the counts of 24 games are the same).

## 0.167.0 (2026-12-21)

- Engine: `screen.letter(character, drawn)`: a cell with the character is drawn with the glyph of the other, for a letter a font keeps in the cell of another character. The grid holds the letter itself.
- Avernus: a text of a language keeps its letters as they are written. Before, a language taken into use had every accented letter of its texts swapped for the character of the cell that draws it, so all that read a text (the text view, a test, the rules of a grammar to come) saw the font's characters. The table of which cell draws which letter is with the looks (`looks.LETTERS`), and the screen is told once.

## 0.166.0 (2026-12-20)

- Avernus: the screens and `main.nox` read no field of the game any more. The session says how the game stands (`Session.state`: restoring, watching, over, won, whether the hero can be told what to do or goes by itself, and how far the game is caught up with), gives the world with where the hero is (`place`), what the hero knows of a cell (`describe`, `harm`, `way`), and does what was done on the game (`save`, `look`, `watch`, `say`, `voice`). The check of the layers fails on a `current.game` or `current.known` in either (`tools/layers.py`). Nothing plays or looks otherwise (`tests/screens.txt` is the same).
- Avernus: the line of an aim is red behind what the hero knows to stop it (the world's `solid`), not behind what the level has there: it told of walls not yet seen.
- Avernus: a frame of a run of games played unwatched is `sim.frame`; `main.nox` only writes its report.

## 0.165.0 (2026-12-20)

- Avernus: the deeds are a list and the card of one, as the pack is: a deed chosen says what it is done by, whether it was ever done, and, in a game, whether it is done in this one or how far it is ("3 of 5 in this game"). They are in the menu of a game and at its end too, not only on the title.
- Avernus: the end of a game says what each deed done in it was done by, under its name.
- Avernus: a screen of numbers (title, menu, end of a game): the games ended, and how often what was done (monsters killed, each breed of them, potions drunk, secrets found and so on), in this game and ever. The numbers of the games ended are there now, off the list of deeds. They are data (`numbers.nox`): a number is an entry and its text; the few read at the end of a game are of the same table.
- Avernus: a deed of some number is data too: how much its count must come to (`of`), with the count (`count`) or the condition that must hold so many times (`when`). Before, five of them had the number inside their condition, where nothing could show how far they were.
- Avernus: a screen may be come to from more than one place and goes back where it was opened from (`menu.from`).

## 0.164.0 (2026-12-20)

- Avernus: what is counted of a game is one counter under keys (`events.COUNTS`, `Game.tally`): the event and what a count of it is kept apart by, as `uses/hero/potion/healing` or `dies/bat/hero`. It was two before: counts under English sentences made to measure the game by ("hero uses potion healing"), which the numbers at the end of a game then read back by how a sentence begins, and counters of their own the deeds kept (pods, kills, doors, moves, vaults, meals). The deeds and the numbers of the end read the one counter (`events.counted`); the deeds note only what is no count (the turn of the last throw, who the thief was). The counts of 24 games by the auto pilot are the same as before, read through the old names.
- Avernus: events tell of things by their keys, not by English words: a secret found is a `door` or a `trap`, a chest is `locked` or `plain`, a thing used is its kind's key, who did it the key of its breed (a kind of item knows its key, as a breed does).
- Avernus: the counts of every game played to its end are kept across games, with the games ended in numbers (`counts` of `saver.record`). A game watched again adds none. Nothing shows them yet.
- Avernus: deeds have tests (`deeds_test.nox`); they had none of their own.
- Avernus: a game saved by an older version is not taken up (the counts kept in it are under the old names).

## 0.163.0 (2026-12-20)

- Avernus: the screens of the game are a module of their own (`screens.nox`): the map with its pointer, every screen over it, the menus, and what a press, a click, a hold and a swipe do. `main.nox` is what puts the game in a window: the size of the grid, the session, the sounds and the frame; it hands the presses over. Nothing plays or looks otherwise (`tests/screens.txt` is the same).
- Avernus: every screen on every grid is a test now (`screens_test.nox`: 26 screens on 32 grids for both inputs, come to by presses as a player's). It takes the place of `tools/sizes.py`, which ran the game with a piece of script pasted into `main.nox` that reached into its variables; the checks run it with the other tests.
- Avernus: a scroll of enchanting works on a ring too, worn or not, as on all else that has a level: it could not be chosen for one before.

## 0.162.0 (2026-12-20)

- Avernus: the screens about things are made of two elements, a list to choose one from and the card of one (`ui.list`, `ui.card`): the pack, what is known and the moves were each written out as both. Nothing looks otherwise.
- Avernus: what a thing that asks for another of the pack may work on is one rule, said by the world (`fits` of a thing of the pack, `percept.WORKS`): the ring to take off for another, what a scroll identifies or enchants. The three screens that ask are one (`choosing` in `main.nox`). Fixed by it: the list for a scroll of enchanting showed staffs and wands dim though they could be chosen, since the screen and the press each had the rule, not the same.
- Avernus: the lines of the title, of the menu and of the end of a game are listed once each (`MENUS` in `main.nox`: the key, the sign, the text, what it does and when it is there). The interface draws them (`ui.offered`) and a press finds its line there; before, each was written where it is drawn and again where it is pressed.

## 0.161.0 (2026-12-20)

- Tests can check what is drawn and what is kept. A file of tests (`lucerna --test`) has the grid looked at as a proof's is, so drawing off the grid or a text over another text fails the test, and it has a store of its own, empty when its tests begin and gone after them. Before, a test had no place to store files.
- Avernus: the screens that are a list or a card (the pack, a thing, what is known, the moves, the sheets, the messages, the help, the keys) are drawn in a test on 32 grids for both inputs (`ui_test.nox`), and the deeds with a record of games that ended. Where the parts go on a grid (`ui.lay`) and where a screen goes (`ui.room`) are the interface's own now, not `main.nox`'s. The tests of the choices and of the presses use the store itself: `settings.keep`, which put a stand-in under it, is `settings.renew`.

## 0.160.1 (2026-12-20)

- Avernus, fixed: the game went on under the title. Every frame took the turns of the game whatever screen was in front, and only a press on the map stopped a hero that went by itself, so one exploring could go on behind the title. The title and the screens it leads to (the seed, the replays, the deeds) are a scene `apart` now (`SCREENS` of `main.nox`): the game takes no commands and no turns under them, only a saved one is caught up with as before, and every way to the title leaves the game as it stands (`Session.still`). What is quiet and what plays the music of the title go by the same mark, so the deeds no longer sound like the dungeon.
- Avernus, fixed: the deeds failed to show once a game had ended in a death ("String index must be an integer"): what most games ended by was looked for among the keys of the causes kept, not the causes.
- Fixed: the error screen was cut on a narrow grid, and stayed as the game had laid it out when a phone was turned. The engine lays it out itself now: the grid takes the room there is with cells as large as they were, a button with no room beside the last goes under it, the note on the proof is wrapped as the error is, and for a finger the buttons are three rows high.

## 0.160.0 (2026-12-20)

- Avernus: how loud the game is, in percent. "Sound" in the menu has a line for all of it, for the sounds (what happens and what a place sounds like) and for the music; a line chosen is ten quieter, off at nought, and full again after that, the same on every device. One of a group is as loud as its own loudness times its group times all (`sounds.LOUD`, `sounds.quieter`; `sound.volume` of the engine is all). The screen's last line chooses where music plays, on the screens or everywhere; music is off at nought, so that choice has no "off". F4 and F6 of the menu and `sounds.set` are gone. The choice is kept as `volume` with the others; one of before to have no sound is not taken over. The menu is a line shorter, so `tests/screens.txt` is written anew; `proofs/inputs.proof` goes through the new screen.
- Fixed, found by the fuzzer: a proof with a run of very many frames, each written very long, asked for all the memory it named. A run is refused by its bytes as by its lines.

## 0.159.0 (2026-12-20)

- Avernus: the moves screen works as the pack does. Its list has every move the hero knows or has seen, each with a letter: those kept ready first, then the others known, then those only seen (dim, with how often of how many). A move chosen says what it is, whether it is made or works by itself when a blow lands, and what can be done: `u` makes it (it must be kept ready), `r` keeps it ready or puts it away. The moves kept ready are buttons beside the commands on every device, dim while they wait. The percept gives all of it (`facts.moves.all`), and `main.nox` reads no move and no level: the last two debts of `tools/layers.py` are paid.
- Avernus: one rule for a place that is full. With one place the new thing goes in place of the old; with several the game asks which (the pack's pick-one screen, the moves' own list). A third ring goes on in place of one worn (`use` with the ring as its target) and a third move in place of one kept ready (`slot` has a value `instead`), where both were refused before.
- Avernus: a thing in use makes way and is not refused (`Game.doff`): thrown or put down, it comes off first; arrows in the quiver that are used again leave it, as a weapon in hand does. The lines "take it off first" are gone.
- The game in words may leave unsaid what a move goes in place of (`slot lunge`).
- Avernus: a game to try things out may begin with moves known (`"moves"` in `avernus.start`, keys of `moves.MOVES`). `games/avernus/proofs/moves.proof` is such a game on a tape: every screen of the moves, a third move and a third ring in place of another, arrows out of the quiver, armour thrown as worn and a dagger put down from the hand.
- Saved games of before are not taken up (save version 0.159.0); `saves/before-instead` keeps one. The screens have new buttons, so `tests/screens.txt` is written anew; 24 unwatched games play the same as before.

## 0.158.0 (2026-12-20)

- A script can ask where a key is: `screen.placeOf(name)` is the place of a key as the name of the key a US keyboard has there, and `screen.keyAt(place)` the key the player's keyboard has at a place. A game binds its keys by place (w, a, s and d are beside each other on every keyboard) and shows the key that is there. The keyboard is on the tape of a proof (`keys PLACE NAME...`, for a keyboard that is not laid out as a US one), so a run plays again the same on another keyboard.
- Avernus: every press goes one way (`bindings.nox`, the Command pattern). A key, a button of a controller and a button of the mouse are a press; by where it comes (the map, a screen, aiming, a replay) the layout says which command it is, and `main.nox` hears only commands. A button of the screen is its command itself. A device has one press for a command, and no press is for two commands that may meet; the layouts are data (`bindings.DEFAULTS`), and the hints, the help and the sidebar are written from them. `ui.PAD`, `ui.PAD_SHOWN`, the keys in `ui.COMMANDS`, and the tables of directions and of keys in `main.nox` are gone.
- Avernus: the keys as they come are new: `w` `a` `s` `d` walk, `q` `e` `z` `c` around them go aslant, `x` waits; explore is space, rest `r`, the moves `f`, the stairs `g`, yourself `h`, auto `p`, what you know `k`, help F1. The arrows, the number pad and `hjkl` no longer walk. In a list, left and right turn the pages; while aiming, only enter throws. In a replay that is over, pause leaves it.
- Avernus: "keys and buttons" in the menu lists every command with what is pressed for it on what the game is played with. A line chosen takes the next press of any device; a press that was another command's changes places with it, and the last line brings the layout back as it came. Not taken, with the reason said: a key held with shift, ctrl or alt (shift and a step runs), a stick, and in a screen the letters and digits, which are the lines'. The changes are kept with the other choices (`settings.nox`).
- The monkey presses the new keys, so `tests/screens.txt` is written anew. What it no longer comes by is played on purpose: `games/avernus/proofs/inputs.proof` is a tape of keys, clicks, taps and a controller's buttons through every screen (a seed typed, a key taken and given back, a replay), and a test walks the hero into what stands in a step's way. 24 unwatched games play the same as before.

## 0.157.0 (2026-12-20)

- Avernus: the log keeps what was said, not its words. A line of the log is the path of its text and its values (`texts.line`); `texts.say` puts it into words when it is read, so a game reads in the language it is read in, the log of a saved game and the list of games gone by too. A name among the values is a line as well: an actor says what it is called (`named()`: the breed it seems, with "the"), an item its name as the lines it is made of (`Item.named(lore)`; `Item.name` is that in words), a kind of the content the path of its name (`texts.name(entry)`, `texts.word(entry, field)`: `texts.dress` tells an entry where its words are). A form of the language is asked for by name (`texts.a`, `texts.the`, `texts.many`, `texts.does`), and a `{Name}` with a capital in a text is the value `name` as it begins a sentence. Actors keep no names and no verbs of their blows, and `Game.named` is gone: nothing is renamed when the language changes. The tone of a line that names no kind is that of its English text (`texts.tone`). What killed the hero is a line (`Game.killedBy`, `Game.cause`), and the numbers of the games ever ended count the causes by the path of their text (`causes`; the old tally `killers`, kept in words, is let go). A test plays three games and fails on any word a line carries that the language did not give it.
- Avernus: fixed: a weapon of slaying or armour of immunity named its breed by the breed's key and looked for the breed by its name, so for the thirteen breeds whose name is not their key ("goblin archer", "cave troll", "electric eel", ...) it was called wrong ("archer slaying") and did nothing. The end of a game says "an eel", not "a eel".
- Saved games of before are not taken up (save version 0.157.0); `saves/before-lines` keeps one. Every frame of the checks' runs is the same as before, and 24 unwatched games play the same.

## 0.156.0 (2026-12-20)

- Avernus: what cannot be done is refused by the rules, with the reason, and no longer by `main.nox` before it asks. A thing in use that is thrown, arrows already in the quiver that are used again, and a throw or a staff aimed at the hero's own cell (`Game.nowhere`) fail as any action fails, with their line; so every input hears the same, the game in words too. `main.nox` sends the command and says nothing of its own there: a thing in use can be aimed with now, and the throw is refused. Its lines left are the harm warned of before a step (the percept's line), "nothing to do here", and those of the moves screen, which go with that screen's turn. The rules' part changes no game (24 unwatched games the same, and the frames the same under the old input); the monkey's runs differ where it throws what it wears, so `tests/screens.txt` is written anew.

## 0.155.0 (2026-12-20)

- Avernus: the game says every line of the log by the path of its text and the values that go into it, never in words made where it is said. `Game.say`, `mention`, `cheer` and `note` take a path and values; a line handed on (why an action fails, what stands in the way of an autopilot, a harm warned of) is a `texts.line(path, values)`, and `texts.chain` puts lines after one another in one breath (a ring put on and known at once). `Game.put` is the one place that makes the words of a line. The 36 reasons of `turn.fail` and the lines of blows (`Game.tell`) go the same way; the moods' and the conditions' own lines are named by their paths. `tools/texts.py` checks these calls as it checks `texts.fill`. The log reads the same word for word: every frame of the checks' runs is the same as before.

## 0.154.0 (2026-12-20)

- Avernus: a game as it is played is one thing, `session.nox` (the Facade pattern). Its `Session` holds the game, what the hero knows of it (the world), the commands it takes, and its life: begun, taken up again from what was saved, watched again, sought in, gone back in, and stepped on by a frame (`advance`). `main.nox` has one and asks it; it no longer imports `play`, `percept` or `events`, and `tools/layers.py` holds it to that (two imports are left as debts, for the moves screen). The test of the game in words plays through a session too, where it had a copy of what `main.nox` did. The world is told only of the session's own game. `saver.start()` reads the developer's start file; `ui.replayBar` takes the pace with the rest of the replay. Every frame of the checks' runs is the same as before.

## 0.153.0 (2026-12-20)

- Avernus: the interface reads nothing of the game. `ui.nox` imported `items`, `moves` and `deeds` for names; the world says them now: `facts.kinds` (every kind of thing to learn of: key, name, known, about; `facts.learned` is gone), the moves with their names, what they do and how often one has to be seen (`facts.moves`, with `places`), the deeds of an ended game by name, and `saver.deeds()` lists every deed with whether it was ever done. `tools/layers.py` holds `ui.nox` to the rule of the readers. `view.nox` no longer imports `ui.nox`: whoever lays the screen out hands it the frame (`view.fit`). What is heard near the hero is the hero's hearing: `facts.near` (steps to the nearest fire and deep water) in `percept.nox`, and `sounds.near(world)` makes the layers of it; `main.nox` no longer walks the level for it. `facts.place` says what the place sounds like and whether the hero stands on the stairs. Every frame of the checks' runs is the same as before.

## 0.152.0 (2026-12-20)

- Avernus: the player's choices are kept in one place. `settings.nox` holds the layout, the size of the cells, the sound, the music and the language in one file of the store, `avernus.settings`; the five files they were in before are taken over the first time and removed. `main.nox` asks `settings.get` and `settings.set` and knows of no file for them.

## 0.151.0 (2026-12-20)

- Avernus: what the pointer says of a cell, the warning before a step into known harm and the way a click would take are questions to the hero's knowledge: `Percept.describe(game, x, y)`, `Percept.harm(game, x, y)` and `Percept.way(game, x, y)` in `percept.nox`, with tests of their own. `main.nox` asks them and no longer reads the level for them, nor imports `terrain`. Every frame of the checks' runs and of two longer ones is the same as before.

## 0.150.0 (2026-12-20)

- Avernus: what sets the hero to act by itself is a command too. `play.COMMANDS` has `explore`, `auto`, `recover` (rest until healed), `run dx dy`, `travel x y` (by the way the hero knows; a step at a time with an enemy in sight), `stairs` (down them, or to them), `fight x y` (the creature in sight there) and `stop`; `play.PILOTS` says what each does, and `Game.obey(name, values)` takes any command. These are not recorded: the steps they lead to are, so a saved game is as it was. `main.nox` sends them as it sends a step, and no longer imports `autopilot`; whom the hero can fight and whether it stands on the stairs it reads from the world. The game in words has them with no change of its own (`explore`, `travel 12 4`, `run e`). Every frame of the checks' runs and of five longer ones is the same as before.

## 0.149.0 (2026-12-20)

- Avernus: the rules know nothing of the interface. `play.nox` imported `ui.nox` for one thing, the letter of a thing's place in the pack in "You now have a potion (c)." Now the line keeps `{place}` where it names the place and says which it is (`Log.note(text, kind, place)`, `Game.placed`; the event `says` and the world's `facts.said` carry it), and whoever shows the line calls the place its own way: the interface by its letter, as before, the game in words by its number, as its lines name it (`use 2`). The tables of `ui.nox` are no longer among the game's static data (`play.TABLES`): a game holds nothing of theirs. With that `tools/layers.py` has no debt left: no module of the rules imports one of the outputs. Every frame of the checks' runs and of four longer ones is the same as before; 24 unwatched games count the same.

## 0.148.0 (2026-12-20)

- Avernus: the sheets, the moves, the messages and the end read the game's world, not the game. The world says what the game has told the hero (`facts.said`), the hero's sheet (`facts.sheet`: what it fights with and wears, its strength, its noise, its turns), its moves (`facts.moves`: those in use, those known with the turns until each is ready, those seen made), of the place whether the stairs are known and how many traps are found, of each creature in sight what it is about (`about`), and how the game ended once it has (`facts.end`). `ui.sheet`, `ui.moves`, `ui.messages`, `ui.latest` and `ui.ending` take the world; a sheet names whose it is by `"hero"` or by the creature's place among those in sight; `ui.replayBar` is given where the replay is, and `ui.pause` nothing of the game. Of the game `ui.nox` reads no more. Every frame of the checks' runs and of six longer ones is the same as before, and a run takes as long.

## 0.147.0 (2026-12-20)

- Avernus: the pack's screens read the game's world, not the game. The world says what the hero carries, in the order of the pack (`facts.pack`: of each thing its name, how it is in use, what it is, how it stands against what is in its place, what the pack calls using it, what a use asks first and what it works on by itself), how heavy it is (`facts.load`) and which kinds the hero has learned (`facts.learned`). `ui.pack`, `ui.known` and `ui.aiming` take the world, and the screens of `main.nox` name a thing by its place in the pack (`menu.slot`), as a command does: `main.nox` reads no item of the game. Every frame of the checks' runs and of six longer ones is the same as before, and a run takes as long. `tools/sizes.nox` imports `items` itself, as `main.nox` no longer does.

## 0.146.0 (2026-12-20)

- Avernus: the sidebar reads the game's world, not the game. The world says where the hero is (`facts.place`: the depth of how many, the mood and the style of the place), the hero as it is (`facts.self`: its health, what is on it, whether it is burdened, the autopilot at work) and of each creature in sight its health as it shows, whether it flees and what is on it; `ui.parts` takes the world. The name of a creature in the world is its plain one ("goblin"). `Monster.shownHealth` is the one place that scales the health of a guise. Every frame of the checks' runs and of six longer ones is the same as before.

## 0.145.0 (2026-12-20)

- Avernus: the game can be played in words. `prose.nox` is a view with no picture and an input with no keys: it reads the game's world alone (`tools/layers.py` checks that it imports nothing of the rules), gives what was said since it last asked (`heard`), where the hero is and what it knows of around it in sentences (`look`), the commands open now (`offers`), and asks a command written as a line (`ask`: `walk e`, `rest`, `throw 2 12 4`, `use 2 at 12 4`, `use 2 on 3`), answering in a sentence why a line was not taken. It is no way to play yet: `prose_test.nox` plays in it, to prove that the world says all of the game (a line does what its action does, every command of the game has its line, a game of 300 lines plays the same twice and all its log was heard).
- For that, what the game tells the hero is told as it is said: every line of the log goes through `Game.note(text, kind)` (`say`, `mention`, `cheer`), which also tells the event `says`. `Log.add` is gone (`log.tone(text)` gives the kind of a plain line). The things of the world have a `name`, as the hero knows them. Every frame of the checks' runs is the same as before.

## 0.144.0 (2026-12-20)

- Avernus: keeping the game is an output of it, as showing and sounding it are. The new `saver.nox` hears what happens (`saves`, `kept`, `ends`, `deed`, `death`, `win`) and writes the files of the store, and reads them for `main.nox` (`saved`, `snapshot`, `past`, `gone`, `archive`, `forget`, `deeds`, `record`). `play.nox` and `deeds.nox` know of no file and import no `store` (the last two such debts in `tools/layers.py`); `play.past`, `play.archive`, `deeds.kept` and `deeds.record` are the saver's, and `ui.deedsScreen` is given what it lists. The files are the same byte for byte: four long runs leave the same store and show the same frames, and 24 unwatched games count the same.

- Avernus: what the player asks of the hero is a command sent through the game's world. `play.COMMANDS` names the commands and what each takes (`walk`, `rest`, `search`, `descend`, `open`, `drop`, `throw`, `use`, `move`, `slot`): the form a saved game has had its actions in all along, so a saved game, a replay and an input now speak the same (`play.order` makes the action of a command, `play.commandOf` the command of an action, `hero->obey(name, values)` takes one). `main.nox` describes them to the world, says with every frame whether they are open (while the game is the player's to play), sends what a key, a click or a button asks, and has the game take them at its next update; it makes no action itself. Eight long runs show the same frames and leave the same store as before, and the saves are as they were.

## 0.143.0 (2026-12-20)

- Avernus: what is heard comes from the game's world too. `sounds.hear` listens to the world's events and plays the sound of each that has one, unless it is of someone the hero does not know of; `Game.sound` is gone, and `events.nox` and `play.nox` import no `sounds` (two debts less in `tools/layers.py`). Nothing is told to the world while a saved game is taken up again, so its sights no longer play unseen then. The view and the sights have a chance of their own for the flames and the drops: they took the game's (`game.sparks`), which also picks the shapes a hero who sees things sees, so a game looked at was not quite the game unseen. The screens of the checks and the shares of lines run (`tests/screens.txt`, `tests/coverage.txt`) are written anew for that: the monkey's keys meet the game at other moments. 24 unwatched games count the same.

- Nox 0.101.2: the profiler no longer writes into freed memory when its table of places grows while it looks at the stack. Runs that count the lines run (`LUCERNA_COVERAGE`) crashed of it now and then.

## 0.142.0 (2026-12-20)

- The turn loop keeps time and draws nothing. The effects (`Flash`, `Missile`, `Curtain`) are in the new `stage` module ([docs/stage.md](docs/stage.md)), played by a `stage.Stage` (`show`, `update`, `draw(place)`, `busy`, `clear`). A loop waits while it is held: `loop.held` says whether, `loop.waited(seconds)` is called while it does. `loop->show`, `loop->draw`, `loop.place` and `turn.Flash`, `turn.Missile`, `turn.Curtain` are gone: make a stage and give the loop its `busy` and `update` (see [docs/turn.md](docs/turn.md#the-hold)).

- Avernus: what happens goes through the game's world too. `percept.nox` tells each event to the world with what the hero knows of it (`Percept.tell`): an item by what it seems, the actor only if it is the hero or a creature in sight, in the shape it has. `sights.nox` hears the world's events and reads the world only (`tools/layers.py` checks that it imports nothing of the rules), plays its effects on a stage of its own and holds the world while they play; the camera follows the hero of the world (`view.camera(world)`). A copy of a game no longer holds the effects playing. Three things show otherwise, as what the hero knows has it: a creature that is elsewhere at once out of sight leaves no trail to where it went, the mark of a condition shows over the hero where it does not see its own cell either, and what dies sheds drops in the colour of the shape it had. Every frame of the checks' runs is the same as before, and of 17 longer runs all but one, which differs by the last two alone; 24 unwatched games count the same. Saves are of version "0.142.0", as the turn loop has other fields (the old one is kept as `saves/before-stage`).

## 0.141.0 (2026-12-20)

- Avernus: the view draws the game's world, not the game. `percept.nox` says to a world (`lib/world.nox`) what the hero knows: the tiles of the cells known, the traps found, what lies there to be seen, what is in sight and the blood, fire and gas seen there, the light, the things seen on the floor by what they seem, the creatures in sight or felt from afar by the shape they have, and the hero. `view.nox` reads that and `looks.nox` only, and imports no module of the rules (`tools/layers.py` fails if it does); where the camera is still comes from the hero. The world is made anew only when the game changed: a turn, a round, a new look, another game. Every frame of the checks' runs is the same as before, and a run takes as long. 24 unwatched games count the same. `percept_test.nox` checks that the world tells nothing the hero does not know. Saves are of version "0.141.0", as the turn loop has a field more (the old one is kept as `saves/before-acts`).

- `world`: `lay(name, field)` gives a layer whole. `turn`: `loop.acts` counts the actions performed.

## 0.140.0 (2026-12-20)

- The `world` module (`lib/world.nox`, [docs/world.md](docs/world.md)): what a game says of itself to whatever shows it, and what those who play it say back. A world has the state (layers of cells in `rl` fields, names kept as numbers, the things on the cells, facts; `changes` counts each time it is made anew), the events (`tell`, `listen`, `deliver`, and `hold` for an output that needs the game to wait) and the commands (`describe`, `open`, `send`, `take`). It knows no game, and all it holds is plain data, so it has a `hash` and can be written as `json`. No game uses it yet; Avernus's view, sights and sounds will read it in place of the game.

- Nox 0.101.1: `serial.decode` refuses an object whose fields are not those its class has now. Such an object made later reads of a field give a neighbouring one, in objects that had nothing to do with it (seen in Avernus after a field of the game was taken away with no new save version).

## 0.139.0 (2026-12-20)

- Avernus: the camera is the view's, not the game's. Which part of the level shows is worked out from where the hero is whenever it is asked (`view.camera`, `view.shown`, `view.onLevel`), so the game keeps no camera, knows no layout of the screen (`play.nox` no longer reads `ui.FRAME`) and tells the turn loop no place for its effects: `main.nox` does, as it draws. Every frame of the checks' runs is the same as before, and so are 24 unwatched games. Saves are of version "0.139.0", as a game has a field less (the old one is kept as `saves/before-camera`).

## 0.138.0 (2026-12-20)

- Avernus: how a thing looks is no longer said with what it is. The signs and colours of the tiles, the decor, the traps, the gases, the breeds, the conditions and the items are in `looks.nox`, the tile view's own file, each by the thing's name (a tile's key, a breed's `key`, a kind's, a condition's); `level.nox`, `monsters.nox`, `items.nox`, `stats.nox` and `terrain.nox` keep the names and the rules only. `ui.itemLook` and the like are `looks.item`, `looks.breed`, `looks.hero`, `looks.trap`; the flame and the gas over a cell are drawn by `view.nox` (`terrain.look` is gone). What a potion, a ring, a staff or a wand seems made of is a name in the game (`Lore.looks`), its colour in `looks.SEEMS`. Whether blood stays on a tile is a rule of its own now (`awash`), not read off its ground colour. `looks_test.nox` fails when a thing of the content has no look, or a look no thing. What happens says what it is of, not how it shows: a thing in flight is a bolt (its key) or an item, cells that light up are a bolt's, an item's or a flash by name (`hurt`, `hit`, `current`), and the hero takes up an item; `sights.nox` finds the sign and the colour (`looks.flight`, `looks.flash`). The colours of the lights are in `lights.nox`, by the name of what gives each; a tile's `light` is how far it shines. So `items.nox`, `level.nox`, `monsters.nox`, `stats.nox`, `terrain.nox` and `play.nox` import no `palette` any more, and `tools/layers.py` (run by the checks) fails when a module of the game imports one of its outputs; the imports that still do are listed there as debts, each with the step that ends it. Every frame of the checks' runs is the same as before, and so are 24 unwatched games. Saves are of version "0.138.0", as a copy of a game no longer points at colours (the old one is kept as `saves/before-looks`).

- The Android monkey of the checks (`tests/android_monkey.sh`) starts the app again, up to three times, when an emulator just started dropped the start (seen once on master: the first seed never began, the second played through); what `am start` said is kept beside the run's log.

## 0.137.1 (2026-12-20)

- Avernus: what the hero sets out with is data of the rules (`rules.hero.starts`, a dagger and leather armour as before), in the form a breed's `starts` has in `monsters.nox`, and one function outfits both (`Game.outfit`). A thing goes to its place by one rule whether it is picked up or set out with (`Game.ready`: the hand, the body, what one shoots with, the quiver). Games play the same (24 unwatched games counted the same as before).

## 0.137.0 (2026-12-20)

- Avernus: the messages screen (`m`) shows every message the log keeps, newest first, in pages turned like those of every other screen (`ui.box`); it showed only as many as fitted before. How many the log keeps is a number of the rules (`rules.pace.messages`, 100 as before). The log is the game's own now (`log.nox`): the game keeps the lines and the interface draws them (`ui.latest`, `ui.messages`), so the rules no longer make a thing of the interface to keep their messages in. Games play the same (24 unwatched games counted the same as before); the screens of the checks are written anew for the new messages screen. Saves are of version "0.137.0", as a copy of a game names the log's class by its module (the old one is kept as `saves/before-log`).

## 0.136.1 (2026-12-20)

- Sounds no longer stay off for good when there was no device to play them on at the first sound (seen on a phone started muted: no sound later either, whatever the game's switch said). The device is asked for again about once a second, and a loop asked for meanwhile is kept and plays once the device is there. What was wrong is said once on stderr. `tests/audio_test.cpp` checks it with a driver that is not there, then one that is.

## 0.136.0 (2026-12-19)

- Nox 0.101.0: `**` and the `math` functions are Nox's own, so a game that uses them plays out the same bits on Linux, Windows, macOS and Android, not only the same rules. Avernus's checks show the same screens as before.

## 0.135.1 (2026-12-19)

- Avernus sights: a sign about someone ("!" when a monster notices, "‼" when a condition comes over it, the "!" of a howl, a trap's "^" under whoever set it off) shows on the cell above it, so it no longer hides the one it is about. What the hero takes up rises above it for a moment in its own sign and colour (the `pickup` event carries `glyph` and `color`). Only to be seen: games are the same.

## 0.135.0 (2026-12-18)

- `tests/screens.txt` keeps what the checks' monkey seeds showed, and the checks fail where a seed shows otherwise: a change that makes the game play or look otherwise writes the new numbers in the same commit, so the history says which changes did (docs/proofs.md, "As it played").

## 0.134.0 (2026-12-18)

- `tests/mutate.nox` changes only lines the tests run (it counts them first), and says how many changes it left out on the others; changes there would only say what the coverage says. Of the first 49 changes on Avernus, 17 were caught: new tests (`items_test.nox`: what goes on, what is thrown, an item's prefix; the height of a box in `ui_test.nox`) catch four of those that were not.
- Avernus is played by chance on Android too: the checks of every change start the app on an emulator with a seed (`--el monkey SEED --ei frames N`, see docs/proofs.md) and play seeds 1 and 2 (`tests/android_monkey.sh`); on Android what the program writes to its output goes to the system's log. `-Pabi` and `-Pdebuggable` build the app for one processor, with its files open to adb for the proof of a failure.

## 0.133.0 (2026-12-18)

- A game can tell its monkey what a player could do now: `monkey` of `screen.run` gives key names and `[x, y]` cells to click, and half of what `lucerna --monkey` does is one of those; while the game offers nothing (it is busy) the monkey does a quarter as much (docs/proofs.md).
- Avernus offers the buttons and lines of the screen and, on the map, a step every way and every command; nothing while the hero walks on its own or a saved game is played again. Its monkey now gets down the levels: the lines run by the tests and three seeds rose from 82.6% to 85.9% (`tests/coverage.txt` written anew; monsters.nox and view.nox ran a little less, most files more).
- What the game-aware monkey found at once: a way found by `rl` (Dijkstra, A*) could differ on macOS and Android, whose standard library orders entries of the same cost in its heap otherwise than Linux's and Windows's; of two the same, the lower cell now comes first everywhere. Avernus's saves are of version "0.133.0", as one of before may go another way now (its old one is kept as `saves/before-ties`).

## 0.132.0 (2026-12-18)

- `lucerna check` also checks the game's tests (`*_test.nox` beside its main script), and tells what a module of the game exports that no script, test or tool uses (docs/building.md). A module that only returns a table (`palette.nox`), or that a script hands on as a value, is read as a whole.
- Avernus: what it found is exported no more (32 names: the classes of actions and moves only made in their own module, tiles, `play.Played`, `ui.buttons` and others). `play.TABLES` names the game's static data, no longer found by walking the modules; a test finds a table left out. `tools/sizes.nox` imports `ui` itself, so its use is seen.

## 0.131.0 (2026-12-18)

- A game's folder `saves` holds saved games kept for the tests, one folder each: ctest starts the game from a fresh copy of each and plays 400 frames, so a save of an older version, or a broken one, is taken up or turned down, never a failure (docs/proofs.md). Avernus keeps four: of this version, from before its tables were written by name, of another version, and broken. `lucerna pack` leaves the folder out.

## 0.130.0 (2026-12-18)

- Nox 0.100.0: `serial` finds a class by its module (`play.Game`), so a game no longer lists its classes; Avernus drops `play.classes()` and `tools/classes.py`, and the autopilot's resting is `autopilot.Rest`, no longer named apart from `actions.Rest`.
- Avernus: the game's static data (each module's tables in capitals and what they hold, `play.KNOWN`) is held by a snapshot as itself, not copied: `clone` shares it and `serial` writes it by name, so a loaded monster points at its breed itself and keeps up with changes of the game's numbers. A snapshot saved before is not read (the game is played again from its actions, as before). The round-trip test requires the very same tables, and a new test that a game leaves the static data as it was.

## 0.129.0 (2026-12-18)

- Put away (on a phone, for another app, which may end it without a word), the program asks the game to keep what it must: the script's `close` is called, and the game goes on when it comes back, without the time it was away in a frame. A tape line `away` says it, and the monkey puts the program away now and then.
- A run for a test ends by saying what it showed (`lucerna: 6000 frames, screens 793e1128fa47297d`), every frame's screen carried into one number; `tests/monkey.sh` keeps it for each seed in `OUT/screens.txt`. The checks play seeds 1 to 3 on Linux, Windows and macOS, and seed 1 with the sanitizers, and fail when a seed showed otherwise on one of them.
- What the checks of the same seeds found at once: the monkey's drag rolled its end point in an order the compiler picks (GCC one way, Clang the other), so its games went another way on macOS; it rolls one number after the other now. And the engine and Nox are built so that no compiler fuses a multiplication and an addition into one rounding (Clang does where the processor can: phones, Apple's computers), which would give other numbers there.
- A proof whose run of frames ended in `\r` before its count (`frame 7\r x1`) was not written back as it was read (found by the fuzzer).
- Avernus: drops of blood fly off in a way picked as a point in a circle, not by an angle's sine and cosine, which macOS works out a little otherwise than Linux and Windows (the check of the same seeds found a drop landing on another cell there). Square roots are the same everywhere.
- `--screens FILE` writes what a run showed frame by frame (the number after each frame, the screen's text and colours whenever it changed), so the check shows where two systems parted.
- Nox 0.99.0: a class inherits only from `Name` or `module.Name`, a module is closed (what it gives out cannot be changed), the name an `import` gives is a constant, and `lucerna check` reports a call with the wrong number of arguments.

## 0.128.1 (2026-12-18)

- Avernus: the title takes taps and keys while the saved game is played again behind it (they were all lost until it was done, so `continue` seemed hard to press); the way under the pointer is not drawn in the finger's layout, where a tap is already on its way and a swipe is a step.

## 0.128.0 (2026-12-18)

- `LUCERNA_SANITIZE`: the engine and Nox built with AddressSanitizer and UndefinedBehaviorSanitizer. The checks of every change run the tests and a game played by chance so, and look at the engine's C++ with clang-tidy (`.clang-tidy`, every warning an error).
- `tests/mutate.nox`: mutation testing of a game, one operator of its code changed at a time against its tests; each day forty minutes of it, reported in the run's summary.
- Fuzzers (`LUCERNA_FUZZ`, `tests/fuzz`): packages, proofs and the pictures of fonts, sheets and tiles fed made-up bytes by libFuzzer, a minute each on every change, twenty each day. What they found in their first minutes, fixed:
  - A package whose file says it is gigabytes long (more than its packed bytes can make) asked for that memory; such a file is not read now.
  - A proof whose run of frames says it is a billion long asked for the memory of it; a tape is at most about 10 hours of frames.
  - A proof was not always written back as it was read: a line that ended with two `\r`, a line of frames with more than its count after it.
  - miniz made a pointer past the end of a package in memory (undefined, though nothing was read through it).

## 0.127.0 (2026-12-18)

- A proof holds Nox's report of its error (`report` line; Nox 0.96.0's `nox_set_report`): the function the error was raised in and every one that called it, with the values of their variables then, for a failure that does not play the same way again.
- A crash of the program (a signal: a bug in C++ or C) ends the black box with an error that names it and the lines the scripts were at (`nox_where`). The next time the game starts, it shows that error on the error screen, whose Save the proof saves the box: a crash on a phone leaves a proof that can be taken off it.
- Nox 0.96.0 (also `nox -r`, `nox -R` and the crash lines of the `nox` command).

## 0.126.0 (2026-12-18)

- `LUCERNA_COVERAGE=FILE`: every run of the program (games, `--test`, proofs, the monkey) adds the lines its scripts ran to one file. `tests/coverage.nox` (run with Nox) adds them up for each file of the engine's library and the games and holds each to the least share of its lines in `tests/coverage.txt`; a fall of more than half a point fails. CI runs the tests and the monkey's seeds 1-3 with it and shows the shares in the summary. Today: 82.6% of 6638 lines.
- Avernus: tests for the files that ran least: `runics_test.nox` (every runic, 30% to 98%), `effects_test.nox` (the effects of items, 46% to 99%), `moves_test.nox` (learning by watching, slots, cooldowns, lunges, 50% to 63%).
- `tests/monkey.sh` plays so many runs, or so many seconds (`3600s`): `tests/monkey.sh LUCERNA GAME OUT FIRST HOWMANY [FRAMES]`. Every change plays seeds 1-3 (the same lines each time), the daily run an hour.

## 0.125.0 (2026-12-18)

- A run that checks a game (`--frames`, `--proof`, `--monkey`) fails on drawing that is likely a mistake: anything written off the grid, and text over text of the same picture with no background of its own (`core/overdraw.hpp`, an error of kind `"screen"` at the line that drew it). What Avernus's `tools/sizes.py` did by rewriting the game's drawing through `probe.nox` the engine now does for every game; `probe.nox` is gone and `sizes.py` only lays the screens out.
- The monkey now and then shows the grid on a display of another size, density and kind, so the game is laid out anew and checked on more grids.
- `turn` effects (`Flash`, `Missile`, `Curtain`) are drawn through `loop.place`, a `fun(x, y)` from a cell of the level to the screen (nil when not shown), so an effect stays where it belongs while the view moves or the grid is laid out anew; `draw(place)` is an effect's own. Without it the cells are screen cells, as before.
- Avernus, found by the monkey: a sight drawn when the grid was laid out anew, or outside the view (a flash, drops, a missile), was drawn over the side panel or off the grid, and so were the way to the pointer and the aim. `Game.shown(x, y)` (instead of `onScreen`) is the screen cell of a level cell or nil; the sights keep level cells, and `loop.place` puts them on the screen.

## 0.124.0 (2026-12-18)

- `lucerna GAME --monkey SEED` plays a game by chance: keys games commonly read and the pointer on cells of the grid, about one thing in four frames of 1/60 s, as fast as it can; the same seed is the same run. It is recorded like any run, so where it fails it stops with status 1 and leaves its proof. `tests/monkey.sh` plays seed after seed for so many seconds and gathers the proofs.
- CI plays Avernus so for three minutes on every change (seeds 1 on) and for an hour each day (a new daily run of the linux job); the proofs of failed runs are an artifact.
- Avernus, found by the monkey: a creature a machine put on its site stood, now and then, where a chest or a statue came after it. What is strewn (`Level.strew(dice, taken)`) and the tiles of a later machine keep off the cells of creatures already there. Test `testNoOneStandsWhereALaterThingCame`.
- The invariants say that anyone may be in deep water (the hero wades in, others are hurled there; all swim or drown) and only one that floats over a chasm, and which tile a misplaced creature stands on.
- Avernus: every step of a game checks its invariants (`Game.step`), played, watched, restored or tested, not only the games played unwatched, so a broken rule fails where it broke and leaves a proof.

## 0.123.0 (2026-12-18)

- Proofs ([docs/proofs.md](docs/proofs.md)): the engine writes down everything a game is given (window size, keys, pointer, F5, frame times) with the game's files as the run began and the seed of unseeded `rl.rng()`, into `.box` in the store, removed when the game quits. A failure keeps it as a proof in `.proofs` (the last ten); a program that stopped without quitting leaves `<game>-before.proof` the next time.
- The error screen has buttons a finger can press: Load again (F5), Save the proof (S; the system's save dialog, on Android the phone's files), Quit (Esc), and says where its proof is kept.
- `lucerna GAME --replay PROOF` plays a proof again in the window, then the game goes on; `--proof PROOF` plays it at once and quits, status 1 if it fails. Both play in a store of their own, made from the proof's files.
- ctest plays each `games/*/proofs/*.proof` (and `tests/*/proofs/`) with `--proof`: a proof put there is a test that the failure is gone. `lucerna pack` leaves the folder out.
- A frame's time is given to the game rounded to a ten-thousandth of a second, as the tape keeps it, so a run and its replay see the same numbers. `rl.rng()` without a seed draws its seed from one stream for each run (SplitMix64).
- The core tests read their `.keys` files through the same tape lines.

## 0.122.2 (2026-12-18)

- Avernus: a continued game loads its saved snapshot again. Since 0.99.45 the list of classes a snapshot may hold had two named `Actor` (the engine's `turn.Actor` and `stats.Actor`, built on it); its assert failed inside the load's `try`, so every continued game was played again from its start. `play.classes()` (moved from main.nox) takes the engine's classes first and lets a class of the game take the name of the one it builds on.
- New `invariants.nox`: what must hold between two steps (the hero dead only when the game is over; everyone alive on the level, where it may be by how it goes, one to a cell but under water; hp at most the most; every monster listed once; every item in one place; a game played again has its actions). Games played unwatched (sim.nox, measure.py) check it after every step.
- New `roundtrip_test.nox`: a game played straight through equals the same game played again from its actions, gone on with from a snapshot, and from a snapshot written out and read in, compared by everything they hold; and the checks find a broken game.
- `tools/sizes.nox` imports what it uses itself.

## 0.122.1 (2026-12-18)

- Avernus replays: a jump in the replay of a game that had been saved and continued failed (`field 'replay' is nil` in the replay bar). The snapshot it went back to was taken while the saved game was restored, and kept that mode: the replay restored itself ("Restoring" over it), then dropped its actions. `play.fromSnapshot` (moved from main.nox) now makes a game that is neither restored nor watched nor seeking; the caller says how it goes on. Test `testAGameFromASnapshotIsNotRestoredNorWatched`.
- A replay that stops fitting the game no longer loses its actions either: it ends where it stops, and says so (`message.game.replayCut`); a restored game is cut the same way. Test `testAReplayThatDoesNotFitEndsWhereItStops`.
- The replay bar says what it counts: `step 120 of 840  depth 2  turn 310  paused`, and the hand layout's buttons are `step +` and `step -`, like `level +` and `level -`.
- A step back or on (from a snapshot, at most 500 actions) is played in one frame; a longer jump (a level, a click on the bar) and restoring a saved game show how far they have got instead of a map that jumps about. "A replay of your game." is said once, not at every step back.

## 0.122.0 (2026-12-18)

- Avernus: creatures that fly or swim for good. A breed's `innate` conditions are its own until something puts them out (turns nil): the eels and the marsh troll are gilled (`swims` is gone), the bloats float, and a new bat floats and flits about by the confused stumble rule (caves, depth 2). A negated eel comes up and stays up; a negated or weighed-down flier over a chasm falls (`Game.ground`, one rule for every end of floating).
- New condition `weighted`, against `floating`: slower, nothing hurls or drags it, the hero will not wade in, and in deep water it sinks (drowning). Given by a new potion of heaviness (thrown, it brings fliers down) and a new herb of the shores, the leadroot, the floatcap's other half.
- Ways by how one goes (`Actor.way`: walk, swim, float): `Level.open(x, y, way)`, `Level.costOf(way)` with a new `flown` cost, `Game.toHero(way)` keeps one map per way (`toSwimmer` is gone). The autopilot floats over chasms and deep water it knows, only as far as its floating lasts (`Level.knownWay`); a step it could not finish over a chasm or water stops it at the edge (`Game.strands`), and the hero is told when it floats out.
- A step into what is under the water costs the turn (it may come up) instead of failing: a floating hero over an eel no longer kept trying forever.
- Save "0.122.0". Measure, seeds 1-160: 87 won / 73 died (54%).

## 0.121.1 (2026-12-18)

- Avernus: one job, one place (last pass of the review). `tactics.next` is the free next step of a path for the autopilot, monsters and tactics; `items.dealt` the damage of a blow, a throw and a shot; `items.purify` lifts a curse for the vault and the chest; `Game.killedBy` names the killer for the archive and the ending; `Level.floorOf` gives a room's floor to machines and monsters; `level.SIDES` the four sides. What most breeds share is said once (`USUAL` in monsters.nox) and each breed says only where it differs. `Game.burst` stays: runics cannot import terrain. The same games, message by message (seeds 1-40).

## 0.121.0 (2026-12-18)

- Avernus sights: what flies (thrown, shot, cast, lightning leaping on) is an event (`flies`) shown by sights.nox, like every other sight; `Game.fly` is gone. A game played unwatched no longer waits for it, so a seed gives another game. Save "0.121.0". Measure, seeds 1-160: 75 won / 85 died (47%).

## 0.120.3 (2026-12-17)

- Avernus code, no rule changed (the same games and messages for the same seeds): `Game.rouse` is the one rule for a noise that wakes those near and brings them to look (a howl, a bell, a barrel that breaks); `Game.told` says a key's `heard` line when the hero does not see the actor (a howl, a bell); `level.STEPS` holds the eight ways a step goes (written out five times before); every "next to each other" is `level.steps(..) <= 1`.

## 0.120.2 (2026-12-17)

- Avernus code, no rule changed (the same games for the same seeds): whether a monster sees the hero (`Game.spots`) is whether it sees the hero's cell (`Game.seesCell`), or telepathy; the line of sight to the hero's cell is the hero's own view, as it was.

## 0.120.1 (2026-12-17)

- Avernus code, no rule changed (the same games for the same seeds): the rules of the elements (scorch, singe, blaze, acid, corrode, wash, spark, conduct, discharge, touched) are functions of terrain.nox beside how fire and gas spread, no longer methods of the Game.

## 0.120.0 (2026-12-17)

- Avernus: every line that tells what someone does to the hero as "you" and to others by name goes through `Game.told` (25 more): the texts are pairs (`you`, `it`) under one key, and texts.py checks keys chosen with `if` or named by a value. The same messages, word for word.
- Avernus sights: every flash is an event (`flashes`, and `explode` with the cells it burns in), shown by sights.nox, and so is the spray of a death; none shows in a game played unwatched or while a saved game is restored. Before, a blow's or a bolt's flash paused the turns of a game the autopilot played unwatched too, and the colours of an explosion were drawn from the game's own dice. Save "0.120.0"

## 0.119.1 (2026-12-17)

- Avernus code, no rule changed (the same games for the same seeds): `level.steps` is how many steps apart two cells are and `level.around` the cells around one (29 and 21 copies of each before); `Game.release` lets out what a potion holds (gas, fire, a storm) whether it is drunk or shatters; `Game.slide` is how far whoever is hurled and whatever rolls goes.

## 0.119.0 (2026-12-17)

- Pointer: a click is the left button or a finger let go on the cell it went down on or one next to it (a finger trembles; on a phone a tap that drifted a cell was lost before); a `drag` is now one event when it is let go farther, from where it went down to where it is let go (a swipe), instead of one for every cell.
- Avernus on a phone: a swipe over the map is a step that way, as its key is (into a chasm or deep water too); a click where no known way goes (a cell not seen yet, deep water, a chasm) walks as near to it as one does, and its way shows under the pointer; the pointer and its way are gone after a key or a controller's button until the mouse moves; the pages of a screen turn with one line, "page 1 of 2, next" (left and page up still go back). No save bump.

## 0.118.0 (2026-12-17)

- `rng->weighted(weights)`: a key of a list or a map of weights, picked in proportion to them (one roll; nil if no weight is above 0).
- Avernus: every pick by frequency uses it (items, moods, styles, barrels, traps, and the breeds of a room, which were a list with each breed in it as many times as it weighs). The same odds, other rolls, so other games for a seed. Save "0.118.0"

## 0.117.3 (2026-12-17)

- Avernus code: every place a Game Programming Patterns pattern is used names it in a comment (Type Object, Flyweight, Command, Observer, State, Game Loop); no rule changed.

## 0.117.2 (2026-12-17)

- Nox 0.93.3: `lucerna --dap` starts the game whichever of launch and configurationDone the editor sends last.

## 0.117.1 (2026-12-17)

- Avernus sights: a condition that comes over someone shows "‼" on it in the condition's own colour, the first turn only (one rule for all; the gold sign of fear was the only one before); ripples ("~") ring whoever goes into or out of deep water, and an eel that goes under or comes up; a trap that goes off shows its sign; a pod that bursts throws drops in its colour (`Game.drops`, shared with the drops of a death)
- Avernus: the jolt of an electric eel strikes as a bolt does (`Game.strike`): it is seen on whom it strikes, in or out of water, and lights the grass there as lightning does. Save "0.117.1"

## 0.117.0 (2026-12-17)

- Avernus: an explosion bursts open the barrels it touches at once (swamp gas from one goes up next) and hurls whom it hurts and does not kill a step away from where it began, into a chasm, water or fire as well (`Game.drag` takes how far, `rules.terrain.blastPush`; `Game.smash` with no one to blame)
- Avernus: burning grass and wood smokes (`rules.terrain.smoke`); lightning sets dry grass alight where it lands (`Game.spark`); a gas thins out faster over water (`rules.terrain.waterFade`); dream spores flare up where fire touches them and set alight where they are (`flares` of `terrain.GASES`)
- Avernus: one that cannot swim for itself in deep water, held or confused, goes under and is hurt each turn (`rules.terrain.drown`), the hero too
- Avernus balance: eels live in 30% of the wide deep waters (60% before), the electric eel from depth 7, and a pack of monsters for every 9 rooms (8 before). Save "0.117.0"; seeds 1-160: 75 won / 85 died (64 / 96 at 0.116.0; 59 / 101 with these reactions and the old numbers)

## 0.116.1 (2026-12-17)

- Nox 0.93.2: in the editor's debug console, an expression typed while the game is stopped (`actor.hp`) shows its value; extension 0.13.1 formats `.nox` with Nox where Prettier is the default and shows a fresh profile at once.

## 0.116.0 (2026-12-17)

- Avernus: eels (from depth 3) and electric eels (from depth 6) live in deep water and never leave it (`submerges` of a breed): under the water one is not seen, no blow, throw or bolt reaches it and no gas, but lightning through the water does; it comes up to bite whoever stands at the edge, and goes under again (`Game.dive`, `actions.Dive`, `rules.monsters.dive`). Deep water of `rules.levels.eels.water` cells has one, `rules.levels.eels.chance` of the time
- Avernus: the electric eel is lightning to the touch (`touch = "shock"`): a blow it gives or takes may jolt whoever it is, armor or weapon between or not, and the jolt runs on through water (`rules.items.shock`); lightning does it no harm
- Avernus: the autopilot no longer follows a quarry into deep water, nor strikes at one under it, which could ask a failing step for ever. Save "0.116.0"; seeds 1-160: 64 won / 96 died (72 / 88 before)

## 0.115.1 (2026-12-17)

- Nox 0.93.0: the editor's debugger stops at breakpoints in `lib/*.nox` (`turn`), Step Over over `loop->update` no longer stops in the turn fiber, `lucerna check` reports an import of the top level no script uses (Avernus's `main.nox` imported `tactics`, `machines` and `effects` for nothing: gone), the formatter keeps Windows line ends.
- `nox-profile.json` and `lcov.info` (`--profile`, `--coverage`) are ignored by git; docs/building.md names `nox.testCommand` in the editor's settings.

## 0.115.0 (2026-12-17)

- Avernus: water and lightning. Whoever comes out of water is `wet` a while: fire does not catch on it, lightning strikes it half again as hard (`rules.combat.soaked`). Lightning that strikes in water runs on through it, `rules.combat.conduct` steps, and strikes everyone standing there but whom it struck already, its caster too (`Game.conduct`); its sparks are seen running outward over the water. Lightning sets off swamp gas where it strikes (`Game.spark`)
- Avernus: the potion of storms: lightning strikes where it is drunk or where it shatters, on the cell and all around, and runs on through water (`Game.discharge`). A monster does not throw lightning while it stands in water
- Avernus: steam, where fire meets water (a burning one steps into water, fire is cast over it): it scalds whoever stands in it, but those fire does not catch on, and blinds a moment (`terrain.watery` names water once for all of these)
- Avernus: deeds Conductor (strike 3 foes at once through water) and Cooling off (put out the fire on you in water three times). Save "0.115.0"; seeds 1-160: 72 won / 88 died (71 / 89 before)

## 0.114.0 (2026-12-17)

- Avernus: the fire elemental (`E`, from depth 6), the second breed with a `touch`: its fire catches on a bare hand that strikes it and on bare skin it strikes, while a weapon or armour between takes no harm (`Game.touched`); it sets alight the grass it treads. Save "0.114.0"; seeds 1-160: 71 won / 89 died (77 / 83 before)

## 0.113.0 (2026-12-17)

- Avernus: what is in use comes off as a ring does, by using it again: a weapon (the hands are bare then, the hero's own damage), armour, a bow
- Avernus: fire puts an end to things, one of a heap each turn: a scroll or meat on the floor burns up, a potion boils and bursts as if thrown there (`Game.scorch`), and one that burns now and then loses a scroll or meat of its pack (`Game.singe`, `rules.items.singe`)
- Avernus: acid, and the acid mound (from depth 5): a breed's `touch` is done to whatever touches it in a blow, given or taken (`Game.touched`). Acid eats at what is between, the weapon that strikes or the armour struck, one weaker (`Game.corrode`), or else at the skin: the condition `corroded`, which water washes off as it puts out fire (`Game.wash`). The mound leaves a cloud of acid, which does the same to whoever stands in it. Save "0.113.0"; seeds 1-160: 77 won / 83 died (94 / 66 before; the user asked for about half, rather harder)

## 0.112.0 (2026-12-17)

- Avernus: potions and scrolls of a kind stack as arrows, stones, thrown weapons and meat did (`stacks` of `items.CATEGORIES`, `items.stacks`): one heap, one line of the backpack, "3 murky potions". What is drunk, read, eaten, thrown, shot, stolen or swept away by water goes one at a time (`Game.part`); what is dropped goes as a heap. A heap weighs as many times one as are in it (`items.weightOf`); one arrow, stone or thrown weapon weighs less, so a usual bundle weighs about what it did. A wand's charges are its `charges`, as a staff's, no longer its `count`. Save "0.112.0"; seeds 1-160: 94 won / 66 died (91 / 69 before)

## 0.111.2 (2026-12-17)

- Avernus: a deed may ask for a thing more than once (`times` in `deeds.DEEDS`, counted in `noted.times`); those one deed of a kind gave too easily now ask for more: Troll slayer 5 trolls, A long arm 5 kills, Locksmith 2 locked chests, Own medicine 3 kills, Alchemist 3, Recovered 2 thieves. In the autopilot's games (seeds 41-120, Troll slayer and Locksmith 41-80): Troll slayer 55%, Recovered 54%, Alchemist 31%, Own medicine 26%, Locksmith 12%, A long arm 11%

## 0.111.1 (2026-12-17)

- Avernus: seven more deeds, for what had none: Mirror (a bolt the hero turns back kills its caster), Stormcaller (lightning that leaps to 3 or more), Overboard (a monster dragged into a chasm or deep water), Alchemist (what a thrown potion lets out kills), Unseen (a level from the third on left without being noticed), Feast (5 pieces of meat eaten) and Recovered (the thief that robbed the hero killed by it); new events `reflects`, `chains`, `hurled`, `steals`. In 120 games of the autopilot: Alchemist 100, Recovered 91, Feast 48, Stormcaller 13, Mirror 4, Overboard 2, Unseen 1

## 0.111.0 (2026-12-17)

- Avernus: five more herbs, each shorter than the potion of the same: shadewort (darkened 15 turns, in crypts), glowcap (radiant 15, a mushroom of caves and hollows), nettle (weakened 10, overgrown levels), sleepcap (a small cloud of paralysis, hollows) and the rare swiftroot (hasted 5, ruins). Mushrooms (floatcap, puffball, glowcap, sleepcap: `fungus` in `level.HERBS`) grow on bare stone, without a patch of grass. Save "0.111.0"; seeds 1-160: 91 won / 69 died
- Avernus: the autopilot puts down what weighs it down only where there is room for it (`Game.spot`, which `Game.place` uses too); a drop that found no room was asked again for ever (seed 52 hung)

## 0.110.0 (2026-12-17)

- Step Back in the editor's debugger (`lucerna --dap`): `back` of `screen.run` goes back a step between frames; Avernus plays the game again to before the hero's last action and stops there, so Continue plays it again to the same breakpoints
- `--profile` also writes the time of every line into `nox-profile.json`, which Nox's VS Code extension shows at the end of the lines
- Nox 0.92.1 (Step Back, the time of each line, the benchmarks checked in CI, `debug.break()` formatted without a space)

## 0.109.0 (2026-12-17)

- A failed script is still asked to close (`close` of `screen.run`), so a game saves what led to its error; its first error stands
- Avernus: a game that went wrong becomes a test, `tools/bug.py NAME` (`bug_NAME_test.nox` plays the saved game's actions again and fails on its error); `play.again` plays a saved game again unwatched, shared with `play_test`

## 0.108.2 (2026-12-17)

- Avernus: fire in flight burns by one rule (`Game.blaze`), the fire bolt's: grass and barrels along the way, where it ends, and a barricade or a barrel beside that. A burning thing thrown lit only grass where it landed, a fire arrow only where it ended. Save "0.108.2"; seeds 1-160: 95 won / 65 died

## 0.108.1 (2026-12-17)

- Every Nox script of the repository (the library, Avernus, the tests) is formatted as `nox -f` formats it, and ctest's `format` checks it; the build makes the nox command for it (`build/extern/nox/nox`)
- Nox 0.90.0: names coloured by what they are, parameter names before arguments and import links in the editor; every script of its own formatted, `tools/format.py`

## 0.108.0 (2026-12-17)

- `lucerna --dap`: a live console into the running game: a line typed in the editor's Debug Console runs in the game's scripts between two frames (an expression shows its value, a line ending in `;` or `}` runs as statements); its errors are shown there and the game goes on
- `lucerna --dap` debugs one test from the editor (Debug Test in VS Code's Testing view), in a VM made as `lucerna --test` makes it
- Nox 0.89.0

## 0.107.0 (2026-12-17)

- Tests in Nox, run by `lucerna --test` and by ctest (one test a file): `tests/lib/turn_test.nox` (energy and speed, waiting for orders, failed orders and actions, actions done instead, free actions, effects, the end of the last player) and Avernus's `level_test` (same seed same level, every tile known, the stairs reachable), `play_test` (same seed same game, the recorded actions play the same game again across a level, a game to try things out, healing, every item kind) and `ui_test` (the layouts of every way of playing)
- `lucerna pack` leaves out files named `*_test.nox`
- Avernus: a frame of the game is `Game.step` and a game played unwatched `play.unwatched`, shared by main.nox and the tests

## 0.106.3 (2026-12-17)

- Avernus: one blow and one flight. `Game.blow(attacker, target, how)` strikes by hand, with a thrown weapon and with a shot alike (chance, damage with runics, message, flash, sounds, what follows); `Game.fly(path, glyph, color, wait)` shows whatever flies (thrown, shot, cast, chain lightning). The one rule that differed: a runic of vulnerability now lays its wearer open to thrown and shot things too, not only to blows by hand. Save "0.106.3"

## 0.106.2 (2026-12-17)

- Avernus: one wound and one death for everyone. `stats.Actor.hurt` brings health down to nothing at the lowest and keeps the `killer`; `Game.dies` tells what follows for the hero and a monster alike (the `dies` event, what it carried falls, meat, what it was full of); a monster that lives through a blow wakes (`struck`). Paralysis is a condition that `holds` (`stats.held`). Two old faults go with it: a dead monster hit again in the same turn died again (a second burst of gas, a second chance of meat), and a mending in the same turn raised the dead. Deeds of killing count monsters only. Save "0.106.2"; seeds 1-80: 46 won / 34 died (was 41 / 39)

## 0.106.1 (2026-12-17)

- Avernus: `Game.told(actor, key, values)` (and `cheered` for good news) tells what an actor does from the texts `key.you` and `key.it`, filled with the same values; 34 lines that wrote both forms by hand use it, the one place that decides whose "you" a line is. `tools/texts.py` checks both texts of every such line. The games are the same

## 0.106.0 (2026-12-17)

- `lucerna --test FILE[:NAME]...` runs the `test...` functions of Nox scripts (Nox 0.88.0's test runner, through `TestRunner`) in VMs made as a game's, with the engine's modules and library there; the VS Code Testing view uses it when `nox.testCommand` names lucerna (see [building](docs/cli.md)). `Script::prepare` and `Script::setErrorHook` serve it. Not on Android
- Nox 0.84.0 to 0.88.0 in `lucerna --dap`: the debugger stops where an uncaught error is raised, breakpoints take conditions, hit counts and log messages, Set Value changes a variable while stopped; the editor folds code and finds declarations in every file (Ctrl+T)

## 0.105.0 (2026-12-17)

- `lucerna --dap` serves an editor's debugger (Nox 0.82.0's debug adapter, run by the engine through `DapRunner`): F5 in VS Code plays the game with its breakpoints, stack, variables, pause button and console, and the game loaded again by F5 in the window keeps them. `"runtime"` in `launch.json` names the lucerna program (see [building](docs/cli.md)). Not on Android
- Nox 0.81.0 to 0.83.0: a list, a map or an object opens in the debugger's variables, the pause button stops a running script, a step limit stops operators that call one another, and the editor offers quick fixes (an unused variable, unreachable code, a misspelt name)

## 0.104.1 (2026-12-17)

- Avernus: what befalls whom something touches has one description and one code, `Game.befall` (the Type Object pattern, after webrogue's `Item.use`): a potion, a pod of a herb, a piece of meat, a weapon's kind, a bolt, a move and a runic all say it with the same fields (`heal`, `felt`, `gives`, `turns`, `fire`). The healing of the potion, the bloodwort, the meat, the potion of life and a weapon of mercy was written five times, now once; nothing heals one who is whole. The same 80 games as before, game by game
- `tools/texts.py` knows a text group named as data (a `felt` such as `"message.herb.heal"`)

## 0.104.0 (2026-12-17)

- `turn.free()`: an action may succeed without ending its actor's turn. No energy is spent, `onAct` is not called, and the same actor is asked again at once; after `turn.FREE` (8) free actions in a row the next one costs a turn, so that no actor can stop time. See `docs/turn.md`
- Avernus: taking a move into use or out of it is free, for the hero and for monsters alike. Saves of earlier versions do not load (save version 0.104.0)

## 0.103.0 (2026-12-17)

- `lucerna --coverage FILE` writes which lines of a game's scripts ran, and how often, to FILE in LCOV's format (Nox 0.79.0's coverage), and `measure.py --coverage` adds them up over all the games of the sim into `lcov.info`, naming the real files, so an editor can mark the lines no game reached (see [building](docs/cli.md))

## 0.102.0 (2026-12-17)

- `lucerna --debug` runs the game's scripts in Nox 0.77.0's debugger: it stops at the first line, at breakpoints and at `debug.break()`, and takes its commands in the terminal (see [building](docs/cli.md))

## 0.101.0 (2026-12-16)

- `lucerna --profile` tells where the time of a game's scripts went, each time the game is dropped (Nox 0.76.0's profiler), and `measure.py --profile` does it for the first run of the sim (see [building](docs/cli.md))

## 0.100.2 (2026-12-16)

- Nox 0.75.0: the editor knows the engine's modules from their documents (help and completion on `screen.`, `store.`, `sound.`, `rl.`, ...) and finds `lib/turn.nox` as a module of the game (see [building](docs/tools.md#errors-marked-in-the-editor) for the settings)

## 0.100.1 (2026-12-16)

- Nox 0.72.1: `nox --lsp` marks errors in the editor as you type (see [building](docs/tools.md#errors-marked-in-the-editor)), and broken code with several `a, b = ...` no longer takes seconds to report

## 0.100.0 (2026-12-16)

- `lucerna check GAME` finds mistakes without running the game: a name a module does not have, a variable no one declares, a module that cannot be found, imports in a circle, a local, function or import nothing uses, code after a `return` (Nox 0.71.0, `nox_check`, with the engine's modules there). CI checks Avernus so
- F5 goes on with the game instead of starting it over: the new `close` callback of `screen.run` is called before the scripts are loaded again, and what it returns the new ones find in `screen.kept()`. It is also called when the game is left, so nothing is lost when the window is closed
- A game run from its folder is loaded again by itself when one of its scripts is saved, as with F5
- Avernus: saves when it is left or loaded again, and after F5 in the middle of a game goes on with it at once, without the title. Seven names nothing used are gone (`lucerna check`); `deeds` is imported as `_deeds` by the play, which needs it only for what it listens to

## 0.99.54 (2026-12-16)

- Nox 0.70.1: a range made from C with a NaN bound no longer reads back as another kind of value

## 0.99.53 (2026-12-16)

- Avernus: one way of turning pages, the same on every screen. The pack, the known things, the moves and the help each cut their own lists into pages, the box had another way for what was too tall (`more`), and the ending a third for its deeds. Now only the box does it (`ui.box`): a screen hands it all its lines, and what does not fit goes by pages with the same two lines (previous, next) and the same keys (left and right, page up and down, space) everywhere. The heading stays on every page, the letters of a list start from `a` on each (`ui.LETTER`, `ui.picked`)
- Avernus: a game played to its end is kept once to watch again. It was kept when it ended and again when its ending was left, so the list had it twice, the second a turn longer (`Game.finish` keeps it; `Game.save` of a game that is over does nothing). The turn that ends a game is its last: the ending and the list say the same number

## 0.99.52 (2026-12-16)

- Avernus: no screen scrolls any more. A box with more rows than the grid showed those around the line chosen, so its lines moved under the finger and the line that goes back hung off: the pack with long names, and on a phone held sideways the menu and the deeds. Now what does not fit goes on by pages, turned with a line of its own (`more (1 of 2)`, page down)
- Avernus: a line of the pack or of the known things keeps to its place: a name longer than its place is cut (`..`), so a page is as tall whatever is on it. A line to choose is as tall as the layout has it and no taller for a text of two rows
- `tools/sizes.py` fails where a screen is taller than the grid, and fills the pack with long names to try it

## 0.99.51 (2026-12-16)

- Avernus: a shrub grows in the grass only: it stood on the bare floor of a ruin too. A line of what is strewn may name the ground it stands `on`
- Avernus: a herb stands in a patch of grass of its own, thick by the stalk and ragged two steps off (`rules.levels.tuft`); a pod grows in the grass as on the bare floor. Grass burns, and so a herb goes with the fire that reaches its patch
- Saved games of an older version are not carried over (save version 0.99.51)

## 0.99.50 (2026-12-16)

- The first screen of the engine no longer writes, under the line that adds a game, the folder a package may be put into by hand

## 0.99.49 (2026-12-16)

- Avernus: three more deeds, twenty-two in all: Herbalist (a pod burst of every herb), On thin air (floating out over a chasm) and Like a fish (swimming with gills). The game tells of two more things for them: `hovers`, one that floats stepping out over a chasm or deep water, and `dives`, one with gills in deep water. Nothing changes in play

## 0.99.48 (2026-12-16)

- The icon of Lucerna is the lamp of 24 pixels again, as it was before 0.99.47, drawn now in the colours of the game: a slate lamp whose flame glows from red to gold as the title of Avernus does; around it the icon is clear, with no background. The window shows it 4 times as large again

## 0.99.47 (2026-12-16)

- Avernus: a pack of monsters for every 8 rooms of a level, where it was every 9 (`rules.levels.packs`). With the herbs the autopilot won 180 of 320 games; now it wins 164 of 320, about half, as the game is meant to be. (A hero of 35 health in place of 40 was tried and changed nothing that 160 games show: it stays 40)
- The icon of Lucerna is a lamp made of signs, as the title of Avernus is: an outline of lines filled with dots and crosses that glow from red to gold, 16 cells a side in the game's font (128 pixels; it was a drawing of 24). `art/icon.py` draws it and writes every form of it
- Saved games of an older version are not carried over (save version 0.99.47)

## 0.99.46 (2026-12-16)

- Avernus: two herbs that harm. The puffball (sign ±, in hollow moods and now and then in caves): its pod lets out a cloud of confusion gas. The hemlock (sign ¥, on overgrown levels): its pod poisons those on it and beside it for 8 turns. A line of `level.HERBS` may name a `gas` and its `volume`
- Avernus: the shrub (sign ♠, the one the bloodwort gave up): leaves in the way on overgrown levels and here and there in ruins. It does nothing but stand there, and burns
- Saved games of an older version are not carried over (save version 0.99.46)

## 0.99.45 (2026-12-16)

- Avernus: floating, a new condition (30 turns): one that floats goes over a chasm and over deep water as over the floor, and springs no trap and bursts no pod. When it ends over a chasm, down it goes, as anyone on a chasm does who does not float (`Game.acted`). One hurled over a chasm, or left on one by a burnt bridge, stays up while it floats. The autopilot does not step off an edge, floating or not
- Avernus: the floatcap, a herb of the brinks (sign ↑, by a chasm), whose pod makes those on it and beside it float; and the potion of levitation, which does the same for whoever drinks it
- Avernus: `Actor.floats()` and `Actor.under(key)`; a twentieth colour for the potions (lilac)
- Avernus: walking into someone is a blow whatever they stand on or hang over: the ground is asked only of one who would step there. A goblin camp places its pack last, since a goblin could be born where its chest then came, and no blow reached it there (a game stood still for ever on it)
- Saved games of an older version are not carried over (save version 0.99.45)

## 0.99.44 (2026-12-16)

- Avernus: the gillwort, a herb of the shores (sign ↕, by the rim of a lake). Its pod gives gills to those on it and beside it for 40 turns: the gilled swim, so deep water is a way for them like any other and takes nothing they carry. A monster that gets them comes after the hero through the water
- Avernus: one question says who swims, `Actor.swims()`: a breed that does, or anyone gilled. The water takes nothing from one that swims, a marsh troll included
- Avernus: a line of `STREWN` may ask for a tile `beside` it; the Gardener deed counts the pods of every herb
- Avernus: the autopilot no longer searches a level through for what a locked door hides when the key lies in its sight and it leaves it, too loaded to take it up: a game went on like that for 40000 turns
- Saved games of an older version are not carried over (save version 0.99.44)

## 0.99.43 (2026-12-16)

- Avernus: the bloodwort is the first of the herbs, a table of plants (`level.HERBS`) that stay where they grew: a stalk, its pods, how many it bears, how fast, and what a pod does. Growing, bursting and the way the hurt find a pod go by the table, so another herb is two tiles and a line. Nothing plays differently: 160 games end as they did
- Avernus: a bloodwort is drawn with one sign, ♣; the other it had, ♠, is free for another plant

## 0.99.42 (2026-12-16)

- The Linux release files run on older systems: they are built on Ubuntu 22.04 and carry the compiler's own libraries, so they ask for the C library alone, glibc 2.35 or newer (it was 2.38, with the system's libstdc++). CI checks both
- The Linux release files are built with libdecor, which draws the window's frame under GNOME on Wayland

## 0.99.41 (2026-12-16)

- Avernus: the line that counts a saved game back ("Restoring your game") was wider than an upright phone and lay over the title's choices. It is drawn over the map alone, on as many rows as the map's width asks (`ui.waiting`), and says less. The size check has a scene for it

## 0.99.40 (2026-12-15)

The engine by itself on a phone, and packages that say what they are:

- Android: the app is the engine by itself (`org.lucerna.player`, `lucerna-android.apk` in the releases), which opens with the games it has, or with `-Ppackage=game.lucerna` it is that game. A `.lucerna` file opened with the engine's app is copied among its games and run. The Avernus app is made of the same `avernus.lucerna` as everywhere else, and no longer of the game's folder
- Android: each game keeps its own files in a folder of its own in the app's storage, where all used to share one. A game saved by an older Avernus app is not found by this one
- `games.add()` and the line of the first screen that uses it: a package chosen in the system's file dialog joins the games
- A package says what it is in `package.txt`, which `lucerna pack` writes: the `name` its files are kept under, a `title` for lists of games, and the `engine` that packed it. An engine older than that does not run it, and says which Lucerna it wants
- Avernus has a `package.txt` (title Avernus)

## 0.99.39 (2026-12-15)

- Started with no game, the engine shows the games there are ([its own first screen](docs/package.md#the-games-there-are)): the packages beside the program, where it is started and in the user's folder of games. The one chosen runs, and comes back to that screen when it quits
- That screen is a game written in Nox (`lib/launcher.nox`), with the new `games` module: `games.list()`, `games.run(file)`, `games.folder()`
- Fixed: the build could hold only one module in `lib` (the list of them ended the command at its first `;`)

## 0.99.38 (2026-12-15)

A game can be one file, and it can be the program itself ([packages](docs/package.md)):

- Everything a game is made of comes through one reader (`src/app/files.hpp`): its scripts, and now its pictures and sounds as well, which used to go to the disk by their own ways. What stands behind the reader is a folder or a package, and the game cannot tell
- A package is a zip archive with `main.nox` at its root, named `game.lucerna`; `lucerna avernus.lucerna` runs it, and `lucerna games/avernus` runs a folder
- `lucerna pack FOLDER [FILE]` makes the package of a game's folder (all of it but what begins with a dot and its `tools`); the same folder gives the same bytes
- `lucerna fuse FILE PROGRAM` writes a copy of the engine with the package after it: started with no game named, it runs that game
- The new `src/pack` (no SDL, no Nox) reads and writes archives with miniz 3.0.2 (`extern/miniz`, MIT)
- Releases: every build of master replaces the files of the `latest` prerelease (which takes the place of `android-latest`): the engine by itself for Windows and Linux, `avernus.lucerna`, and Avernus as a program for Windows, Linux and Android. A tag `vX.Y.Z` makes a release of its own with the same files and that version's part of this changelog
- Windows: the compiler's libraries are linked into `lucerna.exe`, which needs only `SDL3.dll` beside it (CI checks it)

## 0.99.37 (2026-12-15)

- Fixed: on an upright phone the screen that asks for the seed of a new game hung off both sides of the grid (its row of digits was wider than the screen). The digits go in as many rows as the grid needs
- `tools/sizes.py` draws every screen of the game now (20 scenes on 32 grids, 640 pictures): the seed screen, the deeds, the games to watch again, a kind of the known things, the throw list and aiming were not among them. It fails on the fault above; the other five were sound

## 0.99.36 (2026-12-15)

A game of Avernus can have no hero at all (step H4, the last of a core that takes no hero for granted):

- `play.Game(seed, [hero = false])` is a game with no hero in it: its creatures live by themselves, nothing of it is saved, heard or counted, and it is seen through all its creatures at once, each by its own eyes and the light there is (`Game.oversee`, which `Game.look` turns to)
- `turn.Loop`: with no actor that takes orders the loop has nobody to wait for, and runs one round at each `update`
- The level is drawn by one function for any game and any part of the grid (`view.draw` in the new `view.nox`): the game played and the one behind the title show by the same code, so the creatures behind the title now move in the light of the place. `backdrop.nox` lost its hero buried in the rock, its own sight and its own drawing
- What was written for the one hero goes by the list of heroes: who stands on a cell, whom a bolt or a splash reaches, who learns an item by seeing it used. Deeds are a hero's: a game with none has none
- Fixed: the auto pilot counted a creature across a cut corner (two holes of a chasm between them) as one to fight, though neither could strike the other, and stood there for ever. One beside it is one a blow lands on (`autopilot.beside`)
- `tools/measure.py --first N` starts the measure from any seed

## 0.99.35 (2026-12-15)

Time is the turn loop's, not the hero's (step H1 of a core that takes no hero for granted):

- `turn.Loop` counts its rounds (`rounds`) and tells of each (`onRound`): a round is over when every actor has had its go, and an actor of ordinary speed acts once in each
- Avernus: the world takes its own turn at the end of a round (`Game.round`): gas and fire spread and staffs get their charges back then, where the game used to work the world's time out from the hero's speed after each of the hero's turns. `Game.rounds` is the clock for what is nobody's own time: how fresh blood and scent are, and whether a fight was just now
- This changes the order of things within a turn (the world moves after the monsters, not before them), so a saved game of an older version is not continued

## 0.99.34 (2026-12-15)

Where an actor's actions come from is no business of the turn loop, nor of the hero (step H3 of a core that takes no hero for granted):

- `turn.Loop` has no `player` any more. An actor says whether its actions are orders from outside (`ordered()`, false unless its class says otherwise): an order that fails costs such an actor no time, and the loop ends when the last of them is dead. A game that set `loop.player = hero` gives its hero `fun ordered(self) { return true; }` instead
- Avernus: the hero has a control (`Hero.control`), anything with `give(action)` and `next(game, hero)`; the player's (`play.Played`) goes by the tape of a game played again, then the order given last, then the autopilot. Keys, clicks and buttons give their orders through `hero->command(action)`
- A saved game of an older version is not continued (the hero and the loop have other fields); 80 games played by themselves went as before

## 0.99.33 (2026-12-15)

The monsters of Avernus are against the heroes there are, not against the one hero (step H2 of a core that takes no hero for granted):

- A game keeps its heroes in a list (`Game.heroes`); the one it is seen through and played by is among them. An actor says whether it is a hero (`heroic`), and the rules ask that in place of comparing it with the game's hero
- A monster hunts the nearest hero that lives (`Game.foe`), hears and sees that one (`noise`, `fighting`, `spots` take the hero), and the ways to the hero lead to all of them. With no hero in the game it lives by itself: it wanders, picks things up, and sleeps on if asleep
- The game behind the title has no hero for its creatures: the list is empty there
- A saved game of an older version is not continued (the game has a new field); 80 games played by themselves went as before

## 0.99.32 (2026-12-15)

- Avernus: how large the cells are can be chosen (F8, or the line "size" of the menu; step R5 of the responsive layout): as suits the screen, or the pixels of the 8 by 8 font a whole number of times. Only sizes the window, or the phone's screen, has room for are offered, the layout follows as when a window is made another size, and the choice is kept (`avernus.size`)

## 0.99.31 (2026-12-15)

The layouts of Avernus are counted from their parts (steps R3 and R12 of the responsive layout):

- A shape of the screen is a grid of tracks around the map (`left`, `right`, `head`, `foot` in `ui.INPUTS`), each a list of the parts in it; one function draws them all (`ui.parts`, `column`) in place of the sidebar and the header
- A part says the fewest rows it looks right in and the most it has use for (`ui.needs`); the rows of a track, the smallest grid of a shape and the smallest window come from these (`ui.measured`, `ui.least`), no longer set by hand
- What a grid has over its smallest goes to the map, but for a share the left column and the head take until they have all they have use for (`ui.SHARE`): a tall phone lists every monster in sight above the map, a wide window has a wider sidebar
- What is on the hero shows under its health, as under a monster's. The moves kept ready are no longer listed beside the map: keys `1` and `2` make them, and the screen of the moves
- `tools/sizes.py` (run by CI) lays the game out on 32 grids, draws every screen on each and fails if anything is written off the grid or text over text (step R6); it found the black behind the title a cell off a 33 cell grid

## 0.99.30 (2026-12-15)

The line of the level says more in Avernus, and opens a sheet of the level (step R11 of the responsive layout):

- Under "Depth 2 of 8" the sidebar names what the place is like where the hero stands: the mood of the level unless it is a plain one, and the style of this part of it (`ui.place`; texts `mood.*.name`, `style.*`)
- A click on those lines opens the sheet of the level: what the mood and the style are like, whether the stairs down are known, and how many traps have been found

## 0.99.29 (2026-12-15)

Everyone that lives is the same entry in the sidebar of Avernus, and has a sheet (steps R8 to R10 of the responsive layout):

- The hero and a monster in sight show alike: a sign, a name, a bar of health (`ui.entry`), and under it what is on them now: the hero's moves kept ready and its conditions, a monster's conditions. Too great a load shows as one of the hero's ("Burdened")
- What the hero is, wears and carries is on its sheet instead of always in the sidebar: weapon, armour, strength, stealth, load, rings (`ui.sheet`, key `c`, or a click on its entry). A monster's sheet says what the look at it says, and has a line that fights it
- A click on a monster of the sidebar opens its sheet; it fought it before. A click on the map still fights
- The upright layouts need fewer rows above the map (9, were 12)

## 0.99.28 (2026-12-15)

Avernus lays itself out by the room there is (steps R1 and R2 of the responsive layout):

- A layout is two things apart: what the game is played with (`ui.INPUTS`: keys or a finger) and the shape of the grid (wide or upright). The three named layouts are three of the four; the fourth, keys on an upright grid, has the commands as lines under the map, two in a row (`ui.listed`)
- The grid is counted from the window on a desk too: making the window another size lays everything out again, with as many cells as fit and smaller cells where the smallest layout would not fit else (`screen.open` with `window = false`). The window has a smallest size
- Behind the title a game of its own is played with no hero in it, a new one every time the title comes up: the turns go round, and the creatures of the level live by their own rules (`backdrop.nox`; the hero waits in the rock of the level's corner, where nothing reaches it). Nothing of it is heard, counted or kept
- F3 changes what it is played with (keys or touch) and gives the window the size of that input's wide layout; the shape follows the window, or how a phone is held

## 0.99.27 (2026-12-15)

- Behind the title of Avernus a few creatures wander a level made for it, shown as if they were all played at once: what one sees in its colours, what any has seen grey, the rest not at all (`backdrop.nox`). It is only to be looked at: no game is played there, and it uses no dice of a game
- `screen.open` takes `window = false`, which leaves the window the size it is, for a game that chooses its grid by the window, and `least = [cols, rows]`, the fewest cells the window may be made to hold

## 0.99.26 (2026-12-15)

No screen of Avernus is off the grid, by one rule in one place (the first step of the responsive layout):

- `ui.box`, which draws every screen, keeps itself on the grid: no wider than it, moved onto it, and with more rows than the grid has it shows those around the line chosen and follows the choice
- The title screen has one drawn name, the narrow one of the tall layout, in the middle on every grid; the wide one is gone
- A page of a list holds as many lines as the grid has rows for (`ui.page`), instead of a number each layout had (`page`): the pack, the moves, what is known, the help and the replays

## 0.99.25 (2026-12-15)

A layout for a phone held upright in Avernus (`LAYOUTS.tall`):

- The hero and, beside it, what it has ready and the monsters in sight are in rows between the log and the map (`head`), what is under the pointer and the buttons, three in a row, in rows under it (`foot`); the map has the whole width. The screens take the whole grid, but for aiming and the end of a game
- The three layouts show the same parts by the same code: the sidebar is now `status`, `state`, `sighted` and `told`, each drawn in a column the layout gives it, and `buttons` lays out a column or a grid. The desk and the hand look as they did
- On Android turning the phone changes between the hand and the tall layout (`suited`), and held upright the grid takes all of the height. F3 goes through the three layouts
- The frame has the row the map begins at (`top`) apart from the rows of the log, and a layout says that it is for a finger (`touch`) instead of that being read from its right column
- Where the grid is too narrow for the drawn name of the title screen, a narrow one is drawn: thinner letters in the same style (`TITLE_NARROW`)

## 0.99.24 (2026-12-15)

Three faults of Avernus that play showed:

- A game that is won has no more turns. Winning by the autopilot left it running: it ordered the stairs again and again, each time one more turn and the sound of winning once more. The win ends the hero's pilot now, and the hero of a game that has ended acts no more
- The ending screen is never off the screen. Deeds that do not fit the rows left come a page at a time, with a line to turn it (`d`, `ending.more`), and the box is kept on the grid
- On Android the whole layout is on the screen whichever way it is held. The cells were sized by the height alone, so a phone held upright showed a grid narrower than the layout and cut its sides off; they are the largest with which the layout fits both ways now, and the grid is never smaller than the layout

## 0.99.23 (2026-12-15)

Each kind of thing that casts handles the same bolt in its own way in Avernus:

- A scroll is never aimed. The scrolls of firebolt, lightning, slowness and negation cast at every enemy their reader has in sight (`around`, as the scroll of fear already did; `Game.enemies`); the scroll of negation ends the reader's conditions too. They were a wand with one charge before
- A wand is aimed and does not come back by itself, but scrolls fill it: one of recharging gives every wand a charge, one of enchanting read on a wand gives it two (`rules.items.wand`). Nothing filled a wand before, and a scroll of enchanting did nothing for one. A monster reads a scroll of recharging for an empty wand as for an empty staff
- A staff is aimed, comes back by itself, and its level makes its bolt stronger: a quarter more harm, longer conditions and more gas for every level above the one it is found at (`items.boltOf`, `rules.items.staffPower`). Its level was only its charges before. The move that forces a bolt out of a staff casts the same bolt
- 80 games: 42 won, 38 died (38 and 42 before). Games saved by an earlier version are not continued

## 0.99.22 (2026-12-15)

- Avernus: venom and flame are runics, and come on any weapon as the others do (`magic.SUFFIXES`): a dagger of venom, a sword of flame, an axe of flame. Now and then a blow of venom poisons, a blow of flame sets its target and dry grass under it on fire, by the runics' own chance, which grows with the weapon's enchantment
- Avernus: the poisoned dagger, the flaming sword and the chilling mace are no kinds of their own any more. They ran a second set of rules beside the runics, in fields of the weapon's kind; a mace of slowing was a chilling mace under another name. The dagger is found now as the sword is, and the mace is a plain weapon
- Avernus: a weapon thrown works its runic where it hits, as a blow of it does
- The torch is still on fire by itself, as a fire arrow is: that is what it is, not magic it carries
- 80 games: 38 won, 42 died (40 and 40 before; fire 7, the goblin 7, the shade 6). In them a blow with a weapon of flame set its target alight 25 times of 149, one of venom poisoned 18 times of 72. Games saved by an earlier version are not continued

## 0.99.21 (2026-12-15)

- Avernus: resting and searching are one command. `z` searches for five turns, each surer than the one before, and then rests until the hero is well; the `s` command is gone. One who rests looks around
- Avernus: a hero killed while hallucinating is remembered as killed by what the monster was, not by what it seemed (the record, the archive and the numbers of games played unwatched gave the guise, another at every run)
- The motto of the project heads the README
- A game saved while searching by an earlier version cannot be read, so games saved by an earlier version are not continued

## 0.99.20 (2026-12-15)

- Avernus: a trail of blood. One of flesh, or the hero, at half its health or less (`rules.terrain.blood.at`) bleeds on the floor at every step, not only where it is struck: a monster that ran shows which way, and the hero's own blood tells of the hero. A monster that is not after the hero and comes upon its blood, on its cell or beside it, while the blood is fresh (`fresh`, 40 turns), knows the hero is about, and so does its pack: they go there, and the scent leads them on
- Avernus: water over a stain and fire on it wash the blood off for good; looking at blood says whether it is fresh
- Avernus: fear shows as the font's golden "‼" over whoever it takes, in place of a blinking "!"
- 80 games with the trail: 40 won, 40 died (37 and 43 before; the goblin archer 7, the shade 7, the goblin 6, poison 5, the cave troll 4)
- Games saved by an earlier version are not continued

## 0.99.19 (2026-12-15)

- Avernus: sights, after Hauberk's effects (`sights.nox`, `SIGHTS` by event, `rules.pace.sight`): a white "!" for a moment over a monster that comes to know where the hero is, a golden one blinking over whoever fear takes; green lines around one healed at once (a potion, a pod of bloodwort, meat, the runic of mercy); drops fly from where one left to where it is at a teleport or a blink; a map read comes to be seen outward from the hero (`turn.Curtain`); ">!<" at a howl and golden "> <" where an alarm rings; an arrow flies as a line the way it goes (`-`, `|`, `/`, `\`). Only to be seen: each is a sign on a cell of the grid, no rule asks about them, and none shows in a game played unwatched (80 games are the same as before, count by count)
- Avernus: looking at a floor with blood on it says so ("the floor stained with blood")
- New events to listen to: `notices`, `heals`, `teleported`, `mapped`; a trap sprung and an alarm tell where

## 0.99.18 (2026-12-15)

- Avernus: things only to be seen lie on the floor (`DECOR` in `level.nox`, kept in `Level.marks`): bones in the quarters built as a crypt and in nests, rubble in ruins, and scorched floor where something burned down. They are in no one's way and no rule asks about them; looking at one names it
- Avernus: a style strews its own quarter (`strewn` in `STYLES`): statues in the corners of halls, cobwebs by the walls of caves
- Avernus: blood. Where one of flesh, or the hero, is struck by another, the floor stays darker (`Level.stains`, `palette.blood`), while it is in sight. Only to be seen
- Avernus: drops fly apart where someone dies in sight, after Hauberk (`Game.splash`, `rules.pace.splash`): red from one of flesh, its own colour from another. Only to be seen, and none flies in a game played unwatched
- Avernus: the one that plays by itself, in deep water with someone standing in its way out, strikes at whoever is beside it (it rested there for good in one game of 80)
- The statues and cobwebs make other dungeons of the same seeds: 80 games give 37 won, 43 died (the shade 7, cave troll 5, goblin 5, goblin archer 5). Games saved by an earlier version are not continued

## 0.99.17 (2026-12-15)

- Avernus: a pickaxe breaks a barricade down from the pack; it need not be in hand (the same for monsters). The one that plays by itself goes for a barricade it has seen when it carries one. In 80 games the hero cleared 11 barricades (none before); 44 won, 36 died. Barricades cleared are counted (`clears`). Games saved by an earlier version are not continued

## 0.99.16 (2026-12-15)

- Avernus: a weapon or an armor of the pack says what is in its place now, with its numbers, to read against its own ("In your hand now: a dagger, damage 3-4, accuracy 100%.")
- Avernus: a step by hand onto a trap that is known, or into fire or bad air in sight, is asked about once: the message says so, and the same step again takes it. Walking by a click and the autopilots went around these already

## 0.99.15 (2026-12-15)

- Avernus: what the hero knows has a screen (`D`, or "what you know" in the menu): every kind of potion, scroll, staff, wand and ring there is, those known bright, and choosing one says what it does if that is known

## 0.99.14 (2026-12-15)

- Avernus: six more deeds, nineteen in all: knowing every scroll, knowing every kind of potion, scroll, staff, wand and ring, a kill with a move learned, 6 vaults unlocked, a level from depth 3 on passed without a wound, and a monster seen dying of a trap it sprang (of fire or poison within 20 turns of it). Nothing changes in play
- Avernus: the list of deeds on the title leaves its empty lines out where it would not fit the screen

## 0.99.13 (2026-12-15)

- Avernus: six more things are heard: a pod of bloodwort bursting, eating, a potion of life, a secret found, a move learned and a deed done. An event named as a sound plays it (`pod`, `found`, `learns`, `deed`); eating and the potion of life became events for it (`eat`, `life`). Nothing changes in play

## 0.99.12 (2026-12-15)

- Avernus: the games ever ended are counted (`avernus.record` in the store: how many, how many escaped, the deepest depth, what killed how often), and the list of deeds on the title says so in three lines under the deeds. A game played again or unwatched is not counted

## 0.99.11 (2026-12-15)

- Avernus: the hero's health shows in colour. The hero's sign on the map and in the sidebar, and the health bar with it, go from green through lime, yellow and orange to red as health is lost, in five steps (`ui.HEALTH`)
- Avernus: a message has a colour by its kind, and still fades with its age (`ui.TONES`): one that cries out ("!", the mark of danger in the texts) is red, good news is green (a wound healed, a harm gone, a good condition, a move learned, an item identified), a deed done and the escape are gold, the rest stays white and grey. `Log.note(text, kind)`, `Game.cheer` and `Game.glad` say good news

## 0.99.10 (2026-12-15)

- Avernus: the end of a game sums it up in a few numbers (monsters killed, potions drunk, scrolls read, secrets found, the lowest health), above the deeds done; they come from the same counts the measuring keeps
- Avernus: the deeds ever done are kept (`avernus.deeds` in the store), and the title has a list of all the deeds there are, those done bright (`d`). It changes nothing in play, and a game played again or unwatched adds none

## 0.99.9 (2026-12-15)

- Avernus: deeds. A game may be remembered for thirteen things (reaching depth 4 and 8, escaping, escaping without a potion of healing, killing a troll, a kill with what is thrown or shot, a monster dying in a blast in sight, living through a blow that leaves 3 health or less, 5 pods of bloodwort burst, a locked chest opened, 10 secret doors found, 3 moves learned, every potion known). A deed is told of in the messages when it is done and listed at the end of the game; it changes nothing in play. `deeds.nox` has them as data (`DEEDS`: the event and a condition; names in `texts.nox`), listening to the events; the measure counts them (`--tally deed`). Games saved by an earlier version are not continued

## 0.99.8 (2026-12-15)

- Avernus: more is told as events, for what is to listen later (deeds, feedback), with nothing changed in play: `wounded` (who, how much, by whom or what), `learns` (a move), `identified` (a kind of item the hero comes to know), and `dies`, `death`, `win`, `stairs` and `pickup` say what they are about (by whom, how deep, which item). `events.nox` lists them

## 0.99.7 (2026-12-15)

- Avernus: one rule of healing for everyone. A wound closes by a point every `regen` turns of one's own (`stats.mend`), for the hero and a monster alike; a monster used to count its turns unhurt too, and so had the first point back at once. Games saved by an earlier version are not continued
- Avernus: the pilot strikes an enemy next to it that no path leads to (one pulled into deep water, where it flounders); the two used to stand there for ever

## 0.99.6 (2026-12-15)

- Avernus, tidied with nothing changed in play: what happens in a game is told as an event. `Game.happen(what, actor, about)` tells whoever listens (`events.nox`, `events.listen`), and the two things the game used to do by hand wherever something happened are listeners now: the sound of it (an event named as a sound of `sounds.SOUNDS` plays it) and the count of it for the measuring (`events.COUNTS`, the line each event is counted under). A new thing to do when something happens is a listener, with no line changed where it happens. A throw is counted when the thing flies, no longer when it is only tried
- `tools/measure.py` keeps `counts.txt` too (how often everything happened), and `--same` compares it as well

## 0.99.5 (2026-12-15)

- Avernus: the tools that measure it are in the repository, in `games/avernus/tools`. `measure.py` plays many games unwatched over a few runs of the engine and adds the reports up (ends, depths, killers), and with `--same DIR` fails if the summary differs from an earlier run: the proof that a tidying changed nothing. `classes.py` fails if a class is not in what its module returns, since a saved game could not find it then; the tests run it
- Avernus: where a number goes is a written rule (`rules.nox`, the README's Tuning): what one thing is like is a field of that thing in its table, what a rule counts with is in `rules.nox`. The few rule numbers still in the code moved there (`load.rings`, `levels.trapFar`, `monsters.rally`, `pilot.narrow`, `pilot.prize`, `items.life.tries`, `items.mercy`, `moves.helpAt`), with nothing changed in play

## 0.99.4 (2026-12-15)

- Avernus, tidied with nothing changed in play: the play has a module of its own. `play.nox` holds the hero and the game (the state of a descent and all that happens in it, 1800 lines that read no key and draw nothing), and `main.nox` is what makes a game of it and puts it on the screen: the layout, saved games and replays, the keys, the mouse and the drawing. How the screen is laid out is `ui.FRAME`, which both read. The version a saved game goes by, `VERSION`, is in `play.nox` now. The screens over the map are one table, `SCREENS` of `main.nox`: for each, what a key does on it and how it is drawn, where a chain of thirty `if`s on the mode used to be; a new screen is a line there

## 0.99.3 (2026-12-15)

- Avernus, tidied with nothing changed in play: the hero and a monster are both a `stats.Actor`, which holds what they are alike in (place, health, the numbers of a fighter, what they carry, wear and know, their moves) and how wounds close (`heal`, `whole`). `Hero` and `Monster` keep only what is theirs, and every place that healed by its own sum calls `heal`

## 0.99.2 (2026-12-15)

- Avernus, tidied with nothing changed in play: an item is said in one place. A kind's sign is in `items.KINDS` beside the rest of it (`sign`; the tables of signs in `ui.nox` are gone), what goes for a whole category is `items.CATEGORIES` (what the pack calls using one, the verb and the sound of it, whether using one is the end of it, the sign of those with none of their own), and what an item does beyond a condition, a gas or a bolt is a function by its kind in the new `effects.nox`, which `Game.affect` looks up. A new potion or scroll is a kind, its texts and, if it does something new, a function

## 0.99.1 (2026-12-14)

- Avernus, tidied with nothing changed in play: all there is to say of a tile is one line of `level.TILES` (its name, look, second look, whether it is solid, blocks, is shunned by paths, is open ground to run on, shines, burns and to what). The tables `LIGHTS` and `TILE_KEYS` of `level.nox`, `ASHES` and `STOUT` of `terrain.nox` and the list of open ground in `autopilot.nox` are gone, and `level.LOOKS` is made of `TILES` for the screen. The letters items had in the view of characters (`items.GLYPHS`) are gone, as every item has a sign; modules no longer give out some thirty names nobody else used; `palette.nox` lists the colours not in use yet

## 0.99.0 (2026-12-14)

- Avernus: the balance after life, bloodwort and meat. A potion of healing is found less than half as often (its `frequency` 14, from 30) and meat is left a little less often (`rules.items.meat.chance` 0.08), now that there is more to heal with. Of 80 games the pilot wins 41 and dies in 39, with no killer standing out. Saved games of earlier versions are not continued

## 0.98.0 (2026-12-14)

- Avernus: meat, and who goes for what heals. A monster of flesh (a breed's `flesh`: rats, jackals, goblins, gnolls and trolls) may leave a piece of meat when it dies (`rules.items.meat`: `chance`, `heal`). Meat is a new category of item, `food`, with the font's sign for it; pieces lie and are carried together like arrows, and eating one takes a turn and closes wounds. There is no hunger. All who use items eat when none of it would be wasted, the hero's pilot too. A hurt monster that flees makes for a pod of bloodwort near it, and the pilot walks to one it knows of rather than rest (`Level.pod`, `rules.terrain.bloodwort.reach`). Saved games of earlier versions are not continued

## 0.97.0 (2026-12-14)

- Avernus: bloodwort. A stalk that stands in the way (one of the font's two tree signs, by where it stands) grows up to three pods on the floor around it. Whoever steps on a pod bursts it, and it heals all who are on it or beside it, the hero and monsters alike; a new pod grows in fifty turns (`rules.terrain.bloodwort`: `heal`, `pods`, `grows`). No path leads over a pod unasked, as over a trap that is known. Stalk and pods burn. Up to two stand on a level and more on an overgrown one (`level.STREWN`, with `open` for bare floor all around). Saved games of earlier versions are not continued

## 0.96.0 (2026-12-14)

- Avernus: the potion of life. Drinking it raises the most health its drinker can have by 5 for good and heals every wound. One surely lies on every second level (`rules.items.life`: `gain`, `every`) and a few more turn up among the other finds. Its flask is known to all from the start (a kind marked `plain`), and a kind marked `lasting` is drunk on purpose only by the hero: monsters may carry one, and drop it when they die, but never spend it. Saved games of earlier versions are not continued

## 0.95.0 (2026-12-14)

- Avernus: stepping stones. Where a lake would cut a part of the level off, the way through its deep water is a row of stones (the font's sign for them, grey on the dark water) and no longer shallow water: a dry way across, on which nothing is put out and nobody swims. `level.STONES` is the tile and the `crossing` of the lake in `level.POOLS`. Saved games of earlier versions are not continued

## 0.94.12 (2026-12-14)

- Avernus: fewer signs of our own. Resting is `@` and looking is `!`; in a replay the pause is the font's play sign and the steps are `>` and `<`; a wand has the sign Hauberk meant for wands (cell 140) and the torch the one of its light sources (cell 170). The drawn signs of resting, the pause and looking are gone from the font: only the vent and the key are ours, beside the accented letters

## 0.94.11 (2026-12-14)

- Avernus: the interface counts letters, not bytes. A text is bytes and an accented letter is two or three, so a line holding one was broken or cut too early and stood off centre. `texts.wide` and `texts.cut` measure and cut by what the screen shows, and the lines, boxes, bars and the sidebar use them; `texts.capital` knows the capitals of the accented letters

## 0.94.10 (2026-12-14)

- Avernus: the font has the accented letters of Hungarian, á é í ó ö ő ú ü ű and their capitals, drawn into cells it left empty (`art/tiles.py` `SIGNS`). A text is written with the letter itself: `texts.LETTERS` names the character of the font that stands for each, and `texts.use` spells the texts of a language so when it is first used. `tools/texts.py` fails on a letter the font cannot show. No text uses them yet

## 0.94.9 (2026-12-14)

- Avernus: a condition that harms the hero is told with an exclamation mark, as other sudden danger is ("You are poisoned!", "Your arms grow weak!"); one that helps, and what another is seen to suffer, keeps its full stop. The rule is in `games/avernus/texts.md`

## 0.94.8 (2026-12-14)

- Avernus: the language can be chosen. `texts.ORDER` lists the languages the menu of the game steps through (F7, a line shown once there is more than one), `texts.following` gives the next one, and the choice is kept in the store file `avernus.language`. A game under way follows at once: `Game.named` gives the hero and every monster its name and verbs again, also when a saved game was left in another language. English is the only language so far, so nothing looks different yet

## 0.94.7 (2026-12-14)

- Avernus: the texts keep one set of rules, written down in `games/avernus/texts.md`. An exclamation mark is left for sudden danger and for winning; no message names a key; no text is a piece of a sentence or begins with a space (a broken barrel, a trap and what an item turns out to be are whole sentences, joined by `texts.sentences`); you wield, wear, put on and ready; titles, labels and help lines have one shape each (the moves screen has a title and a line under it); words that stood in several places are once under `common`; the spelling is American (armor, color, paralyzed). `tools/texts.py` checks what a machine can of this

## 0.94.6 (2026-12-14)

- Avernus: `games/avernus/tools/texts.py` checks `texts.nox` against the code: every text asked for is there, every `{name}` of a text is given a value, no text is left unused, and another language has nothing English lacks. It counts the texts and words of every group (955 texts, about 5000 words), and runs with the tests on Linux. The README of the game says how the texts work

## 0.94.5 (2026-12-14)

- Avernus: the sentences that the code built from names are texts too: the full name of an item (`naming`) and what the pack says of it (`describe`), what looking at a monster says (`seen`), the names of tiles (`tile`), the looks of unknown items (`look`), what magic a thing carries (`prefix`, `suffix`), the hero's and the monsters' words for a blow, and what kills. The grammar of English is in functions of `texts.nox` (`article`, `definite`, `unmet`, `plural`, `third`), and `texts.bind` runs a function again when the language changes. No sentence of the game is left in its code. Nothing on the screen changes

## 0.94.4 (2026-12-14)

- Avernus: the names and descriptions of the content are in `texts.nox`: items and what they cast, monsters and the words for their blows, moves, conditions, gases, traps and what a level's mood says. The tables of content hold no words: `texts.dress(table, group)` puts the texts of a group on the entries of a table, and does so again when the language changes. Nothing on the screen changes

## 0.94.3 (2026-12-14)

- Avernus: the messages of the game (about 220 sentences of the log, from `main.nox`, `actions.nox`, `moves.nox`, `runics.nox`, `terrain.nox`, `machines.nox`, `monsters.nox` and `autopilot.nox`) are in `texts.nox` under `message`, with a `you` and an `it` form where the hero and another are told of differently. `texts.capital` and `texts.article` do what the code did by hand for a name that begins a sentence and for "a" or "an". Nothing that is said changes

## 0.94.2 (2026-12-14)

- Avernus: the texts of the interface (buttons, menus, the help, the side of the map, the pack, the moves, aiming, the endings) are in `texts.nox`, named by a path (`texts.get("pack.title")`, `texts.fill("side.depth", [depth = 3, depths = 8])`) and no longer in the code that draws them. A language is one table there; what it lacks is said in English. Nothing on the screen changes

## 0.94.1 (2026-12-14)

- Avernus: nobody looses fire while standing on or beside what burns (grass, webs, wood): the same rule for the hero and for monsters (`tactics.tinder`). Barrels, tables and chairs are slow to catch from a fire beside them, a cave has fewer cobwebs, a crypt fewer shades, and a shade sleeps more often and claws for one less at most. A level has a pack of monsters for every 9 rooms (it was 10). Of 80 games 40 are won; the goblin kills 9, the shade 8, fire 6, the gnoll 5, the cave troll 4

## 0.94.0 (2026-12-14)

- Avernus: the view in plain characters is gone, with its F2 key and menu line: the level, the items and the traps are always the signs of the font, and a new thing needs one sign, not two. The hero and the monsters are the letters they were

## 0.93.0 (2026-12-14)

- Avernus: the mood of a level leans to some styles (`styles` of a mood): a flooded, a riven and an overgrown level are more of ruins and caves
- Avernus: who lives where follows the style of the place (`breeds` of a style): goblins in the halls, shades and thieves in a crypt, rats, jackals and trolls in a cave, gnolls and bloats in a ruin; it multiplies with what the mood has
- Avernus: in the tile view a chair is the chair of the font (cell 227), and an altar takes cell 210

## 0.92.0 (2026-12-14)

- Avernus: twelve more rooms drawn by hand, each for a style: a dining hall, a statue hall, a guardroom and a kitchen in the halls; tombs, cells and a shrine in a crypt; twin pools and a web den in a cave; a collapsed hall, a broken court and a fallen library in a ruin. The rooms there were belong to a style where they fit (`group` of a plan)
- Avernus: statues, tables and chairs, of the font's signs: a statue and a table are in the way but seen past, a chair is stepped past; wood burns

## 0.91.1 (2026-12-14)

- Avernus: fewer things to find, now that chests and barrels keep some: one barrel in ten has a thing in it (one in five before), a level has one chest and not one and a half, and one thing fewer lies about

## 0.91.0 (2026-12-14)

- Avernus: a level is cut into two or three quarters side by side, each built in a style of its own (`STYLES` in `level.nox`): halls of large rooms and straight corridors, a crypt of small rooms and winding ways, a cave, or a ruin where built rooms and caves mix; a room knows its style (`room.style`)

## 0.90.0 (2026-12-14)

- Avernus: the pilot that gathers opens the chests it has seen (a locked one when it has a key) and, curious and with three quarters of its health, breaks barrels; monsters that carry things go and open a chest they see
- Avernus: a bolt of repulsion rolls the first barrel on its line away, as far as it hurls anyone; fire that flies over a barrel sets it alight

## 0.89.0 (2026-12-14)

- Avernus: barrels and chests have their places: two new rooms drawn by hand, a storeroom and a cellar (marks `0` and `&` of `level.MARKS`); a goblin camp keeps a chest and two barrels, and part of the loot of a barricaded room is in a chest

## 0.88.0 (2026-12-14)

- Avernus: chests stand in the corners of rooms: walking into one opens it, a turn's work, and what it kept lies about it; one in four has a trap in the lock (gas, fire or an alarm), and now and then one is bound in iron: it wants a key, which is somewhere else on the level as a vault's is, and keeps two things that are never for the worse
- Avernus: machines have a `corner` place and a `rigged` chance for a feature; `terrain.trip` sets a trap off wherever it is

## 0.87.0 (2026-12-14)

- Avernus: barrels stand in the corners of rooms: in the way but seen over, they burn, and whoever walks into one breaks it open, a loud turn's work; most are empty, some keep a thing, caustic or swamp gas, or water that leaves shallows (`CASKS` in `terrain.nox`)
- Avernus: what stands about on a level is data (`STREWN` in `level.nox`, and `strewn` of a mood); the cave level has old cobwebs in its nooks, a look only

## 0.86.2 (2026-12-14)

- Avernus: the six tunes are fuller: a second voice, broken chords, a bass line and drums under each lead

## 0.86.1 (2026-12-14)

- Avernus: in the tile view a barricade is the barred door of the font (cell 13) and a cage is `#`, as it is in characters; the two barrel signs are free for barrels

## 0.86.0 (2026-12-14)

- `rl.dungeon` takes `quarters`: rectangles of the level built another way (`roomSize`, `caves`, `planned`, `winding`, and a `group` of plans), each room wholly in one and saying which (`room.quarter`); a plan may have a `group`. A level with no quarters comes out as before

## 0.85.0 (2026-12-14)

- Avernus: the menu has a line for where music plays (F6): on the screens (as the game comes), everywhere, or nowhere; kept between games. Everywhere adds a quiet tune under the dungeon, by its depth: `tune-upper` (depths 1 to 3), `tune-middle` (4 to 6), `tune-lower` (7 and 8)

## 0.84.0 (2026-12-14)

- Avernus: music on the title screen and at the end of a game: three tunes that go round (`tune-title`, `tune-death`, `tune-win`), written as notes in `art/sounds.py` (`TUNES`: beats a minute and voices of "name:beats") and played by `sounds.music`

## 0.83.0 (2026-12-14)

- Avernus: three sounds are heard over the ambience by what is near the hero: fire crackling (from 8 cells off, louder the nearer), deep water lapping (from 5), and the hero's heart at a quarter of its life or less. Layers of `sounds.nox` (`sounds.layer`), the numbers in `rules.pace.heard`

## 0.82.0 (2026-12-14)

- Avernus: every level has an ambience by its mood (`ambience` in `level.MOODS`, a key of `sounds.LOOPS`): a far rumble, water and drops, a draught, a hollow hum with echoing drops, dry grass stirring. Five loops of eight seconds made by `art/sounds.py` (`LOOPS`: layers of the same parts, the end blended into the start); they give way to one another in two seconds and are silent on the title screen and at the end

## 0.81.0 (2026-12-14)

- `sound.loop(name, volume?, fade?)` plays a file again and again and fades to the volume asked for, and `sound.stop(name?, fade?)` fades one loop out, or all of them

## 0.80.2 (2026-12-14)

- Avernus: the tile view is what the game starts in, and the view chosen with F2 is kept between games

## 0.80.1 (2026-12-14)

- Avernus: fewer goblin camps (0.6 a level, was 0.8), and the hollow level is easier: 0.6 of the usual packs (was 0.7), no more shades than elsewhere, and half the goblin camps (a mood may now scale the count of a machine with `machines`). Saved games of 0.80 do not go on

## 0.80.0 (2026-12-14)

- Avernus: the mood of a level weights the breeds that live there (`breeds`, by the key of a breed: how many times likelier it is, 0 for never). Marsh trolls and marsh bloats on a flooded level, archers and thieves on a riven one, rats, cave trolls and shades in a hollow one, spore bloats, jackals and fire-eaters on an overgrown one. Saved games of 0.79 do not go on

## 0.79.0 (2026-12-14)

- Avernus: an overgrown level has fields of dry grass and patches of glowing fungus over its rooms and corridors. They are pools like the lake and the chasm (`meadow`, `grove`), with two new numbers: `rock` false leaves the rock inside as it is, and `thin` is the chance of each cell to be taken. Saved games of 0.78 do not go on

## 0.78.0 (2026-12-14)

- `rl.cavern(width, height, rng, options?)`: a level that is one cave, every piece of it joined by tunnels, with its wider places given as rooms (chambers), in the shape of `rl.dungeon`'s result
- Avernus: a hollow level is such a cave from end to end, with no corridors or chasm (a mood may now ask for it with `cavern`); doors hang only in its narrows where one cuts a corner off (`doors`), so that vaults and the like have a place, and fewer packs live on its smaller floor (`packs`). Saved games of 0.77 do not go on
- Avernus: the report of `avernus.sim` tells the mood of the level each game ended on

## 0.77.0 (2026-12-14)

- Avernus: a riven level has long chasms (two tries at one of up to 99 by 19 cells), bridged where they would cut something off. Saved games of 0.76 do not go on

## 0.76.0 (2026-12-14)

- Avernus: the damp mood is now the flooded one: two lakes of up to 79 by 41 cells, which may lie over many rooms. A pool has two more numbers for that: `fords`, how many times it may be crossed where it would cut something off (shallows through a lake, a bridge over a chasm, by the shortest way), and `shore`, how wide its rim is. Saved games of 0.75 do not go on

## 0.75.0 (2026-12-14)

- Avernus: levels have moods (`MOODS` in `level.nox`): a damp level has more lakes, a riven one more chasms and bridges, a hollow one mostly caves for rooms, and the hero notices on coming there. A mood sets the numbers of its level (pools, caves) and is drawn by its frequency, never the same twice running; the first level is plain. `avernus.start` may name the `mood` of its first level. Saved games of 0.70 do not go on

## 0.74.0 (2026-12-14)

- A `sound` module: `sound.play(name, volume?)` plays a WAV file beside the game's script over whatever else plays, `sound.volume(volume?)` sets how loud all are. SDL mixes up to 16 at once; with nothing to play on, sounds are left out
- Avernus: sounds for what happens (blows, doors, potions, scrolls, bolts, thrown and shot things, fire, explosions, traps, the stairs, death and the way out), 22 of them, made by `art/sounds.py` from square waves, triangle waves and noise. `sounds.nox` names them, and the menu of the game turns them off and on

## 0.73.0 (2026-12-14)

- Avernus: the title has one line for a new game: it asks for a seed, and with none given the dungeon is any. Replay opens a list of the game that was left and the games gone by (those that ended, and those left for a new one; the last 8 are kept in the store), to choose which to watch
- Avernus: the end of a game that is watched again shows how it ended without the choices, which could not be taken there
- Avernus: a press of the left stick of a controller puts a focus on the buttons of the screen, on the map and in a replay: the D-pad steps it, A presses the button, B leaves. The same focus steps over the digits of the seed
- Avernus: the lines of the title, of the menu and of the end of a game show a sign each where a finger plays

## 0.72.1 (2026-12-14)

- Avernus: the letters of the title stand apart, each closed below on its own; the bar that joined them is gone

## 0.72.0 (2026-12-14)

- Avernus: a title screen, the name Lucerna drawn in characters as Hauberk draws its own, with a menu: continue, new game, new game from a seed (typed or tapped), replay, leave. The menu of the game goes back to it, and so does leaving a replay

## 0.71.4 (2026-12-14)

- Avernus: the key or the button of a move kept ready (`1`, `2`, LT, RT) says that its slot is empty when no move is in it; the script failed with an index error before

## 0.71.3 (2026-12-14)

- Avernus: the key and the icons of resting and of the pause are signs of our own in the font's empty cells too, so the sheet holds the font and the buttons of controllers only; `sprites.nox` is gone

## 0.71.2 (2026-12-14)

- Avernus: the icon of looking is a cursor, and the icon of searching the question mark of the font; the two bows take the font's bow, and the crossbow has it in the colour of iron

## 0.71.1 (2026-12-14)

- Avernus: the last pictures that did not fit the signs are signs too: the fire and the icon of the moves are the font's, and the mace is the font's too (the sign the torch had, which takes the font's candle), and the vent, the two bows and the icons of searching and looking are signs of our own in cells the font leaves empty. Every other barricade is the font's second barrel

## 0.71.0 (2026-12-14)

- Avernus: a robe, the lightest armour, which goblin shamans and mages wear; and a pickaxe, a heavy and clumsy weapon that breaks down a barricade when walked into it in the hand. Saved games of older versions start anew
- Avernus: throwing knives and the four kinds of arrows are signs of the font too; their pictures are gone from the sheet

## 0.70.0 (2026-12-14)

- Avernus: with tiles on, the level, the items and the traps are drawn with the signs of the font in the colours of the palette: walls, doors, the wall with a torch, floor, waters, chasm, bridge, altar, cage, barricade, traps, weapons, armours, rings, staffs and wands. The pictures drawn for them are gone from the sheet; it keeps only what the font has no sign for
- Avernus: a potion is one of the font's four flasks and a scroll one of its four, by its look and never by what it does; the spear and the javelin take the font's spear; the icon of explore is a sign of the font

## 0.69.0 (2026-12-14)

- Avernus: the icons of the interface are signs of the font where it has one: auto, the pack, the stairs, the messages, the menu, back, and the controls of a replay but the pause. The pictures drawn for them are gone from the sheet
- Avernus: in its font the two guillemets stand at their own places and the sword has a smaller hilt
- Avernus: the fungus, the barricade and the scroll take the signs of the font as they are

## 0.68.5 (2026-12-14)

- Avernus: the stairs, tile and icon, are the `>` of the font, with no ground of their own; the key is drawn anew

## 0.68.4 (2026-12-14)

- Avernus: the tiles stand still: the torches, the fungus, the grass, the vents, the fire, the waters and the potions no longer move. A tile can still be given frames

## 0.68.3 (2026-12-14)

- Avernus: icons of the interface drawn again, the arrows in one style after Hauberk's font: auto, to the start and the two steps of a replay are chevrons, back and the two level steps are arrows; the pack is a chest, and the messages are a scroll, no longer like the menu. The stairs, tile and icon, are steps seen from the side

## 0.68.2 (2026-12-14)

- Avernus: more tiles after the signs of Hauberk's font: the dagger, the sword (with a smaller hilt), the torch on a wall, the grass and the barricade, now a barrel; the chilling mace has a spiked head and the fungus is a pair of mushrooms. The sling and the three armours follow that font too

## 0.68.1 (2026-12-14)

- Avernus: tiles drawn after the signs of Hauberk's font, in the colours of Avernus: the floor, the altar, the cage, the trap and its kinds, the shallows, the deep water, the chasm, the potion, the scroll, the ring, the staff, the wand, the axe, the crossbow, the torch and the stones. The locked door is the closed door in iron, and neither has a line down it. The bridge is planks with gaps, and wood is one colour wherever it is drawn

## 0.68.0 (2026-12-14)

- Avernus: its font is the 8 pixel font of Hauberk (MIT, the notice is in `games/avernus/art/font.COPYRIGHT`), with the signs that font has beyond the letters

## 0.67.2 (2026-12-14)

- Avernus: the palette and the tiles of the level are its own again, as they were before 0.67.0 (brown walls of stone, wooden doors, grass and shallows on black, red in the fire); the vents and the glass of a potion still move

## 0.67.1 (2026-12-14)

- Avernus: the pictures of the hero and the monsters are gone from the sheet, with the switch that showed them: they are characters in both views. The fire is orange again, not the crimson of the new palette
- Avernus: the signs of a PlayStation controller are larger (5 by 5 pixels) and further apart in colour: the circle is orange and the square magenta, which were too alike

## 0.67.0 (2026-12-14)

- Avernus: the palette leans towards that of Hauberk. The greys are tinted (`grey` warm, `slate` cool, `stone` a sandy brown), the backgrounds of step 0 are deep in colour (a maroon, a navy), and a family's hue shifts a little from its dark step to its light one. The names and the steps of contrast are as they were
- Avernus: the tiles of a level are drawn dark and quiet, after Hauberk: grey brick walls, a floor of one dot, arched doors, grass on dark ground, shallows and deep water both filled. The vents and the glass of a potion move now too (`sprites.nox` lists the pictures that move)
- Avernus: with tiles the hero and the monsters stay characters, as roguelikes have them; `PORTRAITS` in `ui.nox` shows their pictures instead

## 0.66.1 (2026-12-14)

- The documentation has a folder of its own, after Nox's: `docs/game.md` (writing a game), `screen.md`, `rl.md`, `turn.md`, `store.md` and `building.md`, a page for each subject, and `README.md` is an introduction that points to them
- What is Avernus's own is in `games/avernus/README.md`: how to play it, what is in it, its files, colours and pictures, layouts, tuning, measuring and the pilots. The engine's pages no longer explain the game
- The small game of the README is a smoke test (`tests/smoke/lantern.nox`), so the example always runs
- CONTRIBUTING says where documentation goes, and that neither the engine's code nor its pages depend on a game

## 0.66.0 (2026-12-14)

- Avernus has one palette, `palette.nox`: sixteen families of colour in five steps of contrast against black, and every colour of the game is one of them by name (before, 153 different colours were written in 290 places). The digit of a name is its step, which says what the colour is fit for: 0 a background, 1 a glyph (3.6 to 1), 2 text (6.2 to 1), 3 and 4 brighter. `art/tiles.py` draws the sheet with the same palette, and checks its steps and what is written on the buttons
- Avernus: with tiles (F2) the hero, every monster, the items and the traps are pictures too, 8 pixels a side: one for each breed, for each weapon, armour and kind of arrow, for a potion, a scroll, a ring, a staff, a wand and the key (those known by their colour take it), and for each kind of trap. `art/tiles.py` writes where they are into `sprites.nox`; what has no picture stays a character
- CONTRIBUTING has the rule of colours and contrast: text 4.5 to 1, glyphs and the pictures of the interface 3 to 1, the tiles as far as the drawing allows, one palette

## 0.65.2 (2026-12-13)

- Avernus: the dim texts are light enough to read. Old lines of the messages, the commands of the sidebar, what the pack cannot use now, the moves seen but not learned and the name of the darkened condition are 4.5 to 1 or more against the black; the glyphs that were under 3 to 1 are lifted over it (deep water, the chasm, inky potions, garnet and onyx rings, ebony staffs)
- Avernus: the controls of a replay have their pictures in the hand, as the commands have
- Avernus: changing the layout changes the hints with it at once: none for a finger in the hand, the keys on the desk (a controller's stay). Before, they stayed as they were until the next key or tap

## 0.65.1 (2026-12-13)

- Avernus: the pictures of a controller's buttons read better. The letters on the light buttons (LB, RB, L1, R1, L, R and the four of a Nintendo controller) are dark slate, not black, which was lost against the game's black; the dark buttons are a shade darker under their white letters, and the cross and circle of a PlayStation controller a shade lighter. Every letter and sign is now 5 to 1 or more against its button

## 0.65.0 (2026-12-13)

- A controller says what its buttons are marked with: before its first key, and whenever one of another kind takes over, comes the key `pad_kind_xbox`, `pad_kind_playstation` or `pad_kind_nintendo`. The names of the buttons stay those of their places
- Avernus shows the buttons as the controller in use marks them: its sheet has a row of pictures for each kind (cross, circle, square and triangle, L1 to R3; B, A, Y and X in their Nintendo places, ZL, ZR, plus and minus)

## 0.64.0 (2026-12-13)

- Avernus: a bolt of repulsion or beckoning hurls into deep water too, as into a chasm (`Game.drag`): the hero swims there, and one that does not swim only makes for the shore (`tactics.ashore`), the auto pilot as well
- Taking a move into use or out of it is an action (`moves.Slot`), a turn's work that a saved game plays again: before, a game saved after a change of moves could play back another way. The auto pilot uses the moves worth most to it (a move's `worth`, `moves.better`) instead of the first two it learned
- An item kind may have a `depth` it is found from: bows and arrows come from depth 4, the goblin archer who teaches shooting from depth 5. The spore bloat (depth 4) bursts in dream spores
- Saves of Avernus from before 0.64 are not continued

## 0.63.1 (2026-12-13)

- Avernus: a monster that went down ahead of the hero no longer waits inside a locked vault; a potion lets its gas or fire out by what it is made of (`gas`, `fire`), not by its name; the sidebar says when the hero swims; the staff of lightning is described as it works now
- Saves of Avernus from before 0.63.1 are not continued

## 0.63.0 (2026-12-13)

- More ways to carry what Avernus already has. Three scrolls: fear (kind field `around`: what it gives falls on every enemy its reader has in sight), teleportation (the farthest of a few places picked by chance) and recharging (fills staffs, never wands). Whoever runs reads the first two if it knows them (`items.rout`, `items.getaway`)
- A staff of confusion (bolt `confusion`), which the goblin mage may start with; the gnoll quack mends a wounded friend (move `mend`, with `hurt`: only for the wounded), and the hero who learns it mends itself
- Two floor traps: the trapdoor (`falls`: down to the next level as down a chasm, monsters too; none on the last level) and the spore trap (gas `spores`, which makes its breather see things)
- The auto pilot stays with the enemy it went for while that one is in sight: between two far apart it could walk to and fro for ever
- Saves of Avernus from before 0.63 are not continued

## 0.62.0 (2026-12-13)

- Swimming in Avernus: the hero steps into deep water by its own will (no autopilot does), and a breed that `swims` (the marsh troll) comes after it; everyone else waits on the shore, where a swimmer next to it is still within reach of a blow. Each step in deep water may take something carried and not in use (`rules.terrain.swept`), and what lies in deep water floats about until it comes ashore (`Game.drift`). Deep water puts fire out, and from in it the level is seen blue and moving
- Three ways a bolt may go, as data in `items.BOLTS`: `chains` (lightning leaps on from whom it hits to the nearest other, friend or foe of its caster, and no longer goes through a line), `pierces` with a `reach` (a jet of flame, through everyone in a short line), and `blast` (a fireball bursts on everyone around where it ends, its caster too). With them a staff of flames, a wand of fireball, the move `flames` and the goblin fire-eater (depth 5, `fireproof`) who breathes it: the hero learns it by seeing it
- `turn.Missile` has a `wait`, as `turn.Flash` has: one flies after another
- Saves of Avernus from before 0.62 are not continued

## 0.61.1 (2026-12-13)

- One thing to a cell in Avernus: whatever is put on the floor (`Game.place`: a drop, a throw, a dead monster's things, a level's own items) slides to the nearest free cell in sight within `rules.items.slide` steps when something that does not stack with it lies there already. A machine that sets its prize where a level item lay moves that item aside: this was how two things came to lie on one cell. A drop with no room around fails and says so
- The sidebar's list of monsters stops above the command buttons instead of running into them, and the log names a staff or wand without its charges
- Saves of Avernus from before 0.61.1 are not continued

## 0.61.0 (2026-12-13)

- The move that needs a staff in Avernus: `overcharge` forces a bolt out of a staff its maker carries, whether the staff has a charge or not (a move with `staff = true`, as `shot` needs something to shoot with). The goblin mage (depth 7), a new kind of goblin, starts with a staff of firebolt, lightning or poison (a breed's `starts` may name a list to pick from), overcharges it and casts bolts of slowness; the hero learns the move by seeing it
- Whoever runs gets away with what it has (`items.getaway`, `tactics.slip`): it blinks the way that takes it farthest from its enemy, or casts smoke over an enemy that still has its light. Monsters and the auto pilot alike, with a staff they know
- A careful step onto a cell where two things lie takes the one that does not slow the walker down: the auto pilot could walk to and fro there for ever
- Measured on seeds 1 to 80: the auto pilot wins 49 games and dies in 31
- Games saved by an older version are not loaded (save version 0.61)

## 0.60.0 (2026-12-13)

- Four more wands in Avernus. The wand of beckoning pulls whoever its bolt hits along its line up to the caster, and the wand of repulsion hurls them a few steps on, into what lies in wait there or over the edge of a chasm (`pulls`, `pushes`: one rule, `Game.drag`, two ways). The wand of banishment sinks them to the next level. The wand of polymorph turns a monster into another kind, by chance (the hero's shape holds)
- One rule for whoever goes down a level, by a bolt of banishment, a potion of descent or a fall down a chasm (`Game.sink`): the hero arrives there, and a monster is not gone any more but waits down there, awake, with all it carries, hurt if it fell
- Weakness is two points of strength, and shorter: three made the deep levels deadlier than they should be. The auto pilot that is too loaded to move and stands on something no longer tries to drop on top of it for ever
- Measured on seeds 1 to 80: the auto pilot wins 44 games and dies in 36; a monster goes down a level ahead of it about once a game
- Games saved by an older version are not loaded (save version 0.60)

## 0.59.0 (2026-12-13)

- Three more staffs in Avernus, each a bolt made of what there was: the staff of poison (a bolt of venom that `gives` poison), the staff of smoke (a bolt with a `gas`: a cloud of dark smoke bursts out where it ends) and the staff of blinking (a bolt that `blinks`: it harms no one and carries whoever casts it as far along its line as the way is free). `Game.shift` puts an actor on another cell at once, for a blink as for a lunge, and what lies in wait there springs
- Measured on seeds 1 to 80: the auto pilot wins 39 games and dies in 41; it casts with a staff 17 times a game
- Games saved by an older version are not loaded (save version 0.59)

## 0.58.0 (2026-12-13)

- Four conditions in Avernus, each against one there was. The frightened (against the brave) strike no blow and run if they can, monsters and the auto pilot alike; the radiant (against the darkened) shine far and are noticed from twice as far; the mending (against the poisoned) heal a point every turn; the weakened are three points of strength down for a while, so what they carry and use may become too heavy
- What gives them: the potions of fear, radiance, mending and weakness (thrown, they splash as all potions do), and the shade's sapping touch, a "hit" move the hero can learn. Those that drink healing when hurt drink a known potion of mending too
- Who is loaded beyond what it can move with no longer brings the game to a halt: a monster stands, and the auto pilot drops the heaviest thing it does not use
- Measured on seeds 1 to 80: the auto pilot wins 37 games and dies in 43
- Games saved by an older version are not loaded (save version 0.58)

## 0.57.0 (2026-12-13)

- One rule gives a condition or fire in Avernus, whatever it comes from. A weapon's kind, a bolt, a "hit" move, a runic and a potion all say what they leave in the same fields (`gives`, `turns`, `fire`), and `Game.leave` and `Game.bestow` do it and tell of it in the condition's own words (`felt`, `seen` in `stats.CONDITIONS`). The potions and the runics that only give a condition are data now, with no code of their own, and a firebolt sets the grass under whom it hits alight as a flaming sword does
- Telepathy is a condition as the others are (it was a counter of the game's, for the hero only): wisdom stretches it, negation ends it, and a monster that drinks it knows where the hero is
- A condition may name the one it is `against`: given to someone who has the other, the two put each other out. Hasted and slowed, blinded and telepathic are such pairs
- Measured on seeds 1 to 80: the auto pilot wins 47 games and dies in 33
- Games saved by an older version are not loaded (save version 0.57)

## 0.56.0 (2026-12-13)

- Staffs and wands in Avernus, two new kinds of item that carry the bolts the scrolls already cast. A bolt is now data (`items.BOLTS`: `damage`, `fire`, `pierces`, `gives` and `turns`, `negates`), and a scroll, a staff, a wand and a move all name one by its key, so one effect has four carriers: a scroll casts it once, a wand a few times (3 to 5 charges, kept as its count; an empty wand stays), a staff again and again (as many charges as its level, 2 at first, and one comes back every 500 turns divided by its level), a move after its wait
- The staff of firebolt and of lightning, the wand of slowness and of negation. They are unknown until used, as potions are (a staff is named by its wood, a wand by its metal); a scroll of enchanting raises a staff by a level and a charge. Whoever uses things uses them: the auto pilot and the goblins and gnolls cast with them by the rules they throw and read by
- The auto pilot no longer walks onto a trap it knows of while it looks for what is hidden (it could loop there, gassed again and again, until the game was given up)
- Measured on seeds 1 to 80: the auto pilot wins 40 games and dies in 40; it casts with a staff 15 times a game and with a wand twice
- Games saved by an older version are not loaded (save version 0.56)

## 0.55.0 (2026-12-13)

- More monsters of Avernus that carry and use things. The goblin thief (depth 3) has a "hit" move that `steals`: its blow snatches something out of the pack of whom it lands on (nothing in use, no key), and a monster that has stolen runs for good (`Monster.loot`); what it took lies where it dies, as all a monster carries does. The hero learns the move by seeing it and then snatches from monsters that carry
- The gnolls, kin of the jackals: the gnoll (depth 4) hunts in packs and howls as a jackal, and picks up, uses and throws things as a goblin; the gnoll quack (depth 6) blows a cloud of confusion gas (`daze`, the third move that lets a gas out) and breathes any gas as air
- Measured on seeds 1 to 80: the auto pilot wins 46 games and dies in 34; a thief steals from it 3 times a game
- Games saved by an older version are not loaded (save version 0.55)

## 0.54.0 (2026-12-13)

- Four more prefixes for the weapons and armour of Avernus, with three things a prefix may now change: a light one weighs half as much and asks for two less strength (`weight`, `strength`), a heavy weapon hits a good deal harder for more of both, a glowing one adds to its user's light (the `mods` a prefix already had), and spiked armour pricks whoever lands a blow on its wearer (`thorns`). The hero and monsters alike
- Measured on seeds 1 to 80: the auto pilot wins 38 games and dies in 42
- Games saved by an older version are not loaded (save version 0.54)

## 0.53.0 (2026-12-13)

- Dark rooms in Avernus, more of them the deeper (a machine, `dark room`; `Level.dark` marks its cells): the light one carries reaches less than half as far in one (`rules.senses.swallowed`), for the hero and monsters alike, and something lies in each. A torch on its wall shines there as anywhere
- The torch, a poor weapon that burns: in the hand it adds to one's light (a kind's `light`, through stats.refresh), on the floor it shines where it lies (so does anything with a `light`), thrown it sets dry grass alight where it lands, and a blow of it may set whoever it hits on fire
- Measured on seeds 1 to 80: the auto pilot wins 38 games and dies in 42
- Games saved by an older version are not loaded (save version 0.53)

## 0.52.0 (2026-12-13)

- Moves that give a condition, in Avernus: a "hit" move now names what its blow leaves (`gives`, `turns`; poison is one of them) and a move that `helps` puts its condition on a friend in sight within `reach`. The cave troll's staggering blow slows for a few turns; the goblin shaman's quickening makes another monster near it twice as fast (it gave up its bolt of slowness for it). The hero learns both by seeing them, and quickens itself
- The smoke shade, a lesser shade from depth 6, breathes dark smoke (`pall`, the second move that lets a gas out) and comes through it
- The auto pilot looks every room over once as it comes in (`Auto.lookOver`, a search of five turns), while it is curious: it finds 14 traps a game and steps on 0.7, where it stepped on 1.7
- What a monster does with a move reads right when the verb is more than a word ("calls the dark", not "call the darks")
- Measured on seeds 1 to 80: the auto pilot wins 37 games and dies in 43
- Games saved by an older version are not loaded (save version 0.52)

## 0.51.0 (2026-12-13)

- Two more gases in Avernus, made of what gas already is (`GASES` in terrain.nox, with a new `turns` for how long a breath holds): paralysing gas, which thins out fast and holds whoever breathes it, friend or foe, while it lasts; and dark smoke, which puts out the light of whoever stands in it (the condition of the potion of darkness, for as long as one is inside). Each comes as a potion (paralysis is rare) and as a trap in the floor (paralysis from depth 4)
- A move that lets a gas out where it is aimed (`gas`, `volume` and `reach` of a move; `moves.Breathe`): caustic breath. The marsh troll has it, a troll from depth 5 whose breed `breathes` gas as air, so it walks through its own cloud; the hero learns the move by seeing it, as any other
- A step now notices what is hidden two cells away, a little more often (`rules.senses.glance`): traps are found before they are stepped on more often than not
- The auto pilot, cut off from the stairs (a bridge burned behind it), jumps into a chasm it can reach, once it can take the fall; it used to search for a secret door for ever
- Measured on seeds 1 to 40: the auto pilot wins 21 games and dies in 19
- Games saved by an older version are not loaded (save version 0.51)

## 0.50.0 (2026-12-13)

- Hidden traps in the floor of Avernus, two on the first level and five on the last: one lets out caustic gas, one confusion gas, one bursts into flames (from depth 2), one rings a bell that wakes whatever would hear a howl from there and sends it after the hero who rang it. They are data (`TRAPS` in terrain.nox, laid by `terrain.lay`, sprung by `terrain.spring`). A trap is floor to see until a search finds it (the same search that finds secret doors, so a ring of awareness helps) or someone springs it in sight; monsters walk into hidden ones as the hero does. A found trap is a tile of its own (`level.TRAP`, tile 26 of the sheet) that paths go round (`rules.levels.shunned`), the hero's and the monsters' alike; a step onto one by hand still springs it
- Measured on seeds 1 to 40: the auto pilot wins 19 games and dies in 21; it springs 2.9 traps a game, monsters 6.7, and it finds 3.4 before stepping on them
- Games saved by an older version are not loaded (save version 0.50)

## 0.49.0 (2026-12-13)

- Weapons made to be thrown in Avernus: throwing knives, spears and javelins. They come in numbers like arrows (a kind's `count`, with a `plural` for its name), do their own damage when thrown (`thrown`), lie where they land and never break; a throw takes one of them and leaves the others in the pack. Whoever throws (the auto pilot, goblins) reaches for them before a spare weapon
- Fixed: a torch on a wall could be walked onto, as a barricade could before 0.47.1; a step now fails on anything that is no floor (the auto pilot walked through one into a barricaded room on seed 30)
- Measured on seeds 1 to 40: the auto pilot wins 23 games and dies in 17
- Games saved by an older version are not loaded (save version 0.49)

## 0.48.0 (2026-12-13)

- Weapons in Avernus whose blow leaves something, by the fields that what is shot already has (`gives` and `turns`, `fire`, and a `chance`): the poisoned dagger, the flaming sword (it sets dry grass alight under whom it hits) and the chilling mace, which slows. Thrown, they do the same; monsters use them as any weapon. `Game.inflict` is the one place that does it, for blows, throws and shots
- Measured on seeds 1 to 40: the auto pilot wins 24 games and dies in 16; it poisons with the dagger 1.6 times a game
- Games saved by an older version are not loaded (save version 0.48)

## 0.47.2 (2026-12-13)

- Fixed in Avernus: the auto pilot stopped for good when it unlocked a vault (only the simulator started it again); it now goes on and takes its pick, and the other autopilots still stop there for the player to choose
- Fixed: the last step of a walk to where the player pointed is the hero's own, so a tap or a click on a thing on an altar takes it, instead of "step on it yourself"

## 0.47.1 (2026-12-13)

- What shoots and what is shot have places of their own in Avernus, as the weapon in the hand has (`ranged` and `quiver`): using a bow or a sling from the pack makes it the one to shoot with, using arrows or stones puts them in the quiver, and a shot needs both. The pack and the sidebar show them; the auto pilot and the monsters ready theirs by the rule everyone has (`items.choose`), and a goblin archer starts with its own ready
- What is picked up goes to its place if that is empty, for everyone: a weapon to the empty hand, an armour on, what shoots and what is shot to theirs (a ring is still put on by choice)
- Fixed: a barricade could simply be walked onto, by the player too; only fire clears it now, as meant
- Fixed: a lunge could pass a corner that no step may cut, and so carry its maker into a closed place
- Fixed: the auto pilot went back and forth before a vault's thing too heavy for it to carry
- Measured on seeds 1 to 40: the auto pilot wins 26 games and dies in 14, none runs out of turns
- Games saved by an older version are not loaded (save version 0.47.1)

## 0.47.0 (2026-12-13)

Bows, arrows and those who shoot them in Avernus, and weapon runics that are felt:

- Weapons that shoot (a kind's `shoots` and `shot`): the short bow, the long bow, the crossbow and the sling. What they shoot is a new category of item that comes in numbers (`count`): arrows and stones, and fire arrows, poisoned arrows and slowing arrows (a kind's `fire`, or `gives` and `turns`, the conditions that are already there). One that is shot lies where it lands unless it breaks (`breaks`), and those of a kind join in the pack and on the floor
- A new move, shot, for everyone: it needs something to shoot with and something to shoot, both carried, not held (`items.loaded`); the weapon's accuracy, enchantment and runic count for the shot. The hero learns it by seeing it made three times, as any move; using arrows in the pack makes them the ones shot first
- The goblin archer (from depth 6) starts with a short bow and arrows (a breed's `starts`), steps back from an enemy nearer than its `keeps` while it has arrows, and leaves what remains when it dies. Goblins and shamans may learn to shoot
- Weapon runics, as chosen: the chance of a runic counts with the item's own enchantment, no longer less for a lack of strength; three in five weapons and armours are enchanted (were two in five), two in five of those for the worse (was half). On the 40 seeds the hero's runics now work 1.3 times a game (paralysis, slowing, confusion)
- Measured on seeds 1 to 40: the auto pilot wins 20 games and dies in 20 (0.46.0: 30 and 10)
- Games saved by an older version are not loaded (save version 0.47)

## 0.46.0 (2026-12-13)

New monsters for the deeper levels of Avernus, and a pilot that picks its fights better:

- The cave troll (from depth 4): slow and often asleep, with a blow worth four of a goblin's
- The bloats: they do no harm, drift toward the hero and let a gas out when they die (a new trait of a breed, `bursts`, with the gas and how much of it): the bloat (caustic gas, from depth 4), the giddy bloat (confusion, from 5) and the marsh bloat (methane, from 6). A breed whose damage is 0 never strikes
- The shade (from depth 7) sees through the dark and makes a new move, gloom: it puts out its enemy's light (the condition of the potion of darkness). A move can now put a condition on the enemy by data (`gives`, `turns`); the hero learns gloom as any move, and making it darkens the hero itself
- The auto pilot takes what lies on an altar outside a vault (a key, most often), so traps spring in measured games too (3 a game on the 40 seeds)
- Fixed: the auto pilot chose the enemy nearest as the crow flies, which could be one around a corner that it cannot strike while another stood next to it; it now chooses by the steps to it. It also strikes an enemy next to it that stands in gas or fire
- Measured on seeds 1 to 40: the auto pilot wins 30 games (0.45.1: 7 to 10), nearly all of the gain from the fix above; the numbers were tuned for the pilot that fought badly, and are now too easy
- Games saved by an older version are not loaded (save version 0.46)

## 0.45.1 (2026-12-13)

- Fixed: a vault made what it held good by its enchantment only, so a cursed runic (mercy, plenty) could sit on a sword that looked a prize; what a vault holds now carries nothing for the worse
- The auto pilot leaves alone a monster it knows no way to (over a chasm, behind a locked door), and the walk to a narrow place counts as part of its wait there: none of the 40 measured games runs out of turns any more
- The simulator counts every blow struck with a runic weapon, by runic
- Games saved by an older version are not loaded (save version 0.45.1)

## 0.45.0 (2026-12-13)

A first round of balance for Avernus, measured on 40 games of the auto pilot (seeds 1 to 40): it wins 10 of them, where it won 4:

- Numbers: jackals live from depth 2 and howl again only after 60 turns (was 20); a poisoned blow poisons for 3 turns (was 5) and one time in five (was three in ten); a rat bites for 1 to 2 (was 1 to 3); goblins are faster (speed 10, was 8); a firebolt is learnt after seeing 3 (was 5); the war axe needs a strength of 16 and banded mail 15 (were 19 and 17); potions of strength and all rings are found more often; levels have more vaults, barricaded rooms and goblin camps
- The auto pilot leaves gas and fire and walks around them (`terrain.harmful`, `rules.pilot.leave`); lets monsters that run away run (`Monster.retreating`); goes on to where it last saw its enemy; takes a stand only against those that come for it; and no longer steps back and forth for ever in five situations that the simulator showed
- Fixed: with more than one vault on a level the auto pilot could stand before the thing it wanted without taking it
- The simulator counts more: the conditions each breed is put under, the runics that work, searches and secret doors found, traps sprung; a game that runs out of turns is listed with what the pilot was about; the JSON report lists every game with its seed
- Games saved by an older version are not loaded (save version 0.45)

## 0.44.3 (2026-12-13)

- Avernus in the hand layout: the lines to choose in the screens are three rows tall, like the buttons of the right column, with their text in the middle; a page of the pack holds five things

## 0.44.2 (2026-12-12)

- The icon is black and white with bluish slate greys and a red flame, and its corners are square

## 0.44.1 (2026-12-12)

- Lucerna has an icon of its own, a lamp of 24 pixels a side: the window shows it, the Windows program carries it, and the Android app has it for its launcher icon in place of SDL's. `art/icon.py` draws it in every form the builds need

## 0.44.0 (2026-12-12)

Avernus plays itself to be measured, and its pilots know their work:

- A file `avernus.sim` in the game's store has the auto pilot play a number of games without being watched, about a thousand turns a second, and writes a report (`avernus.report`, `avernus.report.txt`): how the games ended, how deep they got, what killed the hero, and how often everything happened (`games/avernus/sim.nox`, `Game.count`). The same seeds give the same report
- Explore only explores: it stops and says so when a thing on the floor, the stairs or a locked door comes into view, goes for none of them by itself, and no longer walks on to the stairs
- The hero's curiosity is a number like a monster's, 0.5 to begin with (`rules.hero.curiosity`): as curious as it is, the auto pilot tries what it does not know, takes the thing it would have from a vault (`items.prize`), and searches for what is hidden when the stairs are not found or a door stays locked (`rules.pilot.hunts`, `apart`). The potion of bravery and the ring of curiosity raise it
- The auto pilot fights more than one enemy from a narrow place, if one is near (`tactics.stand`, `rules.pilot.stand`, `wait`), and no longer makes the howl it has learnt; only the pilot that plays uses the hero's things
- Fixed: an actor with both fingers full kept trying to put on a ring it did not know
- Games saved by an older version are not loaded (save version 0.44)

## 0.43.0 (2026-12-12)

The numbers of Avernus in one place:

- `games/avernus/rules.nox` has the numbers the rules count with, about 120 of them in 12 groups (hero, combat, senses, load, turns, terrain, levels, monsters, pilot, items, moves, pace), each with a line on what it sets. The modules read them from there; the numbers that had no name in the code have one now. No number changed: three saved games of 3000 actions each play again to the same state as before
- A file `avernus.start` in the game's store begins new games another way, to try things out: a seed, a depth to start on, and items in the pack. The saved game keeps how it began

## 0.42.0 (2026-12-12)

Game controllers:

- A controller presses keys: its buttons are `pad_a`, `pad_b`, `pad_x`, `pad_y`, `pad_lb`, `pad_rb`, `pad_lt`, `pad_rt`, `pad_start`, `pad_view`, `pad_ls`, `pad_rs`; the left stick and the D-pad are eight directions (`pad_up`, `pad_upright`, ...) that repeat while kept, and the right stick the same as `pad2_up` and so on (`src/core/pad.*`)
- Avernus is played with one: the commands have their buttons in `ui.COMMANDS` (`pad`), and in the screens, while aiming and in a replay the buttons stand for keys (`ui.PAD`). The left stick and the D-pad walk and choose, the right stick looks around, A takes and B goes back
- A new command, act (enter, or A): takes the stairs the hero stands on, or fights the nearest monster
- The help lists every command as a line that does it when chosen, by pages where the lines are tall
- The hints beside what can be chosen follow what was used last: the key, the picture of the controller's button (16 new tiles of the sheet), or nothing after a tap. The lines of the screens no longer spell their keys themselves

## 0.41.0 (2026-12-12)

A sheet for the font and the tiles, and Avernus laid out for a hand:

- `screen.open([sheet = "sheet.png"])` takes the font and the tiles from one picture, 16 cells wide: 16 rows of glyphs, then rows of tiles from 0. `lucerna --font-picture FILE.png` writes the built-in font as a picture to start one from
- Avernus draws with one sheet: the built-in font copied into it (`art/font.png`, to draw over), the tiles of the level, and pictures for its buttons. `tiles.png` is gone
- Its screen is laid out by data (`ui.LAYOUTS`): `desk` is the screen as it was, `hand` is for a phone: a grid of 60 by 27 that grows to fill the screen, a column of big buttons with pictures right of the map, lines of the screens two rows tall, screens over the whole window, and pages of 7 items. While aiming or looking, the buttons are those of the aim. Android starts in `hand`; F3 or the menu changes the layout, and the choice is kept
- The sidebar wraps what is too long for it instead of cutting it

## 0.40.0 (2026-12-12)

One way to work every screen of Avernus, with the keys alone or the pointer alone:

- The commands are a table (`ui.COMMANDS`): keys, name, what the help says, whether the sidebar shows a button. The keys of the game, the sidebar and the help are made from it
- Every screen is the same box: up and down choose a line, enter takes it, its letter still does so at once, the mouse chooses the line it moves over, and the last line always goes back. Escape, a right click and a click beside the box go back one screen, everywhere
- Escape in the game opens a menu (help, messages, tiles, save and leave) instead of leaving at once; `?` is the help. The end of a game is a screen with the same choices as lines
- Looking around: `v` puts a cursor on the map that the direction keys and the mouse move, with what is there described; enter goes there or attacks, as a click does. Tab looks at the nearest monster and then the next, and a long press on the map looks at that cell. Aiming a throw is the same cursor, and has a line to let go
- The moves kept ready are buttons in the sidebar

## 0.39.0 (2026-12-12)

The pointer and the display, for games played by touch:

- A mouse and a finger are one pointer with more to say. The left button, or a finger, clicks when it is let go on the cell it went down on (it used to click going down); kept down for 0.4 seconds it is a hold, and moved to another cell while down it is a drag. `screen.run` takes `hold(x, y)` and `drag(fromX, fromY, x, y)` for them
- `hover(nil, nil)` says the pointer is over no cell any more: it left the window, or the finger was lifted. Avernus no longer keeps a cell lit under a finger that is gone
- `screen.display()` gives where the grid is shown: the room for it in pixels, the pixels a point, whether there is a touch screen, and the system. `resize()` of `screen.run` is called when it changes, so a game can choose its grid by the screen
- The grid keeps clear of the rounded corners and the camera of a phone

## 0.38.0 (2026-12-12)

Rooms drawn by hand, as data:

- `rl.dungeon` takes `plans`: rooms as rows of text (`.` floor, `#` rock, any other character a mark), a `planned` chance of a room being one of them, and `solid`, the marks that are rock. It puts a plan down turned and mirrored any of the eight ways, fills in none of it as a dead end, and gives back which plan a room is (`room.plan`) and where its marks came to lie (`room.marks`); what a mark means is up to the game. A plan whose floor is not of one piece, is shut at its middle or does not reach each side where a door can lead on is an error that names it
- The cross and the round room are no longer built into `rl.dungeon`: they are plans like any other. The option `shapes` is gone; `caves` is the chance of a cave, the one shape still generated. A room's `shape` is `"rectangle"`, `"cave"` or `"plan"`
- Avernus has `rooms.nox`, a list of 22 rooms: crosses and round rooms, pillared halls, a crypt, a torchlit rotunda, a garden with a pond, a flooded hall, a fungus grotto, an island in deep water, a bridge and a keep over a chasm, a sanctum behind a door. A plan may have a `weight`, a range of `depth`, and `last = false` if it needs a level below. To add a room, draw it there
- `level.MARKS` says what each mark is (torch, grass, fungus, shallow and deep water, chasm, bridge, door, a thing to find) and `level.LIGHTS` which tiles shine, for rooms and machines alike (save version 0.38)

## 0.37.0 (2026-12-12)

Bigger lakes and chasms in Avernus, and a better guise:

- A pool is tried at its full size first (a lake in a field of 49 by 27, a chasm in one of 37 by 21) and then smaller and smaller, as Brogue lays its lakes: they come out about four times as large, on nearly nine levels in ten. The sizes are data of `level.POOLS`
- While the hero hallucinates, the health of a monster in the sidebar shows on the scale of the breed it seems to be, so the numbers do not give it away (save version 0.37)

## 0.36.0 (2026-12-12)

Avernus has hallucination, after Brogue:

- A potion of hallucination, and the condition it gives for 150 turns: while the hero hallucinates, every monster seems another breed at each turn, by its glyph, its name in the messages and the sidebar, and its description; the colours of the level, the items and the monsters dance a few times a second
- Only what is shown changes: the rules do not, the looks roll their own chance (`game.sparks`), and a replay plays the same. `Monster.seems()` gives the breed a monster looks like, `Monster.disguise(key)` sets it, and `Game.dream()` deals them out
- Two more colours of potions (save version 0.36)

## 0.35.0 (2026-12-12)

The fifth and last step of the level generator plan: lakes, chasms and bridges.

- `rl.blob(width, height, rng)` gives a blob as Brogue makes them: smoothed noise, of which the largest piece is kept
- Avernus lays pools over the rooms and corridors of most levels: a lake (deep water with shallows at its rim) or a chasm, over a room, give or take. Rock inside one goes under too, so there is a view across; doorways, the stairs and the middle of every room stay dry, and no pool cuts anything off. A corridor crosses a lake as a ford and a chasm as a bridge of wood
- Deep water is no way through for anyone. Shallow water does not burn, and wading into it puts one out
- A step into a chasm is a fall to the next level, with a few points of damage: a way down, or a way out of a fight. No autopilot takes it, and the last level has none. A monster that stumbles in is gone, and leaves what it carried at the edge
- A bridge burns like grass and leaves the chasm; whoever stands on it then falls
- `level.blocked(tile)` is the one rule for what no one walks on; a level keeps `inRoom`; `stats.cure`; `actions.Fall`; six more tiles in `tiles.png` (save version 0.35)

## 0.34.0 (2026-12-12)

The fourth step of the level generator plan: traps, barricades and camps.

- Two more places for a vault's key, both traps: on an altar at a dead end full of dry grass, or at a bare one. Taking the key springs the trap: fire, or caustic gas, by the way out. A machine may have a `trap`, and `machines.spring` sets it off when its thing is taken
- What lies on an altar is taken only by a step of one's own, never by an autopilot or a monster, and is known at sight: the rule of the vaults, now for every altar. So an autopilot stops short of a trap
- A barricaded room on about half of the levels: loot behind a barricade of dry wood, a wall until it burns. A potion of incineration lies on an altar somewhere on the level; a firebolt or any fire next to it does as well
- A goblin camp on some levels from where goblins live: two or three of them awake around their loot, by torchlight
- `machines.nox`: a gate's `key` names the kind of item that opens it and holders say which they hold; features may fill `all` of a site, and a pack may be of a `breed` and a `size`. `monsters.spawn` takes the size of the pack (save version 0.34)

## 0.33.0 (2026-12-12)

The third step of the level generator plan: keys, locked doors and vaults.

- Every Avernus level has a vault: a dead end behind a locked door of iron, with three things on altars, known at sight and never cursed. Taking one shuts cages over the others. It is a vault of any things, an armoury, a library or an apothecary
- Its key is somewhere on the level, in a holder built with the vault: a hiding place behind a secret door, under a sleeping pack at a dead end, or carried by a monster (its description says so). Walking into the locked door with the key opens it and uses the key up; a key does not leave its level
- The same rules for all: a monster that carries picks the key up when it sees it, as any item, and drops it when it dies; no monster and no autopilot takes a thing from an altar
- The autopilots pick up the key and open the door, and stop there: what to take is the player's choice, by a step of their own. They leave the vault alone until then
- `machines.nox`: a blueprint may put another tile in a nook's doorway (`gate`), have `variants`, be a `vault` and need a `key`; `HOLDERS` are the blueprints for where a key is; features may ask for a `spread` of cells, an item of some categories, a key or a `keeper`
- `items.random` takes the categories to pick from; `items.keyOf(actor)`; `actions.Unlock`; three new tiles (locked door, altar, cage), the tiles picture has a second row (save version 0.33)

## 0.32.0 (2026-12-12)

The second step of the level generator plan: chokepoints and machines.

- `rl.chokes(cost)` gives the chokepoints of a map: for every open cell, how many cells blocking it would cut off from the rest (Brogue's choke map). The doorway of a dead-end room is worth the room's size
- `games/avernus/machines.nox` builds what a level has besides rooms and corridors, from data, after Brogue's machines: a blueprint names a kind of site (a room, the corridors, or a nook: what lies behind a door that is the only way in), how many a level gets, and its features (a tile, a pack or an item, and where it goes: any cell, the farthest, a patch, a trail, a wall). One that claims its site keeps it from the others; a level lists its `machines` and the cells `claimed`
- The torches, grass, fungus and gas vents of a level are machines now, placed as before
- A new machine, the nest: behind a door that is the only way into a dead end of 9 to 45 cells, a pack sleeps on an item. One to three a level, more the deeper
- `monsters.spawn` puts a pack on given cells, and `monsters.kinds` lists the breeds of a depth (save version 0.32)

## 0.31.0 (2026-12-12)

The first step of the level generator plan: a better skeleton, on smaller levels.

- `rl.dungeon` takes `shapes`: the chance of a room being a cross, round or a cave (Brogue's cellular automaton) inside its rectangle; rooms tell their `shape`. Corridors keep out of a room's rectangle, and a shaped room always has its middle open and a way to each side
- `rl.dungeon` takes `loopLength`: loops by measure, as Brogue and Hauberk make them. After the dead ends are filled, a wall between two open cells becomes a door if the way round is longer than that many steps
- Avernus levels are 119 by 59 (about four screens) instead of 200 by 120, and there are 8 of them instead of 3: about 45 rooms a level, two in five of them shaped, corridors 31% of the floor instead of 40%, and the farthest cell less than half as far thanks to the loops. A level takes the autopilot about 2100 turns instead of 8000
- Goblins come from depth 3 and shamans from depth 5; monsters, items, torches and vents are spread over the 8 depths (save version 0.31)

## 0.30.0 (2026-12-12)

Avernus plays on its own:

- `autopilot.Auto` (key A, or the sidebar's new "A  auto" button) fights the awake monsters in view, the nearest first, by `tactics.attack`; at a quarter of its health with no known potion of healing it runs, to the stairs if seen, else down a safety map, unless a monster in view is faster; with none awake in view it rests when below 70% health, explores and picks up, searches for secret doors when nothing is left and no stairs were found, and goes down the stairs. Only a key or a click stops it (or death, or the way out); it goes on to the next level
- `tactics.safety` (Brogue's safety map, now also behind `Game.safety`) and `tactics.outrun`
- The autopilots share a base class `autopilot.Pilot` (`steady`, `lasting`: whether it goes on to the next level); `autopilot.explore` gives one step of exploring

## 0.29.0 (2026-12-12)

Avernus fights on autopilot:

- `games/avernus/tactics.nox` holds how to fight (a move, a throw or bolt now and then, a step closer or a blow), taken out of the monsters; monsters fight by it as before, and so does the hero's new autopilot
- A click on a monster in the sidebar's list, or on one farther away on the map, fights it: the hero takes care of its things as on any autopilot (a known potion of healing, a better weapon), makes its moves, throws what it would spare and strikes. Messages do not stop it; it stops when the monster dies, another creature comes into view, the hero falls to a third of its health, it loses the monster, or on a key or click
- `Game.disturb` leaves a steady autopilot going; a key or a click stops any

## 0.28.2 (2026-12-12)

Avernus's texts, read through (save version 0.28):

- The end screen names what killed the hero by its cause: "killed by poison", "killed by fire", not by the condition ("killed by poisoned")
- Moves have a verb for messages: "You have learned to cast a firebolt", "You cannot lunge there", not "learned to slowness"
- Two scrolls never share a title any more (two of the same could come up), and titles are two words of two syllables
- Clearer wording here and there: the welcome, pack and aiming prompts (a click works as well as a letter), the death message without "Press Enter", item, ring and runic descriptions

## 0.28.1 (2026-12-12)

- The hello game is gone: Avernus is the one example game, and the smoke test runs only it
- Each master build puts the Android package into the `android-latest` prerelease, for a phone to download directly

## 0.28.0 (2026-12-12)

Lucerna builds for Android, as a package of one game:

- `android/` is SDL's Android project (its Java classes from SDL 3.4.22, under SDL's zlib licence) with an activity of Lucerna's that starts `<game>/main.nox` from the package's assets; `gradle assembleRelease -Pgame=hello` picks another game than Avernus
- On Android the program is the shared library `libmain.so`, with SDL linked in, instead of the `lucerna` executable
- Android's back button is escape, also to quit after a script failed; a tap is a left click (SDL's own touch-to-mouse), and the grid fills the screen by whole steps as it does a resized window
- CI builds the Avernus package for arm64 and x86_64 and keeps it as the artifact `lucerna-avernus-apk`, signed with the debug key so that it installs as it is

## 0.27.0 (2026-12-12)

Replays in the example game can be controlled, and go back, forward and load fast:

- A bar under the map shows the action of the replay and of how many, the depth, the turn and the speed; a click on the bar goes to that point
- Space pauses; right and left step one action on or back; up and down change the speed (six speeds); home and end go to the start and the end; page down and page up (or `>` and `<`) go to the next level, or the start of this one or the one before; the sidebar lists the controls as buttons
- Every 500 actions the game keeps a copy of itself (Nox 0.70's `clone`), so going back, or far forward, plays on from the nearest copy before the action instead of from the start: under a second instead of seconds
- The latest copy is saved too (`avernus.snapshot`, with Nox's `serial`), so loading a game plays only the actions after it: 0.2 to 0.6 seconds instead of over 6 for a game of 3000 actions. Loading a game without one, or with one of another game or version, plays it from the start as before
- Loading a saved game shows a bar of how far it has got
- Fields and random generators of `rl` copy with `clone` and write with `serial` (their `clone`, `save` and `load`); `turn.Loop` keeps whose turn it is in `current` and has `detach` and `restart` for snapshots
- Monsters work out their ways to rooms again when the cost of walking changes (a secret door found), as they already did their way to the hero: before, they followed the old ones for the rest of the level. A game saved by 0.26 is not played again (version 0.27 of its saves)
- The two autopilots named like actions are the classes `Resting` and `Searching` (still `autopilot.Rest` and `autopilot.Search`): a snapshot finds classes by name
- The program reads a game's scripts through SDL (`SDL_LoadFile`), as it already read its pictures, so they can also come from an Android package later; `Script::setReader` sets how, and the tests still read straight from the disk. Picture names are passed to SDL as UTF-8 on Windows too
- Nox 0.70.0

## 0.26.1 (2026-12-12)

- `turn.Loop` ends when its `player` dies; the other actors took turns forever before, and the script was stopped with "Step limit reached"

## 0.26.0 (2026-12-12)

The example game is called Avernus now, after the Roman entrance to the underworld (`games/avernus`, saved as `avernus.save`), and plays with the mouse alone:

- Every command of the sidebar is a button, and every line of the pack, item, moves, message and ending screens that a key would pick, lit under the mouse
- A click next to the hero steps there, or attacks the monster there; a click on the hero rests, or goes down the stairs; with an enemy in sight, or on a monster farther off, a click takes one step towards it instead of travelling
- A right click closes a screen, as escape does; a click on the map closes the pack, moves or messages
- Long messages wrap, in the log above the map and on every screen; what is under the mouse wraps in the sidebar and ends in "..." where it does not fit above the commands
- Pages of the pack and moves turn by clicking too

## 0.25.0 (2026-12-11)

A review of the example game for rules that differed between the hero and monsters:

- One rule of sight for everyone (`Game.seesCell`): monsters see items to go for, and each other, by their sight, darkvision and the light, as they see the hero
- Everyone who sees a potion, scroll or ring used, or a potion shatter, learns what it is if it can, monsters as well as the hero (`Game.witnessItem`)
- A blow between monsters out of the hero's sight is no longer told, and only a fight the hero is in makes the hero loud
- Gas and fire spread at the pace of the world (`Game.time`), not of the hero, so haste or a heavy load does not change how fast they go
- Saves of 0.24 do not load

## 0.24.0 (2026-12-11)

In the example game, moves to learn:

- Everyone knows some moves and uses at most two of them (`moves.SLOTS`); a monster starts with its breed's
- Seeing a move made often enough teaches it (`learn` in `moves.MOVES`: 3 to 5 times), by the same rule of sight for everyone (`Game.beholds`); the hero learns any move, a monster only those its breed lists in `learns.moves` (`learns.items` is the old flag for items), and uses it if it has a slot free
- One action makes a move for the hero and monsters alike (`moves.Make`), saved with the game; it fails when the move is not in use, not ready again, or does not fit the cell
- `a` shows the hero's moves, a page of them, and those seen but not learned yet; a letter puts one to use or takes it off; `1` and `2` make them, aiming the ones that need a target; the hero's howl is a challenge that calls the monsters to it; poison works by itself on the hero's blows too
- Saves of 0.23 do not load

## 0.23.0 (2026-12-11)

In the example game, weight and a pack with pages:

- Every item weighs something, in points of strength: a ring 0.05, a scroll 0.1, a potion 0.2, a dagger 1 to banded mail 6
- What an actor carries is its load (`stats.refresh`, the same for the hero and monsters): every point over its strength makes it 10% slower and louder, and at one and a half times its strength it cannot move
- Nobody picks up what would make it unable to move; monsters and the autopilot also leave what would slow them down, and go only for what does not (this replaces the four items a monster could carry, and the 26 of the hero)
- The pack has no limit of letters any more: it shows pages of 20 items, lettered a to t, that left and right turn; the pack and the sidebar show the load
- Fix: a brave hero on autopilot drew its chance to try an unknown item from the game's dice, which a replay never draws again, so the replay could go another way; it has a generator of its own now
- Saves of 0.22 do not load

## 0.22.0 (2026-12-11)

Saved games and replays:

- The `store` module: `store.write`, `store.read` and `store.remove` keep a game's files in the user's folder for it, or the one `--store DIR` gives
- In the example game, a game is its seed and the hero's actions: it is saved every 25 actions and on quitting, and played again at once on the next start, to the very same state; death or victory removes it
- After death or victory, `r` replays the game from its start
- The hero acts at most once a frame, so that the turns run alike whether played or played again; the looks of fire take their chance from another generator than the game's
- CI: the Linux job leaves out the runner's Microsoft package source, whose outage failed a run

## 0.21.0 (2026-12-11)

Tiles and animation:

- `screen.open` takes `tiles`, a PNG picture of square tiles, and their side, `tile`; the tiles go into the same atlas as the font, so text and pictures are drawn from one texture
- `screen.tile(n)`: the character of tile `n`, `0xE000 + n`; a tile keeps its own colours, which the cell's colour multiplies, so `screen.shade` lights tiles too
- `screen.animate(glyph, frames, seconds, scatter?)`: a cell shows the frames, tiles side by side, in turn, in step or scattered
- Cells are as big as the larger of a glyph and a tile; the font is drawn bigger to fit
- The atlas is RGBA now: glyphs in white with their coverage as alpha, tiles as drawn

In the example game:

- F2 switches the level between characters and tiles (`tiles.png`, drawn by `art/tiles.py`): walls, floor, doors, stairs, vents, and flickering torches, fungus, grass and fire

## 0.20.0 (2026-12-11)

Spreading terrain in the example game, after Brogue and Hauberk (games/delve/terrain.nox):

- Gas drifts: every turn each cell shares its gas with the open cells around it, and some fades away; where two gases meet, the stronger takes the cell
- Potions of caustic gas and confusion let out a cloud where they are drunk or shatter; whoever stands in it is poisoned or confused, unless their armour is of respiration
- Fire: dry grass grows in some rooms and burns, spreading to the grass around and leaving bare floor; whoever stands in fire catches fire, and whoever burns sets the grass under them alight; fires light up all around
- Firebolts set alight the grass they fly over and where they end; a new potion of incineration bursts into flames
- Deeper down, vents puff out swamp gas, which explodes, the whole cloud at once, when fire touches it
- New armour runics: dampening (fire does not catch on you) and the cursed immolation (now and then, when hit, it bursts into flames)

## 0.19.0 (2026-12-11)

Coloured light:

- `rl.light`: coloured lights, fading with distance and stopped by walls, added up per cell into red, green, blue and brightness fields
- `rl.fov` may take a field of brightness: past a darkvision radius, only lit cells are seen
- `screen.shade`: tints a rectangle of cells by a light, only where a mask allows

In the example game, the same rules of light and sight for the hero and monsters:

- The hero carries a lamp; some rooms have a torch on the wall, fewer the deeper; glowing fungus grows in the corridors; the goblin shaman glows, and whatever burns lights up all around
- What is in sight is tinted by the light on it; one sees a cell far away only if it is lit, and in the dark only as far as one's darkvision
- Monsters see the hero by the same rule, with a sight and a darkvision of their own (rats are short-sighted but see in the dark), or hear the hero fight
- A potion of darkness puts out the hero's lamp and gets the eyes used to the dark: hard to see; a potion of blindness and the blinding runic blind for a while
- The ring of light makes one's own light shine farther; new ring and armour suffix of darkvision

## 0.18.0 (2026-12-11)

Monster moves in the example game, after Hauberk (games/delve/moves.nox):

- A breed lists its moves as data: when each may be used, how likely, and how long it then waits
- The jackal howls, waking and calling every monster within 14 steps; the rat's bite may poison; the goblin lunges from two steps away with a blow that always hits
- A new monster, the goblin shaman, casts firebolts and slowness with the same bolts the scrolls cast
- A monster's description lists its moves

## 0.17.0 (2026-12-11)

Runics and bolt scrolls in the example game, after Brogue (games/delve/runics.nox):

- Weapon runics, on a blow that lands: speed, quietus, paralysis, slowing, confusion, slaying (one kind of monster), and the cursed mercy and plenty
- Armour runics, on a blow taken: mutuality, absorption, reprisal, immunity (one kind of monster), respiration (splashed gas), reflection (thrown items and bolts), and the cursed vulnerability, burden and clamour; rings of absorption, reprisal and reflection
- Good runics come on items enchanted for the better and work more often the higher the enchantment and the lighter the weapon, with Brogue's formula; cursed ones on a third of those enchanted for the worse
- A runic shows itself the first time the hero sees it work, in a monster's hands too
- Scrolls of firebolt, lightning, slowness and negation cast a bolt with the same aiming as throwing; goblins cast those they know at the hero
- New conditions: paralysed and burning

## 0.16.0 (2026-12-11)

Strength in the example game, after Brogue:

- Everyone has a strength (the hero 12, a goblin 14); a potion of strength adds one for good
- Weapons and armour ask for a strength (dagger 12, sword 14, war axe 19; leather 10, scale 13, banded 17): each point lacking counts as 2.5 enchantments less, each point to spare as a quarter more
- The autopilot and monsters choose weapons and armour by what they would do in their own hands; an item's description says what strength it needs; the sidebar shows the hero's

## 0.15.0 (2026-12-11)

Magic items in the example game, after Brogue and Hauberk (games/delve/magic.nox):

- A weapon or armour may have a prefix, always plain to see (keen, brutal, padded, quiet), and armour a hidden suffix (stealth, regeneration, awareness, wisdom) that shows itself once worn; used for 300 turns, a weapon or armour has no secrets left
- Rings: a suffix and an enchantment, cursed below zero, two at a time; unknown ones go by a gem until put on; rings of light and curiosity too
- New stats for everyone, worked out by `stats.refresh` with the rest: stealth, regen, awareness, wisdom (good conditions last longer, bad ones less), sight
- A scroll of identify tells all about an item; monsters read it too
- Weapons and armour are generated as in Brogue: two in five enchanted, half of those for the worse, the weaker ones more often with a suffix
- The autopilot and monsters put on good rings, take off cursed ones, and try unknown rings only when curious

## 0.14.0 (2026-12-11)

Monsters that seek and throw items in the example game:

- A wandering goblin goes for an item it sees within 7 steps, and carries at most 4
- A goblin hunting the hero may throw a spare weapon, or a potion it knows does harm, when nothing is in the way and no packmate would be splashed
- The box over the map while aiming lines up with the messages above it

## 0.13.0 (2026-12-11)

Throwing in the example game:

- `t`, or `t` on an item of the pack, throws it: the nearest monster in sight is aimed at first, tab goes to the next one, and the direction keys or the mouse move the aim; the path it would fly shows on the map
- A thrown item flies at most 10 steps and stops at the first actor or before a wall; a weapon may hit for its own damage, a potion shatters and splashes everyone next to where it breaks, and whoever sees it learns what it was
- The engine's `turn` module has a `Missile` effect, and a `Flash` can wait before it shows

## 0.12.0 (2026-12-11)

Wandering, stealth and scent in the example game, after Brogue:

- Awake monsters of delve wander from room to room with their pack, the first of the pack leading
- A wandering monster notices the hero only when it sees the hero within the stealth range: 14 steps, 7 resting or searching, 28 just after a fight; the sidebar shows it
- The hero leaves a scent; a hunter that loses sight of the hero follows the freshest scent, then the last place it saw the hero, and then gives up and wanders again

## 0.11.0 (2026-12-11)

Secrets, running and the message log in the example game:

- Some doors of delve are secret: they look like walls to the hero, monsters walk through them, and the way to the stairs never needs one
- Searching (`s`) looks five turns, each surer than the last; a secret door next to the hero may also show by itself
- Shift and a direction runs until a wall, a door, stairs, an item or a side passage
- `m` shows the whole message log
- "an azure potion", not "a azure potion"

## 0.10.0 (2026-12-11)

Stats and conditions in the example game:

- Every actor's accuracy, defense, damage, speed and curiosity come from its base and what changes it: its weapon, its armour and its conditions (`games/delve/stats.nox`)
- Conditions that last some turns: poisoned (hurts, stops healing), hasted, slowed, confused (half the steps go astray) and brave (curious)
- Potions of bravery, haste, caustic gas and confusion
- Curiosity decides who gambles on unknown items, by the same rules for all: the hero's is 0, so its autopilot tries unknown items only while brave
- The sidebar lists the hero's conditions; a monster's description tells its own

## 0.9.0 (2026-12-11)

Monsters that use items, in the example game:

- Goblins pick up what they walk over, may start with an item, and drop all they carry when they die
- They use items by the autopilot's rules (better weapons and armour, a known potion of healing when badly hurt) and by two of their own: an unknown potion when about to die, and, if curious, an unknown item when all is calm
- What a breed knows from the start, whether it learns, and how curious it is are data; the hero learns what it sees a monster use

## 0.8.0 (2026-12-11)

Items for the example game:

- delve has potions (healing, telepathy, descent) and scrolls (enchanting, magic mapping) that look different in every game and are known once used, and weapons and armour that differ only in their numbers, which a scroll of enchanting raises
- A lettered backpack (`i`), with a screen for each item to use or drop it
- Using, dropping and picking up are actions any actor can take, and every actor has its own knowledge of the items, so monsters can learn to use them later
- The autopilot picks up the items it sees, takes up better weapons and armour, and drinks a known potion of healing when badly hurt; it never tries an unknown item
- Bigger rooms, and items and monsters in proportion to the rooms
- A box at the end of a game tells how it went

## 0.7.0 (2026-12-11)

Monsters for the example game, and levels larger than the screen:

- `loop.onAct` tells a game of every turn spent; `loop->stop()` ends a loop, for a new level
- delve has rats, jackals and goblins, made from data: they sleep until they hear the hero, hunt it down, and a hurt rat runs away down a Brogue safety map, its pack with it, until it is well again and they come back together
- Brogue's combat in delve: accuracy against defense, damage rolled, no experience
- delve's levels are 200 by 120 cells, and the view follows the hero over them
- The sidebar lists the monsters in sight with their health, and has no background of its own
- Monsters coming into sight stop the autopilot, which does not start while one is awake in sight
- When the hero dies, Enter starts a new game

## 0.6.0 (2026-12-11)

The first part of the example game:

- `rl.dungeon`: levels by Bob Nystrom's Rooms and Mazes, with rooms, winding corridors, doors and a few loops, and no dead ends
- `rl.dijkstra` also takes a field of start values instead of a goal list
- `games/delve`: three levels to walk down, with doors and stairs, a message log and a sidebar that describes what is under the mouse
- The autopilot of delve: explore (`x`), travel where clicked, go to the stairs or down them (`>`), rest (`z`); a key or a new message stops it
- The delve game runs in the tests for a few frames

## 0.5.0 (2026-12-11)

The turn-based game loop:

- The `turn` module, written in Nox and built into the program (`lib/turn.nox`): Hauberk's turn loop with actors, energy and speed, actions that succeed, fail or hand over to another action, and effects that the frame loop plays between turns
- The engine's own Nox modules are found when a game has no module of that name
- The hello game has rats that wake up when they see the @ and chase it down a Dijkstra map; bumping into one bites it
- Script tests run their frames 1/60 of a second apart

## 0.4.0 (2026-12-11)

The `rl` module: the algorithms of a roguelike, in C++:

- `rl.field`: a number for every cell of the map
- `rl.fov`: field of view by symmetric shadowcasting
- `rl.dijkstra` and `rl.downhill`: Dijkstra maps and walking them
- `rl.path`: A* paths; `rl.line`: straight lines
- `rl.rng`: a seedable random number generator whose state can be saved
- `screen.put` with a `nil` glyph keeps the cell's glyph
- The hello game shows only what the @ sees, remembers the rest, and walks where it is clicked along the path shown under the mouse

## 0.3.0 (2026-12-11)

Pixel fonts instead of JetBrains Mono:

- The grid is drawn in SDL's built-in 8x8 ASCII font, or in a PNG font of 16 by 16 glyphs in code page 437 order that the game names with `screen.open([font = "font.png"])`
- Cells are the font's size times a whole scale, so the font stays sharp; `screen.open` takes `scale` (points a font pixel, 2 if left out) instead of `size`
- FreeType and the built-in JetBrains Mono are gone

## 0.2.0 (2026-12-11)

The grid is drawn in JetBrains Mono, and the mouse reaches the scripts:

- JetBrains Mono NL is built into the program; every one of its 1363 characters can be used, and one it does not have is drawn as `?`
- Square cells, each glyph in the middle as the font draws it, nothing stretched
- The whole grid is one draw call from one texture
- The window can be resized: cells grow and shrink in whole pixels and stay square, sharp on HiDPI displays
- `screen.open` takes `size`, the side of a cell in points (20 if left out)
- `screen.run` takes `click(x, y, button)` and `hover(x, y)`

## 0.1.0 (2026-12-11)

The first version: a window that runs a game written in Nox.

- `lucerna main.nox` runs a game; `import name;` loads `name.nox` beside it
- The `screen` module: `open`, `run`, `quit`, `cols`, `rows`, `clear`, `put`, `print`, `fill`, `get`
- Key names for the `key` callback: `a`, `up`, `enter`, `shift+left`, ...
- F5 loads the scripts again; a failed script shows its error in the window
- A callback stuck in a loop is stopped after about a hundred million steps
- Glyphs are drawn with SDL's 8x8 debug font, ASCII only, until the font renderer comes
