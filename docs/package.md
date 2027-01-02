# Packages: a game in one file

A game is a folder with `main.nox` in it.
To give it to someone, it can be one file, and it can be the program itself.
The engine reads all three the same way.
The scripts, the pictures and the sounds of a game come through one reader, and the game cannot tell what stands behind it.

| The game as | Made by | Run by |
| --- | --- | --- |
| a folder | hand | `lucerna games/avernus` |
| a package | `lucerna pack games/avernus` | `lucerna avernus.lucerna` |
| a program | `lucerna fuse avernus.lucerna avernus` | `./avernus` |

## A package

```
lucerna pack FOLDER [FILE.lucerna]
```

writes the game of the folder as one file, named after the folder if no name is given (`games/avernus` gives `avernus.lucerna`).
Everything under the folder goes in, with three exceptions:

- What begins with a dot.
- The folders `tools`, `art` and `extern` at its top.
  A game keeps there what it is made and measured with, what its pictures and sounds are made with, and the work of others.
- Its tests: the folder `tests`, with its [proofs](proofs.md) and saved games, and files named `*_test.nox` (see `lucerna --test`).

The same folder gives the same file, byte for byte.

A package is a zip archive with `main.nox` at its root, so any zip tool can open one or make one:

```
cd games/avernus && zip -9 -r ../../avernus.lucerna . -x 'tools/*' 'tests/*' '.*' '*_test.nox'
```

Names in it are as the scripts write them: `import folder.name;` reads `folder/name.nox`, and `sound.play("sounds/hit.wav")` reads `sounds/hit.wav`.

### What a package says of itself

`lucerna pack` puts a file `package.txt` first into the package, lines of `key: value`:

```
name: avernus
title: Avernus
engine: 0.99.40
```

| Key | What it is |
| --- | --- |
| `name` | What the game's own files are kept under (letters, digits, `_`, `-`): the folder's name, unless the folder holds a `package.txt` that gives another. |
| `title` | What the game is called where games are listed; only from the folder's own `package.txt`. |
| `engine` | The version of the engine that packed it. An engine older than that does not run the package, and says which Lucerna it wants. |
| `base` | The folder of another game that this one is built on, by the way there from its own (see below). |

A package made by hand without the file is called after its own file, and any engine tries it.

### A game built on another

A game may take over another one, its rules, its pictures and its sounds, and change what it likes.
Its `package.txt` says where that is:

```
name: candlelight
title: Avernus by candlelight
base: ../avernus
```

Whatever file this game has none of is then that of its base, and that one may have a base of its own.
So `import core.rules;` reads the `core/rules.nox` of the base until the game has a `core/rules.nox` itself, and then every script reads that.

What a game has a file of its own for still goes by the name of the base's folder.
So that file may take up the one it stands for, and change only what it likes:

```nox
// core/percept.nox
import avernus.core.percept;

class Percept is percept.Percept {
  fun place(self, game) {
    percept.Percept.place(self, game);
    self.world.facts.place.title = "Somewhere";  // No one knows how deep it is.
  }
}

return [= Percept];
```

`lucerna pack` puts the files of both into one package, which has no base any more.

The game's own files (see [the store module](store.md)) are not in the package.
They are kept in the user's folder for the game, by the package's name (`avernus.lucerna` keeps them where `games/avernus` does).

## A program

```
lucerna fuse FILE.lucerna PROGRAM
```

writes a copy of the engine with the package after it.
That is a program that is the game, and runs it when started with no game named.
On Windows give it a name that ends in `.exe`, and keep `SDL3.dll` beside it if the engine has one beside it.
Fusing a program that has a game already gives it the new one in place of the old.

The file is the engine's own bytes, then the package, then 16 bytes.
Those are the length of the package as an 8-byte little-endian number, and the word `LUCERNA1`.

## The games there are

Started with no game named, with none fused to it and no `main.nox` where it is started, the engine shows its own first screen.
It lists the packages it finds beside the program, in the folder it is started in, and in the user's folder of games.
That screen names the user's folder when it finds none.
Of two packages of one name it shows the first.
The game chosen runs, and comes back to that screen when it quits.

That screen is a game like any other, written in Nox (`lib/launcher.nox`) with what every game has, and the `games` module:

| Function | What it does |
| --- | --- |
| `games.list()` | The games there are: a list of `[name, file]`, a name to show and what `games.run` takes. |
| `games.run(file)` | Ends this game once the frame is over and begins that one. |
| `games.folder()` | The user's folder of games, or `nil` if there is none. |
| `games.add()` | Asks the user for a package with the system's file dialog and copies it into the user's folder of games. |

A package added with `games.add` is in the list from then on.

### On a phone

The Android app of the engine by itself (`lucerna-android.apk` of a release) opens with that screen.
A `.lucerna` file opened with it, from a file manager or a download, is copied among its games and run.
The line that adds a game from a file does the same from inside.
A computer that sees the phone over a cable can also put packages into the app's folder there (`Android/data/io.github.aerobird98.lucerna/files`).

## What is not there yet

F5 loads the scripts of a package again from the package as it was read when the game started.
To work on a game, run its folder.
