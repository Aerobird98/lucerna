# Profiling and debugging a game

For whoever writes a game: stepping through its scripts, seeing where its time goes, and which of its lines run.
What to run while writing is in [Checking and testing a game](tools.md).

The tools come from Nox and work as its own do ([Profiling and debugging](https://github.com/Aerobird98/nox/blob/master/docs/debugging.md)), with the engine's modules there.

## The debugger

`lucerna GAME --debug` runs the game's scripts in [Nox's debugger](https://github.com/Aerobird98/nox/blob/master/docs/debugging.md#the-debugger).
It stops at the first line, at breakpoints and where a script calls `debug.break()`.
It takes its commands in the terminal the game was started from (`help` lists them).
The window waits while it is stopped.

`lucerna --dap` serves an editor's debugger instead: the Debug Adapter Protocol of [Nox's debug adapter](https://github.com/Aerobird98/nox/blob/master/editors/README.md), on standard input and output (not on Android).
The editor names the game, which is played as ever.
It stops at the breakpoints set in the editor, shows the stack and the variables there, and prints what the scripts print in its console.
After F5 the game keeps the breakpoints.
In VS Code, with the Nox extension (0.7.0 on), a `launch.json` such as

```json
{
  "type": "nox",
  "request": "launch",
  "name": "Avernus",
  "runtime": "${workspaceFolder}/build/lucerna",
  "program": "${workspaceFolder}/games/avernus/main.nox"
}
```

runs it on F5 (`lucerna.exe` on Windows).

While the game runs, a line typed in the editor's Debug Console runs in the game's scripts between two frames (extension 0.10.0 on):

- an expression shows its value: `game.hero.hp`;
- a line ending in `;` or `}` runs as statements: `game.hero.hp = 99;`.

An error there is shown in the console, and the game goes on.

When the game is stopped, Step Back goes back to before the hero's last action.
The game is played again at once from its last snapshot, passing over the breakpoints, and stops there (in `main.nox`, where the restoring ends).
So Continue plays the same action again to the same breakpoints.
A game provides it with the `back` callback of `screen.run` (see [the screen module](screen.md)), as Avernus does.

## Where the time goes

`--profile` tells where the time of the game's scripts went.
Each time a game is dropped (it quits, or F5 loads it again):

- the report of [Nox's profiler](https://github.com/Aerobird98/nox/blob/master/docs/debugging.md#finding-where-the-time-goes) is written to standard error, the functions and lines that took the most time first;
- the time of every line goes into `nox-profile.json` in the current folder.
  Nox's VS Code extension shows it at the end of the lines (extension 0.12.0).

The scripts run in debug mode then, a little slower.

## Which lines run

`--coverage FILE` counts how often each line of the scripts runs, and writes it to FILE when the game is dropped.
The format is that of [Nox's coverage](https://github.com/Aerobird98/nox/blob/master/docs/debugging.md#which-lines-ran): LCOV's, which editors read to mark the lines that never ran.
Each script is named by the file it was read from, and the engine's own modules by where they are in its sources (`lib/turn.nox`).
After F5, the lines of the game loaded again are added to the file.

With `LUCERNA_COVERAGE=FILE` in the environment, every run of the program adds the lines its scripts ran to FILE, tests (`--test`) included.
So one file holds those of a whole `ctest` and of the monkey's runs.
A run's own `--coverage` names its own file instead.

```
nox tools/coverage.nox FILE ROOT
```

adds them up for each file of the engine's library and the games (not their tests).
It holds each to the least share of its lines that must run, in `tools/coverage.txt`.
It fails when a file falls more than half a point below it.
The checks of every change run it after the tests and three of the monkey's seeds, and show the shares.
When tests are added, or a change leaves fewer lines that can run, `--write` makes the shares of now the least from now on.
