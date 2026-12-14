# Draws games/avernus/sheet.png, all the game draws with in one picture:
# the font on top (art/font.png, 16 by 16 glyphs of 8 pixels: the 8 pixel
# font of Bob Nystrom's Hauberk, see art/font.COPYRIGHT) and
# the tiles under it, 8 pixels a side, in rows of 16. Most of what the
# game shows is a sign of the font in a colour; the tiles are only what
# the font has no sign for: the level's from tile 0 (see TILES in
# level.nox), the icons of the commands from tile 32 (see COMMANDS in
# ui.nox) and the buttons of a controller from tile 48 (see GLYPHS
# there), the icons of a replay, and then the pictures of some items,
# which the game finds by sprites.nox, written here too. Every colour is
# one of palette.nox.
#
#   python3 games/avernus/art/tiles.py
import os
import re
from PIL import Image

S = 8
here = os.path.dirname(__file__)

# The colours are those of the game: palette.nox, read here by name. Its
# steps must be what it says they are against black (see there).
COLOURS = {}
for name, r, g, b in re.findall(r'(\w+) = "#(..)(..)(..)"', open(os.path.join(here, "..", "palette.nox")).read()):
    COLOURS[name] = (int(r, 16), int(g, 16), int(b, 16), 255)
def contrast(colour, under=(0, 0, 0, 255)):
    def light(c):
        part = [v / 255 for v in c[:3]]
        part = [v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4 for v in part]
        return 0.2126 * part[0] + 0.7152 * part[1] + 0.0722 * part[2] + 0.05
    high, low = max(light(colour), light(under)), min(light(colour), light(under))
    return high / low
STEPS = [(1.2, 2.0), (3.5, 3.8), (6.0, 6.5), (10.0, 11.0), (14.5, 15.5)]
for name, colour in COLOURS.items():
    if name[-1].isdigit():
        least, most = STEPS[int(name[-1])]
        assert least <= contrast(colour) <= most, (name, contrast(colour))

# Each tile is 8 rows of 8 characters; a character is a colour of PALETTE,
# by its name in palette.nox.
PALETTE = {
    ".": None,
    "k": "black",
    "s": "stone1",   # stone
    "S": "stone2",
    "d": "stone0",   # mortar, and what frames a door
    "f": "grey1",    # a speck of the floor
    "w": "orange1",  # wood
    "W": "orange0",
    "y": "yellow4",  # flame
    "o": "orange3",
    "r": "red2",
    "g": "lime2",    # grass
    "G": "lime1",
    "t": "teal3",    # fungus
    "T": "teal1",
    "v": "stone2",   # vent
    "V": "stone0",
    "e": "white",    # stairs, the icons, and the letters of dark buttons
    "E": "slate2",
    "i": "slate4",   # iron, and the light buttons of a controller
    "I": "slate1",
    "a": "stone3",   # altar
    "A": "stone1",
    "b": "blue3",    # water
    "B": "blue1",
    "n": "blue0",    # deep
    "c": "slate1",   # chasm
    "1": "green3",   # the buttons of a controller: A,
    "2": "red2",     # B,
    "3": "blue2",    # X,
    "4": "yellow4",  # Y
    "J": "slate0",   # the letters on its light buttons,
    "K": "slate1",   # its dark buttons,
    "7": "blue3",    # the cross of a PlayStation controller and
    "8": "orange3",  # its circle,
    "5": "slate0",   # the dark buttons of a PlayStation controller,
    "6": "magenta3", # and its square
}
PALETTE = {c: None if name is None else COLOURS[name] for c, name in PALETTE.items()}
# What is written on a button has to read: 4.5 to 1 against it or more.
for ink, button in ["k1", "k2", "k3", "k4", "Ji", "eK", "75", "85", "65", "15"]:
    assert contrast(PALETTE[ink], PALETTE[button]) >= 4.5, (ink, button, contrast(PALETTE[ink], PALETTE[button]))

VENT = [
    ["........", "..VVVV..", ".VvvvvV.", ".VvkkvV.", ".VvkkvV.", ".VvvvvV.", "..VVVV..", "........",],
    ["...A....", "..VVAV..", ".VvvvvV.", ".VvkAvV.", ".VvAkvV.", ".VvvvvV.", "..VVVV..", "........",],
]
FIRE = [
    ["...y....", "..yoy...", ".yooy.y.", ".oorroy.", "yorrroo.", "oorrrroo", "orrrrrro", ".rrrrrr.",],
    ["....y...", ".y.yoy..", ".yooyo..", "yoorroo.", "oorrrroy", "oorrrroo", "orrrrrro", ".rrrrrr.",],
    ["..y.....", "..oy..y.", ".yoo.yo.", ".oorrooy", "yorrrroo", "oorrrroo", "orrrrrro", ".rrrrrr.",],
]

# The icons of the commands, in the order of ICONS in ui.nox.
ICONS = {
    "rest": ["..eee...", ".ee.....", "ee......", "ee......", "ee......", ".ee...e.", "..eeee..", "........"],
    "search": [".eee....", "e...e...", "e...e...", "e...e...", ".eee....", "....ee..", ".....ee.", "......e."],
    "throw": ["....eeee", ".....eee", "....e.ee", "...e...e", "..e.....", ".w......", "w.......", "........"],
    "moves": ["...y....", "...y....", ".y.y.y..", "..yyy...", "yyyyyyy.", "..yyy...", ".y.y.y..", "...y...."],
    "look": ["........", "..eeee..", ".e....e.", "e..bb..e", "e..bb..e", ".e....e.", "..eeee..", "........"],
}
EMPTY = ["........"] * 8

# The icons of a replay's controls, a row of their own after the buttons of
# the controllers (REPLAY_COMMANDS in ui.nox counts them from 64).
REPLAY = {
    "pause": ["........", ".ee.ee..", ".ee.ee..", ".ee.ee..", ".ee.ee..", ".ee.ee..", "........", "........"],
}

# The buttons of a controller, in the order of GLYPHS in ui.nox: a letter
# of 3 by 5 pixels on a disc or a plate of 7 by 7 (the signs of a
# PlayStation controller are 5 by 5).
LETTERS = {
    "A": [".k.", "k.k", "kkk", "k.k", "k.k"],
    "B": ["kk.", "k.k", "kk.", "k.k", "kk."],
    "X": ["k.k", "k.k", ".k.", "k.k", "k.k"],
    "Y": ["k.k", "k.k", ".k.", ".k.", ".k."],
    "L": ["k..", "k..", "k..", "k..", "kkk"],
    "R": ["kk.", "k.k", "kk.", "k.k", "k.k"],
    "T": ["kkk", ".k.", ".k.", ".k.", ".k."],
    "1": [".k.", "kk.", ".k.", ".k.", "kkk"],
    "2": ["kk.", "..k", ".k.", "k..", "kkk"],
    "3": ["kk.", "..k", ".k.", "..k", "kk."],
    "Z": ["kkk", "..k", ".k.", "k..", "kkk"],
    "cross": ["k...k", ".k.k.", "..k..", ".k.k.", "k...k"],
    "circle": [".kkk.", "k...k", "k...k", "k...k", ".kkk."],
    "square": ["kkkkk", "k...k", "k...k", "k...k", "kkkkk"],
    "triangle": ["..k..", ".k.k.", ".k.k.", "k...k", "kkkkk"],
    "plus": ["...", ".k.", "kkk", ".k.", "..."],
    "minus": ["...", "...", "kkk", "...", "..."],
    "start": ["kkk", "...", "kkk", "...", "kkk"],
    "view": ["...", "kk.", "kkk", ".kk", "..."],
}
def on(shape, colour, letters, ink):
    rows = [[colour if c == "#" else "." for c in row] for row in shape]
    for n, name in enumerate(letters):
        left = (7 - len(LETTERS[name][0])) // 2 if len(letters) == 1 else n * 4
        for y, row in enumerate(LETTERS[name]):
            for x, c in enumerate(row):
                if c == "k":
                    rows[1 + y][left + x] = ink
    return ["".join(r) for r in rows]
DISC = [".#####..", "#######.", "#######.", "#######.", "#######.", "#######.", ".#####..", "........"]
PLATE = ["#######."] * 7 + ["........"]
def arrow(dx, dy):
    rows = [list(r) for r in ["..KKK...", "..KKK...", "KKKKKKK.", "KKKKKKK.", "KKKKKKK.", "..KKK...", "..KKK...", "........"]]
    for i in range(2):
        for j in range(2, 5):
            x, y = (j, i if dy < 0 else 6 - i) if dx == 0 else (i if dx < 0 else 6 - i, j)
            rows[y][x] = "e"
    return ["".join(r) for r in rows]
GLYPHS = {
    "pad_a": on(DISC, "1", ["A"], "k"), "pad_b": on(DISC, "2", ["B"], "k"),
    "pad_x": on(DISC, "3", ["X"], "k"), "pad_y": on(DISC, "4", ["Y"], "k"),
    "pad_lb": on(PLATE, "i", ["L", "B"], "J"), "pad_rb": on(PLATE, "i", ["R", "B"], "J"),
    "pad_lt": on(PLATE, "K", ["L", "T"], "e"), "pad_rt": on(PLATE, "K", ["R", "T"], "e"),
    "pad_up": arrow(0, -1), "pad_down": arrow(0, 1), "pad_left": arrow(-1, 0), "pad_right": arrow(1, 0),
    "pad_ls": on(DISC, "K", ["L"], "e"), "pad_rs": on(DISC, "K", ["R"], "e"),
    "pad_start": on(DISC, "K", ["start"], "e"), "pad_view": on(DISC, "K", ["view"], "e"),
}
# The same buttons as other controllers mark them, in the same order: a
# row of the sheet each (ui.nox PAD_KINDS). The places are the same, so on
# a Nintendo controller the lower button of the four, pad_a, shows a B.
PLAYSTATION = dict(GLYPHS)
PLAYSTATION.update({
    "pad_a": on(DISC, "5", ["cross"], "7"), "pad_b": on(DISC, "5", ["circle"], "8"),
    "pad_x": on(DISC, "5", ["square"], "6"), "pad_y": on(DISC, "5", ["triangle"], "1"),
    "pad_lb": on(PLATE, "i", ["L", "1"], "J"), "pad_rb": on(PLATE, "i", ["R", "1"], "J"),
    "pad_lt": on(PLATE, "K", ["L", "2"], "e"), "pad_rt": on(PLATE, "K", ["R", "2"], "e"),
    "pad_ls": on(PLATE, "K", ["L", "3"], "e"), "pad_rs": on(PLATE, "K", ["R", "3"], "e"),
})
NINTENDO = dict(GLYPHS)
NINTENDO.update({
    "pad_a": on(DISC, "i", ["B"], "J"), "pad_b": on(DISC, "i", ["A"], "J"),
    "pad_x": on(DISC, "i", ["Y"], "J"), "pad_y": on(DISC, "i", ["X"], "J"),
    "pad_lb": on(PLATE, "i", ["L"], "J"), "pad_rb": on(PLATE, "i", ["R"], "J"),
    "pad_lt": on(PLATE, "K", ["Z", "L"], "e"), "pad_rt": on(PLATE, "K", ["Z", "R"], "e"),
    "pad_start": on(DISC, "K", ["plus"], "e"), "pad_view": on(DISC, "K", ["minus"], "e"),
})

# The pictures of what lies on a level: the items and the traps, from
# tile SPRITES on (the hero and the monsters are characters). Each has a legend of its own, a
# character for a colour of palette.nox, so one shape drawn once serves
# all its kind in their own colours (the arrows, the daggers).
# The game finds a picture by the key of what it shows: this script
# writes where each is into sprites.nox, so a new item or trap gets
# its picture by being drawn here under its key (without one it stays
# the character it is in text).
def pic(legend, rows):
    assert len(rows) == S and all(len(row) == S for row in rows), rows
    return [[None if c == "." else COLOURS[legend[c]] for c in row] for row in rows]
# The key, golden by the tint the game gives it.
TINTED = {"W": "white", "G": "grey3"}
CATEGORIES = {
    "key": pic(TINTED, ["........", ".WW.....", "W..W....", "W..WWWWW", ".WW..W.W", "........", "........", "........"]),
}
def arrows(tip):
    return pic({"t": tip, "w": "orange1", "f": "grey4"}, ["........", "....t..t", "...w..w.", "..w..w..", ".w..w...", "f..f....", "........", "........"])
STEEL = {"i": "slate4", "I": "slate2", "w": "orange1", "W": "orange1", "s": "grey3", "r": "red2", "y": "yellow4", "o": "orange3", "l": "stone2", "b": "sky4", "B": "sky3", "g": "grey2"}
KINDS = {
    "chill": pic(STEEL, ["....b.b.", "...bbbbb", "....bBb.", "...bbbbb", "...wb.b.", "..w.....", ".w......", "w......."]),
    "knives": pic(STEEL, ["........", "........", "..i...i.", ".iI..iI.", ".I...I..", "w...w...", "........", "........"]),
    "shortbow": pic(STEEL, ["........", "..WW....", "..s.W...", "..s..W..", "..s..W..", "..s.W...", "..WW....", "........"]),
    "longbow": pic(STEEL, ["..ww....", "..s.w...", "..s..w..", "..s...w.", "..s...w.", "..s..w..", "..s.w...", "..ww...."]),
    "arrows": arrows("slate4"), "firearrows": arrows("orange3"), "poisonarrows": arrows("green3"), "slowarrows": arrows("sky3"),
}

# The tiles stand still: of those drawn in frames only the first is on the
# sheet. The game can move a tile (`MOVING` in level.nox, `moving` in
# sprites.nox); to move one again, put all its frames here.
TILES = [VENT[0], FIRE[0]]
FIRST_ICON = 32
assert len(TILES) <= FIRST_ICON
TILES += [EMPTY] * (FIRST_ICON - len(TILES)) + list(ICONS.values())
FIRST_GLYPH = 48
assert len(TILES) <= FIRST_GLYPH
TILES += [EMPTY] * (FIRST_GLYPH - len(TILES)) + list(GLYPHS.values()) + list(PLAYSTATION.values()) + list(NINTENDO.values())
FIRST_REPLAY = FIRST_ICON + 64
assert len(TILES) == FIRST_REPLAY
TILES += list(REPLAY.values())
SPRITES = len(TILES)
where = {}
moving = []
for group, pictures in [("categories", CATEGORIES), ("kinds", KINDS)]:
    where[group] = {}
    for key, picture in pictures.items():
        where[group][key] = len(TILES)
        # A list of pictures is the frames of one that moves.
        if isinstance(picture[0][0], list):
            TILES.append(picture[0])
        else:
            TILES.append(picture)
# A picture has to be seen on the black of a level: eight pixels or more
# of it 3 to 1 against black.
for i in range(SPRITES, len(TILES)):
    assert sum(1 for row in TILES[i] for c in row if c is not None and contrast(c) >= 3) >= 8, i
with open(os.path.join(here, "..", "sprites.nox"), "w", newline="\n") as out:
    out.write("// Where the pictures of the items that have one\n")
    out.write("// are among the tiles of the sheet, by their keys. Written by\n")
    out.write("// art/tiles.py with the sheet: change it there, not here.\n")
    out.write("return [\n")
    groups = ["  %s = [%s]" % (group, ", ".join("%s = %d" % pair for pair in where[group].items())) for group in ["categories", "kinds"]]
    groups.append("  // Those that move: [tile, frames, seconds a frame].\n  moving = [%s]" % ", ".join("[%d, %d, %s]" % one for one in moving))
    out.write(",\n".join(groups) + "\n];\n")
assert len(GLYPHS) == 16

font = Image.open(os.path.join(here, "font.png")).convert("RGBA")
assert font.size == (16 * S, 16 * S)
image = Image.new("RGBA", (16 * S, 16 * S + (len(TILES) + 15) // 16 * S), (0, 0, 0, 0))
image.paste(font, (0, 0))
for i, tile in enumerate(TILES):
    assert len(tile) == S and all(len(r) == S for r in tile), i
    for y, row in enumerate(tile):
        for x, c in enumerate(row):
            colour = PALETTE[c] if isinstance(c, str) else c
            if colour is not None:
                image.putpixel((i % 16 * S + x, 16 * S + i // 16 * S + y), colour)
image.save(os.path.join(here, "..", "sheet.png"))
print(len(TILES), "tiles; icons from", FIRST_ICON, ":", " ".join(ICONS), "; glyphs from", FIRST_GLYPH, ":", " ".join(GLYPHS))
