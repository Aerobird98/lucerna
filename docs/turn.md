# The turn module

The turn-based game loop of Bob Nystrom's roguelike Hauberk ([A
Turn-Based Game Loop](https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/)),
written in Nox ([lib/turn.nox](../lib/turn.nox)); `games/avernus` uses it.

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

- An action is an object with `perform(game, actor)`, which gives back
  `turn.succeed()`, `turn.fail(why)` or `turn.instead(other)`: another
  action to do in its place, so that walking into a monster can attack it.
  `turn.free()` is a success that does not end the actor's turn: no energy
  is spent, `onAct` is not called, and the same actor is asked again at
  once (catan's "not completed"). After `turn.FREE` (8) free actions in a
  row the next action costs a turn whatever it gives, so that no actor can
  stop time.
- An actor (a `turn.Actor`) has `energy` and `speed`; it earns its speed in
  energy every round and acts when it has `turn.COST` (12). `turn.NORMAL`
  (12) is one action a round. Its `alive()` going false takes it out of the
  loop. Its `ordered()` says whether its actions are orders from outside
  (a player's; false unless the class says otherwise): an order that
  fails costs such an actor no time, and the loop ends when the last of
  them is dead. Its `nextAction(game)`
  gives `nil` to wait: the loop stops there and asks again on the next
  frame, which is how the hero waits for a key.
- `loop->show(effect)` plays an effect, an object with `update(seconds)`
  (false once it is over) and `draw(place)`. The loop stops after the action
  that showed it and goes on when every effect is over, so the rules never
  depend on the frame rate. `turn.Flash(x, y, colour, seconds)` colours a
  cell's background for a moment, `turn.Missile(path, glyph, colour, step)`
  flies a glyph along a list of cells, and `turn.Curtain(cells)` keeps cells
  dark for a while each. Their cells are of the level when `loop.place`, a
  `fun(x, y)`, gives the cell of the screen one is shown on (`nil` when it
  is not shown), so that an effect stays where it belongs while the view
  moves or the grid is laid out anew; without it they are screen cells. `loop->busy()` tells whether effects are
  playing, `loop->waiting()` whether the loop waits for an action.
- `loop.onFail`, a `fun(actor, why)`, hears about failed actions, and
  `loop.onAct`, a `fun(actor)`, about every turn spent (for what happens
  once a turn, such as healing). `loop.onRound`, a `fun()`, is called
  when every actor has had its go, and `loop.rounds` counts those: time
  that is nobody's own, for what the world does by itself. An actor of
  ordinary speed acts once a round. A loop in which no actor takes orders
  has nobody to wait for: it runs by itself, one round at each `update`.
- `loop->stop()` ends the loop after the action going on, for a new level.
- A snapshot of a game (Nox's `clone` or `serial`) cannot hold the fiber
  the turns run in, nor functions: `loop->detach()` lets go of them in the
  copy, and `loop->restart()` goes on from the actor whose turn it was
  (`loop.current`). Give the restarted loop its `onFail` and `onAct`
  again.
