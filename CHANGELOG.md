# Changelog

What changed in each version of Lucerna, newest first. A version is the one
in `project()` of `CMakeLists.txt`; what its three numbers mean is in
[CONTRIBUTING.md](CONTRIBUTING.md#version-numbers). Every commit that changes
the version adds its line here.

## 0.1.0 (2026-12-11)

The first version: a window that runs a game written in Nox.

- `lucerna main.nox` runs a game; `import name;` loads `name.nox` beside it
- The `screen` module: `open`, `run`, `quit`, `cols`, `rows`, `clear`, `put`, `print`, `fill`, `get`
- Key names for the `key` callback: `a`, `up`, `enter`, `shift+left`, ...
- F5 loads the scripts again; a failed script shows its error in the window
- A callback stuck in a loop is stopped after about a hundred million steps
- Glyphs are drawn with SDL's 8x8 debug font, ASCII only, until the font renderer comes
