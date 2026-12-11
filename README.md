# Lucerna

A small roguelike engine: a grid of glyphs and tiles drawn with SDL3,
with the game itself written in [Nox](https://github.com/Aerobird98/nox).

The engine owns the window, the frame loop and the grid. The game, its
rules, its turns and what it draws, lives in Nox scripts. Windows and Linux
are the targets; macOS builds, but nobody tests it.

The grid is drawn in a pixel font: SDL's built-in 8x8 ASCII font, or one
the game brings as a PNG picture. Cells are square, each glyph in the
middle of its cell, and every pixel of the font is drawn as a whole square
of screen pixels, so the font stays sharp at any size.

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
build/lucerna games/hello/main.nox
```

On Windows with MSYS2 (UCRT64), install `mingw-w64-ucrt-x86_64-gcc`,
`mingw-w64-ucrt-x86_64-cmake`, `mingw-w64-ucrt-x86_64-ninja`,
and `mingw-w64-ucrt-x86_64-sdl3`, then build with `cmake -B build -G Ninja`.

## Running a game

```
lucerna path/to/main.nox
```

`import name;` in a game's scripts loads `name.nox` beside the main
script, and `import folder.name;` loads `folder/name.nox`.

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
  click = fun(x, y, button) { ... },// a mouse button on a cell: "left", "right", "middle"
  hover = fun(x, y) { ... }         // the pointer moved onto another cell
]);
```

| Function | What it does |
| --- | --- |
| `screen.open(options?)` | Sets the grid size (`cols`, `rows`, 60 by 34 if left out), how many points a pixel of the font takes (`scale`, 1 to 16, 2 if left out), the `font` (a PNG file beside the main script; SDL's built-in one if left out) and the window `title`, and clears the grid. |
| `screen.run(callbacks)` | Sets the functions the engine calls; any can be left out. |
| `screen.quit()` | Closes the window after this frame. |
| `screen.cols()`, `screen.rows()` | The size of the grid. |
| `screen.clear(bg?)` | Every cell becomes a space on `bg` (black if left out). |
| `screen.put(x, y, glyph, fg?, bg?)` | Writes one character. |
| `screen.print(x, y, text, fg?, bg?)` | Writes text to the right, one character a cell; gives the number of cells written. |
| `screen.fill(x, y, width, height, glyph, fg?, bg?)` | Writes the character into every cell of the rectangle. |
| `screen.get(x, y)` | The character of a cell, `nil` outside the grid. |

Cells are counted from 0, from the top left. A glyph the font does not
have is drawn as `?`. What falls outside the grid
is cut off. A colour is `"#rrggbb"`, `"#rgb"` or a number `0xrrggbb`; a
colour left out (or `nil`) keeps the one the cell has, so a glyph can be
put on a background painted before.

Key names are SDL's in lower case, with spaces as underscores: `a`, `up`,
`escape`, `space`, `keypad_8`, `f1`, and `enter` for Return. `ctrl+`,
`alt+` and `shift+` come first while those keys are held.

A callback that runs for too long (about a hundred million loop turns and
calls) is stopped with an error, so a script stuck in a loop cannot freeze
the window.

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

## Tests

`ctest` runs the core's tests and every script in `tests/scripts`: each
`name.nox` runs as a game, gets the keys in `name.keys` one frame at a
time (`click x y button` and `hover x y` lines are the mouse), and its grid must then match `name.grid` (and its error
`name.error`, if there is one).

## License

MIT, see [LICENSE.txt](LICENSE.txt).
