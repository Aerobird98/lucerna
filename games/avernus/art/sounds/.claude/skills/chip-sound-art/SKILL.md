---
name: chip-sound-art
description: How the retro 8-bit sounds of Avernus are made. Use when making or changing a sound effect, an ambience, a tune, or how loud or how high any of them plays.
---

# Chip sounds

All that is heard in Avernus is played by one small sound chip, in one key.
Whoever writes a sound here cannot hear it, so it is made by rule, judged by number, and then by the user's ear.
The rules were read from 3354 songs of the NES, 230 effects of five praised games and recordings of water, wind and fire.
The scripts are in `games/avernus/art/sounds/`, and how loud and how high each plays is in `outputs/sounds.nox`.

## What matters most

1. **One scale for everything.**
   Effects are made of A C D E G alone, the minor pentatonic scale.
   Of all 66 sets of five tones it is the smoothest when any two sound at once, so any sound may meet any other.
2. **Bb is danger, and nothing else is.**
   A semitone over the root is the roughest interval there is: a wound, a trap, an alarm, death.
3. **Pitches are ratios of whole numbers** to A: C 6/5, D 4/3, E 3/2, G 9/5.
   Their overtones fall on each other and do not beat.
4. **The direction is the meaning.**
   What is good rises in clean tones: three of four pickups do.
   What harms falls and is rough or noisy.
5. **Noise is bright.**
   The middle of a blow's spectrum is at 1500 to 5300 Hz, and a dull one is lost on a phone.
6. **Every file is as loud as every other**, -14 LUFS in its loudest 0.4 seconds.
   So loudness is said once, in `sounds.nox`.
7. **A phone plays next to nothing under 500 Hz.**
   What must be heard is a pulse, whose overtones carry it, and not a triangle.
8. **All music is one theme**, moved, mirrored and turned about.
9. **Harmony needs some tension.**
   With none it is bland: see the table of the music.

## The chip

- It is told what to do 60 times a second and has 16 steps of volume.
- It has two pulses (12, 25 or 50 percent of the time high), a triangle for the bass, and one noise.
  Thin is 12, full 25, hollow 50.
- The noise has a note as well: how often it takes a new value, so A9 hisses and A6 rumbles.
  Its short form is a metallic tone.
- Notes are text: `E5*4 -*2 A5*12@14>0` is four frames of E, two of rest and an A that fades away.
  `A3~A2*8` slides, and `A4/C5/E5*12` is a chord as one voice can play it, its tones in turn.
- `chip.py` runs eight times finer than the file and cuts off what the file cannot hold.
  A plain square wave at the rate of the file has false tones instead.

## What happens

| Kind | Long, ms | Middle of the spectrum, Hz | What it is |
| --- | --- | --- | --- |
| Hit | 160 to 370 | 1500 to 5300 | Bright noise that starts at once, a knock under it. |
| Hurt | 120 to 320 | 280 to 1400 | Two tones a semitone apart, falling. |
| Kill | 350 to 1000 | 280 to 1200 | A tone that falls by three to ten semitones, noise that sinks. |
| Break | 240 to 450 | 1300 to 4600 | Bursts of noise, each lower. |
| Explosion | 440 to 1900 | 760 to 2800 | Noise from high to low, longest of all. |
| Door | 350 to 670 | 1000 to 4000 | Noise in two parts, the creak and the thud. |
| Throw, miss | 160 to 320 | 900 to 2900 | Noise that rises. |
| Magic | 520 to 1500 | 700 to 3700 | A fast slide, and metal under it. |
| Pickup | 270 to 520 | 1000 to 3200 | Two tones, up a fourth or a fifth. |
| Healing | 280 to 550 | 670 to 1800 | A thin chord that climbs. |
| Reward | 620 to 1900 | 980 to 3800 | Three to six tones upward, the last long, with an echo. |
| Alarm | 260 to 1100 | 610 to 3100 | Two tones by turns. |
| Fall | 930 to 1230 | 320 to 1100 | One long slide down, then a thud. |
| Death | 1200 to 3100 | 690 to 1100 | Falling tones, the last long. |

- The first 50 ms say what it is, so nothing fades in but what flies past.
- A small creature sounds a fourth higher and a big one a fifth lower.
  So what a creature does is made of A D E G, which stay in the scale when they are moved so.
  Only a healing is a full chord.
- What is told often is short, plain and quiet, and what is rare may be long.
  A door is heard three times as often as a blow, and is half as loud.
- What several do at one time is heard once.

## What a place sounds like

- A place is two or three loops, and no two lengths in seconds share a divisor.
  Loops of 8, 11 and 17 seconds meet again in the same way after 25 minutes.
- A loop runs from its end into its start: a note that rings on past the end is heard at the start.
- Waves are noise about 1400 Hz that loses 7 dB an octave above it and swells by 3 to 5 dB.
- Fire is a low roar and twelve crackles a second, of a few milliseconds, most small and few big.
- A drop is a short tone that rises, as the bubble it makes comes up to the surface.
- Three drips fall 3, 4 and 5 times a loop, and their pitches are 3 to 4 to 5.
  They are one chord, in time and in tone.
- Wind sings on the tones of the scale.
- A place is some 10 dB under what happens in it.

## Music

| Middle half of the professionals | Title | Dungeon | Win | Death |
| --- | --- | --- | --- | --- |
| Notes that begin a second | 5 to 11 | 5 to 10 | 4 to 9 | 4 to 9 |
| Notes of the melody a second | 2 to 5 | 2 to 5 | 2 to 5 | 2 to 5 |
| Tension, percent of the time | 12 to 26 | 16 to 32 | 4 to 20 | 6 to 24 |
| In a minor key, percent | 45 | 62 | 24 | 46 |

- Tension is a second, a tritone or a seventh to the bass.
  A seventh in the broken chords gives it.
- Half the moves of a melody are steps, a fifth are thirds, an eighth are fourths and fifths.
  As many go down as up.
- It has three to five lengths of note, the longest about four times the shortest.
- It says things again: two of three groups of four intervals come back.
- A phrase asks and ends open, and its twin answers and comes home.
- The bass is 19 to 20 semitones under the melody and is silent a third of the time.
- Dungeon music has no drums: its beat is in the bass.
  It never stops, so it is half as loud as a blow, and every effect stands out over it.
- The mode darkens with the depth: Dorian, Aeolian, Phrygian.
  One tone sinks each time, and the five of the effects stay.
- A mirrored theme turns its cadence too: what came home from the fifth comes home from the fourth.
- The golden section is a tale: the highest note lies anywhere, most often at the start.

## Depth

Each level sounds a semitone lower than the one above and as much slower, music, place and effects together.
So the last is a pure fifth under the first, and nothing ever clashes.
A cave of Dragon Warrior sinks so too, three semitones a floor.

## Making one

1. Say what it is to tell, and find its kind in the table.
2. Write it: `effects.py`, `places.py` or `tunes.py`.
3. Make it: `python3 games/avernus/art/sounds/make.py pickup`.
4. Measure it: `python3 games/avernus/art/sounds/measure.py pickup`.
   A mark says that half of the professionals do otherwise, so have a reason or change it.
5. Give it a line in `sounds.nox`.
   Effects are between 0.3 and 0.9, a blow 0.6, a loop of a place 0.2 and the tune under it 0.3.
6. Let the user hear it beside the old one, for only an ear can say that it is good.
