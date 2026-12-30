"""Animated tiles and doors of FireRed's tilesets. Used by import_kanto.py."""

import os
import re
import shutil


def animations(fr, root):
    source = open(fr + "/src/tileset_anims.c").read()
    out = ["// Made by tools/import_kanto/import_kanto.py. Included by src/tileset_anims.c.\n"]
    slug = lambda name: re.sub(r"(?<=[a-z])(?=[A-Z])", "_", name).lower()
    for name in re.findall(r"^void InitTilesetAnim_(\w+)\(void\)", source, re.M):
        kind = "primary" if name == "General" else "secondary"
        if not os.path.exists(root + "/data/tilesets/%s/kanto_%s/anim" % (kind, slug(name))):
            continue
        parts = re.findall(r"^static const u16 sTilesetAnims_%s_\w+\[\] = .*?;" % name, source, re.M)
        parts += re.findall(r"^static const u16 \*const sTilesetAnims_%s_\w+\[\] = \{.*?\};" % name, source, re.M | re.S)
        parts += re.findall(r"^static void (?:QueueAnimTiles|TilesetAnim)_%s(?:_\w+)?\(u16 timer\)\n\{.*?^\}" % name, source, re.M | re.S)
        parts += re.findall(r"^void InitTilesetAnim_%s\(void\)\n\{.*?^\}" % name, source, re.M | re.S)
        text = "\n\n".join(parts)
        text = re.sub(r"(sTilesetAnims|QueueAnimTiles|TilesetAnim|InitTilesetAnim)_" + name, r"\1_Kanto" + name, text)
        text = re.sub(r'INCBIN_U16\("data/tilesets/(\w+)/(.*?)\.4bpp"\)', r'INCGFX_U16("data/tilesets/\1/kanto_\2.png", ".4bpp")', text)
        out.append(text + "\n")
    open(root + "/src/data/tilesets/kanto_anims.h", "w").write("\n".join(out))


def doors(fr, root):
    source = open(fr + "/src/field_door.c").read()
    labels = dict(re.findall(r"#define (METATILE_\w+)\s+(0x\w+)", open(fr + "/include/constants/metatile_labels.h").read()))
    folder = root + "/graphics/door_anims/kanto"
    os.makedirs(folder, exist_ok=True)
    data, table = [], []
    for label, sound, tiles, palettes in re.findall(
            r"\{(METATILE_\w+),\s*(\w+),\s*DOOR_SIZE_1x1, sDoorAnimTiles_(\w+), sDoorAnimPalettes_(\w+)\}", source):
        path = re.search(r'sDoorAnimTiles_%s\[\] = INCBIN_U8\("(.*?)\.4bpp"' % tiles, source).group(1)
        shutil.copyfile("%s/%s.png" % (fr, path), "%s/%s.png" % (folder, os.path.basename(path)))
        numbers = re.search(r"sDoorAnimPalettes_%s\[\] = (\{.*?\})" % palettes, source).group(1)
        data.append('static const u8 sDoorAnimTiles_Kanto%s[] = INCGFX_U8("graphics/door_anims/kanto/%s.png", ".4bpp");\n'
                    "static const u8 sDoorAnimPalettes_Kanto%s[] = %s;\n" % (tiles, os.path.basename(path), palettes, numbers))
        table.append("    {%s, %s, 1, sDoorAnimTiles_Kanto%s, sDoorAnimPalettes_Kanto%s}, // %s\n"
                     % (labels[label], sound, tiles, palettes, label))
    open(root + "/src/data/kanto_doors.h", "w").write(
        "// Made by tools/import_kanto/import_kanto.py. Included by src/field_door.c.\n\n" + "".join(data)
        + "\nstatic const struct DoorGraphics sKantoDoorAnimGraphicsTable[] =\n{\n" + "".join(table) + "    {}\n};\n")


def main(fr, root):
    animations(fr, root)
    doors(fr, root)
