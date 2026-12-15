# Packages: a game in one file

A game is a folder with `main.nox` in it. To give it to someone, it can be
one file, and it can be the program itself. The engine reads all three the
same way: the scripts, the pictures and the sounds of a game come through
one reader, and the game cannot tell what stands behind it.

| The game as | Made by | Run by |
| --- | --- | --- |
| a folder | hand | `lucerna games/avernus` |
| a package | `lucerna pack games/avernus` | `lucerna avernus.lucerna` |
| a program | `lucerna fuse avernus.lucerna avernus` | `./avernus` |

## A package

```
lucerna pack FOLDER [FILE.lucerna]
```

writes the game of the folder as one file, named after the folder if no
name is given (`games/avernus` gives `avernus.lucerna`). Everything under
the folder goes in but what begins with a dot and the folder `tools` at
its top, which is where a game keeps what it is made and measured with.
The same folder gives the same file, byte for byte.

A package is a zip archive with `main.nox` at its root, so any zip tool can
open one or make one:

```
cd games/avernus && zip -9 -r ../../avernus.lucerna . -x 'tools/*' '.*'
```

Names in it are as the scripts write them: `import folder.name;` reads
`folder/name.nox`, and `sound.play("sounds/hit.wav")` reads
`sounds/hit.wav`.

The game's own files (see [the store module](store.md)) are not in the
package: they are kept in the user's folder for the game, named after the
package (`avernus.lucerna` keeps them where `games/avernus` does).

## A program

```
lucerna fuse FILE.lucerna PROGRAM
```

writes a copy of the engine with the package after it: a program that is
the game, and runs it when started with no game named. On Windows give it
a name that ends in `.exe`, and keep `SDL3.dll` beside it if the engine has
one beside it. Fusing a program that has a game already gives it the new
one in place of the old.

The file is the engine's own bytes, then the package, then 16 bytes: the
length of the package as 8 bytes, least first, and the word `LUCERNA1`.

## The games there are

Started with no game named, with none fused to it and no `main.nox` where
it is started, the engine shows its own first screen: the packages it
finds beside the program, in the folder it is started in, and in the
user's folder of games (which that screen names when it finds none). Of two
packages of one name it shows the first. The game chosen runs, and comes
back to that screen when it quits.

That screen is a game like any other, written in Nox (`lib/launcher.nox`)
with what every game has, and the `games` module:

| Function | What it does |
| --- | --- |
| `games.list()` | The games there are: a list of `[name, file]`, a name to show and what `games.run` takes. |
| `games.run(file)` | Ends this game once the frame is over and begins that one. |
| `games.folder()` | The user's folder of games, or `nil` if there is none. |

## What is not there yet

F5 loads the scripts of a package again from the package as it was read
when the game started: to work on a game, run its folder.
