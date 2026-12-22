# The store module

A game's own files, such as a saved game, kept in the user's folder for the game (`SDL_GetPrefPath("Lucerna", <the game's folder name>)`, or the folder given with `--store DIR`).
A name is letters, digits, `_`, `-` and `.`, so a file stays in that folder.

| Function | What it does |
| --- | --- |
| `store.write(name, text)` | Writes the file, `true` if it worked; a crash never leaves half a file. |
| `store.read(name)` | The text of the file, `nil` if there is none. |
| `store.remove(name)` | Removes the file, `true` if there was one. |

`store.write` writes a new file first, then replaces the old one with it.

The text is the game's to choose: Nox's `json` and `serial` modules write and read a saved game.
