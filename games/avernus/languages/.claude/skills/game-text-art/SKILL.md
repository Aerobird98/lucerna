---
name: game-text-art
description: How the texts of Avernus are written, in English and in Hungarian. Use when writing, translating or judging a description, message, hint or name of the game, or any story told in it.
---

# Game texts

What shape a text has, who is "you" and where a colon may stand is in [the rules](../../../../texts.md).
This page is about what to say, and how to say it so that it is a pleasure to read.

## The voice

Someone who has been down there and come back sits beside the player, and tells them what they will need.
They are calm, sparing and a little dry, and they are on the player's side.
They do not praise the game, explain its rules or play a part.

## What matters most

1. **It is about the one who plays.**
   What will this do to me, and what can I do about it?
2. **It says the one thing that sets this apart.**
   Cover the name: if the text could stand over something else, it says nothing yet.
3. **It shows, and then it draws the conclusion.**
   First a picture or a habit, then what follows from it for you.
4. **It is true.**
   Read the numbers in the data before you write, and once more after.
   The troll's fist was once said to be worth four of a goblin's, and it was worth two.
5. **It stops in time.**
   What the name, the picture or the line beside it says already is left out, and so is what changes nothing.

## From the facts to a text

1. Collect the facts from the code as plain notes: what it does, how often, to whom, and what puts an end to it.
2. Underline the one you would want to know before you meet it.
3. Say it aloud, as to a friend who is about to go down, and write down what you said.
4. Write three openings that differ, and keep one.
5. Cut a third of it.
   What you miss after a while, put back.
6. Read it aloud together with all that stands on the same card or in the same log.
7. Run `python3 games/avernus/tools/texts.py`, and look at it on the narrowest screen.
8. Read it once more with rested eyes, as one who has never played.

## Sentences

- Someone does something: "webs hang from its walls", and not "there are webs on the walls".
- Two sentences are enough for most things, and three for any: forty words at the most.
- The end of a sentence is what stays with the reader, so put there what must stay.
- Give what one can see, hear or feel, and let the reader judge.
  "Terrible", "mighty" and "mysterious" are judgements, and they show nothing.
- Speak as people do.
  "Be it friend or foe", "for the duration" and "an affected creature" are the words of a contract.
- A number stands only where it helps to decide.
- A word with two meanings will be read in the wrong one, so choose another.
- A joke comes out of the facts, told with a straight face, and stands where it is read once.
  "Most heroes drink it one turn too late."

## One text, not a list

A text holds together when each sentence takes up what the last one left.

- What is known comes first, and what is new comes last.
  "It is slow, and it sleeps half its life away.
  That is your luck, for one blow of its fist is worth two of a goblin's."
- Between two sentences stands a "so", a "but", a "for" or an "until", said or not.
  If only "and also" fits, one of the two belongs elsewhere.
- One thing keeps one name, and a text does not change whom it is about in the middle.
- What is read together is written together: the card, the lines of a fight, the gases, the rings.
  Kin share a build, so that the difference stands out, and no word comes twice by accident.

## Kinds of text

| Kind | What it does | Such as |
| --- | --- | --- |
| Description | What sets it apart, and what to do about it. | "It sits in its web and waits for a thread to tear." |
| Message | What has just happened, in the fewest words, for it comes a thousand times. | "The rat bites you." |
| Change | How it feels, and not what it is called. | "Your head clears." |
| Refusal | Why not, and what would help. | "The chest is locked. Its key must be somewhere on this level." |
| Hint | One thing to do, in one sentence. | "Stand in a doorway, and they can only come one by one." |
| Place | One sense, and one cause. | "The floor is cracked here, and a cold draft comes up through it." |
| Name | A word one can call out, and see. | "smoke shade" |

A line that comes often is plain, and one that comes once in a game may be more than that.

## Stories

The story of a game is what the player did, and its end tells it in moments (`log.STORY`).
Whatever else is told goes by the same rules.

- Someone wants something, and something stands in the way.
  Without both it is a description.
- Between two events stands "so" or "but".
  Where only "and then" fits, nothing has happened yet.
- Begin as late as you can, and leave as soon as it is over.
- One scene that can be seen is worth more than a history of the kingdom.
- What matters at the end has been seen before, as something small.
- Leave out what the reader can find out alone: half is more than the whole.
- End on a deed or a picture, and never on what it means.
- Names of kings, dates and prophecies cost the reader more than they give.

## Hungarian

A Hungarian text is not translated: both are written from the same facts, and may say them in another order.

- What the sentence is about to say stands right before its verb: "Vele kezdd.", "Két lépésről rád ront."
- The verb carries the sentence, so no "megölésre kerül" and no "képes megmérgezni".
- What the ending says already is left out: "téged", "ő", and many an "egy".
- Short words tie it together: de, ezért, mert, hanem, amíg, mire.
- It has turns of speech of its own, and they are better than any translated: "rád se hederít", "és már fut is", "lepottyan".
- A turn nobody has ever said is a slip, however neat it is.
  "Magában semmi, csakhogy sosincs magában" was one.
- A noun has verbs and adjectives of its own: a wound "összeforr", water "nyaldossa" a stone, a chasm is "tátongó".
- A name is an adjective and a noun, as "lassító pálca", and never "lassítás pálcája".
- After a number the noun is in the singular, so what lies in a heap is spoken of as one.
- The endings go on the last word of a name: "falba vájt karomnyomok", and not "karomnyomok a falban".

## Before and after

| Before | After | What changed |
| --- | --- | --- |
| A hurt rat runs away, and its pack with it, until it is well again. | Hurt one and the whole pack runs with it, and once it has healed they all come back. | You are in it, and the worst of it stands at the end. |
| It heals every wound. | All your wounds close. Most heroes drink it one turn too late. | It says when to drink it. |
| Whoever breathes it cannot move while it lasts, friend or foe. It thins out fast. | Throw it from afar, let the cloud thin out, and then be quick. | The facts became something to do. |
| You are no longer confused. | Your head clears. | It is felt. |
| Magában semmi, csakhogy sosincs magában. | Egy patkánnyal könnyű elbánni, csakhogy sosem jár egyedül. | It is what one would say. |

## Learned from

Strunk and Orwell say what to cut, Gopen and Swan where the weight of a sentence falls, and Géza Gárdonyi how Hungarian does it.
On stories it is Ursula Le Guin, with Trey Parker and Matt Stone for the "so" and the "but".
On games it is Emily Short, Bruno Dias, Jeff Vogel, Josh Ge and Mark Rosewater.
