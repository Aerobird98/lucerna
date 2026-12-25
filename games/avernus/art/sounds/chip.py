"""A sound chip like that of the consoles of 1985: pulse waves, a triangle in steps and noise, each told what to do 60 times a second.

A voice is one channel of it, and is written as notes. "E5*4 -*2 A5*12@14>0" is an E for four frames, two frames of rest and
an A for twelve that fades from volume 14 to nothing (volumes go from 0 to 15). "A3~A2*8" slides from the one to the other,
and "A4/C5/E5*12" is a chord as one channel can play it, its tones in turn.

Every pitch is a whole-number ratio to A, so that what sounds together shares its overtones and does not beat."""

import re

import numpy as np

FRAMES = 60  # a second: how often pitch and volume can change
RATE = 22050  # samples a second in a file
FINE = 8  # The chip runs so many times finer; what no file can hold is then taken out, and does not come back as a false tone.
TICK = RATE * FINE // FRAMES  # fine samples a frame

RATIOS = {
    "A": 1, "Bb": 16 / 15, "B": 9 / 8, "C": 6 / 5, "D": 4 / 3, "D+": 27 / 20, "E": 3 / 2, "F": 8 / 5, "F#": 5 / 3, "G": 9 / 5,
}  # fmt: skip
NOTE = re.compile(r"([^*@]+)(?:\*([\d.]+))?(?:@(\d+)(?:>(\d+))?)?$")
TURN = 2  # frames each tone of a chord sounds before the next


def hertz(name):
    letter, octave = re.fullmatch(r"([A-G][b#+]?)(\d+)", name).groups()
    # An octave is counted from C, the ratios from A.
    return 440.0 * RATIOS[letter] * 2.0 ** (int(octave) - (4 if letter[0] in "AB" else 5))


# ---- the waves, each between -1/2 and 1/2, of how many times it has come round


def pulse(duty):
    """High for so many percent of the time: 50 is hollow, 25 full, 12 thin."""
    share = {12: 0.125, 25: 0.25, 50: 0.5}[duty]
    return lambda phase: (phase % 1 < share) - share


def triangle(phase):
    return np.abs(np.floor(phase * 32) % 32 - 15.5) / 15 - 16 / 30


def register(bits):
    """The noise of the chip: bits that go round a register and are as good as chance for 2**bits - 1 steps."""
    state, out = 1, np.empty(2**bits - 1)
    for i in range(len(out)):
        out[i] = state & 1
        state = state >> 1 | ((state ^ state >> 1) & 1) << (bits - 1)
    return out - 0.5


LONG, SHORT = register(15), register(7)


def noise(phase):
    """Its note is how often it takes a new step, so a low one rumbles and a high one hisses."""
    return LONG[phase.astype(np.int64) % len(LONG)]


def metal(phase):
    """The short noise: so few steps that they are heard as a tone, the note, and a harsh one."""
    return SHORT[(phase * len(SHORT)).astype(np.int64) % len(SHORT)]


# How loud each is beside the others at the same volume, as the mixer of the chip has it.
LOUD = {triangle: 1.13, noise: 0.66, metal: 0.66}


class Voice:
    """A wave, and for every frame its pitch in hertz and its volume."""

    def __init__(self, wave, hz, volume):
        self.wave, self.hz, self.volume = wave, np.asarray(hz, float), np.asarray(volume, float)

    def samples(self, frames):
        phase = np.cumsum(np.repeat(self.hz, TICK)) / (RATE * FINE)
        out = self.wave(phase) * np.repeat(np.round(self.volume) / 15, TICK) * LOUD.get(self.wave, 1.0)
        return np.pad(out, (0, frames * TICK - len(out)))

    def echo(self, after, share, times=1):
        """This voice and, so many frames later each time, that much of it again: what a hall gives back."""
        wait = np.zeros(after)
        again = Voice(self.wave, np.append(wait + self.hz[0], self.hz), np.append(wait, self.volume * share))
        return [self] + (again.echo(after, share, times - 1) if times > 1 else [again])


def voice(wave, notes, step=1, volume=(15, 15), key=None, breath=0, wobble=0.0):
    """A voice of notes. `step`: frames that a length of 1 lasts. `volume`: from what to what a note goes that does not say.
    `key`: the letter that stands for another ("F": "F#"). `breath`: frames of silence at the end of a note. `wobble`: how
    much of its pitch a long note swings by."""
    hz, loud = [], []
    for note in notes.split():
        tones, length, start, end = NOTE.match(note).groups()
        count = round(float(length or 1) * step)
        first = volume[0] if start is None else int(start)
        last = (volume[1] if start is None else first) if end is None else int(end)
        if tones == "-":
            hz += [hz[-1] if hz else 440.0] * count
            loud += [0] * count
            continue
        names = [re.sub(r"^\D+", lambda letter: (key or {}).get(letter[0], letter[0]), name) for name in re.split(r"[~/]", tones)]
        at = np.arange(count)
        pitches = [hertz(name) for name in names]
        if "~" in tones:
            line = np.geomspace(pitches[0], pitches[-1], count)
        else:
            line = np.array(pitches)[at // TURN % len(pitches)]
        hz += (line * (1 + wobble * np.sin(2 * np.pi * at / 10) * (at > 15))).tolist()
        loud += (np.linspace(first, last, count) * (at < count - breath)).tolist()
    return Voice(wave, hz, loud)


def play(voices, frames=None):
    """The samples of voices that sound together. With `frames` they go round: what is as long runs from its end into its start."""
    longest = max(len(v.hz) for v in voices)
    fine = sum(v.samples(max(longest, frames or 0)) for v in voices)
    if frames:
        # What rings on past the end is heard at the start.
        fine = np.pad(fine, (0, -len(fine) % (frames * TICK))).reshape(-1, frames * TICK).sum(0)
    else:
        fine = np.pad(fine, (0, TICK * (2 + longest % 2)))
    count = len(fine) // FINE
    spectrum = np.fft.rfft(fine)[: count // 2 + 1]
    spectrum *= np.clip((1 - np.linspace(0, 1, len(spectrum))) * 16, 0, 1)
    return np.fft.irfft(spectrum, count) * count / len(fine)
