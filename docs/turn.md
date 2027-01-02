# The turn module

A turn-based game loop: actors take turns by their speed, and each turn is an action.
The loop waits while it is held (for effects that play, say).
It keeps the time of a game and draws nothing.
It is the game loop of Bob Nystrom's roguelike Hauberk ([A Turn-Based Game Loop](https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/)), written in Nox ([lib/turn.nox](../lib/turn.nox)).
`games/avernus` uses it.

The same actors and actions go in real time as well (see [In real time](#in-real-time)).

```
import turn;

class Rat is turn.Actor {
  speed = turn.NORMAL \ 2;                   // half as fast as others
  fun nextAction(self, game) { Walk(...) }   // nil: wait
}

var loop = turn.Loop(game);   // game goes to every nextAction and perform
loop->add(hero);
loop->add(Rat());

screen.run([
  update = fun(seconds) { loop->update(seconds); },
  draw = fun() { ... }
]);
```

## Actors

An actor is a `turn.Actor`.
It earns its `speed` in `energy` every round, and acts when it has `turn.COST`.

| Name | What it is |
| --- | --- |
| `turn.Actor` | The class a game's actors inherit from. It has `energy` (0) and `speed` (`turn.NORMAL`). |
| `actor->nextAction(game)` | The actor's next action, or `nil` to wait: the loop stops there and asks again on the next frame. |
| `actor->alive()` | False takes the actor out of the loop. |
| `actor->ordered()` | Whether its actions are orders from outside, a player's (false unless the class says otherwise). |
| `turn.COST` | The energy an action costs: 12. |
| `turn.NORMAL` | The speed of an ordinary actor, 12: one action a round. |

## Actions

An action is any object with `perform(game, actor)`, which gives back one of these:

| Name | What it means |
| --- | --- |
| `turn.succeed()` | Done; the actor's turn is spent. |
| `turn.fail(why)` | Not done. `loop.onFail` hears about it. |
| `turn.instead(other)` | Do the action `other` in its place, so that walking into a monster can attack it. |
| `turn.free()` | Done, and the turn is still the actor's: no energy is spent, `onAct` is not called, and the same actor is asked again at once. |
| `turn.FREE` | How many free actions in a row an actor may take: 8. |

## The loop

| Name | What it does |
| --- | --- |
| `turn.Loop(game)` | A loop. `game` is handed to every `nextAction` and `perform`. |
| `loop->add(actor)` | Adds an actor. |
| `loop->update(seconds)` | Every frame: waits while the loop is held, or runs turns until an actor waits or an action holds it. True if anything was done. |
| `loop->stop()` | Ends the loop after the action going on, for a new level. |
| `loop->busy()` | Whether the loop is held (see [The hold](#the-hold)). |
| `loop->waiting()` | Whether the loop waits for an actor's (the player's) next action, or has yet to begin. |
| `loop->rest(seconds?)` | For an action, in the midst of it: waits until nothing holds the loop (see [The hold](#the-hold)). In real time it waits for so many seconds. |
| `loop->acting()` | The actor whose action rests so, or nil. |
| `loop->resting()` | Whether an action rests so. |
| `loop->led()` | Whether any actor in the loop takes orders. |
| `loop.onFail` | A `fun(actor, why)`, called when an action fails. |
| `loop.onAct` | A `fun(actor)`, called after every turn spent: for what happens once a turn, such as healing. |
| `loop.onRound` | A `fun()`, called when every actor has had its go: for what the world does by itself. |
| `loop.rounds` | How many rounds there have been: the time of the loop. |
| `loop.acts` | How many actions were performed, whatever came of them. With `rounds`, it tells whoever shows the game that there may be something new to show. |
| `loop.current` | The place in the list of the actor whose turn it is. |
| `loop.held` | A `fun()` that says whether something asks the loop to wait (see [The hold](#the-hold)). |
| `loop.waited` | A `fun(seconds)`, called at each `update` the loop waited, with the time gone by. |

An actor of ordinary speed acts once a round.
A loop in which no actor takes orders has nobody to wait for: it runs by itself, one round at each `update`.

## The hold

What shows an action may need time for it: a missile in flight, a flash.
The loop draws nothing itself, but it waits for whoever does.
While `loop.held()` gives true, no turn runs, and `loop.waited(seconds)` is called at each `update` instead.
The loop stops after the action that left it held and goes on when it is let go.
So the rules never depend on the frame rate.

An action that lets something fly calls `loop->rest()` once that is shown.
It goes on when the missile is there, so nobody is hurt, and nothing burns, before that.
With nothing holding the loop, `rest` does nothing: a game that no one watches goes the same.

The effects themselves are in the [stage](stage.md) module:

```
var shown = stage.Stage();
loop.held = fun() { shown->busy() };
loop.waited = fun(seconds) { shown->update(seconds); };
```

## In real time

```
var loop = turn.Clock(game, 30);   // a round lasts 30 ticks, half a second

screen.run([
  update = fun(seconds) { for tick in loop->ticks(seconds) { loop->update(tick); } },
  draw = fun() { ... }
]);
```

A `turn.Clock` is the same loop by the clock, in which nobody waits for anybody.
The time goes by in ticks, 60 a second, and each `update` is one of them.
Every actor earns its energy bit by bit, as much in a round as in one of turns.
It acts as soon as it has enough.
So the same actors do the same things, each of which lasts as long as it costs, and none of them has to know.

- An order is carried out at once, and the next not before that has taken its time.
  Nobody saves up two actions by waiting.
- An actor that has no action, `nil`, goes on earning until it has one.
  With the energy of a second turn it lets the first go by, so what happens once a turn happens to it too.
- What an action lets fly holds up that action alone: `rest(seconds)` goes on after so many seconds.
  The others go on meanwhile, so what comes of it is for who is there by then.
- `onRound` is called as often as the clock has gone round.

| Name | What it does |
| --- | --- |
| `turn.Clock(game, round, time?)` | A loop in real time, of which a round lasts so many ticks. On a new level, `time` is that of the loop before it. |
| `turn.TICK` | The seconds of a tick, 1/60. |
| `loop->ticks(seconds)` | The ticks that go by in so many seconds: a list with the seconds of each. It is never longer than a round. |
| `loop.time` | How many ticks have gone by. |
| `loop->now(actor, action)` | An actor does an action at once, at no cost and whether it is its turn or not. Gives what came of it so far. |
| `actor->passes(game)` | Called when a turn of an actor goes by in which it did nothing. |

It is never held, and always `waiting()`: a player may do something at any moment.
What is left of a picture's seconds after its ticks counts for the next one.
The `ticks` of a `turn.Loop` are the seconds as they are, so the same `update` does for both.

## The same game again

A game of turns is the orders the player gave: given again, they make the same game.
By the clock it is also when each was given.
The same orders at the same ticks make the same game, however many pictures were shown.

| Name | What it does |
| --- | --- |
| `loop->noted(order)` | An order, a list, as it is written down when it is carried out: by the clock with its tick before it. |
| `loop->due(noted)` | What was written down as the order again, or nil while it is not the time for it. |

```
record->push(loop->noted(["walk", 1, 0]));   // as the hero does it
var order = loop->due(record[next]);         // for its nextAction, in the game played again
```

An empty order written down is a tick alone: until then the time goes by.
With one for each turn that `passes`, and one at the end, a record says how long a player did nothing.
Save a record between two ticks, not in the midst of one: an order that failed and a turn that passes may share one.

## Snapshots

Nox's `clone` and `serial` cannot copy the fiber the turns run in, nor functions.
So no copy can be made while an action rests (`loop->resting()`).
Before a snapshot, `loop->detach()` lets go of the fiber, `onFail`, `onAct`, `onRound`, `held` and `waited`; the loop then stands still.
`loop->restart()` goes on from the actor whose turn it was (`loop.current`).
Give the restarted loop its `onFail`, `onAct`, `onRound` and `place` again.
