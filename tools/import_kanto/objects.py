"""Characters and other map sprites of FireRed. Used by import_kanto.py.

A map object's graphics id is one byte, and Emerald already uses all of them. So in Kanto the
same numbers stand for FireRed's sprites instead, except the ones in SHARED and the player's.
GetObjectEventGraphicsInfo picks the table with IsPlayerInKanto().
"""

import os
import re
import shutil

PLAYER = re.compile(r"RED_|GREEN_|RS_|LINK_|VAR_|PLAYER")
# Emerald's numbers that the code checks for, and FireRed's sprite for the same thing
SHARED = {"ITEM_BALL": "ITEM_BALL", "CUTTABLE_TREE": "CUT_TREE", "BREAKABLE_ROCK": "ROCK_SMASH_ROCK",
          "PUSHABLE_BOULDER": "PUSHABLE_BOULDER"}
# Emerald's numbers that stay the same in Kanto
KEEP = re.compile(r"BRENDAN|MAY|^BARD$|BERRY_TREE|MOVING_BOX|KECLEON|SS_TIDAL|SS_ANNE|SUBMARINE|TRUCK|CABLE_CAR|BOAT|"
                  r"^RED$|^LEAF$|LATIAS|LATIOS|KYOGRE|GROUDON|RAYQUAZA|DEOXYS|STATUE")
TAGS = ("NPC_BLUE", "NPC_PINK", "NPC_GREEN", "NPC_WHITE")
FIRST_TAG = 0x1140


def main(fr, root):
    read = lambda path: open(fr + "/" + path).read()
    src = "src/data/object_events/object_event_"
    info, pics, graphics = read(src + "graphics_info.h"), read(src + "pic_tables.h"), read(src + "graphics.h")
    pointers = dict(re.findall(r"\[OBJ_EVENT_GFX_(\w+)\]\s*=\s*&gObjectEventGraphicsInfo_(\w+)", read(src + "graphics_info_pointers.h")))
    rules = dict(re.findall(r"^\S*?/(\w+/\w+)\.4bpp: .*\n\t.*?(-mwidth.*)$", read("spritesheet_rules.mk"), re.M))
    names = re.findall(r"#define OBJ_EVENT_GFX_(\w+)\s+\d+", read("include/constants/event_objects.h"))
    emerald = re.findall(r"#define OBJ_EVENT_GFX_(\w+)\s+(\d+)", open(root + "/include/constants/event_objects.h").read())

    wanted = [n for n in names if n in pointers and not PLAYER.match(n) and n not in SHARED.values()]
    free = [int(number) for name, number in emerald if int(number) < 239 and name not in SHARED and not KEEP.search(name)]
    ids = {name: free[i] for i, name in enumerate(wanted)}
    ids.update({name: int(dict(emerald)[key]) for key, name in SHARED.items()})

    used_pics, tags, out_graphics, out_pics, out_info, table, defines = {}, list(TAGS), [], [], [], [], []
    done = set()
    for name, number in sorted(ids.items(), key=lambda item: item[1]):
        struct = pointers[name]
        defines.append("#define OBJ_EVENT_GFX_KANTO_%-28s %d\n" % (name, number))
        table.append("    [OBJ_EVENT_GFX_KANTO_%s] = &sKantoGraphicsInfo_%s,\n" % (name, struct))
        if struct in done:
            continue
        done.add(struct)
        body = re.search(r"gObjectEventGraphicsInfo_%s = \{\n(.*?)\n\};" % struct, info, re.S).group(1)
        images = re.search(r"\.images = (\w+)", body).group(1)
        tag = re.search(r"\.paletteTag = OBJ_EVENT_PAL_TAG_(\w+)", body).group(1)
        if tag not in tags and tag != "NONE":
            tags.append(tag)
        body = re.sub(r"\.paletteTag = OBJ_EVENT_PAL_TAG_(?!NONE)", ".paletteTag = OBJ_EVENT_PAL_TAG_KANTO_", body)
        body = body.replace("gObjectEventSpriteOamTables_", "sOamTables_").replace("sPicTable_", "sKantoPicTable_")
        body = body.replace("sAnimTable_CutTree", "sAnimTable_CuttableTree").replace("sAnimTable_RockSmashRock", "sAnimTable_BreakableRock")
        out_info.append("static const struct ObjectEventGraphicsInfo sKantoGraphicsInfo_%s = {\n%s\n};\n" % (struct, body))
        if images in used_pics:
            continue
        used_pics[images] = True
        rows = re.search(r"%s\[\] = \{\n(.*?)\n\};" % images, pics, re.S).group(1)
        for pic in dict.fromkeys(re.findall(r"gObjectEventPic_(\w+)", rows)):
            if pic in used_pics:
                continue
            used_pics[pic] = True
            path = re.search(r'gObjectEventPic_%s\[\] = INCBIN_\w+\("(.*?)\.4bpp"' % pic, graphics).group(1)
            new = path.replace("object_events/pics/", "object_events/pics/kanto/")
            os.makedirs(os.path.dirname(root + "/" + new), exist_ok=True)
            shutil.copyfile("%s/%s.png" % (fr, path), "%s/%s.png" % (root, new))
            options = rules.get("/".join(path.split("/")[-2:]))
            out_graphics.append('static const u32 sKantoPic_%s[] = INCGFX_U32("%s.png", ".4bpp"%s);\n'
                                % (pic, new, ', "%s"' % options.strip() if options else ""))
        out_pics.append("static const struct SpriteFrameImage sKantoPicTable_%s[] = {\n%s\n};\n"
                        % (images.removeprefix("sPicTable_"), rows.replace("gObjectEventPic_", "sKantoPic_")))

    palettes = dict((tag, pal) for pal, tag in re.findall(
        r"\{gObjectEventPal_(\w+),\s*OBJ_EVENT_PAL_TAG_(\w+)\}", read("src/event_object_movement.c")))
    tags = tags[:4] + [t + "_REFLECTION" for t in TAGS] + tags[4:]
    out_tags, out_table = [], []
    for i, tag in enumerate(tags):
        path = re.search(r'gObjectEventPal_%s\[\] = INCBIN_U16\("(.*?)\.gbapal"' % palettes[tag], graphics).group(1)
        new = path.replace("palettes/", "palettes/kanto/")
        os.makedirs(os.path.dirname(root + "/" + new), exist_ok=True)
        shutil.copyfile("%s/%s.pal" % (fr, path), "%s/%s.pal" % (root, new))
        out_tags.append("#define OBJ_EVENT_PAL_TAG_KANTO_%-22s 0x%X\n" % (tag, FIRST_TAG + i))
        out_graphics.append('static const u16 sKantoPal_%s[] = INCGFX_U16("%s.pal", ".gbapal");\n' % (palettes[tag], new))
        out_table.append("    {sKantoPal_%s, OBJ_EVENT_PAL_TAG_KANTO_%s}, \\\n" % (palettes[tag], tag))

    note = "// Made by tools/import_kanto/import_kanto.py\n\n"
    open(root + "/include/constants/kanto_event_objects.h", "w").write(
        "#ifndef GUARD_CONSTANTS_KANTO_EVENT_OBJECTS_H\n#define GUARD_CONSTANTS_KANTO_EVENT_OBJECTS_H\n\n" + note
        + "// What these numbers stand for on maps in Kanto, in place of Emerald's\n" + "".join(defines) + "\n#endif\n")
    open(root + "/src/data/object_events/kanto_object_events.h", "w").write(
        note + "".join(out_tags) + "\n" + "".join(out_graphics) + "\n#define KANTO_OBJECT_EVENT_PALETTES \\\n" + "".join(out_table)
        + "\n" + "\n".join(out_pics) + "\n" + "\n".join(out_info)
        + "\nstatic const struct ObjectEventGraphicsInfo *const sKantoGraphicsInfoPointers[NUM_OBJ_EVENT_GFX] = {\n" + "".join(table) + "};\n")
