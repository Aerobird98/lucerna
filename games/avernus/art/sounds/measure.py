"""Measures the sounds of Avernus, so that a sound can be judged by whoever cannot hear it.

  python3 games/avernus/art/sounds/measure.py [part of a name]

Every number stands beside the middle half of what the games of professionals have: the 230 effects of Pokemon Red, Zelda:
Link's Awakening, Spelunky Classic, Shattered Pixel Dungeon and Anodyne whose names say what they are for, and 3354 songs of
the NES (NES-MDB). "<" and ">" mark what is outside. Half of the professionals' own are, so a mark is a question and no
fault."""

import os
import sys
import wave

import numpy as np

from chip import FRAMES, RATE, noise, triangle

SOUNDS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "sounds")

# What a professional effect of a kind is like: how long in ms, how bright (the middle of its spectrum, in Hz), how noisy (0 a
# tone, 100 white noise). The middle half of them, from and to.
EFFECTS = {
    "hit": ((160, 368), (1501, 5349), (10, 57)),
    "hurt": ((117, 321), (278, 1367), (2, 8)),
    "kill": ((348, 1005), (275, 1237), (1, 13)),
    "throw": ((164, 323), (923, 2915), (7, 36)),
    "break": ((242, 451), (1294, 4628), (2, 49)),
    "explosion": ((438, 1873), (758, 2785), (6, 23)),
    "fire": ((302, 479), (480, 872), (5, 13)),
    "water": ((148, 253), (1377, 5345), (1, 38)),
    "door": ((354, 672), (1044, 3984), (6, 43)),
    "trap": ((170, 435), (2886, 5076), (3, 67)),
    "alarm": ((259, 1112), (614, 3053), (0, 1)),
    "fall": ((926, 1229), (316, 1095), (0, 8)),
    "magic": ((521, 1509), (681, 3694), (4, 27)),
    "teleport": ((279, 1191), (880, 2362), (8, 20)),
    "pickup": ((272, 522), (993, 3180), (0, 4)),
    "heal": ((275, 545), (667, 1797), (0, 5)),
    "reward": ((622, 1894), (978, 3757), (0, 2)),
    "death": ((1176, 3075), (692, 1132), (0, 3)),
}
KINDS = {
    "miss": "throw", "shatter": "break", "explode": "explosion", "splash": "water", "squelch": "water", "rustle": "throw", "scratch": "break", "hiss": "door", "knock": "door", "shoot": "throw", "zap": "magic", "heart": "hurt",
    "unlock": "pickup", "notice": "alarm", "howl": "alarm", "scream": "alarm", "caw": "alarm", "roar": "kill", "bay": "kill", "snare": "trap", "stairs": "fall", "drink": "heal", "eat": "break", "read": "magic",
    "pod": "water", "found": "pickup", "life": "heal", "learn": "reward", "deed": "reward", "win": "reward",
}  # fmt: skip
# And a tune of a kind: seconds, notes that begin a second, those of the melody, those of the bass, and tension: how much of the
# time, in percent, a pulse stands at a second, a tritone or a seventh to the bass.
TUNES = {
    "title": ((22, 55), (5.3, 11), (1.9, 5), (2.0, 5.8), (12, 26)),
    "dungeon": ((23, 50), (5.1, 10), (1.8, 4.8), (1.8, 4.8), (16, 32)),
    "death": ((3, 9), (3.9, 8.8), (2.1, 5.4), (1.0, 4.0), (6, 24)),
    "win": ((4, 10), (4.2, 8.9), (2.2, 5), (1.9, 4.5), (4, 20)),
}


def spectrum(samples):
    return np.fft.rfftfreq(len(samples), 1 / RATE), np.fft.rfft(samples)


def loudness(samples, lowest=0):
    """How loud the loudest 0.4 seconds are, in LUFS (ITU-R BS.1770); of what is above `lowest` Hz only, if given."""
    window = int(0.4 * RATE)
    padded = np.pad(samples, (window, window))
    f, bins = spectrum(padded)
    s = 1j * f
    # The ear takes what is high as louder, and hardly hears what is very low.
    head = (1.585 * s**2 + 1.2588 * 2378.6 * s + 1682.0**2) / (s**2 + 2378.6 * s + 1682.0**2)
    low = s**2 / (s**2 + 76.2 * s + 38.1**2)
    if lowest:
        low = low * s**2 / (s**2 + 1.414 * lowest * s + lowest**2)
    power = np.concatenate([[0], np.cumsum(np.fft.irfft(bins * head * low, len(padded)) ** 2)])
    return 10 * np.log10((power[window:] - power[:-window]).max() / window + 1e-12) - 0.691


def effect(samples):
    """How long it is heard, in ms, how bright in Hz, how noisy in percent."""
    window = RATE // 200
    level = np.sqrt(np.convolve(samples**2, np.ones(window) / window, "same"))
    heard = np.flatnonzero(level > level.max() / 32)
    samples = samples[heard[0] : heard[-1] + 1]
    # The power of its spectrum, over pieces of a tenth of a second.
    size = 2048
    samples = np.pad(samples, (0, max(0, size - len(samples))))
    pieces = [samples[i : i + size] * np.hanning(size) for i in range(0, len(samples) - size + 1, size // 2)]
    f = np.fft.rfftfreq(size, 1 / RATE)
    power = np.mean([np.abs(np.fft.rfft(piece)) ** 2 for piece in pieces], axis=0)
    band = power[(f > 100) & (f < 10000)] + 1e-18
    flat = np.exp(np.log(band).mean()) / band.mean()
    return (heard[-1] - heard[0]) / RATE * 1000, (f * power).sum() / power.sum(), flat * 100


def tune(voices, frames):
    """Seconds, notes a second (of all, of the melody, of the bass) and tension in percent, read from the voices."""
    starts, pitches, sounding = [], [], []
    for voice in voices:
        loud = np.round(voice.volume) > 0
        pitch = np.round(12 * np.log2(voice.hz / 440))
        # Every note of a tune ends in a breath, so one begins where silence does not.
        starts.append(np.flatnonzero(loud & ~np.append(False, loud[:-1])))
        pitches.append(np.pad(pitch, (0, max(0, frames - len(pitch))))[:frames])
        sounding.append(np.pad(loud, (0, max(0, frames - len(loud))))[:frames])
    seconds = frames / FRAMES
    waves = [voice.wave for voice in voices]
    bass = waves.index(triangle)
    both, sharp = 0, 0
    for at, wave_ in enumerate(waves):
        if wave_ in (triangle, noise):
            continue
        together = sounding[at] & sounding[bass]
        both += together.sum()
        sharp += np.isin((pitches[at] - pitches[bass])[together] % 12, (1, 2, 6, 10, 11)).sum()
    # What begins within two frames begins together.
    every = len(np.unique(np.concatenate(starts) // 2))
    return seconds, every / seconds, len(starts[0]) / seconds, len(starts[bass]) / seconds, 100 * sharp / both


def marked(values, ranges, digits):
    out = []
    for value, (low, high), form in zip(values, ranges, digits):
        text = form % value
        out.append("%9s" % (("<" if float(text) < low else ">" if float(text) > high else "") + text))
    return " ".join(out)


def read(name):
    with wave.open(os.path.join(SOUNDS, name + ".wav")) as file:
        return (np.frombuffer(file.readframes(file.getnframes()), np.uint8) - 128.0) / 127


def main():
    from tunes import TUNES as tunes

    names = sorted(name[:-4] for name in os.listdir(SOUNDS) if name.endswith(".wav") and "".join(sys.argv[1:2]) in name)
    effects = [name for name in names if name[:5] not in ("loop-", "tune-")]
    if effects:
        print("%-12s %-10s %9s %9s %9s" % ("effect", "kind", "ms", "bright", "noisy"))
    for name in effects:
        kind = KINDS.get(name, name)
        print("%-12s %-10s %s" % (name, kind, marked(effect(read(name)), EFFECTS[kind], ("%.0f", "%.0f", "%.0f"))))
    if any(name.startswith("tune-") for name in names):
        print("\n%-12s %-10s %9s %9s %9s %9s %9s" % ("tune", "kind", "seconds", "notes/s", "melody/s", "bass/s", "tension"))
    for name in (name[5:] for name in names if name.startswith("tune-")):
        kind = name if name in TUNES else "dungeon"
        print("%-12s %-10s %s" % (name, kind, marked(tune(*tunes[name]()), TUNES[kind], ("%.0f", "%.1f", "%.1f", "%.1f", "%.0f"))))
    print("\n%-12s %9s %9s" % ("file", "LUFS", "on phone"))
    for name in names:
        samples = read(name)
        print("%-12s %9.1f %+9.1f" % (name, loudness(samples), loudness(samples, 500) - loudness(samples)))


if __name__ == "__main__":
    main()
