# The turn module

A turn-based game loop: actors take turns by their speed, each turn is an
action, and the loop waits while effects play. It is the game loop of Bob
Nystrom's roguelike Hauberk ([A Turn-Based Game Loop](https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/)),
written in Nox ([lib/turn.nox](../lib/turn.nox)). `games/avernus` uses it.

```
import turn;

class Rat is turn.Actor {
  fun nextAction(self, game) { return Walk(...); }   // nil: wait
}

var loop = turn.Loop(game);   // game goes to every nextAction and perform
loop->add(hero);
loop->add(Rat());

screen.run([
  update = fun(seconds) { loop->update(seconds); },
  draw = fun() { ...; loop->draw(); }
]);
```

## Actors

An actor is a `turn.Actor`. It earns its `speed` in `energy` every round,
and acts when it has `turn.COST`.

| Name | What it is |
| --- | --- |
| `turn.Actor` | The class a game's actors inherit from. It has `energy` (0) and `speed` (`turn.NORMAL`). |
| `actor->nextAction(game)` | The actor's next action, or `nil` to wait: the loop stops there and asks again on the next frame. That is how the hero waits for a key. |
| `actor->alive()` | False takes the actor out of the loop. |
| `actor->ordered()` | Whether its actions are orders from outside, a player's (false unless the class says otherwise). An order that fails costs such an actor no time, and the loop ends when the last of them is dead. |
| `turn.COST` | The energy an action costs: 12. |
| `turn.NORMAL` | The speed of an ordinary actor, 12: one action a round. |

## Actions

An action is any object with `perform(game, actor)`, which gives back one
of these:

| Name | What it means |
| --- | --- |
| `turn.succeed()` | Done; the actor's turn is spent. |
| `turn.fail(why)` | Not done. `loop.onFail` hears about it. |
| `turn.instead(other)` | Do the action `other` in its place, so that walking into a monster can attack it. |
| `turn.free()` | Done, and the turn is still the actor's: no energy is spent, `onAct` is not called, and the same actor is asked again at once. |
| `turn.FREE` | How many free actions in a row an actor may take: 8. The next one costs a turn whatever it gives, so that no actor can stop time. |

## The loop

| Name | What it does |
| --- | --- |
| `turn.Loop(game)` | A loop. `game` is handed to every `nextAction` and `perform`. |
| `loop->add(actor)` | Adds an actor. |
| `loop->update(seconds)` | Every frame: plays the effects, or, when there are none, runs turns until an actor waits or an action shows an effect. |
| `loop->draw()` | Draws the effects playing; call it after the game's own drawing. |
| `loop->stop()` | Ends the loop after the action going on, for a new level. |
| `loop->busy()` | Whether effects are playing. |
| `loop->waiting()` | Whether the loop waits for an actor's (the player's) next action. |
| `loop->led()` | Whether any actor in the loop takes orders. |
| `loop.onFail` | A `fun(actor, why)`, called when an action fails. |
| `loop.onAct` | A `fun(actor)`, called after every turn spent: for what happens once a turn, such as healing. |
| `loop.onRound` | A `fun()`, called when every actor has had its go: for what the world does by itself. |
| `loop.rounds` | How many rounds there have been: the time of the loop. |
| `loop.acts` | How many actions were performed, whatever came of them. With `rounds`, it tells whoever shows the game that there may be something new to show. |
| `loop.current` | The place in the list of the actor whose turn it is. |
| `loop.place` | A `fun(x, y)` that gives the screen cell where a level cell is shown, or `nil` when it is not shown (see [Effects](#effects)). |

An actor of ordinary speed acts once a round. A loop in which no actor
takes orders has nobody to wait for: it runs by itself, one round at each
`update`.

## Effects

An effect is any object with `update(seconds)`, which gives false once it
is over, and `draw(place)`. `loop->show(effect)` plays one. The loop stops
after the action that showed it, and goes on when every effect is over, so
the rules never depend on the frame rate.

| Name | What it shows |
| --- | --- |
| `loop->show(effect)` | Plays the effect. |
| `turn.Flash(x, y, colour, seconds)` | Colours a cell's background for a moment. |
| `turn.Missile(path, glyph, colour, step)` | Flies a glyph along a list of `[x, y]` cells, `step` seconds a cell. Its `wait` field delays the start by that many seconds. |
| `turn.Curtain(cells)` | Keeps cells dark, each for its own time: `cells` is a list of `[x, y, seconds]` (a map drawing itself outward, say). |

Without `loop.place`, an effect's cells are screen cells. With it, they
are cells of the level, and `place` gives the screen cell each is shown
on. Then an effect stays where it belongs while the view moves or the grid
is laid out anew.

## Snapshots

Nox's `clone` and `serial` cannot copy the fiber the turns run in, nor
functions. Before a snapshot, `loop->detach()` lets go of the fiber,
`onFail`, `onAct`, `onRound` and `place`; the loop then stands still.
`loop->restart()` goes on from the actor whose turn it was
(`loop.current`). Give the restarted loop its `onFail`, `onAct`,
`onRound` and `place` again.
