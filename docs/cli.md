# The lucerna command

For whoever runs a game or writes one: what the `lucerna` program is started with.
What the tools behind the options do is in [Checking and testing a game](tools.md) and [Profiling and debugging a game](debugging.md), and building the program is in [Building](building.md).

```
lucerna [game] [--frames N] [--store DIR] [--profile] [--coverage FILE] [--debug]
        [--replay PROOF | --proof PROOF | --monkey SEED] [--screens FILE] [--picture FILE.png]
lucerna [game] --text [--plain] [--store DIR] [--replay PROOF | --proof PROOF]
lucerna --dap
lucerna --test FILE[:NAME]...
lucerna check GAME
lucerna pack FOLDER [FILE.lucerna]
lucerna fuse FILE.lucerna PROGRAM
lucerna --font-picture FILE.png
```

The game is a folder with `main.nox` in it, that `main.nox` itself, or a [package](package.md).
With no game named, the program runs:

1. the package fused to it, if it has one;
2. else the `main.nox` of the folder it is started in;
3. else [the games there are](package.md#the-games-there-are), to choose from.

## Options

| Option | What it does |
| --- | --- |
| `--frames N` | Quits after N frames (for tests). Chance falls the same way in every such run. |
| `--store DIR` | Keeps the game's files (see [the store module](store.md)) in DIR instead of the user's folder. |
| `--replay PROOF`, `--proof PROOF` | Play a run again from the proof a failure left (see [proofs](proofs.md)). |
| `--monkey SEED` | Plays the game by chance until it fails (see [proofs](proofs.md#played-by-chance)). |
| `--text` | Plays the game in words on the console, with no window (see [tools](tools.md#a-game-in-words)). |
| `--plain` | With `--text`: the lines typed are left to the terminal, with no line editor (see [the terminal module](terminal.md)). |
| `--screens FILE` | Writes what every frame showed (see [proofs](proofs.md#played-by-chance)). |
| `--picture FILE.png` | Writes the last frame of the run as a picture, with `--frames`, `--proof` or `--monkey`; with `#` in the name, every frame. |
| `--test`, `check` | Test and check a game: see [checking and testing](tools.md). |
| `--profile`, `--coverage FILE`, `--debug`, `--dap` | Profile and debug a game: see [profiling and debugging](debugging.md). |
| `pack`, `fuse` | Make a game one file, or a program of its own (see [packages](package.md)). |
| `--font-picture FILE.png` | Writes the built-in font as a picture and quits (see [sheets](screen.md#sheets)). |

The `#` in the name of a picture is the number of its frame: `walk/#.png` makes `walk/00001.png` and so on.

What the engine does while a game runs (F5, errors, resizing) is in [writing a game](game.md#while-it-runs).
