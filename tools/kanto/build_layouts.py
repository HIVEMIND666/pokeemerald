#!/usr/bin/env python3
"""Builds Kanto's map layouts out of Emerald's own map art.

    python3 tools/kanto/build_layouts.py

The places follow FireRed's, but every block comes from an Emerald tileset, so
nothing here reads or copies FireRed's art. Buildings are cut out of Emerald's
maps ("stamps"), and the shores, roads and piers are drawn from simple shapes.

It writes data/layouts/Kanto_*/{map,border}.bin and adds the layouts that are
missing to data/layouts/layouts.json. The .bin files are what the game uses.
Running this again replaces them, so make changes here and not in a map editor.
"""
import collections, json, os, struct

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..'))
LAYOUTS_JSON = 'data/layouts/layouts.json'
layouts = json.load(open(LAYOUTS_JSON))
by_id = {l.get('id'): l for l in layouts['layouts']}


def read_map(name):
    l = by_id['LAYOUT_' + name]
    n = l['width'] * l['height']
    data = struct.unpack('<%dH' % n, open(l['blockdata_filepath'], 'rb').read()[:n * 2])
    return l['width'], data


class Canvas:
    """A map being drawn. A block's collision and elevation are the ones that
    the reference maps use most often for it."""

    def __init__(self, width, height, fill, *references):
        self.w, self.h = width, height
        seen = collections.defaultdict(collections.Counter)
        for name in references:
            for block in read_map(name)[1]:
                seen[block & 1023][block & ~1023] += 1
        self.usual = {m: c.most_common(1)[0][0] for m, c in seen.items()}
        self.cells = {}
        for y in range(height):
            for x in range(width):
                self.put(x, y, fill)

    def put(self, x, y, metatile, solid=None):
        if not (0 <= x < self.w and 0 <= y < self.h):
            return
        attr = self.usual[metatile]
        if solid is not None:
            attr = 0x0400 if solid else 0x3000
        self.cells[x, y] = metatile | attr

    def metatile(self, x, y):
        return self.cells.get((x, y), 0) & 1023

    def stamp(self, source, sx, sy, w, h, x, y):
        width, data = read_map(source)
        for j in range(h):
            for i in range(w):
                if 0 <= x + i < self.w and 0 <= y + j < self.h:
                    self.cells[x + i, y + j] = data[(sy + j) * width + sx + i]

    def row(self, x, y, metatiles, solid=None):
        for i, m in enumerate(metatiles):
            self.put(x + i, y, m, solid)

    def save(self, folder, border):
        path = 'data/layouts/' + folder
        os.makedirs(path, exist_ok=True)
        data = [self.cells[x, y] for y in range(self.h) for x in range(self.w)]
        open(path + '/map.bin', 'wb').write(struct.pack('<%dH' % len(data), *data))
        open(path + '/border.bin', 'wb').write(struct.pack('<4H', *border))


def rect(x0, y0, x1, y1):
    """All cells from x0,y0 up to and including x1,y1."""
    return {(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)}


# Blocks of gTileset_General and gTileset_Slateport
GRASS, GRASS_SHORE_N, WATER = 0x001, 0x002, 0x170
QUAY = 0x202
FLOWERS, BUSH, SIGN = 0x004, 0x243, 0x003
PALMS, PALM_FRONT = 0x0C7, 0x016
FENCE = 0x149


def outdoors(width, height, land, quay, road):
    """Draws water, grass with a rocky shore, stone quays and paved roads."""
    c = Canvas(width, height, WATER, 'SLATEPORT_CITY', 'MAUVILLE_CITY', 'PETALBURG_CITY')
    ground = land | quay

    def clamp(x, y):
        return min(max(x, 0), width - 1), min(max(y, 0), height - 1)

    def on(shape, x, y):  # shapes go on past the edge of the map
        return clamp(x, y) in shape

    for y in range(height):
        for x in range(width):
            n, s, w, e = (on(ground, x + i, y + j) for i, j in ((0, -1), (0, 1), (-1, 0), (1, 0)))
            nw, ne = on(ground, x - 1, y - 1), on(ground, x + 1, y - 1)
            if (x, y) in quay:
                col = 0 if not w else 2 if not e else 1
                line = 0 if not n else 2 if not s else 1
                c.put(x, y, [[0x255, 0x245, 0x24D], [0x234, QUAY, 0x23C], [0x2FE, 0x25D, 0x2FF]][line][col])
            elif (x, y) in land:
                if (x, y) in road:
                    r = lambda i, j: on(road | quay, x + i, y + j)
                    col = 0 if not r(-1, 0) else 2 if not r(1, 0) else 1
                    line = 0 if not r(0, -1) else 2 if not r(0, 1) else 1
                    m = 0x208 + col + line * 8
                    if m == 0x211:  # inside corners
                        m = (0x232 if not r(-1, -1) else 0x233 if not r(1, -1) else
                             0x23A if not r(-1, 1) else 0x23B if not r(1, 1) else m)
                    c.put(x, y, m)
                else:
                    c.put(x, y, GRASS if n else GRASS_SHORE_N)
            elif n:
                c.put(x, y, 0x188 if w else 0x18A if e else 0x189)
            elif w:
                c.put(x, y, 0x190 if nw else 0x179)
            elif e:
                c.put(x, y, 0x192 if ne else 0x178)
            elif nw:
                c.put(x, y, 0x198)
            elif ne:
                c.put(x, y, 0x19A)
    return c


def palms(c, cells):
    """A palm grove. The palms at its south end show their trunks."""
    for x, y in cells:
        c.put(x, y, PALM_FRONT if (x, y + 1) not in cells and y + 1 < c.h else PALMS)


def rocks(c, x, y):
    if all(c.metatile(x + i, y + j) == WATER for i in range(2) for j in range(2)):
        c.row(x, y, (0x150, 0x151))
        c.row(x, y + 1, (0x158, 0x159))


def boat(c, x, y):
    c.stamp('SLATEPORT_CITY', 34, 44, 3, 3, x, y)


SEA = [WATER | 0x1000] * 4


def vermilion_city():
    land = (rect(21, 0, 47, 2) | rect(8, 3, 47, 9) | rect(14, 10, 47, 11) | rect(20, 12, 47, 12)
            | rect(8, 13, 47, 20) | rect(8, 21, 19, 28) | rect(24, 21, 31, 24))
    lawn = rect(25, 29, 33, 34)
    pier = rect(34, 21, 38, 26) | rect(23, 27, 40, 38)
    road = (rect(22, 0, 24, 19) | rect(10, 7, 24, 9) | rect(12, 18, 47, 20) | rect(35, 20, 37, 20))
    c = outdoors(48, 40, land, pier, road)
    # the ferry terminal on its island
    for x, y in lawn:
        c.put(x, y, GRASS)
    c.row(24, 28, [0x2DE] + [0x34C] * 9 + [0x2DD])
    c.row(24, 35, [0x2D6] + [0x33C] * 9 + [0x2D5])
    for y in range(29, 35):
        c.put(24, y, 0x345)
        c.put(34, y, 0x343)
    c.stamp('SLATEPORT_CITY', 25, 7, 7, 6, 26, 29)
    for y in range(32, 35):
        c.put(25, y, BUSH)
        c.put(33, y, BUSH)
    # houses, with their doors where FireRed has them
    c.stamp('SLATEPORT_CITY', 4, 16, 4, 4, 8, 3)
    c.stamp('SLATEPORT_CITY', 18, 16, 4, 4, 14, 3)
    c.stamp('SLATEPORT_CITY', 4, 16, 4, 4, 18, 14)
    c.stamp('SLATEPORT_CITY', 4, 16, 4, 4, 27, 21)
    c.stamp('SLATEPORT_CITY', 2, 22, 5, 5, 10, 13)
    c.stamp('SLATEPORT_CITY', 12, 23, 4, 4, 28, 14)
    c.stamp('MAUVILLE_CITY', 5, 1, 6, 5, 11, 21)
    # the gate to Route 6
    c.stamp('SLATEPORT_CITY', 16, 7, 5, 2, 21, 0)
    c.put(21, 2, 0x263)
    c.put(25, 2, 0x264)
    # groves in the north east
    palms(c, rect(26, 0, 47, 4) | rect(42, 5, 47, 14))
    # the building site
    for y in range(8, 15):
        for x in range(32, 39):
            col = 0 if x == 32 else 2 if x == 38 else 1
            line = 0 if y == 8 else 2 if y == 14 else 1
            c.put(x, y, (0x118, 0x120, 0x128)[line] + col, solid=False)
    # fences and hedges
    c.row(8, 24, [FENCE] * 3)
    c.put(18, 24, FENCE)
    c.put(17, 23, 0x130)
    c.put(17, 24, 0x131)
    c.row(32, 16, [BUSH] * 10)
    c.row(42, 16, [FENCE] * 6)
    for x, y in ((33, 6), (9, 17), (34, 17), (45, 17)):
        c.put(x, y, SIGN)
    for x, y in ((12, 5), (13, 5), (26, 7), (26, 9), (26, 11), (26, 13), (20, 5), (20, 7 - 1),
                 (22, 17), (26, 17), (17, 26), (11, 27), (12, 27), (15, 27), (16, 27), (25, 22), (25, 24)):
        if c.metatile(x, y) == GRASS:
            c.put(x, y, FLOWERS)
    for x, y in ((5, 1), (3, 4), (1, 8), (4, 13), (1, 17), (5, 20), (2, 24), (5, 29), (8, 32), (12, 34),
                 (16, 33), (19, 36), (44, 36), (43, 31), (17, 0)):
        rocks(c, x, y)
    boat(c, 42, 24)
    boat(c, 18, 30)
    c.save('Kanto_VermilionCity', SEA)


def route6():
    """Only scenery: the way to Saffron City is closed."""
    c = outdoors(48, 20, rect(21, 0, 47, 19), set(), rect(22, 0, 24, 19))
    palms(c, rect(26, 0, 47, 19))
    for y in range(20):
        c.put(21, y, 0x142)
    for x, y in ((16, 3), (12, 9), (6, 14), (17, 15)):
        rocks(c, x, y)
    c.save('Kanto_Route6', SEA)


def route11():
    """Only scenery: a sleeping Pokémon blocks the way to Route 12."""
    c = outdoors(30, 40, rect(0, 0, 29, 20), set(), rect(0, 18, 29, 20))
    palms(c, rect(0, 0, 29, 14))
    c.row(0, 16, [FENCE] * 30)
    for x, y in ((6, 25), (15, 28), (22, 24), (11, 34)):
        rocks(c, x, y)
    c.save('Kanto_Route11', SEA)


TRASH_CAN = 0x275  # in gTileset_MauvilleGym


def vermilion_gym():
    """Mauville's Gym, laid out like Vermilion's: rows of trash cans, then two
    electric barriers on the way to the Leader."""
    c = Canvas(10, 22, 0x20A, 'MAUVILLE_CITY_GYM')
    c.usual[TRASH_CAN] = 0x3400
    c.usual.update({m: 0x3400 for m in (0x222, 0x223, 0x22A, 0x22B, 0x24E, 0x218)})
    c.stamp('MAUVILLE_CITY_GYM', 0, 0, 10, 6, 0, 0)
    for y in (6, 7):
        c.row(0, y, (0x001, 0x001, 0x20D, 0x246, 0x20A, 0x20A, 0x247, 0x20F, 0x001, 0x001))
    c.row(0, 8, (0x213, 0x213, 0x215, 0x246, 0x20A, 0x20A, 0x247, 0x217, 0x213, 0x213))
    c.row(0, 9, (0x20E, 0x20E, 0x21D, 0x246, 0x20A, 0x20A, 0x247, 0x21F, 0x20E, 0x20E))
    c.row(0, 10, (0x24F, 0x202, 0x202, 0x24E, 0x20A, 0x20A, 0x218, 0x24F, 0x202, 0x202))
    c.row(4, 6, (0x220, 0x221), solid=True)
    c.row(4, 7, (0x228, 0x229), solid=True)
    c.row(4, 8, (0x222, 0x223), solid=True)
    c.row(4, 9, (0x22A, 0x22B), solid=True)
    for y in (12, 14, 16):
        for x in (1, 3, 6, 8):
            c.put(x, y, TRASH_CAN)
    c.stamp('MAUVILLE_CITY_GYM', 0, 17, 10, 4, 0, 18)
    border = open(by_id['LAYOUT_MAUVILLE_CITY_GYM']['border_filepath'], 'rb').read()
    c.save('Kanto_VermilionCity_Gym', struct.unpack('<4H', border[:8]))


NEW = [
    ('VermilionCity', 'VERMILION_CITY', 48, 40, 'General', 'Slateport', vermilion_city),
    ('Route6', 'ROUTE6', 48, 20, 'General', 'Slateport', route6),
    ('Route11', 'ROUTE11', 30, 40, 'General', 'Slateport', route11),
    ('VermilionCity_Gym', 'VERMILION_CITY_GYM', 10, 22, 'Building', 'MauvilleGym', vermilion_gym),
]

for name, const, w, h, primary, secondary, draw in NEW:
    draw()
    if 'LAYOUT_KANTO_' + const not in by_id:
        layouts['layouts'].append({
            'id': 'LAYOUT_KANTO_' + const,
            'name': 'Kanto_%s_Layout' % name,
            'width': w,
            'height': h,
            'primary_tileset': 'gTileset_' + primary,
            'secondary_tileset': 'gTileset_' + secondary,
            'border_filepath': 'data/layouts/Kanto_%s/border.bin' % name,
            'blockdata_filepath': 'data/layouts/Kanto_%s/map.bin' % name,
        })
json.dump(layouts, open(LAYOUTS_JSON, 'w'), indent=2)
open(LAYOUTS_JSON, 'a').write('\n')
