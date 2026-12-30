# How the texts of Avernus are written

The rules every text in `english.nox` keeps, so that the game speaks with one voice and a new text has a place and a shape.
What a machine can check of them, `tools/texts.py` checks.
How to find what to say, and to say it well, is in the [skill](languages/.claude/skills/game-text-art/SKILL.md) beside the texts, which Claude Code reads too.

## Voice

- The game speaks to the player as **you**, in the present tense: "You drop the dagger.", "The goblin picks up a key."
- A sentence is short and says one thing.
  What explains it is a sentence of its own, or follows a comma: "You leave the mace.
  It would slow you down."
- A description is about the one who plays: what this does to you, and what you can do about it.
  Its name stands over it, so it may begin without one: "Thick cloth, light to wear and of little use against a blow."
  It is never a name, a colon and an explanation.
- One thing has one word.
  You **wield** a weapon, **wear** armor, **put on** a ring, **ready** a bow or what it shoots.
  A **level** is the place, its **depth** the number.
  A **side branch** leaves the **main way**, and a **way down** leads into it: the **stairs** are only those of the main way.
  Wounds **close**; another **looks healthier**.
- American spelling: armor, color, paralyzed, clamor, burned.
  The names in the code (`armour`, `COLOURS`) are not texts and stay as they are.

## Messages

- A message is a whole sentence with its full stop.
  No message is put together from pieces of sentences: where two things can happen, there are two texts (`barrel.you.empty`, `barrel.you.water`).
  Sentences that follow one another are joined by the code (`texts.sentences`), so no text begins or ends with a space.
- An exclamation mark is for sudden danger to the hero and for winning.
  That is fire, a fall, a trap, an explosion, a theft, a monster's move, and a condition that harms the hero ("Your head spins!").
  A condition that helps ends with a full stop, as does what another is seen to suffer.
  What the hero does itself, finds or learns ends with a full stop.
- Where the hero and another are told of differently, the text has a `you` and an `it` form.
  `{Actor}` is a name that begins a sentence ("The goblin"), `{actor}` one inside it ("the goblin").
- A condition has words of its own for how it begins (`felt`, and `seen` on another) and how it ends (`ended`).
  Without the last its end is not told.
- No message names a key or a button.
  What to press is shown by the interface beside the text, by what the game is played with.
  Only the help (`help.keys`, `help.pad`, `help.touch`) speaks of keys.

## The interface

- A title begins with a capital and has no full stop: "Your pack".
  What to do stands on a line of its own under it.
- A label or a button is in small letters with no full stop: "save and leave".
  So is what is heard, which says what it sounds like: "a door opens".
- A line of the help is a name, a colon and what it does.
  It is in small letters, with a full stop: "rest: rests until healed or disturbed."
- A question asks what the choice is for: "Throw what?"
- A word that stands in several places is one text under `common` (back, leave, replay, on, off, Load).

## Marks

- A colon stands only between a label and its value: "Traps found: 3", "On you: poisoned 4", "rest: rests until healed or disturbed."
  It joins no two clauses and leads in no explanation, in any language.
  `tools/texts.py` holds every text to it; the few lines of help that list words to say are named there.
- Round brackets hold the state of a thing: "(in hand)", "(asleep)", "(x3)" for a message said three times.
- Square brackets hold the numbers of an item: "[2/3]" for the charges of a staff.
- Numbers with a sign are an enchantment: "+1", "-2".

## A new text

1. Find its group in `english.nox`, or make one beside those like it.
2. Name it by what it is about, not by its words: `item.noCharge`.
3. Write `{name}` where a value goes, and name the value for what it is: `{item}`, `{depth}`.
4. Ask for it with `texts.get(path)` or `texts.fill(path, [name = value])`, the path written out where it is asked for, so that the check finds it.
   A line of the log is not put into words where it is said: the game says its path and its values.
   That is `game->say(path, [name = value])`, or `texts.line(path, values)` for a line handed on, as the reason an action fails with.
   A name among the values is a line as well, never words: `actor->named()`, `item->named(lore)`, or `texts.name(entry)` for an entry of a table of content.
   `texts.a`, `texts.the` or `texts.many` give its form.

   Write `{Actor}` with a capital where the value `actor` begins a sentence.
   The text itself may name the form a value takes, with the forms before the name, the nearest to the name first: `{a Name}`.
   A form is a rule of the language's grammar (the `grammar` of its module).
   There are the four the game names (`a`, `the`, `many`, `does`), and whatever else a language needs in its own texts, a case, say.
   One a language has no rule for changes nothing.
5. Run `python3 games/avernus/tools/texts.py`.

## Colours of the messages

A message has the colour of its kind and fades with its age (`side.TONES`).
The kind follows from the rules above, not from a choice made line by line.

- A line that ends in "!" is of danger and is red.
- Good news the game tells with `Game.cheered` or `Game.recovered` is green.
  That is a wound healed, a harm gone, a good condition, a move learned, an item identified.
- A deed done and the escape are gold.
- A hint is blue (`hints.nox`).
  It is one sentence, in two rows of a phone's log at most.
- Everything else is plain.
