# Contributing to Lucerna

Lucerna is part of the Nox project and follows the rules of [Nox's CONTRIBUTING.md](https://github.com/Aerobird98/nox/blob/master/CONTRIBUTING.md) wherever they apply.
This file repeats the ones that do and says what is different here.

Everything in this repository is written in English: code, comments, commit messages, documentation, issues and pull requests.

## Commits

One commit holds one logical change that builds and passes the tests on its own.
Unrelated changes go in separate commits.

### Subject line

- Imperative mood, as if completing "This commit will ...": `Add the font renderer`, not `Added the font renderer`.
- Starts with a capital letter and has no trailing period.
- At most 72 characters.
- Says what changed, specifically; `Fix` or `Changes` alone is not a subject.
- No type prefixes (`feat:`, `fix:`) and no tags in brackets.
- Code in the subject is written as it appears in the source: `screen.print`, `Grid::fill`.

Documentation-only commits name the file: `Update README`.
Moving the Nox submodule to a newer commit is `Update Nox to 0.70.0`.

### Version numbers

The version is the one in `project()` of `CMakeLists.txt`.
A commit that changes it ends its subject with the new version in parentheses:

    Add the font renderer with JetBrains Mono (v0.2.0)

A commit that does nothing but change the version is `Bump version to 0.2.0`.

- While the major number is 0, anything may still change.
  The **minor** number goes up with every change a game or a player can see.
  That is a module or function of the scripts added, changed or removed, or a change to what the program does or how it draws.
  The **patch** number goes up for fixes and for work that changes nothing but speed or memory.
- From 1.0.0 on, the **major** number goes up only when a game that worked may stop working.
- Changes to documentation, tests and tools alone leave the version as it is.

A commit that changes the version also adds an entry under a heading of the new version.
What changed in the engine goes in `CHANGELOG.md`, said for someone who writes a game with Lucerna.
What changed in Avernus goes in `games/avernus/CHANGELOG.md`, said for someone who plays it or reads it.
An entry is one sentence of at most 30 words, and one change is one entry.
The `docs` test holds every version after 0.199.0 to that.

### Body

The body is optional for small, self-explanatory changes.
When present, a blank line separates it from the subject, lines wrap at 72 characters, and it explains what changed and why.
Trailers (`Co-Authored-By:` and the like) come last, after a blank line.

### Pull requests and merges

- Branch from `master`; one topic per pull request.
- The pull request title follows the subject line rules above.
- Pull requests are merged with a merge commit, keeping GitHub's default message.
- CI must be green before merging: Linux and Windows build and test, macOS only has to build.

## Code style

- C++20.
  Nox itself stays C99 and is used through `include/nox.h` only.
- Formatting is defined by `.clang-format`, the same as Nox's.
  Run `clang-format-18 -i` on the files you touch: ctest's `format_cpp` checks them where it finds that version.
- Nox scripts (the library, the games, the tests) are written the one way `nox -f` writes them: `python3 extern/nox/tools/format.py --root . build/extern/nox/nox` formats them all, and ctest's `format` checks it.
- Types are `CamelCase`, functions and variables `camelCase`, private members end in `_`, constants are `kCamelCase`.
  Everything is in the namespace `lucerna`.
- Comments say why, not what, and are full sentences.

## Colours and contrast

What a game of this repository shows has to be easy to read, and it is measured.
The measure is the contrast of two colours as [WCAG 2](https://www.w3.org/TR/WCAG22/#contrast-minimum) counts it.
It goes from 1 to 1 (the same) to 21 to 1 (black and white).

- Nothing is told by colour alone, nor by sound alone: a word, a sign or a shape says it too.
  A line of a list that is brighter because it is done says that it is done.
- Text is 4.5 to 1 or more against what is behind it.
  Text is the messages, the sidebar, the screens, the hints and what is written on a button.
- A glyph on the level and a picture of the interface (an icon, a controller's button) is 3 to 1 or more.
- The tiles of a level and the pictures of what is on it are drawings, not interface.
  For them this is an aim and not a rule: keep a picture's main shape 3 to 1 against black where the drawing allows.
- What is dim on purpose (what the hero remembers but does not see, a cell in the dark) is outside the rule.
  Say so where it is set.
- A game has one palette, and a colour is written once, there.
  In Avernus that is `games/avernus/outputs/palette.nox`.
  The digit of a colour's name is its step of contrast against black, so the name itself says what the colour is fit for.
  Text takes step 2 or more, a glyph step 1 or more, and step 0 is a background.
- No colour is written as a number anywhere else, in the scripts or in `art/tiles.py`.
  That script checks the steps and the letters on the buttons every time it draws the sheet.
- The models of the voxel view are painted in families of their own, written once in `art/voxels/kit.py`.

## Layers

- `src/core` is the engine's core: the grid and what goes with it.
  It knows nothing of SDL or Nox, so it can be tested and reused without them.
- `src/script` runs the scripts: the Nox VM and the modules the engine gives them.
  It knows the core and Nox, not SDL.
- `src/app` is the program: the window, the frame loop and the drawing, with SDL3.

A game sees only what the script modules give it, so a change to how the program draws never changes a game.

## Tests

- `ctest --test-dir build` must pass.
- What the engine does in C++ is tested in `tests/engine`: a `TEST` in the file of its part.
- Every function of a script module, and every fixed bug a script can reach, gets a script test in `tests/engine/scripts`.
  The test is `name.nox`.
  Beside it, `name.grid` holds the grid it must leave, `name.keys` the keys it gets and `name.error` the error it must fail with.
- A function of a script module gives the number of arguments it takes in its table entry.
  So a wrong count is an `arity` error and not a quiet nil.
- A bug found in a game is fixed with a test that failed before the fix.
  That is a Nox test in the game's `tests` folder, or its proof in `tests/proofs` there ([proofs](docs/proofs.md)).
- No file of the scripts may run fewer of its lines than `tools/coverage.txt` says ([which lines run](docs/debugging.md#which-lines-run)).
  A change that adds tests or takes lines away writes it anew (`--write`).

## Documentation

The rules of [Nox's CONTRIBUTING.md](https://github.com/Aerobird98/nox/blob/master/CONTRIBUTING.md#documentation) hold here as they are written there.
A fact has one home and a page has one reader.
What can be counted has a budget, and a sentence has a line of its own.
`ctest`'s `docs` checks what can be counted, with Nox's `tools/docs.py`, against the allowances of `tools/docs.txt`.
A page may only get better: `python3 extern/nox/tools/docs.py --root . --write` lowers its allowance.

### Where a fact lives

| Fact | Its home | Elsewhere |
| --- | --- | --- |
| What the engine is | `README.md`, which explains no module | A link. |
| What a module gives scripts | Its page in `docs/` | A link. |
| An option of the `lucerna` command | The table of `docs/cli.md` | What it does is in `docs/tools.md`, `docs/debugging.md`, `docs/proofs.md` or `docs/package.md`. |
| How to build the program | `docs/building.md` | The commands of a first build, in `README.md`. |
| A test or check of the engine | `docs/internals.md` | A link. |
| What is Avernus's own | `games/avernus/README.md` and `games/avernus/docs/`, and nowhere in `docs/` | The engine's pages may point to the game as an example, but never depend on it. |
| What changed in a version | `CHANGELOG.md` for the engine, `games/avernus/CHANGELOG.md` for Avernus | Nowhere. |

A change to what a module gives scripts updates its page in the same pull request.
The same goes for the code as for the pages: nothing under `src/` or `lib/` knows of a game.

### Here too

- What the reader looks for comes first: "In a test run, ..." rather than "..., as a game plays; in a test run, ...".
- The common technical word wins over a turn of phrase: "little-endian", not "least first".
- `docs/tutorial.md` shows the steps of `tests/tutorial` and what they draw; ctest's `tutorial` fails when the two differ.
  A change that changes a step updates both.
- A table of callbacks, options or the like, whose names are not a module's, stands under a `##` heading of its own.
  Otherwise the editor takes them for the module's names.
- The editor reads those tables too (the help and completion of `nox --lsp`).
  So every name a module gives scripts has a row of its own kind.
  Its first cell names it in backquotes: `screen.put(x, y, glyph, fg?, bg?)`, or `module.NAME` for one that is not called.
  Two names with one text share a cell (`screen.cols()`, `screen.rows()`).
  Its second cell says what it does.
- A module written in Nox (`lib/`) is read from its source instead: the comment above a declaration is its help.
