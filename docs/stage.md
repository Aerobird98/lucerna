# The stage module

What plays over the grid for a moment to show what happened ([lib/stage.nox](../lib/stage.nox)).
That is a cell that lights up, a sign that flies along a path, or cells that come to be seen one after the other.
A stage plays its effects all at once, frame by frame, and says whether any is still playing.
So a turn-based game can wait for them ([turn](turn.md#the-hold)).

```
import stage;

var shown = stage.Stage();
loop.held = fun() { return shown->busy(); };
loop.waited = fun(seconds) { shown->update(seconds); };

// As things happen:
shown->show(stage.Flash(x, y, "#ff0000", 0.1));

// Every frame, after the game's own drawing:
shown->draw(nil);
```

## The stage

| Name | What it does |
| --- | --- |
| `stage.Stage()` | A stage with nothing playing. |
| `shown->show(effect)` | Plays the effect, with whatever else is playing. |
| `shown->busy()` | Whether any effect is playing. |
| `shown->update(seconds)` | So much time went by. The effects that are over are gone. |
| `shown->draw(place)` | Draws the effects playing. Call it after the game's own drawing. |
| `shown->clear()` | Nothing plays any more. |
| `shown.effects` | The effects playing. |

Without a `place` (`nil`), an effect's cells are screen cells.
With one, a `fun(x, y)`, they are cells of the level.
`place` gives the screen cell each is shown on, or `nil` when it is not shown.
Then an effect stays where it belongs while the view moves or the grid is laid out anew.

## The effects

An effect is any object with `update(seconds)`, which gives false once it is over, and `draw(place)`.
The module has three.

| Name | What it shows |
| --- | --- |
| `stage.Flash(x, y, colour, seconds)` | Colours a cell's background for a moment. |
| `stage.Missile(path, glyph, colour, step)` | Flies a glyph along a list of `[x, y]` cells, `step` seconds a cell. |
| `stage.Curtain(cells)` | Keeps cells dark, each for its own time: `cells` is a list of `[x, y, seconds]` (a map drawing itself outward, say). |
| `effect.wait` | Of a flash or a missile: seconds before it starts (0 at first). |
| `stage.placed(place, x, y)` | Where an effect of your own draws a cell: through `place`, or the cell itself without one. |
