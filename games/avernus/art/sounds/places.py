"""What a place sounds like, again and again under all else: loops, each of its own length.

No two lengths share a divisor, so two loops that play together meet again in the same way only after minutes, and three after
hours: a place is never heard to repeat itself. A loop runs from its end into its start with no seam."""

import random

from chip import FRAMES, noise, pulse, triangle, voice

HOLLOW, FULL, THIN = pulse(50), pulse(25), pulse(12)


def times(count, seconds, first, notes, frames):
    """The same notes so many times a loop, evenly, the first after so many frames. `frames`: how long the notes are."""
    beats = [first + round(i * seconds * FRAMES / count) for i in range(count)]
    rests = [start - end for start, end in zip(beats, [0] + [beat + frames for beat in beats])]
    return " ".join("-*%d %s" % (rest, notes) for rest in rests)


def hum(seconds=8):
    """The depth itself: a fifth that swells and sinks, and the air in the halls."""
    half = seconds * FRAMES // 2
    return [
        voice(HOLLOW, "A2*%d@4" % (2 * half)),
        voice(HOLLOW, "E3*{0}@0>4 E3*{0}@4>0".format(half)),
        voice(noise, "A7*{0}@4>2 A7*{0}@2>4".format(half)),
    ]


def drips(seconds=17):
    """Three drips that fall 3, 4 and 5 times a loop and sound as high as they are quick, 3 to 4 to 5: a chord in both."""
    out = []
    for count, first, notes in ((3, 40, "G5~C6*3@11>5"), (4, 130, "C6~E6*3@11>5"), (5, 77, "E6~G6*3@10>4")):
        drop = notes + " " + notes.split("~")[1].split("*")[0] + "*4@4>0"
        out += voice(HOLLOW, times(count, seconds, first, drop, 7)).echo(13, 0.4, 3)
    return out


def water(seconds=11):
    """Waves against stone, no two as long, and what bubbles up in them."""
    swell = ((70, 9), (54, 6), (84, 10), (61, 7), (61, 8))
    waves = ["D7~A7*{0}@3>{1} A7~D7*{0}@{1}>3".format(half, top) for half, top in swell]
    return [voice(noise, " ".join(waves)), voice(HOLLOW, "-*150 D5~G5*4@5>2 -*9 E5~A5*4@4>1 -*260 C5~E5*5@5>2")]


def wind(seconds=13):
    """A draught that sings where it finds a gap, on the tones of the scale."""
    return [
        voice(noise, "A6~E7*150@3>10 E7~C7*120@10>5 C7~G7*110@5>11 G7~A6*180@11>3 A6~D7*110@3>7 D7~A6*110@7>3"),
        voice(triangle, "-*90 E5~G5*90@0>5 G5~D5*120@5>0 -*20 D5~A5*100@0>6 A5~E5*150@6>0", wobble=0.01),
    ]


def leaves(seconds=9):
    """Dry leaves that stir, and a cricket."""
    chirp = " ".join(["E8*2@4 -*2"] * 3)
    return [
        voice(noise, "A9*40@0>6 E9*70@6>1 -*50 A9*30@0>4 E9*60@4>0 -*70 A9*50@0>7 E9*80@7>1 -*90"),
        voice(THIN, times(5, seconds, 33, chirp + " -*26 " + chirp, 50)),
    ]


def fire(seconds=7, crackles=12):
    """A low roar, and crackles as real fires have them: about twelve a second, most of them small."""
    chance = random.Random("fire")
    out, left = [], seconds * FRAMES
    while left > 0:
        wait = min(left, 1 + round(chance.expovariate(crackles / FRAMES)))
        out.append("%s*%d@%d" % (chance.choice(["A5", "C6", "D6"]), wait, chance.choice([4, 5, 6])))
        left -= wait
        if left >= 2:
            size = min(15, round(5 * chance.paretovariate(1.6)))
            out.append("%s*1@%d E8*1@%d" % (chance.choice(["A9", "E9", "A8"]), size, size // 3))
            left -= 2
    return [voice(noise, " ".join(out))]


def heart(seconds=0.6):
    """The hero's own, when little life is left: one beat a loop, a hundred a minute."""
    return [voice(HOLLOW, "A3~A2*6@15>5 -*6 A3~A2*7@11>2"), voice(noise, "A7*3@12>4 -*9 A7*3@9>2")]


PLACES = {"hum": (hum, 8), "drips": (drips, 17), "water": (water, 11), "wind": (wind, 13), "leaves": (leaves, 9), "fire": (fire, 7), "heart": (heart, 0.6)}
