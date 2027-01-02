# Tuning and texts

How the game is tuned, and how its texts are written.

## Tuning

The numbers the rules of Avernus count with are in one file, `core/rules.nox`.
They stand by what they are about, each with a line on what it sets.
They are about the hero, combat, senses, load, how long things last, fire and gas, the levels, monsters, the pilots, items and pace.
What there is in the dungeon stays data of its own module (`BREEDS`, `KINDS`, `MOVES`, `CONDITIONS`, `BLUEPRINTS`, `PLANS`, ...).
Change a number and press F5 to play on with it.

Where a new number goes:

- If it says what one thing is like, it is a field of that thing in its table.
  Such are a breed's health, a kind's damage, a move's chance and a plan's size.
- If a rule counts with it whatever the thing, it goes in `core/rules.nox`.
  Such are a chance, a threshold, a span and a limit.
  There it stands under what it is about, with a line on what it sets.
The code itself keeps only geometry and counting (the eight cells around, a half for a middle).

A file `avernus.start` in the game's store (see [the store module](../../../docs/store.md); `--store DIR` picks the folder) begins every new game another way, to try things out:

```
{"seed": 7, "depth": 3, "items": ["healing", "sword", "firebolt"], "moves": ["lunge"]}
```

Any of them can be left out.
They are the same dungeon every time, a deeper level to start on, things in the pack and moves the hero knows from the first.
The things are keys of `items.KINDS`, the moves keys of `moves.MOVES`.
A `"mood"` (a key of `architect.MOODS`) sets what the first level is like.

A `"branch"` (a key of `architect.STYLES`) has a side branch of that style open there.
With `"step"` 1 or 2 the game starts on a level of that branch instead.

With a `"round"` the game goes by the clock and not by turns (see [the turn module](../../../docs/turn.md#in-real-time)).
A round lasts so many 60ths of a second: with 32 the hero takes about two steps a second.
It stands still while a screen is open, and goes by faster while the hero rests (`PACE.rests`).

A game begun so is saved and played again like any other.

## Texts

Every text the player reads is in one file, `languages/english.nox`, as the numbers are in `core/rules.nox`.
The code names a text by its path and gives the values that go into it.
The sentence stands in the file, with a `{name}` where a value goes:

```nox
texts.get("pack.title")                                      // "Your pack"
    texts.fill("route.main.title", [depth = 3, depths = 8])  // "Depth 3 of 8"
```

The texts are grouped by what they belong to:

- the interface (`command`, `help`, `side`, `pack`, `menu`, ...),
- what the log says (`message`, with a `you` and an `it` form where the hero and another are told of differently),
- the words of the content (`item`, `monster`, `move`, `condition`, ...).

A table of content holds no words of its own: `texts.dress(KINDS, "item")` puts `item.healing.name` on `KINDS.healing.name`.
So a new potion is an entry in `items.KINDS` and its `name` and `about` in `languages/english.nox` under the same key.

What the game tells the hero it says by path and values too, never in words of its own.
It says `game->say("message.find.door")`, or `game->told(actor, "message.dive.under")` for the `you` or the `it` of it.
`turn.fail(texts.line("message.item.noCharge"))` says why an action cannot be done.

The log keeps what was said, not its words: a line is its path and its values (`texts.line`).
Whoever reads it puts it into words (`texts.say`), so a game reads in the language it is read in.

A name among the values is a line too: an actor's (`actor->named()`), an item's (`item->named(lore)`), or that of a kind of the content (`texts.name(entry)`).
It comes in the form the sentence needs (`texts.a`, `texts.the`, `texts.many`).
A `{Name}` with a capital in a text is the value `name` as it begins a sentence.

What a language does to a word is its grammar (the `grammar` of its module).
It has a rule for each form a text may ask of a value.

English has four (`a`, `the`, `many`, `does`).
A text names the form before the value (`{a Name}`), so each language asks for what its own sentence needs.
A form it has no rule for changes nothing.

A language is one more table of the shape of English's (`languages/english.nox`).
What it lacks is said in English, and a path with no text at all shows itself on the screen.

Hungarian is the second language (`languages/hungarian.nox`: its texts and its grammar).
Its names take endings (`{acc target}` is "patkányt", `{ins item}` "karddal", `{on ground}` "padlón").
The endings go by rules of the vowels of the word, with the exceptions listed beside them as data (`OTHERWISE`).
Its verbs take the forms of what another does and of what you do.

A blow is said in three shapes: `you` (you strike), `yours` (you are struck), `it` (others).
A language may write each its own way.

To add a language, write its module as `languages/hungarian.nox` is, name it in `LANGUAGES` and put its key into `ORDER`.
With more than one in `ORDER` the menu of the game has a line that steps through them (F7).
The choice is kept with the others (`outputs/settings.nox`).
All that is on the screen reads in it at once, the messages already said too.

Games played unwatched are always in English.
The tests play the same game in each language and want the same lines said, with nothing left in English (`hungarian_test.nox`).
They also draw every screen on every grid in each (`screens_test.nox`).

The font has the accented letters of Hungarian (á é í ó ö ő ú ü ű and their capitals), drawn by `art/tiles.py`.
A text is written with the letter itself.

A letter the font's code page has a cell for is drawn into that cell.
A sign the font kept there moves to an empty one (`MOVED`).
One it has none for goes into an empty cell.
Then the screen is told which character of the font draws it (`looks.LETTERS`, `screen.letter`).

A sign and a letter never share a character (`screens_test.nox` holds every sign to it).
Another letter needs a cell in `SIGNS` there and, if the code page has none for it, a line in `LETTERS`.
The words typed in the text view are taken without their accents too (`texts.bare`).

How a text is written (the voice, the marks, where an exclamation mark belongs) is in [texts.md](../texts.md).

`python3 games/avernus/tools/texts.py` checks the file against the code.
It checks that every language has each text asked for, that each `{name}` is given a value, and that no text is left unused.
It also counts the texts and words of every group.
The same check runs with the tests.
