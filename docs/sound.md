# The sound module

Short sounds, played over one another: a blow, a door, a jingle.
And loops under them: the wind, water, a tune.
A sound is a WAV file, named by its path from the game's folder, as a picture is.
`"sounds/hit.wav"` is in the folder `sounds` of the game.

| Function | What it does |
| --- | --- |
| `sound.play(name, volume?)` | Plays the file, now, over whatever else plays. |
| `sound.volume(volume?)` | Sets how loud every sound is from now on, from 0 to 1, if given; gives the volume as it is. |
| `sound.loop(name, volume?, fade?)` | Plays the file again and again, end to start, until it is stopped. |
| `sound.stop(name?, fade?)` | Ends the loop of that file, fading for `fade` seconds (1 if left out); with no name (or `nil`), every loop. |

For `sound.play`, `volume` is from 0 to 1 (1 if left out), of the volume of all.
A file that is not there, or not a `.wav`, is an error.

For `sound.volume`, 0 is silence, and loops that play follow at once.

A loop gets as loud as `volume` (1 if left out) in `fade` seconds (1 if left out, 0 for at once).
For a file that loops already, only how loud it is changes, the same way: one loop a file.

The file is read at its first play and kept.
Up to 16 sounds play at once; one more replaces the oldest.
Loops do not count among those: there can be as many as are asked for.
A loop should begin as it ends, or the seam is heard.

Any WAV that SDL reads will do, of any rate and width.
Small ones (mono, 8 bits, 11025 Hz) keep a game light and sound like the machines roguelikes come from.

Where there is nothing to play sounds on (a test run, a machine without sound), `sound.play` does nothing: a game need not ask.
A loop asked for then is kept, and plays if a device turns up later (a phone that had none to give when the game began).

```nox
import sound;

sound.volume(0.8);
sound.play("sounds/door.wav");
sound.play("sounds/step.wav", 0.3);

sound.loop("sounds/wind.wav", 0.4);     // Fades in for a second.
sound.loop("sounds/wind.wav", 0.1, 3);  // Quieter, over three.
sound.stop("sounds/wind.wav");          // And out.
```
