# Draws games/avernus/sheet.png, all the game draws with in one picture:
# the font on top (art/font.png, 16 by 16 glyphs of 8 pixels, a copy of the
# engine's built-in font: `lucerna --font-picture font.png` writes it) and
# the tiles under it, 8 pixels a side, in rows of 16: the level's from
# tile 0 (see TILES in level.nox), the icons of the commands from tile 32
# (see COMMANDS in ui.nox) and the buttons of a controller from tile 48
# (see GLYPHS there). The picture can be drawn over by hand; keep
# the order, and the frames of an animation side by side.
#
#   python3 games/avernus/art/tiles.py
import os
from PIL import Image

S = 8
# Each tile is 8 rows of 8 characters; a character is a colour of PALETTE.
PALETTE = {
    ".": None,
    "k": (0, 0, 0, 255),
    "s": (110, 100, 82, 255),   # stone
    "S": (150, 138, 112, 255),  # light stone
    "d": (52, 46, 36, 255),     # mortar
    "f": (56, 56, 56, 255),     # floor speck
    "w": (150, 108, 62, 255),   # wood
    "W": (100, 70, 38, 255),    # dark wood
    "y": (255, 214, 96, 255),   # flame
    "o": (255, 140, 40, 255),
    "r": (210, 60, 20, 255),
    "g": (70, 150, 60, 255),    # grass
    "G": (40, 100, 40, 255),
    "t": (80, 200, 170, 255),   # fungus
    "T": (40, 120, 110, 255),
    "v": (140, 110, 80, 255),   # vent
    "V": (70, 50, 34, 255),
    "e": (230, 230, 230, 255),  # stairs
    "E": (120, 120, 140, 255),
    "i": (200, 208, 232, 255),  # iron
    "I": (96, 104, 136, 255),
    "a": (208, 192, 144, 255),  # altar
    "A": (128, 112, 80, 255),
    "b": (112, 160, 224, 255),  # water
    "B": (48, 80, 168, 255),
    "n": (24, 36, 84, 255),     # deep
    "c": (44, 48, 64, 255),     # chasm
    "1": (96, 200, 96, 255),    # the buttons of a controller: A,
    "2": (224, 80, 80, 255),    # B,
    "3": (88, 136, 240, 255),   # X,
    "4": (240, 200, 64, 255),   # Y
    "J": (64, 70, 96, 255),     # the letters on its light buttons (6 to 1 against them),
    "K": (80, 87, 116, 255),    # its dark buttons (white on them is 5.7 to 1),
    "7": (125, 165, 255, 255),  # the cross of a PlayStation controller and
    "8": (255, 125, 125, 255),  # its circle, light enough on their dark disc,
    "5": (48, 52, 68, 255),     # the dark buttons of a PlayStation controller,
    "6": (240, 150, 190, 255),  # and its square
}

WALL = [
    "SSSdSSSS",
    "sssdssss",
    "dddddddd",
    "SdSSSSdS",
    "sdssssds",
    "dddddddd",
    "SSSSdSSS",
    "ssssdsss",
]
FLOOR = [
    "........",
    "........",
    "...f....",
    "........",
    "........",
    "......f.",
    "........",
    ".f......",
]
DOOR = [
    "dWWWWWWd",
    "dwwWwwwd",
    "dwwWwwwd",
    "dwwWwyyd",
    "dwwWwwwd",
    "dwwWwwwd",
    "dwwWwwwd",
    "dWWWWWWd",
]
OPEN_DOOR = [
    "dW.....d",
    "dw.....d",
    "dw.....d",
    "dw.....d",
    "dw.....d",
    "dw.....d",
    "dw.....d",
    "dW.....d",
]
STAIRS = [
    "EEEEEEEE",
    "eeeeeeee",
    "..EEEEEE",
    "..eeeeee",
    "....EEEE",
    "....eeee",
    "......EE",
    "......ee",
]
def torch(flame):
    rows = [list(r) for r in WALL]
    for y, row in enumerate(flame):
        for x, c in enumerate(row):
            if c != ".":
                rows[y][x] = c
    return ["".join(r) for r in rows]
TORCH = [
    torch(["...y....", "..yoy...", "..ooo...", "...w....", "...w....", "........", "........", "........"]),
    torch(["....y...", "...yoy..", "..oooo..", "...w....", "...w....", "........", "........", "........"]),
    torch(["..y.....", "..oyy...", "..roo...", "...w....", "...w....", "........", "........", "........"]),
]
FUNGUS = [
    ["........", ".t...T..", "tTt..t..", ".T....t.", "....tTt.", ".t...T..", "tTt.....", ".T...t..",],
    ["........", ".T...t..", "tTt..T..", ".t....T.", "....tTt.", ".T...t..", "tTt.....", ".t...T..",],
]
GRASS = [
    ["........", ".g....g.", ".g.g..g.", "gG.g.gG.", "G..G.G..", "...G....", "g....g..", "G....G..",],
    ["........", "..g....g", ".g..g.g.", "gG.g.gG.", "G..G.G..", "...G....", ".g....g.", "G....G..",],
]
VENT = [
    "........",
    "..VVVV..",
    ".VvvvvV.",
    ".VvkkvV.",
    ".VvkkvV.",
    ".VvvvvV.",
    "..VVVV..",
    "........",
]
FIRE = [
    ["...y....", "..yoy...", ".yooy.y.", ".oorroy.", "yorrroo.", "oorrrroo", "orrrrrro", ".rrrrrr.",],
    ["....y...", ".y.yoy..", ".yooyo..", "yoorroo.", "oorrrroy", "oorrrroo", "orrrrrro", ".rrrrrr.",],
    ["..y.....", "..oy..y.", ".yoo.yo.", ".oorrooy", "yorrrroo", "oorrrroo", "orrrrrro", ".rrrrrr.",],
]

LOCKED = [
    "dIIIIIId",
    "diiIiiid",
    "diiIiiid",
    "diiIyyid",
    "diiIykid",
    "diiIiiid",
    "diiIiiid",
    "dIIIIIId",
]
ALTAR = [
    "........",
    "........",
    ".aaaaaa.",
    ".AaaaaA.",
    "..AaaA..",
    "..AaaA..",
    ".AaaaaA.",
    ".AAAAAA.",
]
CAGE = [
    ".IIIIII.",
    ".i.i.i..",
    ".i.i.i..",
    ".iaiaia.",
    ".iaiaiA.",
    ".iAiaiA.",
    ".iaiaiA.",
    ".IIIIII.",
]
BARRICADE = [
    "W.w..W.w",
    "wWwwWwWw",
    ".wWWwWw.",
    "WwwWWwwW",
    "wWwWwWWw",
    ".wWwWww.",
    "wWwwWwWw",
    "W.w..W.w",
]
WATER = [
    ["........", ".bb.....", "b..b..bb", "....bb..", "........", "..bb....", ".b..b.bb", ".....b..",],
    ["........", "..bb....", ".b..b.bb", ".....b..", "........", ".bb.....", "b..b..bb", "....bb..",],
]
DEEP = [
    ["nnnnnnnn", "nBBnnnnn", "BnnBnnBB", "nnnnBBnn", "nnnnnnnn", "nnBBnnnn", "nBnnBnBB", "nnnnnBnn",],
    ["nnnnnnnn", "nnBBnnnn", "nBnnBnBB", "nnnnnBnn", "nnnnnnnn", "nBBnnnnn", "BnnBnnBB", "nnnnBBnn",],
]
CHASM = [
    "kkkkkkkk",
    "kckkkkkk",
    "kkkkkckk",
    "kkkkkkkk",
    "kkckkkkk",
    "kkkkkkkc",
    "kkkkkkkk",
    "kkkkckkk",
]
BRIDGE = [
    "WWWWWWWW",
    "wwwWwwww",
    "wwwWwwww",
    "WWWWWWWW",
    "wwwwwWww",
    "wwwwwWww",
    "WWWWWWWW",
    "kkkkkkkk",
]
TRAP = [
    "........",
    "...r....",
    "..rrr...",
    "..rrr...",
    ".rrrrr..",
    ".rrrrr..",
    "rrrrrrr.",
    "f.....f.",
]

# The icons of the commands, in the order of ICONS in ui.nox.
ICONS = {
    "auto": ["........", "e...e...", "ee..ee..", "eee.eee.", "ee..ee..", "e...e...", "........", "........"],
    "explore": ["...e....", "..eee...", ".e.e.e..", "eeeeeee.", ".e.e.e..", "..eee...", "...e....", "........"],
    "stairs": STAIRS,
    "rest": ["..eee...", ".ee.....", "ee......", "ee......", "ee......", ".ee...e.", "..eeee..", "........"],
    "search": [".eee....", "e...e...", "e...e...", "e...e...", ".eee....", "....ee..", ".....ee.", "......e."],
    "pack": ["..www...", ".w...w..", "wwwwwww.", "wWWWWWw.", "wWWyWWw.", "wWWWWWw.", "wwwwwww.", "........"],
    "throw": ["....eeee", ".....eee", "....e.ee", "...e...e", "..e.....", ".w......", "w.......", "........"],
    "moves": ["...y....", "...y....", ".y.y.y..", "..yyy...", "yyyyyyy.", "..yyy...", ".y.y.y..", "...y...."],
    "look": ["........", "..eeee..", ".e....e.", "e..bb..e", "e..bb..e", ".e....e.", "..eeee..", "........"],
    "messages": ["........", "eeeeee..", "........", "eeeee...", "........", "eeeeeee.", "........", "eeee...."],
    "menu": ["........", "eeeeeee.", "........", "eeeeeee.", "........", "eeeeeee.", "........", "........"],
    "back": ["...e....", "..ee....", ".eeeeee.", "eeeeeee.", ".eeeeee.", "..ee....", "...e....", "........"],
}
EMPTY = ["........"] * 8

# The icons of a replay's controls, a row of their own after the buttons of
# the controllers (REPLAY_COMMANDS in ui.nox counts them from 64).
REPLAY = {
    "pause": ["........", ".ee.ee..", ".ee.ee..", ".ee.ee..", ".ee.ee..", ".ee.ee..", "........", "........"],
    "step on": ["........", ".e...e..", ".ee..e..", ".eee.e..", ".ee..e..", ".e...e..", "........", "........"],
    "step back": ["........", ".e...e..", ".e..ee..", ".e.eee..", ".e..ee..", ".e...e..", "........", "........"],
    "faster": ["........", "...e....", "...e....", ".eeeee..", "...e....", "...e....", "........", "........"],
    "slower": ["........", "........", "........", ".eeeee..", "........", "........", "........", "........"],
    "start": ["........", "e..e..e.", "e.ee.ee.", "eeeeeee.", "e.ee.ee.", "e..e..e.", "........", "........"],
    "level back": ["...e....", "..eee...", ".eeeee..", "...e....", "...e....", "...e....", "........", "........"],
    "level on": ["...e....", "...e....", "...e....", ".eeeee..", "..eee...", "...e....", "........", "........"],
}

# The buttons of a controller, in the order of GLYPHS in ui.nox: a letter
# of 3 by 5 pixels on a disc or a plate of 7 by 7.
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
    "cross": ["...", "k.k", ".k.", "k.k", "..."],
    "circle": [".k.", "k.k", "k.k", "k.k", ".k."],
    "square": ["...", "kkk", "k.k", "kkk", "..."],
    "triangle": ["...", ".k.", "k.k", "kkk", "..."],
    "plus": ["...", ".k.", "kkk", ".k.", "..."],
    "minus": ["...", "...", "kkk", "...", "..."],
    "start": ["kkk", "...", "kkk", "...", "kkk"],
    "view": ["...", "kk.", "kkk", ".kk", "..."],
}
def on(shape, colour, letters, ink):
    rows = [[colour if c == "#" else "." for c in row] for row in shape]
    for n, name in enumerate(letters):
        left = 2 if len(letters) == 1 else n * 4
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

TILES = [WALL, FLOOR, DOOR, OPEN_DOOR, STAIRS] + TORCH + FUNGUS + GRASS + [VENT] + FIRE + [LOCKED, ALTAR, CAGE, BARRICADE] + WATER + DEEP + [CHASM, BRIDGE, TRAP]
FIRST_ICON = 32
assert len(TILES) <= FIRST_ICON
TILES += [EMPTY] * (FIRST_ICON - len(TILES)) + list(ICONS.values())
FIRST_GLYPH = 48
assert len(TILES) <= FIRST_GLYPH
TILES += [EMPTY] * (FIRST_GLYPH - len(TILES)) + list(GLYPHS.values()) + list(PLAYSTATION.values()) + list(NINTENDO.values())
FIRST_REPLAY = FIRST_ICON + 64
assert len(TILES) == FIRST_REPLAY
TILES += list(REPLAY.values())
assert len(GLYPHS) == 16

here = os.path.dirname(__file__)
font = Image.open(os.path.join(here, "font.png")).convert("RGBA")
assert font.size == (16 * S, 16 * S)
image = Image.new("RGBA", (16 * S, 16 * S + (len(TILES) + 15) // 16 * S), (0, 0, 0, 0))
image.paste(font, (0, 0))
for i, tile in enumerate(TILES):
    assert len(tile) == S and all(len(r) == S for r in tile), i
    for y, row in enumerate(tile):
        for x, c in enumerate(row):
            if PALETTE[c] is not None:
                image.putpixel((i % 16 * S + x, 16 * S + i // 16 * S + y), PALETTE[c])
image.save(os.path.join(here, "..", "sheet.png"))
print(len(TILES), "tiles; icons from", FIRST_ICON, ":", " ".join(ICONS), "; glyphs from", FIRST_GLYPH, ":", " ".join(GLYPHS))
