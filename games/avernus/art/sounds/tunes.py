"""The music of Avernus: one theme of eight bars, and what mirrors, turns and moves it.

A melody is written in letters alone, as notes in A with neither sharps nor flats. The key signature says what a letter
means: with F# it is Dorian, with nothing Aeolian, with Bb Phrygian, each a shade darker than the one before. Every third of
the dungeon goes one such step down, and the five tones the effects are made of are the same in all three."""

from chip import noise, pulse, triangle, voice

HOLLOW, FULL, THIN = pulse(50), pulse(25), pulse(12)
DORIAN, AEOLIAN, PHRYGIAN, MAJOR = {"F": "F#"}, {}, {"B": "Bb"}, {"D": "D+"}
BAR = 16  # A bar is four beats, a beat four lengths.
SWING = 0.006  # how much of its pitch a long note of the melody swings by

# ---- what moves a melody about on the staff

LETTERS = "CDEFGAB"


def place(name):
    return int(name[1]) * 7 + LETTERS.index(name[0])


def name(place):
    return LETTERS[place % 7] + str(place // 7)


def each(change, melody):
    return "".join((note if note[0] == "-" else name(change(place(note))) + note[2:]) + " " for note in melody.split())


def moved(melody, by):
    """So many steps up the staff: a third is 2, an octave 7."""
    return each(lambda at: at + by, melody)


def mirrored(melody, about):
    """Upside down: what rose falls."""
    return each(lambda at: 2 * place(about) - at, melody)


def backwards(melody):
    return " ".join(melody.split()[::-1]) + " "


def over(chords, lowest, *patterns):
    """Patterns of the steps of a chord (1 its root, 3, 5, 8 the octave, 1/3/5 all in turn), a bar each, over a chord a bar.
    `lowest`: the lowest note a root may be."""
    out = []
    for bar, chord in enumerate(chords.split()):
        root = place(lowest) + (LETTERS.index(chord) - place(lowest)) % 7
        for note in patterns[bar % len(patterns)].split():
            steps, length = note.split("*")
            names = steps if steps == "-" else "/".join(name(root + int(step) - 1) for step in steps.split("/"))
            out.append(names + "*" + length + " ")
    return "".join(out)


# The drums there are on the one noise: their notes, and how many frames these take.
DRUMS = {"k": ("A6*2@13>4 A5*6@6>0", 8), "s": ("A8*3@11>5 E8*9@4>0", 12), "h": ("A9*2@5>1", 2), "-": ("", 0)}


def drums(beat, step):
    """A kick, a snare and a hat: "k*4 h*2 s*2"."""
    out = []
    for stroke in beat.split():
        drum, length = stroke.split("*")
        notes, frames = DRUMS[drum]
        out.append("%s -*%d" % (notes, int(length) * step - frames))
    return voice(noise, " ".join(out))


# ---- the theme: what it asks (it ends open), and what it answers (it comes home)

PHRASE = "A4*6 B4*2 C5*5 B4*1 C5*2  A4*3 F4*3 G4*2 A4*6 G4*2  G4*4 C5*4 E5*6 D5*2 "
OPEN, HOME = "D5*1 C5*1 B4*2 G4*12 ", "C5*2 B4*2 A4*7 -*2 E4*1 G4*1 B4*1 "
THEME = PHRASE + OPEN + PHRASE + HOME
CHORDS = "A D C E A D C A "
MIRROR = mirrored(THEME, "C5")
MIRROR_CHORDS = "A C D G A C D A "


def title():
    step = 8
    march, fill = "k*4 h*2 h*2 s*4 h*2 h*1 h*1 ", "k*4 h*2 k*2 s*4 s*2 s*2 "
    chase, roll = "k*4 s*2 h*1 h*1 k*2 k*2 s*2 h*1 h*1 ", "k*4 s*2 k*2 s*2 s*2 s*2 s*2 "
    return [
        voice(FULL, THEME + MIRROR, step, (12, 6), AEOLIAN, 1, SWING),
        voice(
            THIN,
            over(CHORDS, "F3", "5*2 7*2 8*2 7*2 5*2 3*2 5*2 7*2") + over(MIRROR_CHORDS, "F3", "3/5/7*6 3/5/7*6 3/5/7*4"),
            step, (10, 4), AEOLIAN, 2,
        ),
        voice(
            triangle,
            over(CHORDS, "G2", "1*6 1*2 5*4 8*4") + over(MIRROR_CHORDS, "G2", "1*2 1*2 8*2 1*2 5*2 1*2 7*2 8*2"),
            step, (15, 15), AEOLIAN, 5,
        ),
        drums(march * 7 + fill + chase * 7 + roll, step),
    ], 16 * BAR * step


def win():
    step = 7
    chords = "C F E G C F E C "
    return [
        voice(FULL, moved(THEME, 2), step, (12, 6), MAJOR, 1, SWING),
        voice(FULL, over(chords, "F3", "3*2 5*2 8*2 5*2 3*2 5*2 8*2 5*2"), step, (9, 4), MAJOR, 2),
        voice(triangle, over(chords, "G2", "1*4 5*2 5*2 8*4 5*4"), step, (15, 15), MAJOR, 5),
        drums("k*4 s*2 s*2 k*2 k*2 s*4 " * 8, step),
    ], 8 * BAR * step


def death():
    step = 12
    chords = "E C D A A "
    return [
        voice(FULL, backwards(PHRASE + OPEN) + "A4*8 -*8", step, (12, 4), PHRYGIAN, 1, SWING),
        voice(HOLLOW, over(chords, "F3", "1*2 5*2 8*2 5*2 3*2 5*2 8*2 5*2"), step, (8, 2), PHRYGIAN, 2),
        voice(triangle, over(chords, "G2", "1*2 1*6 1*2 1*6"), step, (15, 15), PHRYGIAN, 8),
    ], 5 * BAR * step


def upper():
    step = 9
    lead = voice(HOLLOW, THEME + MIRROR, step, (10, 4), DORIAN, 1, SWING)
    return lead.echo(3 * step, 0.4) + [
        voice(triangle, over(CHORDS + MIRROR_CHORDS, "G2", "1*3 7*3 8*2 7*3 5*3 3*2"), step, (15, 15), DORIAN, 5),
    ], 16 * BAR * step


def middle():
    step = 11
    chords = CHORDS + MIRROR_CHORDS
    return [
        voice(FULL, THEME + MIRROR, step, (10, 3), AEOLIAN, 1, SWING),
        voice(THIN, over(chords, "F3", "5*1 7*1 8*1 7*1 5*1 3*1 5*1 7*1 " * 2), step, (6, 2), AEOLIAN, 1),
        voice(triangle, over(chords, "G2", "1*6 1*2 7*4 5*4"), step, (15, 15), AEOLIAN, 6),
    ], 16 * BAR * step


def lower():
    step = 12
    return [
        voice(FULL, moved(THEME, -7) + "-*64", step, (11, 3), PHRYGIAN, 1, SWING),
        # A figure of six lengths against bars of sixteen: it meets the bar again only every third time.
        voice(THIN, "A3*1 E4*1 A4*1 B4*1 A4*1 E4*1 " * 32, step, (6, 2), PHRYGIAN, 1),
        voice(triangle, over("A " * 12, "G2", "1*2 1*6 2*2 1*6"), step, (15, 15), PHRYGIAN, 8),
    ], 12 * BAR * step


TUNES = {"title": title, "death": death, "win": win, "upper": upper, "middle": middle, "lower": lower}
