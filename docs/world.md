# The world module

What a game says of itself to whatever shows it, and what those who play it say back ([lib/world.nox](../lib/world.nox)).
It is the one boundary between a game's rules and its inputs and outputs (the Ports and Adapters pattern).
A view, the sounds, a text of the game or a program that plays it reads the world and knows nothing of the rules.
The rules know nothing of them.

```
import world;

var w = world.World(80, 40);

// The game, when something has changed:
w->renew();
w->put("tiles", 3, 4, "wall");
w->add([x = 5, y = 4, kind = "rat"]);
w.facts.depth = 2;
w->tell("hit", [by = "hero", whom = "rat"]);

// An output:
w->listen(fun(name, about) { ... });
if w.changes != seen { ...; seen = w.changes; }   // draw anew only then

// An input:
w->send("move", ["e"]);
```

A world knows no game.
The names (`"tiles"`, `"wall"`, `"hit"`, `"move"`) are the game's own and mean nothing to the module.
All a world holds but its listeners is plain data: numbers, strings, lists and maps.

It has three channels: the state, the events and the commands.

## The state

What there is to know now.
The game, or the part of it that perceives for its hero, fills the state when something has changed.
A reader does its work again only when `changes` has moved (the Dirty Flag pattern).

| Name | What it is |
| --- | --- |
| `world.World(width?, height?)` | A world of that many cells, with nothing in it. Left out, `renew` tells how many. |
| `w.width`, `w.height`, `w.x`, `w.y` | How many cells it has each way, and the first of them: 0, 0 until `renew` says otherwise. |
| `w->has(x, y)` | Whether it has a cell. |
| `w->layer(name)` | The layer of that name: a field of `rl`, one number a cell, made (all 0) when first asked for. |
| `w->lay(name, field)` | A layer given whole: a field of the world's size, the world's own from then on. |
| `w->put(layer, x, y, name)` | Puts a name on a cell of a layer; `nil` takes it off. |
| `w->at(layer, x, y)` | The name on a cell of a layer, or `nil`. |
| `w->add(thing)` | A thing on a cell: a map with at least `x` and `y`. |
| `w.things` | The things, in the order they were added. |
| `w->on(x, y)` | The things on a cell. |
| `w.facts` | Whatever else there is to know, by name. The game sets them as it likes. |
| `w->renew(width?, height?, x?, y?)` | The state begins anew: every layer is 0 and there are no things. The facts stay. Adds 1 to `changes`. |
| `w.changes` | How many times the state began anew. |
| `w->read(name, make)` | What a reader makes of the state (`make(w)`), made once and kept under the name until the state begins anew. |

A layer holds numbers.
A name put on a cell is kept as its number, so the engine can read a layer with no copy made.
Whoever needs a layer for longer than until `renew` takes a copy (`w->layer("light")->copy()`).
A layer may also hold numbers of the game's own, such as how much light falls on a cell.
Set them on the field itself (`w->layer("light")->set(x, y, 7)`).

A world is of other cells once `renew` is told so: so many, from `x`, `y` on.
So a land without an end is told as what is near, and a cell keeps its numbers wherever that begins.

| Name | What it is |
| --- | --- |
| `w->number(name)` | The number of a name: 1 for the first name used, 2 for the next. |
| `w->name(number)` | The name of a number; `nil` for 0. |
| `w.names` | The names by their numbers. |

## The events

What happened, in order (the Event Queue pattern).
The game tells them as they happen.
`deliver` hands each to every listener (the Observer pattern).

| Name | What it is |
| --- | --- |
| `w->tell(name, about)` | Something happened. `about` is plain data of it, or `nil`. |
| `w->listen(listener)` | From now on `listener(name, about)` is called for each event delivered. |
| `w->deliver()` | Hands the events told so far to every listener, oldest first, and forgets them. An event told meanwhile waits for the next `deliver`. |
| `w.events` | The events told and not yet delivered. |

An output that still shows what happened may ask the game to wait for it.
One that shows nothing in time, such as a text or a game played unwatched, never asks.

| Name | What it is |
| --- | --- |
| `w->hold(who)` | Asks the game to wait, under a name of the asker's own. |
| `w->release(who)` | The asker is done. |
| `w->held()` | Whether anyone still asks. The game goes on when nobody does. |

## The commands

What a player may ask of the game, each a finished decision in plain data (the Command pattern).
The game describes its commands once and says which are open now.
An input sends one.
The game takes them.
So a key, a tap, a line of text and a recorded game all reach the rules the same way.

| Name | What it is |
| --- | --- |
| `w->describe(name, params)` | There is such a command. `params` names the values it takes, in order. |
| `w->open(names)` | The commands that can be sent now: those named, and no other. |
| `w->send(name, values)` | Sends a command with the values of its params; false, and nothing is sent, when they do not fit or it is not open. |
| `w->take()` | The commands sent so far, oldest first, each `[name, values]` by name. They are forgotten. |
| `w.commands` | The commands by name, each with `params` and `open`. |

The game says whether the values make sense when it takes the command (a direction that is one, a cell on the level).

## The whole of it

| Name | What it is |
| --- | --- |
| `w->data()` | The world as plain data: the layers as rows of numbers, and all the rest as it is. |
| `w->json()` | The same as JSON text, for an output that is no part of the program. |
| `w->hash()` | Eight hex digits of the world. Two worlds that say the same have the same. |
| `world.digest(text)` | The FNV-1a hash of a string, as eight hex digits. |

The listeners are no part of the data: who listens changes nothing of what the world says.
