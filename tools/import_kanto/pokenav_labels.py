#!/usr/bin/env python3
"""Draws the PokéNav's KANTO MAP labels from its HOENN MAP labels, in the same letters.

usage: python3 tools/import_kanto/pokenav_labels.py
"""

from PIL import Image

FOLDER = "graphics/pokenav/"
K = ["X...X", "X..X.", "X.X..", "XX...", "XX...", "X.X..", "X..X.", "X...X", "X...X"]
T = ["XXXXX", "..X..", "..X..", "..X..", "..X..", "..X..", "..X..", "..X..", "..X.."]


def relabel(image, left, top, background):
    """The five letters of HOENN become KANTO. A letter is 5x9 white pixels (1) with a shadow (2)."""
    def letter(n, first=left):
        return ["".join("X" if image.getpixel((first + n * 6 + x, top + y)) == 1 else "." for x in range(5)) for y in range(9)]

    o, n = letter(1), letter(3)
    a = letter(0, left + 39)  # HOENN MAP
    white = {(left + i * 6 + x, top + y) for i, rows in enumerate((K, a, n, T, o)) for y in range(9) for x in range(5) if rows[y][x] == "X"}
    shadow = {(x + dx, y + dy) for x, y in white for dx, dy in ((1, 0), (0, 1), (1, 1))} - white
    for y in range(top, top + 10):
        for x in range(left, left + 31):
            image.putpixel((x, y), 1 if (x, y) in white else 2 if (x, y) in shadow else background)


header = Image.open(FOLDER + "left_headers/hoenn_map.png")
relabel(header, 4, 7, 8)
header.save(FOLDER + "left_headers/kanto_map.png", bits=4)

# The menu's label is four sprites of 32x16. The image has them below each other.
option = Image.open(FOLDER + "options/hoenn_map.png")
wide = Image.new("P", (128, 16))
for i in range(4):
    wide.paste(option.crop((0, i * 16, 32, i * 16 + 16)), (i * 32, 0))
relabel(wide, 16, 4, 4)
for i in range(4):
    option.paste(wide.crop((i * 32, 0, i * 32 + 32, 16)), (0, i * 16))
option.save(FOLDER + "options/kanto_map.png", bits=4)
