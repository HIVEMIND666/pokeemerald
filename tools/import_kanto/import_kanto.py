#!/usr/bin/env python3
"""Converts maps, characters and trainers from pokefirered to Emerald's format.

usage: python3 tools/import_kanto/import_kanto.py PATH_TO_POKEFIRERED

It makes everything again from maps.txt and trainers.txt, except data/maps: new_map.py makes
those once, and they are then changed by hand. See "Kanto" in platform/pc/README.md.

Layouts and tilesets: both games have room for 1024 tiles, 1024 metatiles and 13 palettes on a map, but FireRed
gives 640, 640 and 7 of them to the primary tileset, and Emerald 512, 512 and 6. So the end
of FireRed's primary tileset is copied to the start of each secondary tileset, and every
number stays the same. That way the layouts need no changes at all.
"""

import json
import os
import re
import shutil
import struct
import sys

from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
HERE = os.path.dirname(os.path.abspath(__file__))
FR_PRIMARY, EM_PRIMARY, TOTAL = 640, 512, 1024
FR_PALS, EM_PALS = 7, 6

# FireRed's metatile behaviors that have another name in Emerald. The ones that map to
# MB_NORMAL only show a text when the player looks at them, or don't exist in Emerald.
BEHAVIORS = {
    "MB_UNUSED_01": "MB_NORMAL",
    "MB_RUNNING_DISALLOWED": "MB_NO_RUNNING",
    "MB_FAST_WATER": "MB_DEEP_WATER",
    "MB_CYCLING_ROAD_WATER": "MB_OCEAN_WATER",
    "MB_UNDERWATER_BLOCKED_ABOVE": "MB_NO_SURFACING",
    "MB_SAND_CAVE": "MB_CAVE",
    "MB_CAVE_DOOR": "MB_NON_ANIMATED_DOOR",
    "MB_WARP_DOOR": "MB_ANIMATED_DOOR",
    "MB_REGULAR_WARP": "MB_AQUA_HIDEOUT_WARP",
    "MB_POKEMART_SHELF": "MB_SHOP_SHELF",
    "MB_TRASH_BIN": "MB_TRASH_CAN",
    "MB_BLUEPRINTS": "MB_BLUEPRINT",
    "MB_ROCK_STAIRS": "MB_NORMAL",
    "MB_UP_RIGHT_STAIR_WARP": "MB_EAST_STAIR_WARP",
    "MB_DOWN_RIGHT_STAIR_WARP": "MB_EAST_STAIR_WARP",
    "MB_UP_LEFT_STAIR_WARP": "MB_WEST_STAIR_WARP",
    "MB_DOWN_LEFT_STAIR_WARP": "MB_WEST_STAIR_WARP",
}
BEHAVIORS.update({"MB_" + name: "MB_NORMAL" for name in (
    "SIGNPOST POKEMON_CENTER_SIGN POKEMART_SIGN CABINET KITCHEN DRESSER SNACKS "
    "CABLE_CLUB_WIRELESS_MONITOR BATTLE_RECORDS FOOD INDIGO_PLATEAU_SIGN_1 "
    "INDIGO_PLATEAU_SIGN_2 PAINTING POWER_PLANT_MACHINE TELEPHONE COMPUTER "
    "ADVERTISING_POSTER FOOD_SMELLS_TASTY CUP PORTHOLE WINDOW BLINKING_LIGHTS "
    "NEATLY_LINED_UP_TOOLS IMPRESSIVE_MACHINE VIDEO_GAME BURGLARY TRAINER_TOWER_MONITOR").split()})

# Places where this game's Kanto differs from FireRed's. Each square gets a copy of another
# square of the same map: (x, y): (x to copy, y to copy).
LAYOUT_CHANGES = {
    # The road from CERULEAN to MT. MOON was one way, eastward. The gap in this ledge opens it.
    "LAYOUT_ROUTE4": {(79, 10): (40, 9), (80, 10): (41, 9), (81, 10): (42, 9), (82, 10): (43, 9), (83, 10): (44, 9)},
}


def read(path, mode="r"):
    with open(path, mode) as f:
        return f.read()


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb" if isinstance(data, bytes) else "w") as f:
        f.write(data)


def behavior_table(fr):
    """Returns the number of Emerald's behavior for each of FireRed's."""
    names = re.findall(r"^\s+(MB_\w+),", read(ROOT + "/include/constants/metatile_behaviors.h"), re.M)
    emerald = {name: i for i, name in enumerate(names)}
    table = {}
    for name, value in re.findall(r"#define (MB_\w+) (0x\w+)", read(fr + "/include/constants/metatile_behaviors.h")):
        name = BEHAVIORS.get(name, name)
        table[int(value, 16)] = emerald.get(name, name)
    return table


class Tileset:
    def __init__(self, fr, name):
        headers = read(fr + "/src/data/tilesets/headers.h")
        body = re.search(r"struct Tileset gTileset_%s =\s*\{(.*?)\n\}" % name, headers, re.S).group(1)
        field = lambda key: re.search(r"\.%s = (\w+)" % key, body).group(1)
        metatiles = read(fr + "/src/data/tilesets/metatiles.h")
        self.name = name
        self.callback = field("callback")
        path = re.search(r"\b%s\[\] = INCBIN_U16\(\"(.*?)/metatiles.bin" % field("metatiles"), metatiles).group(1)
        self.dir = fr + "/" + path
        self.slug = os.path.basename(path)
        self.metatiles = read(self.dir + "/metatiles.bin", "rb")
        self.attributes = struct.unpack("<%dI" % (len(self.metatiles) // 16),
                                        read(self.dir + "/metatile_attributes.bin", "rb")[:len(self.metatiles) // 4])
        self.image = Image.open(self.dir + "/tiles.png")
        self.palettes = [read(self.dir + "/palettes/%02d.pal" % i) for i in range(16)]

    def tiles(self):
        w, h = self.image.size
        return [self.image.crop((x, y, x + 8, y + 8)) for y in range(0, h, 8) for x in range(0, w, 8)]


def write_tileset(kind, slug, tiles, metatiles, attributes, palettes, behaviors, source_palette):
    out = ROOT + "/data/tilesets/%s/kanto_%s" % (kind, slug)
    image = Image.new("P", (128, (len(tiles) + 15) // 16 * 8))
    image.putpalette(source_palette)
    for i, tile in enumerate(tiles):
        image.paste(tile, (i % 16 * 8, i // 16 * 8))
    os.makedirs(out + "/palettes", exist_ok=True)
    image.save(out + "/tiles.png", bits=4)
    for i, palette in enumerate(palettes):
        write(out + "/palettes/%02d.pal" % i, palette)
    converted = []
    for i, attribute in enumerate(attributes):
        behavior = behaviors[attribute & 0x1FF]
        if isinstance(behavior, str):  # Emerald doesn't have it. See check_layout.
            behavior = 0
        converted.append(behavior | ((attribute >> 29) & 3) << 12)
    write(out + "/metatiles.bin", metatiles)
    write(out + "/metatile_attributes.bin", struct.pack("<%dH" % len(converted), *converted))


def check_layout(layout_id, blocks, primary, secondary, behaviors):
    """Stops if the map itself uses a behavior that has no counterpart in Emerald yet."""
    for block in set(struct.unpack("<%dH" % (len(blocks) // 2), blocks)):
        metatile = block & 0x3FF
        attributes = primary.attributes if metatile < FR_PRIMARY else secondary.attributes
        metatile -= 0 if metatile < FR_PRIMARY else FR_PRIMARY
        behavior = behaviors[attributes[metatile] & 0x1FF] if metatile < len(attributes) else 0
        if isinstance(behavior, str):
            raise SystemExit("%s uses %s, which Emerald doesn't have" % (layout_id, behavior))


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    fr = sys.argv[1]
    maps = [line.split()[0] for line in read(HERE + "/maps.txt").splitlines() if line and line[0] != "#"]
    wanted = []
    for name in maps:
        layout = json.loads(read(fr + "/data/maps/%s/map.json" % name))["layout"]
        if layout not in wanted:
            wanted.append(layout)

    behaviors = behavior_table(fr)
    source = {l["id"]: l for l in json.loads(read(fr + "/data/layouts/layouts.json"))["layouts"] if "id" in l}
    layouts_path = ROOT + "/data/layouts/layouts.json"
    layouts = json.loads(read(layouts_path))
    pairs = {}

    for layout_id in wanted:
        old = source[layout_id]
        if (old["border_width"], old["border_height"]) != (2, 2):
            raise SystemExit(layout_id + ": Emerald's map borders are always 2x2")
        name = "Kanto_" + old["name"].removesuffix("_Layout")
        primary = old["primary_tileset"].removeprefix("gTileset_")
        secondary = old["secondary_tileset"].removeprefix("gTileset_")
        if pairs.setdefault(secondary, primary) != primary:
            raise SystemExit(secondary + " is used with two primary tilesets")
        check_layout(layout_id, read(fr + "/" + old["blockdata_filepath"], "rb"), Tileset(fr, primary),
                     Tileset(fr, secondary), behaviors)
        for part in ("border", "blockdata"):
            path = ROOT + "/data/layouts/%s/%s.bin" % (name, "map" if part == "blockdata" else part)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            shutil.copyfile(fr + "/" + old[part + "_filepath"], path)
            if part == "blockdata" and layout_id in LAYOUT_CHANGES:
                old_blocks = read(path, "rb")
                blocks, at = bytearray(old_blocks), lambda x, y: (y * old["width"] + x) * 2
                for to, source_square in LAYOUT_CHANGES[layout_id].items():
                    blocks[at(*to):at(*to) + 2] = old_blocks[at(*source_square):at(*source_square) + 2]
                write(path, bytes(blocks))
        new = {
            "id": layout_id.replace("LAYOUT_", "LAYOUT_KANTO_"),
            "name": name + "_Layout",
            "width": old["width"],
            "height": old["height"],
            "primary_tileset": "gTileset_Kanto" + primary,
            "secondary_tileset": "gTileset_Kanto" + secondary,
            "border_filepath": "data/layouts/%s/border.bin" % name,
            "blockdata_filepath": "data/layouts/%s/map.bin" % name,
        }
        for i, layout in enumerate(layouts["layouts"]):
            if layout.get("id") == new["id"]:
                layouts["layouts"][i] = new
                break
        else:
            layouts["layouts"].append(new)

    graphics, metatiles, headers, externs = [], [], [], []

    def declare(kind, tileset, num_tiles):
        name, path = "Kanto" + tileset.name, "data/tilesets/%s/kanto_%s" % (kind, tileset.slug)
        graphics.append('const u32 gTilesetTiles_%s[] = INCGFX_U32("%s/tiles.png", ".4bpp.lz", "-num_tiles %d -Wnum_tiles");\n\n'
                        "const u16 gTilesetPalettes_%s[][16] =\n{\n%s};\n" % (name, path, num_tiles, name, "".join(
                            '\tINCGFX_U16("%s/palettes/%02d.pal", ".gbapal"),\n' % (path, i) for i in range(16))))
        metatiles.append('const u16 gMetatiles_%s[] = INCBIN_U16("%s/metatiles.bin");\n'
                         'const u16 gMetatileAttributes_%s[] = INCBIN_U16("%s/metatile_attributes.bin");\n' % (name, path, name, path))
        callback = "NULL"
        if tileset.callback != "NULL":
            callback = tileset.callback.replace("InitTilesetAnim_", "InitTilesetAnim_Kanto")
            shutil.copytree(tileset.dir + "/anim", ROOT + "/" + path + "/anim", dirs_exist_ok=True)
            externs.append("void %s(void);\n" % callback)
        headers.append("const struct Tileset gTileset_%s =\n{\n    .isCompressed = TRUE,\n    .isSecondary = %s,\n"
                       "    .tiles = gTilesetTiles_%s,\n    .palettes = gTilesetPalettes_%s,\n    .metatiles = gMetatiles_%s,\n"
                       "    .metatileAttributes = gMetatileAttributes_%s,\n    .callback = %s,\n};\n"
                       % (name, "TRUE" if kind == "secondary" else "FALSE", name, name, name, name, callback))

    primaries = {name: Tileset(fr, name) for name in sorted(set(pairs.values()))}
    for primary in primaries.values():
        write_tileset("primary", primary.slug, primary.tiles()[:EM_PRIMARY], primary.metatiles[:EM_PRIMARY * 16],
                      primary.attributes[:EM_PRIMARY], primary.palettes, behaviors, primary.image.getpalette())
        declare("primary", primary, EM_PRIMARY)
    for name, primary_name in sorted(pairs.items()):
        primary, secondary = primaries[primary_name], Tileset(fr, name)
        tiles = primary.tiles()[EM_PRIMARY:] + secondary.tiles()
        moved = primary.metatiles[EM_PRIMARY * 16:].ljust((FR_PRIMARY - EM_PRIMARY) * 16, b"\0")
        moved_attributes = primary.attributes[EM_PRIMARY:]
        moved_attributes += (0,) * (FR_PRIMARY - EM_PRIMARY - len(moved_attributes))
        palettes = list(secondary.palettes)
        palettes[EM_PALS:FR_PALS] = primary.palettes[EM_PALS:FR_PALS]
        write_tileset("secondary", secondary.slug, tiles[:TOTAL - EM_PRIMARY], moved + secondary.metatiles,
                      moved_attributes + secondary.attributes, palettes, behaviors, secondary.image.getpalette())
        declare("secondary", secondary, min(len(tiles), TOTAL - EM_PRIMARY))

    note = "// Made by tools/import_kanto/import_kanto.py\n\n"
    write(ROOT + "/src/data/tilesets/kanto_graphics.h", note + "\n".join(graphics))
    write(ROOT + "/src/data/tilesets/kanto_metatiles.h", note + "\n".join(metatiles))
    write(ROOT + "/src/data/tilesets/kanto_headers.h", note + "".join(externs) + "\n" + "\n".join(headers))
    write(layouts_path, json.dumps(layouts, indent=2) + "\n")

    import objects, region_map, tilesets_extra, trainers
    tilesets_extra.main(fr, ROOT)
    objects.main(fr, ROOT)
    trainers.main(fr, ROOT)
    region_map.main(fr, ROOT)


if __name__ == "__main__":
    main()
