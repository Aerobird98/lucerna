#!/usr/bin/env python3
"""Makes the sounds of Avernus: sounds/*.wav, each from a few lines here.

A sound is a list of parts played one after another. A part is
(wave, from Hz, to Hz, seconds, from volume, to volume): the pitch and
the volume slide evenly from the one to the other. The waves are those
of an old sound chip: "square", "triangle", and "noise" (whose Hz is how
often it takes a new random level, so low is a rumble and high a hiss);
"rest" is silence. Mono, 8 bits, 11025 Hz: small files, and the sound of
the thing. The loops (LOOPS, below) are made of the same parts.

  python3 art/sounds.py      (from games/avernus)
"""
import os
import random
import struct
import wave

RATE = 11025

SOUNDS = {
    "hit": [("noise", 3000, 800, 0.05, 0.9, 0.2), ("square", 180, 90, 0.06, 0.6, 0.0)],
    "hurt": [("square", 240, 110, 0.10, 0.9, 0.3), ("noise", 900, 300, 0.08, 0.5, 0.0)],
    "miss": [("noise", 2500, 6000, 0.07, 0.3, 0.0)],
    "kill": [("square", 320, 60, 0.22, 0.8, 0.0)],
    "pickup": [("square", 660, 660, 0.05, 0.5, 0.4), ("square", 990, 990, 0.08, 0.5, 0.0)],
    "door": [("square", 110, 90, 0.04, 0.6, 0.3), ("noise", 500, 200, 0.06, 0.4, 0.0)],
    "unlock": [("square", 880, 880, 0.03, 0.5, 0.5), ("rest", 0, 0, 0.03, 0, 0), ("square", 1320, 1320, 0.07, 0.5, 0.0)],
    "break": [("noise", 700, 150, 0.22, 0.9, 0.0)],
    "drink": [("triangle", 300, 480, 0.06, 0.8, 0.2), ("rest", 0, 0, 0.03, 0, 0),
              ("triangle", 330, 520, 0.06, 0.8, 0.2), ("rest", 0, 0, 0.03, 0, 0),
              ("triangle", 360, 560, 0.08, 0.8, 0.0)],
    "read": [("triangle", 523, 523, 0.05, 0.8, 0.6), ("triangle", 659, 659, 0.05, 0.8, 0.6),
             ("triangle", 784, 784, 0.12, 0.8, 0.0)],
    "zap": [("square", 1300, 280, 0.18, 0.6, 0.0)],
    "throw": [("noise", 1200, 5000, 0.12, 0.35, 0.0)],
    "shoot": [("noise", 4000, 2000, 0.02, 0.6, 0.3), ("square", 900, 500, 0.06, 0.4, 0.0)],
    "shatter": [("noise", 7000, 4000, 0.06, 0.8, 0.4), ("square", 2100, 1500, 0.04, 0.4, 0.2),
                ("noise", 5000, 3000, 0.12, 0.4, 0.0)],
    "explode": [("noise", 900, 80, 0.55, 1.0, 0.0)],
    "fire": [("noise", 1500, 2500, 0.10, 0.2, 0.6), ("noise", 2500, 1200, 0.18, 0.6, 0.0)],
    "trap": [("square", 1600, 1600, 0.02, 0.7, 0.7), ("rest", 0, 0, 0.03, 0, 0), ("noise", 6000, 5000, 0.28, 0.4, 0.0)],
    "alarm": [("square", 880, 880, 0.08, 0.6, 0.6), ("square", 660, 660, 0.08, 0.6, 0.6)] * 3
             + [("square", 880, 880, 0.14, 0.6, 0.0)],
    "stairs": [("triangle", 392, 392, 0.06, 0.8, 0.5), ("triangle", 330, 330, 0.06, 0.8, 0.5),
               ("triangle", 262, 262, 0.06, 0.8, 0.5), ("triangle", 196, 196, 0.12, 0.8, 0.0)],
    "fall": [("square", 820, 100, 0.40, 0.5, 0.0), ("noise", 300, 100, 0.10, 0.8, 0.0)],
    "death": [("triangle", 392, 392, 0.16, 0.9, 0.7), ("triangle", 370, 370, 0.16, 0.9, 0.7),
              ("triangle", 330, 330, 0.16, 0.9, 0.7), ("triangle", 262, 262, 0.16, 0.9, 0.7),
              ("triangle", 196, 185, 0.60, 0.9, 0.0)],
    "win": [("square", 523, 523, 0.10, 0.5, 0.4), ("square", 659, 659, 0.10, 0.5, 0.4),
            ("square", 784, 784, 0.10, 0.5, 0.4), ("square", 1047, 1047, 0.45, 0.5, 0.0)],
    "pod": [("noise", 1800, 600, 0.05, 0.6, 0.0), ("triangle", 500, 760, 0.08, 0.6, 0.0)],
    "eat": [("noise", 900, 500, 0.05, 0.6, 0.0), ("rest", 0, 0, 0.05, 0, 0), ("noise", 800, 400, 0.06, 0.6, 0.0)],
    "life": [("triangle", 392, 392, 0.08, 0.8, 0.5), ("triangle", 523, 523, 0.08, 0.8, 0.5),
             ("triangle", 659, 659, 0.08, 0.8, 0.5), ("triangle", 784, 784, 0.22, 0.8, 0.0)],
    "found": [("triangle", 784, 784, 0.05, 0.7, 0.5), ("triangle", 1047, 1047, 0.12, 0.7, 0.0)],
    "learn": [("square", 440, 440, 0.05, 0.45, 0.4), ("square", 554, 554, 0.05, 0.45, 0.4),
              ("square", 659, 659, 0.10, 0.45, 0.0)],
    "deed": [("square", 523, 523, 0.08, 0.5, 0.4), ("square", 784, 784, 0.08, 0.5, 0.4),
             ("rest", 0, 0, 0.04, 0, 0), ("square", 1047, 1047, 0.20, 0.5, 0.0)],
}


def at(times, blip, seconds):
    """A layer of a loop: the parts of blip at each of the times (seconds
    from the start, rising), silence between and to the end."""
    parts = []
    now = 0.0
    for time in times:
        parts.append(("rest", 0, 0, time - now, 0, 0))
        parts += blip
        now = time + sum(part[3] for part in blip)
    parts.append(("rest", 0, 0, seconds - now, 0, 0))
    return parts


def drip(hz, volume):
    return [("triangle", hz, hz * 1.5, 0.03, volume, 0.0)]


def echo(hz, volume):
    """A drip in a great cave: it comes back, quieter each time."""
    parts = []
    for again in range(4):
        parts += [("triangle", hz, hz * 1.4, 0.04, volume / (again + 1) ** 1.5, 0.0), ("rest", 0, 0, 0.22, 0, 0)]
    return parts


# What a place sounds like, played again and again (sounds/loop-*.wav). A
# loop is layers that sound together, each a list of parts as above and
# all as long as LOOP; the end is blended into the start, so the seam is
# not heard.
LOOP = 8.0
LOOPS = {
    # A low rumble, far off.
    "deep": [
        [("noise", 70, 50, 4.0, 0.30, 0.45), ("noise", 50, 70, 4.0, 0.45, 0.30)],
        [("triangle", 55, 55, 8.0, 0.25, 0.25)],
    ],
    # Water against stone, and drops falling into it.
    "water": [
        [("noise", 500, 900, 1.6, 0.05, 0.22), ("noise", 900, 500, 2.4, 0.22, 0.05),
         ("noise", 450, 800, 1.8, 0.05, 0.18), ("noise", 800, 450, 2.2, 0.18, 0.05)],
        at([0.7, 2.9, 3.4, 5.8, 7.1], drip(1100, 0.5), LOOP),
        at([1.9, 6.3], drip(820, 0.4), LOOP),
    ],
    # A cold draught out of the depths.
    "wind": [
        [("noise", 300, 800, 2.5, 0.08, 0.40), ("noise", 800, 350, 2.0, 0.40, 0.12),
         ("noise", 350, 650, 1.5, 0.12, 0.28), ("noise", 650, 300, 2.0, 0.28, 0.08)],
        [("noise", 120, 180, 4.0, 0.15, 0.25), ("noise", 180, 120, 4.0, 0.25, 0.15)],
    ],
    # A great hollow: a hum too low to place, and a drop that echoes.
    "cave": [
        [("triangle", 49, 49, 8.0, 0.35, 0.35)],
        [("noise", 40, 40, 8.0, 0.18, 0.18)],
        at([1.2, 5.3], echo(700, 0.5), LOOP),
    ],
    # Dry grass stirring.
    "rustle": [
        [("noise", 3000, 5000, 0.5, 0.0, 0.16), ("noise", 5000, 3500, 0.9, 0.16, 0.02), ("rest", 0, 0, 0.8, 0, 0),
         ("noise", 3500, 5500, 0.4, 0.0, 0.12), ("noise", 5500, 3000, 1.1, 0.12, 0.0), ("rest", 0, 0, 1.3, 0, 0),
         ("noise", 4000, 6000, 0.6, 0.0, 0.18), ("noise", 6000, 3500, 1.0, 0.18, 0.0), ("rest", 0, 0, 1.4, 0, 0)],
        [("noise", 90, 60, 4.0, 0.12, 0.18), ("noise", 60, 90, 4.0, 0.18, 0.12)],
    ],
    # What is heard over the place, by what is near (sounds.nox, the
    # layers): fire crackling,
    "fire": [
        [("noise", 400, 300, 4.0, 0.20, 0.28), ("noise", 300, 400, 4.0, 0.28, 0.20)],
        at([0.15, 0.5, 0.62, 1.1, 1.75, 1.9, 2.6, 3.05, 3.2, 3.9, 4.4, 4.55, 5.3, 5.9, 6.05, 6.7, 7.2],
           [("noise", 5000, 2000, 0.02, 0.8, 0.0)], LOOP),
        at([0.9, 2.3, 3.6, 5.0, 6.4], [("noise", 1500, 700, 0.05, 0.6, 0.0)], LOOP),
    ],
    # deep water lapping,
    "lapping": [
        [("noise", 600, 1100, 1.2, 0.04, 0.30), ("noise", 1100, 500, 1.6, 0.30, 0.04),
         ("noise", 550, 1000, 1.0, 0.04, 0.24), ("noise", 1000, 500, 1.4, 0.24, 0.04),
         ("noise", 600, 1200, 1.3, 0.04, 0.28), ("noise", 1200, 600, 1.5, 0.28, 0.04)],
    ],
    # and the hero's own heart, when little life is left: eight beats to
    # the loop as it is once the seam is off it.
    "heart": [
        at([beat * (LOOP - 0.4) / 8 for beat in range(8)],
           [("triangle", 70, 45, 0.09, 1.0, 0.0), ("rest", 0, 0, 0.12, 0, 0), ("triangle", 60, 40, 0.11, 0.7, 0.0)], LOOP),
    ],
}
SEAM = 0.4   # Seconds of the end blended into the start.


# The tunes (sounds/tune-*.wav), played again and again where there is
# music: beats a minute, then voices that sound together, each a wave,
# how loud, and its notes as "name:beats" ("-" is a rest; A4 is 440 Hz,
# "#" a half step up, "b" one down). The voices must be as long as each
# other: the tune goes round with no seam. A tune is layers: the
# tune itself, a second voice under it, chords broken up (arp), the bass
# and the drums.
CHORDS = {
    "Am": "A3 C4 E4", "F": "F3 A3 C4", "C": "C4 E4 G4", "G": "G3 B3 D4", "E": "E3 G#3 B3", "Em": "E3 G3 B3",
    "Dm": "D3 F3 A3", "Bb": "Bb2 D3 F3", "Gm": "G2 Bb2 D3", "A": "A2 C#3 E3", "D": "D3 F#3 A3", "B": "B2 D#3 F#3",
    "Cm": "C3 Eb3 G3", "Ab": "Ab2 C3 Eb3", "Fm": "F2 Ab2 C3",
}


def arp(chords, step):
    """The notes of a voice that plays chords broken up: for each
    "name:beats" of chords, its three tones and the first an octave up,
    up and down again, a note every `step` beats."""
    notes = []
    for chord in chords.split():
        name, beats = chord.split(":")
        low = CHORDS[name].split()
        tones = low + [low[0][:-1] + str(int(low[0][-1]) + 1), low[2], low[1]]
        for i in range(round(float(beats) / step)):
            notes.append("%s:%s" % (tones[i % len(tones)], step))
    return " ".join(notes)


def bars(pattern, count):
    return " ".join([pattern] * count)


# In a tune a voice is a wave ("square", "triangle", or "drums"), how
# loud, and its notes. The drums take "k" (a kick), "s" (a snare) and "h"
# (a hat) for names.
TUNES = {
    # The title screen: A minor, slow, a little sad.
    "title": (84, [
        ("square", 0.26, "A4:1.5 B4:.5 C5:2  A4:1 F4:1 A4:2  G4:1 C5:1 E5:2  D5:1 B4:1 G4:2 "
                         "A4:1.5 B4:.5 C5:1 E5:1  F5:2 C5:1 A4:1  B4:2 G#4:1 E4:1  E4:3 -:1"),
        # A second voice a third or so under the tune, in long notes.
        ("triangle", 0.20, "E4:4  C4:4  E4:4  B3:4  E4:4  A3:4  G#3:4  G#3:3 -:1"),
        ("square", 0.10, arp("Am:4 F:4 C:4 G:4 Am:4 F:4 E:4 E:4", 0.5)),
        ("triangle", 0.45, "A2:2 E3:2  F2:2 C3:2  C3:2 G3:2  G2:2 D3:2  A2:2 E3:2  F2:2 C3:2  E2:2 B2:2  E2:2 E3:1 -:1"),
        ("drums", 0.30, bars("k:1 h:.5 h:.5 s:1 h:1", 7) + " k:1 h:1 s:.5 s:.5 s:1"),
    ]),
    # The hero is dead: D minor, falling, a drum like a bell tolling.
    "death": (56, [
        ("square", 0.22, "D4:2 F4:2  D4:1 C4:1 Bb3:2  G3:2 Bb3:2  A3:3 -:1"),
        ("triangle", 0.18, "A3:4  F3:4  D3:4  E3:3 -:1"),
        ("square", 0.08, arp("Dm:4 Bb:4 Gm:4 A:4", 1)),
        ("triangle", 0.45, "D2:4  Bb1:4  G1:4  A1:3 -:1"),
        ("drums", 0.35, bars("k:3 k:1", 4)),
    ]),
    # Out of the dungeon: C major, rising, at a march.
    "win": (112, [
        ("square", 0.26, "C5:1 E5:1 G5:2  A5:1 G5:1 F5:2  E5:1 G5:1 C6:2  A5:1 B5:1 C6:2"),
        ("triangle", 0.20, "E4:2 D4:2  E4:2 C4:2  G4:2 D4:2  F4:1 G4:1 E4:2"),
        ("square", 0.10, arp("C:2 G:2 Am:2 F:2 C:2 G:2 F:1 G:1 C:2", 0.5)),
        ("triangle", 0.45, "C3:2 G2:2  A2:2 F2:2  C3:2 G2:2  F2:1 G2:1 C3:2"),
        ("drums", 0.35, bars("k:1 h:.5 h:.5 s:1 h:.5 k:.5", 3) + " k:1 s:.5 s:.5 s:1 k:1"),
    ]),
    # Under the dungeon, for who wants it there (off as the game comes):
    # quiet and slow, darker the deeper. The upper levels, E minor,
    "upper": (72, [
        ("triangle", 0.28, "E4:2 G4:2  B4:3 -:1  A4:2 F#4:2  E4:3 -:1  G4:2 B4:2  D5:3 -:1  C5:2 A4:2  B4:3 -:1"),
        ("square", 0.07, arp("Em:4 Em:4 Am:4 Em:4 G:4 D:4 Am:4 B:4", 1)),
        ("triangle", 0.38, "E2:4  E2:4  A2:4  E2:4  G2:4  D3:4  A2:4  B2:4"),
        ("drums", 0.18, bars("k:2 h:1 h:1", 8)),
    ]),
    # the middle ones, D minor,
    "middle": (60, [
        ("square", 0.18, "D4:3 -:1  F4:2 E4:2  D4:3 -:1  A3:4  Bb3:3 -:1  D4:2 C4:2  A3:4  -:4"),
        ("square", 0.07, arp("Dm:4 Dm:4 Bb:4 A:4 Gm:4 Bb:4 A:4 A:4", 1)),
        ("triangle", 0.42, "D2:4  D2:4  Bb1:4  A1:4  G1:4  Bb1:4  A1:4  A1:4"),
        ("drums", 0.22, bars("k:2.5 k:.5 h:1", 8)),
    ]),
    # and the last, C minor, with a pulse like a heart.
    "lower": (52, [
        ("square", 0.16, "C4:2 Eb4:2  D4:3 -:1  C4:2 Ab3:2  G3:4  C4:2 Eb4:2  F4:3 -:1  Eb4:2 D4:2  C4:4"),
        ("square", 0.06, arp("Cm:4 G:4 Ab:4 G:4 Cm:4 Fm:4 G:4 Cm:4", 0.5)),
        ("triangle", 0.45, "C2:4  G1:4  Ab1:4  G1:4  C2:4  F1:4  G1:4  C2:4"),
        ("drums", 0.28, bars("k:.5 k:1.5 -:2", 8)),
    ]),
}
DRUMS = {
    "k": [("triangle", 140, 45, 0.09, 1.0, 0.0)],
    "s": [("noise", 3000, 1200, 0.08, 0.8, 0.0)],
    "h": [("noise", 8000, 6000, 0.025, 0.45, 0.0)],
}
STEPS = {"C": -9, "D": -7, "E": -5, "F": -4, "G": -2, "A": 0, "B": 2}


def pitch(name):
    step = STEPS[name[0]] + name.count("#") - name.count("b")
    octave = int(name[-1])
    return 440.0 * 2 ** ((step + 12 * (octave - 4)) / 12)


def tune(beats, voices, rng):
    beat = 60.0 / beats
    total = []
    for wave_, volume, notes in voices:
        parts = []
        for note in notes.split():
            name, length = note.split(":")
            seconds = float(length) * beat
            if name == "-":
                parts.append(("rest", 0, 0, seconds, 0, 0))
            elif wave_ == "drums":
                hit = [(part[0], part[1], part[2], min(part[3], seconds), part[4] * volume, 0.0) for part in DRUMS[name]]
                parts += hit
                parts.append(("rest", 0, 0, seconds - sum(part[3] for part in hit), 0, 0))
            else:
                hz = pitch(name)
                # Struck, then let go a little before the next.
                parts.append((wave_, hz, hz, seconds * 0.85, volume, volume * 0.5))
                parts.append(("rest", 0, 0, seconds * 0.15, 0, 0))
        samples = render(parts, rng)
        if len(total) < len(samples):
            total += [0.0] * (len(samples) - len(total))
        for i, sample in enumerate(samples):
            total[i] += sample
    return total


def mix(layers, rng):
    count = int(LOOP * RATE)
    total = [0.0] * count
    for layer in layers:
        samples = render(layer, rng)
        for i in range(min(count, len(samples))):
            total[i] += samples[i]
    # The loop is shorter by the seam: its start fades in as the end,
    # laid over it, fades out.
    seam = int(SEAM * RATE)
    body = count - seam
    for i in range(seam):
        share = i / seam
        total[i] = total[i] * share + total[body + i] * (1 - share)
    return total[:body]


def write(folder, name, samples):
    data = bytes(max(0, min(255, int(128 + 100 * s))) for s in samples)
    with wave.open(os.path.join(folder, name + ".wav"), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(1)
        out.setframerate(RATE)
        out.writeframes(data)
    print(name, len(data), "bytes")


def render(parts, rng):
    samples = []
    phase = 0.0
    level = 0.0
    for kind, f0, f1, seconds, v0, v1 in parts:
        count = int(seconds * RATE)
        for i in range(count):
            at = i / max(1, count - 1)
            hz = f0 + (f1 - f0) * at
            volume = v0 + (v1 - v0) * at
            before = phase
            phase += hz / RATE
            if kind == "rest":
                value = 0.0
            elif kind == "square":
                value = 1.0 if phase % 1 < 0.5 else -1.0
            elif kind == "triangle":
                value = 4 * abs(phase % 1 - 0.5) - 1
            else:  # noise: a new level each time the phase wraps
                if int(phase) != int(before) or i == 0:
                    level = rng.uniform(-1, 1)
                value = level
            samples.append(value * volume)
    return samples


def main():
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "sounds")
    os.makedirs(folder, exist_ok=True)
    for name, parts in SOUNDS.items():
        # The same noise every time, so the files do not change unasked.
        write(folder, name, render(parts, random.Random(name)))
    for name, layers in LOOPS.items():
        write(folder, "loop-" + name, mix(layers, random.Random(name)))
    for name, (beats, voices) in TUNES.items():
        write(folder, "tune-" + name, tune(beats, voices, random.Random(name)))


if __name__ == "__main__":
    main()
