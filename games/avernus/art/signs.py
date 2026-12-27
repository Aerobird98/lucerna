# Looks over the signs of the tile view: what each thing of
# outputs/looks.nox is drawn with on the sheet, large and as in the game,
# which of them are too alike, and how new drawings stand beside them.
#
#   python3 games/avernus/art/signs.py sheet OUT.png [TRIAL.json]
#   python3 games/avernus/art/signs.py near [TRIAL.json]
#   python3 games/avernus/art/signs.py trial TRIAL.json OUT.png
#
# A trial is the drawings of signs not in the game, by the name of the
# thing: {"trap": {"A": ["..#..", ...]}}, each 8 rows of 8 characters.
# `sheet` and `near` take the first drawing of each in place of today's.
# How a sign is drawn, and why so, is in the skill beside this file.
import itertools
import json
import os
import re
import sys
from PIL import Image, ImageDraw, ImageFont

S = 8
here = os.path.dirname(os.path.abspath(__file__))
game = os.path.join(here, "..")
# How alike two signs may be. Shapes: the part of their pixels they do not
# share, moved over each other by a pixel at the most (a trap and a flask
# had 0.23, the hero and a gnoll 0.19). Colours: the distance in OKLab
# times 100, seen by most and by who does not tell red from green.
SHAPE, COLOUR, BLIND = 0.27, 12, 8

def read(*path):
    with open(os.path.join(game, *path), encoding="utf-8") as f:
        return f.read()
PALETTE = {name: tuple(int(value[i:i + 2], 16) for i in (0, 2, 4)) for name, value in re.findall(r'(\w+) = "#(\w{6})"', read("outputs", "palette.nox"))}
LOOKS = read("outputs", "looks.nox")
SHEET = Image.open(os.path.join(game, "sheet.png")).convert("RGBA")
# The characters code page 437 has below the space, which Python leaves out.
LOW = "☺☻♥♦♣♠•◘○◙♂♀♪♫☼►◄↕‼¶§▬↨↑↓→←∟↔▲▼"

def cell(sign):
    if sign in LOW:
        return LOW.index(sign) + 1
    return {"⌂": 127, "ß": 225, "µ": 230}.get(sign) or sign.encode("cp437")[0]
def drawn(sign):
    left, top = cell(sign) % 16 * S, cell(sign) // 16 * S
    def full(x, y):
        r, g, b, a = SHEET.getpixel((left + x, top + y))
        return a > 0 and max(r, g, b) > 0
    return ["".join("#" if full(x, y) else "." for x in range(S)) for y in range(S)]

# Every sign of a table of looks.nox: [name, rows, colour, ground].
def table(name, group):
    body = re.search(r"^def %s = \[\n(.*?)\n\];" % name, LOOKS, re.S | re.M).group(1)
    signs = re.findall(r'(\w+) = \["(.)", palette\.(\w+)(?:, (?:palette\.)?(\w+))?\]', body)
    return [(group, key, drawn(sign), colour, ground if ground in PALETTE else None) for key, sign, colour, ground in signs]
def signs():
    found = table("TILES", "tile") + table("DECOR", "decor") + table("TRAPS", "trap") + table("BREEDS", "breed") + table("ITEMS", "item") + table("SEEMS", "potion")
    colours = {"staff": "gold2", "wand": "grey4", "ring": "yellow4", "key": "gold4"}
    for key, sign in re.findall(r'(\w+) = "(.)"', re.search(r"def CATEGORIES = \[(.*?)\]", LOOKS).group(1)):
        found.append(("item", key, drawn(sign), colours[key], None))
    for i, sign in enumerate(re.findall(r'"(.)"', re.search(r"def SCROLLS = \[(.*?)\]", LOOKS).group(1))):
        found.append(("item", "scroll%d" % (i + 1), drawn(sign), "stone4", None))
    found.append(("tile", "fire", drawn(re.search(r'def FIRE = "(.)"', LOOKS).group(1)), "orange3", None))
    found.append(("breed", "hero", drawn("@"), "green3", None))
    # And the pictures of the commands and of the lines of the menus.
    for key, sign in re.findall(r'\[id = "(\w+)".*?icon = \[?"(.)"', read("outputs", "layout.nox")):
        found.append(("icon", key, drawn(sign), "white", None))
    named = {one[1] for one in found if one[0] == "icon"}
    for sign, key in re.findall(r'sign = "(.)", text = .*?"\w+\.(\w+)"', read("play", "screens.nox")):
        if key not in named:
            named.add(key)
            found.append(("icon", key, drawn(sign), "white", None))
    return found

# With the first drawing of each thing in a trial in place of today's. (Two
# things of one name are told apart by their group, as "item torch" is; and
# "trap" is the sign of all the traps but the trapdoor.)
def tried(found, trial):
    def rows(group, key, now):
        name = group + " " + key if group + " " + key in trial else "trap" if group == "trap" and key != "trapdoor" else key
        return next(iter(trial[name].values())) if name in trial else now
    return [(group, key, rows(group, key, now), colour, ground) for group, key, now, colour, ground in found]

def paint(draw, x, y, rows, colour, ground, size):
    if ground:
        draw.rectangle((x, y, x + S * size - 1, y + S * size - 1), fill=PALETTE[ground])
    for j, row in enumerate(rows):
        for i, c in enumerate(row):
            if c == "#":
                draw.rectangle((x + i * size, y + j * size, x + i * size + size - 1, y + j * size + size - 1), fill=PALETTE[colour])
FONT = ImageFont.load_default(13)

def sheet(found, out):
    width, x, y = 1400, 6, 6
    image = Image.new("RGB", (width, 3000))
    draw = ImageDraw.Draw(image)
    group = None
    for of, key, rows, colour, ground in found:
        if of != group:
            y += 0 if group is None else 84
            draw.text((6, y), of, fill=PALETTE["gold4"], font=FONT)
            group, x, y = of, 6, y + 18
        elif x + 100 > width:
            x, y = 6, y + 76
        paint(draw, x, y, rows, colour, ground, 6)
        paint(draw, x + 54, y, rows, colour, ground, 2)
        paint(draw, x + 78, y, rows, "memory", None, 2)
        draw.text((x, y + 50), key, fill=PALETTE["grey3"], font=FONT)
        x += 116
    image.crop((0, 0, width, y + 76)).save(out)

def trial(found, drawings, out):
    now = {}
    for group, key, rows, colour, ground in found:
        now[group + " " + key] = (rows, colour, ground)
        now.setdefault(key, (rows, colour, ground))
    most = max(len(each) for each in drawings.values())
    image = Image.new("RGB", (130 + 110 * (most + 1), 78 * len(drawings) + 10))
    draw = ImageDraw.Draw(image)
    for n, (key, each) in enumerate(drawings.items()):
        rows, colour, ground = now[key]
        draw.text((6, 78 * n + 34), key, fill=PALETTE["grey3"], font=FONT)
        for i, (name, one) in enumerate([("today", rows)] + list(each.items())):
            assert len(one) == S and all(len(row) == S for row in one), (key, name)
            x, y = 110 + 110 * i, 78 * n + 8
            paint(draw, x, y, one, colour, ground, 6)
            paint(draw, x + 56, y, one, colour, ground, 2)
            draw.text((x, y + 50), name, fill=PALETTE["gold4"], font=FONT)
    image.save(out)

def apart(a, b):
    def moved(dx, dy):
        cells = lambda rows, dx, dy: {(x + dx, y + dy) for y, row in enumerate(rows) for x, c in enumerate(row) if c == "#"}
        one, other = cells(a, 0, 0), cells(b, dx, dy)
        return 1 - len(one & other) / max(1, len(one | other))
    return min(moved(dx, dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1))
# A colour in OKLab, as it is or as who lacks the green cones sees it
# (Machado, Oliveira and Fernandes, 2009).
def oklab(name, blind):
    line = [v / 255 for v in PALETTE[name]]
    line = [v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in line]
    if blind:
        line = [min(1, max(0, sum(m * v for m, v in zip(row, line)))) for row in ((0.367322, 0.860646, -0.227968), (0.280085, 0.672501, 0.047413), (-0.011820, 0.042940, 0.968881))]
    times = lambda rows, by: [sum(m * v for m, v in zip(row, by)) for row in rows]
    cones = [v ** (1 / 3) for v in times(((0.41222, 0.53633, 0.05145), (0.21190, 0.68070, 0.10740), (0.08830, 0.28172, 0.62998)), line)]
    return times(((0.21045, 0.79362, -0.00407), (1.97800, -2.42859, 0.45059), (0.02590, 0.78277, -0.80868)), cones)
def colours(a, b, blind):
    return 100 * sum((v - w) ** 2 for v, w in zip(oklab(a, blind), oklab(b, blind))) ** 0.5

def near(found):
    same, alike = [], []
    # (A secret door is to look like the wall it is in.)
    seen = [one for one in found if one[0] != "icon" and one[1] != "secretDoor"]
    for one, other in itertools.combinations(seen, 2):
        far = apart(one[2], other[2])
        plain, blind = colours(one[3], other[3], False), colours(one[3], other[3], True)
        if far == 0:
            if plain < COLOUR or blind < BLIND:
                same.append((plain, blind, " ".join(one[:2]), " ".join(other[:2])))
        elif far < SHAPE and one[0] != other[0] or far < SHAPE and "potion" not in (one[0], other[0]):
            alike.append((far, plain, " ".join(one[:2]), " ".join(other[:2])))
    # A sign that stands for things of two kinds: an icon says nothing with
    # the sign of a cobweb.
    means = {}
    for group, key, rows, *_ in found:
        means.setdefault("".join(rows), {}).setdefault(group, []).append(key)
    print("One sign, two meanings:")
    for groups in means.values():
        if len(groups) > 1:
            print("  " + "; ".join(group + " " + ", ".join(keys[:4]) for group, keys in groups.items()))
    print("One sign, colours too near (to most, to the red-green blind):")
    for plain, blind, one, other in sorted(same):
        print("  %5.1f %5.1f  %s, %s" % (plain, blind, one, other))
    print("Two signs too alike (apart, colours):")
    for far, plain, one, other in sorted(alike):
        print("  %5.2f %5.1f  %s, %s" % (far, plain, one, other))

if __name__ == "__main__":
    what, *paths = sys.argv[1:] or ["near"]
    drawings = [json.load(open(path)) for path in paths if path.endswith(".json")]
    pictures = [path for path in paths if not path.endswith(".json")]
    found = signs()
    if what == "trial":
        trial(found, drawings[0], pictures[0])
    elif what == "sheet":
        sheet(tried(found, drawings[0]) if drawings else found, pictures[0])
    else:
        near(tried(found, drawings[0]) if drawings else found)
