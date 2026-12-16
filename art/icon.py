# Draws the icon of Lucerna, a lamp made of signs as the title of Avernus
# is: an outline of lines, filled with dots and crosses that glow from
# red above to gold below. It is 16 cells a side in the font of the game,
# 128 pixels, and is written in every form the builds need: art/icon.png,
# the launcher icons of the Android app, the icon of the Windows program
# (src/app/icon.ico) and the pixels the window shows (src/app/icon.hpp).
# The lamp can be drawn over here; run this again afterwards.
#
#   python3 art/icon.py
import os
from PIL import Image

CELLS = 16
UNIT = 8
N = CELLS * UNIT
BACK = (0, 0, 0, 255)
LINE = (0x81, 0x8c, 0xa2, 255)   # The outline: slate.
FILL = ".:x"                      # What fills it, coloured by the row:
GLOW = [(0xb0, 0x3e, 0x37), (0xb0, 0x3e, 0x37), (0xf5, 0x52, 0x4a), (0xf5, 0x52, 0x4a),
        (0xd7, 0x70, 0x05), (0xff, 0xa1, 0x5d), (0xe7, 0xaf, 0x04), (0xff, 0xd5, 0x79)]

LAMP = [
    "   __   ",
    "  /  \\  ",
    "  \\__/  ",
    "  /..\\  ",
    " /....\\ ",
    "/______\\",
    " |  . | ",
    " | .: | ",
    " | :x | ",
    " |:xx:| ",
    " |xxxx| ",
    " |_xx_| ",
    "/xxxxxx\\",
    "\\______/",
]


def draw(root):
    font = Image.open(os.path.join(root, "games", "avernus", "art", "font.png")).convert("RGBA")
    assert font.width == 16 * UNIT
    picture = Image.new("RGBA", (N, N), BACK)
    left = (CELLS - len(LAMP[0])) // 2
    top = (CELLS - len(LAMP)) // 2
    filled = [y for y, row in enumerate(LAMP) if any(sign in FILL for sign in row)]
    for y, row in enumerate(LAMP):
        assert len(row) == len(LAMP[0])
        for x, sign in enumerate(row):
            if sign == " ":
                continue
            color = LINE
            if sign in FILL:
                at = (y - filled[0]) / (filled[-1] - filled[0])
                color = GLOW[round(at * (len(GLOW) - 1))] + (255,)
            code = ord(sign)
            glyph = font.crop((code % 16 * UNIT, code // 16 * UNIT, (code % 16 + 1) * UNIT, (code // 16 + 1) * UNIT))
            picture.paste(Image.new("RGBA", (UNIT, UNIT), color), ((left + x) * UNIT, (top + y) * UNIT), glyph.getchannel("A"))
    return picture


def header(picture, path):
    data = picture.tobytes()
    lines = [
        "// The icon of Lucerna, %d pixels a side, as bytes of red, green, blue" % N,
        "// and alpha. Written by art/icon.py: change the picture there.",
        "",
        "#pragma once",
        "",
        "namespace lucerna {",
        "",
        "inline constexpr int ICON_SIZE = %d;" % N,
        "// clang-format off",
        "inline constexpr unsigned char ICON_PIXELS[] = {",
    ]
    for at in range(0, len(data), 16):
        lines.append("    " + ", ".join("0x%02x" % byte for byte in data[at:at + 16]) + ",")
    lines += ["};", "// clang-format on", "", "}  // namespace lucerna", ""]
    with open(path, "w", newline="\n") as file:
        file.write("\n".join(lines))


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    picture = draw(root)
    picture.save(os.path.join(root, "art", "icon.png"))
    # Android shrinks a launcher icon to what a screen asks for.
    sizes = {"mdpi": 1, "hdpi": 1, "xhdpi": 1, "xxhdpi": 2, "xxxhdpi": 2}
    for name, times in sizes.items():
        big = picture.resize((N * times, N * times), Image.NEAREST)
        big.save(os.path.join(root, "android", "app", "src", "main", "res", "mipmap-" + name, "ic_launcher.png"))
    # Windows takes the nearest of these; the small ones are the lamp shrunk.
    icon = picture.resize((256, 256), Image.NEAREST)
    icon.save(os.path.join(root, "src", "app", "icon.ico"), sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    header(picture, os.path.join(root, "src", "app", "icon.hpp"))


if __name__ == "__main__":
    main()
