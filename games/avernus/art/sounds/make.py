"""Writes the sounds of Avernus, sounds/*.wav: what happens, what a place sounds like, and the music.

  python3 games/avernus/art/sounds/make.py [part of a name]      (all of them take a few seconds)

Every sound is made by rule and always the same, so git tells what a change to a rule changed. Each is as loud as the others
in its loudest moment, so that how loud a thing is to be is said in one place, outputs/sounds.nox."""

import os
import sys
import wave

import numpy as np

from chip import FRAMES, RATE, play
from effects import EFFECTS
from measure import loudness
from places import PLACES
from tunes import TUNES

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "sounds")
LEVEL = -14  # LUFS, in the loudest 0.4 seconds


def sounds():
    """Every sound by the name of its file, and a function that makes its samples."""
    for name, voices in EFFECTS.items():
        yield name, lambda voices=voices: play(voices)
    for name, (make, seconds) in PLACES.items():
        yield "loop-" + name, lambda make=make, seconds=seconds: play(make(), round(seconds * FRAMES))
    for name, make in TUNES.items():
        yield "tune-" + name, lambda make=make: play(*make())


def write(name, samples):
    # What cannot be so loud without being cut off is as loud as it can be.
    samples = samples * min(10 ** ((LEVEL - loudness(samples)) / 20), 1 / np.abs(samples).max())
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(1)
        file.setframerate(RATE)
        file.writeframes((128 + np.round(127 * samples)).astype(np.uint8).tobytes())


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for name, make in sounds():
        if not sys.argv[1:] or sys.argv[1] in name:
            write(name, make())
            print(name)
