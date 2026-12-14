#!/usr/bin/env python3
"""Makes the sounds of Avernus: sounds/*.wav, each from a few lines here.

A sound is a list of parts played one after another. A part is
(wave, from Hz, to Hz, seconds, from volume, to volume): the pitch and
the volume slide evenly from the one to the other. The waves are those
of an old sound chip: "square", "triangle", and "noise" (whose Hz is how
often it takes a new random level, so low is a rumble and high a hiss);
"rest" is silence. Mono, 8 bits, 11025 Hz: small files, and the sound of
the thing.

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
}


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
        samples = render(parts, random.Random(name))
        data = bytes(max(0, min(255, int(128 + 100 * s))) for s in samples)
        with wave.open(os.path.join(folder, name + ".wav"), "wb") as out:
            out.setnchannels(1)
            out.setsampwidth(1)
            out.setframerate(RATE)
            out.writeframes(data)
        print(name, len(data), "bytes")


if __name__ == "__main__":
    main()
