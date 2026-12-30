"""Kanto's region map: the picture, and which place is where. Used by import_kanto.py.

Emerald's map is 28 squares wide and FireRed's 22, so Kanto is 3 squares further to the right here.
The picture stays FireRed's. The land at its left and top edges is drawn on outward, because
the zoomed map in the PokéNav can show a bit of what is beyond them.
"""

import json
import re

import numpy
from PIL import Image

SHIFT = 3
FIRST_COLOR = 7 * 16
# Places that aren't on FireRed's map. The Underground Path is under Saffron City.
OTHER_PLACES = {"MAPSEC_UNDERGROUND_PATH": (14, 6), "MAPSEC_UNDERGROUND_PATH_2": (14, 6), "MAPSEC_S_S_ANNE": (14, 9),
                "MAPSEC_SILPH_CO": (14, 6), "MAPSEC_ROCKET_HIDEOUT": (11, 6)}


def picture(fr):
    """Returns FireRed's screen as colors, 240x160."""
    folder = fr + "/graphics/region_map/"
    tiles = numpy.array(Image.open(folder + "region_map.png")) & 15
    tiles = tiles.reshape(20, 8, 16, 8).swapaxes(1, 2).reshape(-1, 8, 8)
    colors = [list(map(int, l.split())) for l in open(folder + "region_map.pal").read().split("\n")[3:] if l.strip()]
    colors = numpy.array(colors, numpy.uint8)
    out = numpy.zeros((160, 240, 3), numpy.uint8)
    for i, entry in enumerate(numpy.fromfile(folder + "kanto.bin", "<u2")):
        tile = tiles[entry & 1023]
        tile = tile[:, ::-1] if entry & 1024 else tile
        tile = tile[::-1] if entry & 2048 else tile
        y, x = i // 30 * 8, i % 30 * 8
        out[y:y + 8, x:x + 8] = colors[tile + 16 * (entry >> 12)]
    return out


def write_picture(fr, root):
    screen = picture(fr)
    sea = screen[144:152, 24:32]
    screen[128:152, 192:216] = numpy.tile(sea, (3, 3, 1))  # the button that switched to the Sevii Islands
    land = screen[16:152, 24:216]  # 24 columns and 17 rows. The first row of squares is the third one.
    world = numpy.tile(sea, (64, 64, 1))  # it wraps around: the last columns are to the left of the first
    left, top = 3, 0
    for y in range(-8, 17):
        for x in range(-9, 24):
            sy, sx = max(y, 0), x if x >= 0 else min(-1 - x, 2)
            tile = land[sy * 8:sy * 8 + 8, sx * 8:sx * 8 + 8]
            tile = tile[:, ::-1] if x < 0 else tile
            tile = numpy.repeat(tile[:, :1], 8, 1) if x < -3 else tile
            tile = numpy.repeat(tile[:1], 8, 0) if y < 0 else tile
            if (x < -3 or y < 0) and any((tile[0, 0] == line[0]).all() for line in sea):
                tile = sea
            wy, wx = (y + top) % 64 * 8, (x + left) % 64 * 8
            world[wy:wy + 8, wx:wx + 8] = tile
    colors = numpy.unique(world.reshape(-1, 3), axis=0)
    assert len(colors) < 48, len(colors)
    index = {tuple(c): FIRST_COLOR + 1 + i for i, c in enumerate(colors)}
    pixels = numpy.array([index[tuple(c)] for c in world.reshape(-1, 3)], numpy.uint8).reshape(512, 512)
    palette = [(0, 0, 0)] + [tuple(map(int, c)) for c in colors]
    palette += [(0, 0, 0)] * (48 - len(palette))

    def save(tiles, path):
        rows = (len(tiles) + 15) // 16
        image = numpy.zeros((rows * 8, 128), numpy.uint8)
        for i, tile in enumerate(tiles):
            image[i // 16 * 8:i // 16 * 8 + 8, i % 16 * 8:i % 16 * 8 + 8] = tile
        image = Image.fromarray(image, "P")
        image.putpalette(sum(map(list, [(0, 0, 0)] * FIRST_COLOR + palette), []) + [0] * (3 * (256 - FIRST_COLOR - 48)))
        image.save(path)

    def split(size, flips):
        tiles, seen, entries = [], {}, []
        for y in range(size):
            for x in range(size):
                tile = pixels[y * 8:y * 8 + 8, x * 8:x * 8 + 8]
                for flip in range(4 if flips else 1):
                    view = tile[:, ::-1] if flip & 1 else tile
                    view = view[::-1] if flip & 2 else view
                    if view.tobytes() in seen:
                        entries.append(seen[view.tobytes()] | flip << 10)
                        break
                else:
                    seen[tile.tobytes()] = len(tiles)
                    entries.append(len(tiles))
                    tiles.append(tile)
        return tiles, entries

    tiles, entries = split(64, False)
    assert len(tiles) <= 256, len(tiles)
    save(tiles, root + "/graphics/pokenav/region_map/kanto_map.png")
    numpy.array(entries, numpy.uint8).tofile(root + "/graphics/pokenav/region_map/kanto_map.bin")
    tiles, entries = split(32, True)
    assert len(tiles) <= 256, len(tiles)
    save(tiles, root + "/graphics/pokedex/kanto_region_map.png")
    numpy.array(entries, "<u2").tofile(root + "/graphics/pokedex/kanto_region_map.bin")
    open(root + "/graphics/pokenav/region_map/kanto_map.pal", "w").write(
        "JASC-PAL\n0100\n48\n" + "".join("%d %d %d\n" % c for c in palette))


def write_places(fr, root):
    source = open(fr + "/src/data/region_map/region_map_layout_kanto.h").read()
    rows = [re.findall(r"MAPSEC_\w+", row) for row in re.findall(r"\{(MAPSEC_.*?)\}", source)]
    ground, dungeons = rows[:15], rows[15:30]
    ground = [["MAPSEC_NONE"] * SHIFT + row + ["MAPSEC_NONE"] * (28 - SHIFT - len(row)) for row in ground]
    open(root + "/src/data/region_map/kanto_region_map_layout.h", "w").write(
        "// Made by tools/import_kanto/import_kanto.py\n\nstatic const mapsec_u8_t sRegionMap_KantoLayout[MAP_HEIGHT][MAP_WIDTH] = {\n"
        + "".join("    {%s},\n" % ", ".join(row) for row in ground) + "};\n")

    places = dict(OTHER_PLACES)
    for y, row in enumerate(dungeons):
        for x, place in enumerate(row):
            if place != "MAPSEC_NONE":
                places.setdefault(place, (x, y))
    path = root + "/src/data/region_map/region_map_sections.json"
    data = json.loads(open(path).read())
    for section in json.loads(open(fr + "/src/data/region_map/region_map_sections.json").read())["map_sections"]:
        name = section["id"]
        for own in data["map_sections"]:
            if own["id"] != name or not ("x" in section or name in places):
                continue
            if name in places:
                x, y, width, height = *places[name], 1, 1
            elif section["x"] or section["y"]:
                x, y, width, height = (section[k] for k in ("x", "y", "width", "height"))
            else:
                continue
            own.update(x=x + SHIFT, y=y, width=width, height=height)
    open(path, "w").write(json.dumps(data, indent=2, ensure_ascii=False) + "\n")


def main(fr, root):
    write_picture(fr, root)
    write_places(fr, root)
