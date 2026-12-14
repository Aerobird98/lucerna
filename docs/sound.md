# The sound module

Short sounds, played over one another: a blow, a door, a jingle. A sound
is a WAV file beside the game's main script, named as a picture is
(`"sounds/hit.wav"` is in the folder `sounds` of the game).

| Function | What it does |
| --- | --- |
| `sound.play(name, volume?)` | Plays the file, now, over whatever else plays. `volume` is from 0 to 1 (1 if left out), of the volume of all. A file that is not there, or not a `.wav`, is an error. |
| `sound.volume(volume?)` | Sets how loud every sound is from now on, from 0 (silence) to 1, if given; gives the volume as it is. |

The file is read at its first play and kept. Up to 16 sounds play at
once; one more takes the place of the oldest. Any WAV that SDL reads
will do, of any rate and width: small ones (mono, 8 bits, 11025 Hz) keep
a game light and sound like the machines roguelikes come from.

Where there is nothing to play sounds on (a test run, a machine without
sound), `sound.play` does nothing: a game need not ask.

```nox
import sound;

sound.volume(0.8);
sound.play("sounds/door.wav");
sound.play("sounds/step.wav", 0.3);
```
