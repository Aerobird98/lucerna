# The screen module

The grid the game draws on, and what comes in from the player.
The grid is drawn in a pixel font: SDL's built-in 8x8 ASCII font, or one the game brings as a PNG picture.
Cells are square, each glyph in the middle of its cell.
Every pixel of the font is drawn as a whole square of screen pixels, so the font stays sharp at any size.

A game may also bring tiles, pictures a cell in size, animated or not.
They go into the same atlas as the font, so text and pictures are drawn alike.

```
import screen;

screen.open([cols = 40, rows = 20, scale = 2, font = "font.png", title = "My game"]);

screen.run([
  key = fun(name) { ... },
  update = fun(seconds) { ... },
  draw = fun() { ... }
]);
```

## Callbacks

`screen.run` takes the functions the engine calls.
Any can be left out.

| Callback | When it is called |
| --- | --- |
| `key(name)` | A key was pressed: `"a"`, `"up"`, `"enter"`, `"shift+left"` (see [Keys](#keys)). |
| `update(seconds)` | Every frame, with the time since the last one. |
| `draw()` | Every frame, after `update`. |
| `click(x, y, button)` | A click on a cell: `"left"`, `"right"` or `"middle"` (see [The pointer](#the-pointer)). |
| `hover(x, y)` | The pointer moved onto another cell; `nil, nil` when it left the grid. |
| `hold(x, y)` | A long press on a cell. |
| `dragging(fromX, fromY, x, y)` | Pressed at one cell still, and moved to another. |
| `drag(fromX, fromY, x, y)` | Pressed at one cell, let go at another. |
| `slide(dx, dy)` | What is under the pointer was moved by so many cells, or parts of them. |
| `resize()` | `screen.display()` changed. |
| `close()` | The game is left, loaded again or put away: save here. What it returns is kept for `screen.kept()`. |
| `back()` | The editor's debugger asks to step back (see [tools](debugging.md#the-debugger)). |
| `monkey()` | What a player could do now, for `lucerna --monkey` (see [proofs](proofs.md#played-by-chance)). |

`update` and `draw` are called as often as the display shows a frame.
A picture that is as it was is not shown again.
Once nothing has changed or been pressed for a second, they are called ten times a second, until the next change or press.
So a game that waits costs next to nothing.

`close` is called after an error too, so that the game saves what led to it.
Loaded again, it plays to the error again, or past it once the fix is in.
It is also called when the program is put away, and the game goes on after it.
On a phone that is for another app, which may end it without a word.

`back` is called between frames.
It returns `true` if the game went back a step, and calls `debug.break()` where it arrives, so the debugger stops there.

`monkey` gives a list of key names and `[x, y]` cells to click, `[]` while the game is busy.

## Functions

| Function | What it does |
| --- | --- |
| `screen.open(options?)` | Sets the grid, the font, the tiles and the window, and clears the grid. |
| `screen.run(callbacks)` | Sets the functions the engine calls (see [Callbacks](#callbacks)). |
| `screen.quit()` | Closes the window after this frame. |
| `screen.kept()` | What `close` returned before the scripts were loaded again, as plain data; `nil` otherwise. |
| `screen.cols()`, `screen.rows()` | The size of the grid. |
| `screen.clear(bg?)` | Every cell becomes a space on `bg` (black if left out). |
| `screen.put(x, y, glyph, fg?, bg?)` | Writes one character; a `nil` glyph keeps the cell's own, to colour it. |
| `screen.print(x, y, text, fg?, bg?)` | Writes text to the right, one character a cell; gives the number of cells written. |
| `screen.fill(x, y, width, height, glyph, fg?, bg?)` | Writes the character into every cell of the rectangle. |
| `screen.get(x, y)` | The character of a cell, `nil` outside the grid. |
| `screen.tile(n)` | The character that stands for tile `n` (from 0) of the tiles: put it into a cell like any other. |
| `screen.animate(glyph, frames, seconds, scatter?)` | From now on, a cell with `glyph` shows it and the `frames - 1` characters after it in turn, each for `seconds`. |
| `screen.letter(character, drawn)` | From now on, a cell with `character` is drawn with the glyph of `drawn`. |
| `screen.display()` | Where the grid is shown: `[width, height, density, touch, platform, cell]`, the last the pixels a cell of the grid is wide. |
| `screen.down(name)` | Whether a key is held down now: `"w"`, `"left_shift"`, `"mouse_left"`. |
| `screen.take(taken)` | Hides the pointer, or shows it again: hidden, it turns an eye. Its moves come as a `slide` without end, its buttons as keys (`mouse_left`). |
| `screen.keyAt(place)`, `screen.placeOf(name)` | The key that is where a US keyboard has the key `place`, and the place of the key `name` (see [Keys](#keys)). |
| `screen.lay(x, y, width, height, field, fx, fy, mask, looks, ground?)` | Draws a field over a rectangle, each cell as `looks` has it for its number. |
| `screen.shade(x, y, width, height, light, lx, ly, mask?, least?)` | Tints the colours of a rectangle of cells by a light from `rl.light`. |
| `screen.dim(x, y, width, height, light)` | Makes cells `light` times as bright (0 to 1), with the voxels under them. |

Cells are counted from 0, from the top left.
A glyph the font does not have is drawn as `?`.

A colour is `"#rrggbb"`, `"#rgb"` or a number `0xrrggbb`.
A colour left out (or `nil`) keeps the one the cell has, so a glyph can be put on a background painted before.

In play, anything drawn outside the grid is cut off.
In a checking run (`--frames`, `--proof`, `--monkey`, see [proofs](proofs.md)) a likely mistake is an error of kind `"screen"`, at the line that drew it:

- anything written outside the grid;
- text drawn over other text in the same frame, without a background of its own.
  `screen.clear` and `screen.fill` take the text under them away.

## The functions in detail

### screen.open

The window takes the size of the grid unless `window` is `false`.

| Option | If left out | Meaning |
| --- | --- | --- |
| `cols`, `rows` | 60 by 34 | The grid size. |
| `scale` | 2 | How many points a pixel of the font takes, 1 to 16. |
| `font` | SDL's built-in one | A PNG file beside the main script. |
| `tiles` | | A PNG file; see [Tiles](#tiles). |
| `tile` | The font's | The side of a tile in pixels. |
| `sheet` | | One PNG file with the font and the tiles, in place of both; see [Sheets](#sheets). |
| `title` | | The title of the window. |
| `window` | | `false` leaves the window as it is, for a game that chooses its grid by the window (see `screen.display()`). |
| `least` | | `[cols, rows]`, the fewest cells the window may be made to hold. |

### screen.kept

The scripts are loaded again with F5, or when a script is saved.
Plain data is numbers, strings, lists and maps, as JSON keeps them.
It is there only while the main script runs: a game reads it once, as it starts.

### screen.animate

With `scatter`, cells start at different frames, so a room of them does not flicker in step.
`frames` 1 makes it still again.

### screen.letter

It is for a letter a font keeps in the cell of another character (an `ő` where code page 437 has none).
The grid holds the letter itself, so `screen.get` and everything that reads a text see it as it is written.

### screen.display

| Value | Meaning |
| --- | --- |
| `width`, `height` | The room for the grid in pixels, less what the rounded corners and the camera of a phone cut out. |
| `density` | How many pixels a point is: 1 is about 160 an inch, so `width / density / 160` is the width in inches. |
| `touch` | Whether there is a touch screen. |
| `platform` | The system: `"windows"`, `"linux"`, `"macos"` or `"android"`. |

A game can choose its grid by it, and call `screen.open` again from `resize` when it changes.

### screen.lay

One call draws a whole level, much faster than `screen.put` does.
The field's cell `fx, fy` falls on `x, y`.
`looks` has `[glyph, fg, bg?]` for a number: `[(WALL) = ["#", "#808080"]]`; without one, the cell stays.
A look without a background is on `ground` (black if left out).
With a `mask`, only cells where it is not 0 are drawn.

### screen.shade

The light's cell `lx, ly` falls on `x, y`, and `mask` is that of `screen.lay`.
Red, green and blue are each taken times the light's, but never less than `least` times (0 if left out).

## The pointer

A mouse and a finger are one pointer.
The left button, or a finger, clicks when it is let go on the cell it went down on, or one next to it.
A finger trembles, and cells are small.
The click is on the cell it went down on.
Kept down there for 0.4 seconds it is a `hold` instead.

Moved farther while down, it is a `drag` when it is let go (a swipe, or a drag and drop).
The drag goes from the cell it went down on to the one it is let go on.
On its way it is a `dragging` over every cell, so that a game can show what will come of it.
Back where it went down, or one cell from there, it is a `dragging` to where it went down, and nothing if let go.

A hold and a drag do not click.
The other buttons click as they go down.
A finger that is lifted leaves the grid: `hover(nil, nil)`.

Two fingers move what is under them: a `slide`, again and again, by the cells they went since the last one.
They point at nothing, so the first has left the grid then.
A mouse does so with the left button down in a game that has a `slide`, which gets no `drag` from it then.
The wheel of the mouse is a key, `mouse_wheel_up` or `mouse_wheel_down`, once for each step of it.
Two fingers going apart or together press the same ones.

## Keys

Key names are SDL's in lower case, with spaces as underscores: `a`, `up`, `escape`, `space`, `keypad_8`, `f1`, and `enter` for Return.
`ctrl+`, `alt+` and `shift+` come first while those keys are held.

A key is named by what it writes, so on a German keyboard the key right of `t` is `z`.
A game that binds a key for where it is (`w`, `a`, `s`, `d` to move) asks for its place.
`screen.placeOf(name)` is the name of the key a US keyboard has there (`"y"` for that `z`).
`screen.keyAt(place)` is the other way, for showing the player which key to press.

Both keep what is held in front (`shift+z` is at `shift+y`).
The keyboard is part of a [proof](proofs.md), so a run plays again the same on another one.

## Controllers

A game controller presses keys too, named as on an Xbox controller, which SDL makes of the others.
A button is a key as it goes down: `pad_a`, `pad_b`, `pad_x`, `pad_y`, `pad_lb`, `pad_rb`, `pad_start`, `pad_view`, `pad_ls` and `pad_rs` (the sticks pressed).
A trigger pulled past half is `pad_lt` or `pad_rt`.

The left stick and the D-pad are one of eight directions: `pad_up`, `pad_upright`, `pad_right`, `pad_downright`, `pad_down`, `pad_downleft`, `pad_left`, `pad_upleft`.
A direction comes once when taken, and again and again while kept, as a key kept down repeats.
The right stick is the same as `pad2_up` and so on.
What the keys do is the game's.

A key that says what a controller's buttons are marked with comes before its first key, and whenever one of another kind takes over.
It is `pad_kind_xbox`, `pad_kind_playstation` or `pad_kind_nintendo` (any other kind counts as Xbox).
The names of the buttons stay those of their places: `pad_a` is the lower button of the four on every controller.

## Fonts

A font is a PNG picture of 16 by 16 glyphs in the order of [code page 437](https://en.wikipedia.org/wiki/Code_page_437), the layout of most roguelike tilesets.
ASCII sits in its usual place, and the rest of the picture gives the code page's other characters (`☺`, `♥`, `░`, `═`, ...).
The glyphs can be any size, as long as the picture divides into 16 by 16 of them.
A glyph that is not square sits in the middle of a square cell.

In a picture with transparency, a glyph is its pixels' alpha; in one without, their brightness, with magenta (`#ff00ff`) counted as empty.
The `fg` colour of a cell tints the glyph, so draw it in white.
An empty glyph is one the font does not have (the space aside), and is drawn as `?`.

## Tiles

Tiles are a PNG picture of square tiles, left to right and then top to bottom, numbered from 0.
`screen.tile(n)` gives the character of tile `n` (`0xE000 + n`, in Unicode's private use area).
A tile keeps its own colours, which the `fg` colour of its cell multiplies.
White shows it as drawn, and `screen.shade` lights tiles as it lights glyphs.
Transparent pixels show the cell's background.

Cells are as big as the larger of a glyph and a tile, so one must be a whole multiple of the other.
Tiles of 16 pixels with an 8x8 font draw the font twice as big.
The frames of an animation are tiles side by side; `screen.animate` says how many and how fast:

```
screen.open([tiles = "tiles.png"]);
screen.animate(screen.tile(5), 3, 0.15, true);   // a torch: tiles 5, 6, 7
screen.put(x, y, screen.tile(5), "#ffffff");
```

## Sheets

A sheet is the font and the tiles in one picture, so that all a game draws with is in one place.
It is 16 square cells wide.
Its first 16 rows are the glyphs of a font and every row after them is tiles.
Tiles are numbered from 0 (the sheet's first row of tiles is tiles 0 to 15).

`screen.open([sheet = "sheet.png"])` takes it in place of `font` and `tiles`.
To start one from the built-in font,

```
lucerna --font-picture font.png
```

writes that font as a picture, white on transparent, to draw over and to put the tiles under.
