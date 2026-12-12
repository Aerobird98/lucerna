# Draws games/avernus/tiles.png: the example game's tiles, 8 pixels a side
# like the built-in font, in rows of 16. Hand-drawn tiles can replace the
# picture; keep the order (see TILES in level.nox) and the frames of an
# animation side by side.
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

TILES = [WALL, FLOOR, DOOR, OPEN_DOOR, STAIRS] + TORCH + FUNGUS + GRASS + [VENT] + FIRE + [LOCKED, ALTAR, CAGE, BARRICADE] + WATER + DEEP + [CHASM, BRIDGE]

image = Image.new("RGBA", (16 * S, (len(TILES) + 15) // 16 * S), (0, 0, 0, 0))
for i, tile in enumerate(TILES):
    assert len(tile) == S and all(len(r) == S for r in tile), i
    for y, row in enumerate(tile):
        for x, c in enumerate(row):
            if PALETTE[c] is not None:
                image.putpixel((i % 16 * S + x, i // 16 * S + y), PALETTE[c])
image.save(os.path.join(os.path.dirname(__file__), "..", "tiles.png"))
print(len(TILES), "tiles")
