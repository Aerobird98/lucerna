# Draws the icon of Lucerna, a lamp, 24 pixels a side, and writes it in
# every form the builds need: art/icon.png, the launcher icons of the
# Android app (whole multiples of it), the icon of the Windows program
# (src/app/icon.ico) and the pixels the window shows (src/app/icon.hpp).
# The lamp can be drawn over here; run this again afterwards.
#
#   python3 art/icon.py
import os
from PIL import Image

N = 24
# The colours are those of games/avernus/palette.nox, and the flame glows
# from red to gold as the title of Avernus does.
PALETTE = {
    "M": (0xcf, 0xda, 0xf2, 255),  # slate4
    "m": (0xad, 0xb8, 0xcf, 255),  # slate3
    "d": (0x5b, 0x65, 0x7a, 255),  # slate1
    "g": (0x21, 0x29, 0x3b, 255),  # slate0: the glass
    "o": (0xb0, 0x3e, 0x37, 255),  # red1: the flame, outside
    "y": (0xd7, 0x70, 0x05, 255),  # orange2
    "w": (0xff, 0xd5, 0x79, 255),  # gold4: its heart
}
BACK = (0x00, 0x00, 0x00, 255)                                # black
GLOW = [(0x14, 0x14, 0x18, 255), (0x0a, 0x0a, 0x0c, 255)]   # shade near the glass, half of it farther.

LAMP = [
    "                        ",
    "                        ",
    "          MMMM          ",
    "         M    M         ",
    "         M    M         ",
    "          MMMM          ",
    "         dmmmmd         ",
    "       dmmMMMMmmd       ",
    "      dmmmmmmmmmmd      ",
    "       mggggggggm       ",
    "       mggggogggm       ",
    "       mgggooyggm       ",
    "       mgggoyoggm       ",
    "       mggoyyoggm       ",
    "       mgoywwyogm       ",
    "       mgoywwyogm       ",
    "       mggoyyoggm       ",
    "       mgggddgggm       ",
    "      dmmmmmmmmmmd      ",
    "       dmMMMMMMmd       ",
    "        dmmmmmmd        ",
    "                        ",
    "                        ",
    "                        ",
]


def draw():
    assert len(LAMP) == N and all(len(row) == N for row in LAMP)
    picture = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    for y in range(N):
        for x in range(N):
            far = ((x - 11.5) ** 2 + (y - 13.0) ** 2) ** 0.5
            color = GLOW[0] if far < 8 else GLOW[1] if far < 10.5 else BACK
            if LAMP[y][x] != " ":
                color = PALETTE[LAMP[y][x]]
            picture.putpixel((x, y), color)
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
    picture = draw()
    picture.save(os.path.join(root, "art", "icon.png"))
    sizes = {"mdpi": 2, "hdpi": 3, "xhdpi": 4, "xxhdpi": 6, "xxxhdpi": 8}
    for name, times in sizes.items():
        big = picture.resize((N * times, N * times), Image.NEAREST)
        big.save(os.path.join(root, "android", "app", "src", "main", "res", "mipmap-" + name, "ic_launcher.png"))
    icon = [picture.resize((N * times, N * times), Image.NEAREST) for times in (1, 2, 4, 8)]
    icon[-1].save(os.path.join(root, "src", "app", "icon.ico"), sizes=[(image.width, image.height) for image in icon])
    header(picture, os.path.join(root, "src", "app", "icon.hpp"))


if __name__ == "__main__":
    main()
