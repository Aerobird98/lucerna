# Playing Avernus in words

```
lucerna games/avernus --text
```

plays the game on the console with no window.
It begins at the title, as the window does.
`continue` goes on with the saved game (the same one the window plays) and `new` begins one.
`title` comes back there from a game, which is kept.
In a game a line typed is what the hero does, and what is said and what is around is written after it.

```
You see a rat.
Depth 1 of 8. You have 25 of 25 life.
1: The rat, 3 west.
2: A closed door, 5 north.
The way is free north for 4, south for 2. It is free west for 6 and on into the unknown.
fight 1
You hit the rat.
```

It is played with no picture at all, so nothing said and nothing typed has the numbers of a cell in it.
What there is to go to has a number:

- the creatures in sight (each with its life and what is on it),
- those only sensed from afar, with telepathy,
- the things known to lie about,
- the stairs, the way into a side branch and the candle of the level, once known,
- the doors, chests and altars in sight,
- the nearest of every other kind of thing in sight that is not everywhere.

Such kinds are fire, a gas, a trap found, deep water, a chasm and what grows.
The room the hero stands in is said by its size, and the room's ways out have numbers too.
Open water and a chasm are said by their size as well, and all else is a passage.
What is there only to be seen (a statue, old bones, rubble) is named too, as a trap may be known by it.
A step into harm that is known is asked about once, as on the screens: the same step again takes it.

A line names a cell by that number (`fight 1`, `travel 2`, `throw 0 1`, `use 3 at 1`) or by a way and its steps (`travel n`, `travel e 6`).
A thing of the pack is named by its number or by a word of its name (`use staff`, `throw bow 1`).
A way is typed as a look says it or by its short name (`south`, `s`).

A way alone is a step that way.
With its steps it is a walk that far (`south 3`), refused where the way is not known to be free that far.
An empty line is the last command again.

At a terminal a line is typed in the line editor the Nox REPL has, after its prompt `×>`.
It is edited with the arrows, the up arrow brings earlier lines back and Tab completes a word of a line ([the terminal module](../../../docs/terminal.md)).
The editor writes only what a key changes, so a screen reader speaks the letter typed and not the line again.
`--plain` beside `--text` turns the editor off for a reader it does not suit.

The lines written are set apart:

- how the hero is, in bold,
- danger in red and good news in green, as on the screens,
- what there is to say of the place, dimmed,
- the free ways and the hints in cyan.

None of it shows where a program reads the lines, or with `NO_COLOR` set.

A hero that plays by itself (`pilot`) stops as soon as what was said has gone quiet, to be read.
The empty line goes on with it.

After a command only what is not as it was last told is written.
A thing keeps its number for as long as it is there.
So only what is new and the creatures that are elsewhere now are said again.
So is what is on the hero when it is another thing.
Where one only sensed is by now, a look says.

What the hero hears and does not see is said with the way it is, as in "a door opens to the east".
What the place is like and what goes on near (fire, water) are said as well.
A game that has ended is told as the ending screen tells it, and the view goes on answering.

| Word | What it does |
| --- | --- |
| `help` | Lists what can be said now. |
| `look` | Says all that is around again. |
| `what 1` | What the hero knows of a cell or of who is there, and how a throw at it or a fight would go. |
| `pack`, `pack 2` | What is carried, by the numbers of its places; one thing of it: its use, and what it would do to each creature in sight. |
| `moves`, `moves 0` | The moves known or seen, by their numbers; one of them, and what it would do to each creature in sight. |
| `sheet` | What the hero is and where, which candles of its way burn, and what is on it. |
| `known`, `deeds`, `numbers` | What those screens list; with a number, one of their lines opened. |
| `log` | All that was said. |
| `new`, `new 123` | Begins another game; the dungeon of that seed. |
| `replay`, `replay 309` | Plays the game again from its start, or from that turn of its story, to be told as it went. |
| `language` | Goes on to the next language, and keeps the choice as the menu of the screens does. |
| `quit` | Keeps the game and leaves. |

A game begun on the screens in real time goes on in words too.
Its time goes by only for what the hero does, and waits while a line is read or typed.

At the title `replay` lists the games there are to watch, and `replay 1` is one of them.
There `on` or an empty line goes on with it a few lines at a time.
`deeper` and `back` go by its levels, `start` and `end` to its ends, and `title` leaves it.
The words are texts of the language (`prose` in `languages/english.nox`), so another language types its own.
A program can play it as well as a person: `words.play` takes the lines from anywhere, and the tests do (`prose_test.nox`).
