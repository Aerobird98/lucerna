# Draws games/avernus/sheet.png, all the game draws with in one picture:
# the font on top (art/font.png, 16 by 16 glyphs of 8 pixels: the 8 pixel
# font of Bob Nystrom's Hauberk, see font.COPYRIGHT) and
# the tiles under it, 8 pixels a side, in rows of 16. Every colour is one
# of outputs/palette.nox.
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
for name, r, g, b in re.findall(r'(\w+) = "#(..)(..)(..)"', open(os.path.join(here, "..", "outputs", "palette.nox")).read()):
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

# What the game shows is a sign of the font in a colour (a few signs of
# our own are drawn into cells the game has no use for, see SIGNS); the
# tiles are only the buttons of a controller, from tile 0 (see GLYPHS in
# outputs/widgets.nox).
#
# Signs of our own in cells the font leaves empty, or in those of its signs
# that the game draws none of (UNUSED). (Its lines for frames, 179 to 218, are
# around the parts of the screen: frame in outputs/widgets.nox.) They are drawn
# as its own are (one colour, 7 by 7 from the top left); the game writes them
# by the character of the cell (code page 437) and gives them a colour.
UNUSED = {18, 130, 141, 142, 143, 151, 155, 156, 157, 239, 241, 28, 29, 31, 127}
SIGNS = {
    224: ["........", "..###...", ".##.##..", ".#...#..", ".##.##..", "..###...", "........", "........"],  # vent
    228: ["........", ".##.....", "#..#....", "#..####.", ".##..#.#", "........", "........", "........"],  # key
    # What Hauberk has no sign for, by the rule of the skill beside this
    # file (small-sign-art): the plants, and two icons of the menus.
    225: ["........", "..###...", ".#####..", "...#....", "...#....", "........", "........", "........"],  # glowing fungus
    226: [".#..#...", ".##.##..", "..#..#..", ".##.##..", ".#..#...", ".##.##..", "..###...", "........"],  # gillwort
    230: ["..###...", ".#####..", ".#####..", "..###...", "...#....", "..#.....", "...#....", "........"],  # floatcap
    254: ["........", ".##.....", "####....", "####.##.", ".##.####", "....####", ".....##.", "........"],  # puffball
    141: ["..###...", "...#....", "##.#.##.", ".#.#.#..", "..###...", "...#....", "..###...", "........"],  # hemlock
    142: ["..###...", ".#.#.#..", "#..#..#.", "##.#.##.", "##.#.##.", "...#....", "..###...", "........"],  # shadewort
    143: ["#..#..#.", "........", "..###...", ".#####..", "#######.", "...#....", "..###...", "........"],  # glowcap
    231: ["...#....", ".#.#.#..", "..###...", "#..#..#.", ".#####..", "...#....", "..###...", "........"],  # nettle
    151: [".####...", "#.####..", "#..####.", "..#####.", "....#...", "....#...", "...###..", "........"],  # sleepcap
    155: ["###.###.", "#..#..#.", "##.#.##.", "...#....", "...#....", "...#....", "..###...", "........"],  # swiftroot
    156: [".#.#.#..", "..###...", "...#....", ".#####..", "#######.", ".#####..", "..###...", "........"],  # leadroot
    157: ["........", ".#####..", "#.###.#.", "##.#.##.", "#######.", "##...##.", "........", "........"],  # the controls: a controller
    239: ["...#....", "..##.#..", "####..#.", "####..#.", "####..#.", "..##.#..", "...#....", "........"],  # the sound: a speaker
    241: ["........", ".###....", "#####...", "........", "....###.", "...#####", "........", "........"],  # mud: a ground, so it fills the cell
    28: ["##.###..", "##.##.#.", "...#.##.", "###..#..", "##.#.##.", "#.##.##.", "..##....", "........"],  # and dry: plates with cracks between them
    127: ["########", "###..###", "##....##", "#......#", "#......#", "##....##", "###..###", "########"],  # a hole in the rock: a block of wall
    31: ["........", ".######.", ".######.", ".######.", "...##...", ".#.##.#.", ".######.", "........"],  # a locked chest: the font's chest (245) with a clasp over its front
    18: ["..###...", ".#####..", "###.###.", "##...##.", "##...##.", "##...##.", "##...##.", "........"],  # the way into a branch: an arch
    29: ["........", "...#....", "...##...", "...##...", "...##...", "...##...", "..####..", "........"],  # a candle, out: the font's burning one (242) without its flame
    # The signs of a big beast: what it clawed, and where it lies.
    158: ["....#...", "..#.#.#.", "..#.#.#.", ".#.#.#..", ".#.#.#..", "#.#.#...", "..#.....", "........"],  # claws
    159: ["........", "........", "#.....#.", "##...##.", ".#####..", "..###...", "........", "........"],  # bed
    # The accented letters of Hungarian. A letter the code page has a cell
    # for is drawn into that cell, so a text draws it as itself (the signs
    # the font kept there move away first: MOVED); the others go into
    # empty cells, and which holds which is LETTERS in looks.nox.
    160: [".....#..", "....#...", "..####..", ".....##.", "..#####.", ".##..##.", "..#####.", "........"],  # á
    130: [".....#..", "....#...", "..####..", ".##..##.", ".######.", ".##.....", "..####..", "........"],  # é
    161: [".....#..", "....#...", ".####...", "...##...", "...##...", "...##...", ".######.", "........"],  # í
    162: [".....#..", "....#...", "..####..", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # ó
    163: [".....#..", "....#...", ".##..##.", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # ú
    148: ["..#..#..", "........", "..####..", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # ö
    129: ["..#..#..", "........", ".##..##.", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # ü
    252: ["...#..#.", "..#..#..", "..####..", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # ő
    253: ["...#..#.", "..#..#..", "........", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # ű
    8: ["....##..", "..####..", ".##..##.", ".##..##.", ".######.", ".##..##.", ".##..##.", "........"],  # Á
    14: ["....##..", ".######.", ".##.....", ".#####..", ".##.....", ".##.....", ".######.", "........"],  # É
    15: ["....##..", ".######.", "...##...", "...##...", "...##...", "...##...", ".######.", "........"],  # Í
    20: ["....##..", "..####..", ".##..##.", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # Ó
    21: ["....##..", ".##..##.", ".##..##.", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # Ú
    153: ["..#..#..", "..####..", ".##..##.", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # Ö
    154: ["..#.#...", "##...##.", "##...##.", "##...##.", "##...##.", "##...##.", ".#####..", "........"],  # Ü
    22: ["..##.##.", "..####..", ".##..##.", ".##..##.", ".##..##.", ".##..##.", "..####..", "........"],  # Ő
    152: ["..#..#..", ".#..#...", "##...##.", "##...##.", "##...##.", "##...##.", ".#####..", "........"],  # Ű
}

# Signs of the font that stand in the cells of letters, and the empty cell
# each moves to: a letter and a sign never share a character, so the game
# names these by the character of the new cell (looks.nox).
MOVED = {129: 236, 160: 229, 161: 232, 162: 233, 163: 234, 148: 235}

# The buttons of a controller, in the order of GLYPHS in widgets.nox: a letter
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
# row of the sheet each (widgets.nox PAD_KINDS). The places are the same, so on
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

# The tiles: the buttons of three kinds of controller, a row each.
TILES = list(GLYPHS.values()) + list(PLAYSTATION.values()) + list(NINTENDO.values())
assert len(GLYPHS) == 16

font = Image.open(os.path.join(here, "font.png")).convert("RGBA")
assert font.size == (16 * S, 16 * S)
image = Image.new("RGBA", (16 * S, 16 * S + (len(TILES) + 15) // 16 * S), (0, 0, 0, 0))
image.paste(font, (0, 0))
blank = Image.new("RGBA", (S, S), (0, 0, 0, 0))
for cell, to in MOVED.items():
    box = lambda at: (at % 16 * S, at // 16 * S, at % 16 * S + S, at // 16 * S + S)
    assert font.crop(box(to)).getextrema()[3][1] == 0 or font.crop(box(to)).convert("RGB").getextrema() == ((0, 0), (0, 0), (0, 0)), to
    image.paste(font.crop(box(cell)), box(to)[:2])
    image.paste(blank, box(cell)[:2])
    font.paste(blank, box(cell)[:2])
for cell, rows in SIGNS.items():
    left, top = cell % 16 * S, cell // 16 * S
    if cell in UNUSED:
        font.paste(blank, (left, top))
        image.paste(blank, (left, top))
    assert all(font.getpixel((left + x, top + y))[3] == 0 or max(font.getpixel((left + x, top + y))[:3]) == 0 for x in range(S) for y in range(S)), cell
    assert len(rows) == S and all(len(row) == S for row in rows), cell
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c == "#":
                image.putpixel((left + x, top + y), (255, 255, 255, 255))
for i, tile in enumerate(TILES):
    assert len(tile) == S and all(len(r) == S for r in tile), i
    for y, row in enumerate(tile):
        for x, c in enumerate(row):
            colour = PALETTE[c] if isinstance(c, str) else c
            if colour is not None:
                image.putpixel((i % 16 * S + x, 16 * S + i // 16 * S + y), colour)
image.save(os.path.join(here, "..", "sheet.png"))
print(len(TILES), "tiles:", " ".join(GLYPHS))
