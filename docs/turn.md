# The turn module

A turn-based game loop: actors take turns by their speed, and each turn is an action.
The loop waits while it is held (for effects that play, say).
It keeps the time of a game and draws nothing.
It is the game loop of Bob Nystrom's roguelike Hauberk ([A Turn-Based Game Loop](https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/)), written in Nox ([lib/turn.nox](../lib/turn.nox)).
`games/avernus` uses it.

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
| `loop->rest()` | For an action, in the midst of it: waits until nothing holds the loop (see [The hold](#the-hold)). |
| `loop->acting()` | The actor whose action rests so, or nil. |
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

## Snapshots

Nox's `clone` and `serial` cannot copy the fiber the turns run in, nor functions.
Before a snapshot, `loop->detach()` lets go of the fiber, `onFail`, `onAct`, `onRound`, `held` and `waited`; the loop then stands still.
`loop->restart()` goes on from the actor whose turn it was (`loop.current`).
Give the restarted loop its `onFail`, `onAct`, `onRound` and `place` again.
