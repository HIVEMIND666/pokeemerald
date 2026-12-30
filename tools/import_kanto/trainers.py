"""Trainers of FireRed: portraits, classes and teams. Used by import_kanto.py.

trainers.txt says which ones, and maps.txt about what level they have on each map: they are
met later in this game than in FireRed. Pokémon that would have evolved by then have.
Teams marked "by hand" are in src/data/trainers.h and trainer_parties.h instead.
"""

import os
import re
import shutil

FIRST_ID, FIRST_PIC, FIRST_CLASS = 864, 93, 0x42

# Pokémon that neither game has in the wild also turn up on teams: trainer, position, species.
TEAM_CHANGES = [("PICNICKER_ISABELLE", 2, "FARFETCHD"), ("LASS_HALEY", 2, "BAYLEEF"),
                ("YOUNGSTER_JOEY", 1, "QUILAVA"), ("HIKER_NOB", 1, "SUDOWOODO"), ("CAMPER_FLINT", 0, "CROCONAW")]


def main(fr, root):
    read = lambda path: open(fr + "/" + path).read()
    here = root + "/tools/import_kanto/"
    lines = lambda path: [l.split(None, 1) for l in open(here + path).read().splitlines() if l and l[0] != "#"]
    levels = {name: int(level) for name, level in lines("maps.txt")}
    wanted = [(name, place.strip()) for name, place in lines("trainers.txt")]
    trainers, parties = read("src/data/trainers.h"), read("src/data/trainer_parties.h")
    evolutions = {a: (int(level), b) for a, level, b in re.findall(
        r"\[SPECIES_(\w+)\]\s*= \{\{EVO_LEVEL(?:_\w+)?,\s*(\d+), SPECIES_(\w+)\}", read("src/data/pokemon/evolution.h"))}
    emerald_classes = set(re.findall(r"#define TRAINER_CLASS_(\w+)", open(root + "/include/constants/trainers.h").read()))

    entries, teams = {}, {}
    for name, place in wanted:
        entries[name] = body = re.search(r"\[TRAINER_%s\] = \{\n(.*?)\n    \}," % name, trainers, re.S).group(1)
        party = re.search(r"\.party = \w+\((\w+)\)", body).group(1)
        rows = re.search(r"%s\[\] = \{\n(.*?)\n\};" % party, parties, re.S).group(1)
        teams[name] = [(int(l), s) for l, s in re.findall(r"\.lvl = (\d+),\s*\.species = SPECIES_(\w+)", rows)]
    average = {}
    for place in levels:
        all_levels = [l for name, p in wanted if p == place for l, _ in teams[name]]
        average[place] = sum(all_levels) / max(1, len(all_levels))

    pics, classes, out_trainers, out_parties, defines = [], [], [], [], []
    for i, (name, place) in enumerate(wanted):
        body = entries[name]
        defines.append("#define TRAINER_KANTO_%-28s %d\n" % (name, FIRST_ID + i))
        pic = re.search(r"\.trainerPic = TRAINER_PIC_(\w+)", body).group(1)
        kind = re.search(r"\.trainerClass = TRAINER_CLASS_(\w+)", body).group(1)
        if pic not in pics:
            pics.append(pic)
        if kind not in emerald_classes and kind not in classes:
            classes.append(kind)
        if place == "by hand":
            continue
        struct = "sParty_Kanto_" + "".join(w.capitalize() for w in name.split("_"))
        mons = []
        for level, species in teams[name]:
            level = round(levels[place] + max(-2, min(2, (level - average[place]) / 2)))
            while species in evolutions and evolutions[species][0] <= level:
                species = evolutions[species][1]
            for trainer, position, other in TEAM_CHANGES:
                if (trainer, position) == (name, len(mons)):
                    species = other
            mons.append("    {\n    .iv = 50,\n    .lvl = %d,\n    .species = SPECIES_%s,\n    }" % (level, species))
        out_parties.append("static const struct TrainerMonNoItemDefaultMoves %s[] = {\n%s\n};\n" % (struct, ",\n".join(mons)))
        body = re.sub(r"\.party = .*", ".party = NO_ITEM_DEFAULT_MOVES(%s)," % struct, body)
        body = re.sub(r"\.items = \{.*?\}", ".items = {}", body).replace("TRAINER_PIC_", "TRAINER_PIC_KANTO_")
        out_trainers.append("    [TRAINER_KANTO_%s] =\n    {\n%s\n    },\n" % (name, body))

    graphics, tables, anims = read("src/data/graphics/trainers.h"), read("src/data/trainer_graphics/front_pic_tables.h"), ""
    coords = [c for c in re.findall(r"^    (\{\.size = .*\}),", tables, re.M)]
    numbers = dict(re.findall(r"#define TRAINER_PIC_(\w+)\s+(\d+)", read("include/constants/trainers.h")))
    out = {"graphics": "", "coords": "", "sprites": "", "palettes": "", "anims": "", "defines": ""}
    for i, pic in enumerate(pics):
        symbol = re.search(r"TRAINER_SPRITE\(%s, gTrainerFrontPic_(\w+)" % pic, tables).group(1)
        palette = re.search(r"TRAINER_PAL\(%s, gTrainerPalette_(\w+)" % pic, tables).group(1)
        front = re.search(r'gTrainerFrontPic_%s\[\] = INCBIN_U32\("(.*?)\.4bpp' % symbol, graphics).group(1)
        color = re.search(r'gTrainerPalette_%s\[\] = INCBIN_U32\("(.*?)\.gbapal' % palette, graphics).group(1)
        for folder in ("front_pics", "palettes"):
            os.makedirs(root + "/graphics/trainers/%s/kanto" % folder, exist_ok=True)
        slug = pic.lower()
        shutil.copyfile("%s/%s.png" % (fr, front), "%s/graphics/trainers/front_pics/kanto/%s.png" % (root, slug))
        source = ".pal" if os.path.exists("%s/%s.pal" % (fr, color)) else ".png"
        shutil.copyfile("%s/%s%s" % (fr, color, source), "%s/graphics/trainers/palettes/kanto/%s%s" % (root, slug, source))
        out["defines"] += "#define TRAINER_PIC_KANTO_%-26s %d\n" % (pic, FIRST_PIC + i)
        out["graphics"] += ('static const u32 sKantoTrainerFrontPic_%s[] = INCGFX_U32("graphics/trainers/front_pics/kanto/%s.png", ".4bpp.lz");\n'
                            'static const u32 sKantoTrainerPalette_%s[] = INCGFX_U32("graphics/trainers/palettes/kanto/%s%s", ".gbapal.lz");\n'
                            % (symbol, slug, symbol, slug, source))
        out["coords"] += "    [TRAINER_PIC_KANTO_%s] = %s, \\\n" % (pic, coords[int(numbers[pic])])
        out["sprites"] += "    TRAINER_SPRITE(KANTO_%s, sKantoTrainerFrontPic_%s, TRAINER_PIC_SIZE), \\\n" % (pic, symbol)
        out["palettes"] += "    TRAINER_PAL(KANTO_%s, sKantoTrainerPalette_%s), \\\n" % (pic, symbol)
        out["anims"] += "    [TRAINER_PIC_KANTO_%s] = sAnims_Kanto, \\\n" % pic

    names = dict(re.findall(r"\[TRAINER_CLASS_(\w+)\]\s*= _\(\"(.*?)\"\)", read("src/data/text/trainer_class_names.h")))
    money = dict(re.findall(r"\{TRAINER_CLASS_(\w+), (\d+)\}", read("src/battle_main.c")))
    note = "// Made by tools/import_kanto/import_kanto.py\n\n"
    open(root + "/include/constants/kanto_trainers.h", "w").write(
        "#ifndef GUARD_CONSTANTS_KANTO_TRAINERS_H\n#define GUARD_CONSTANTS_KANTO_TRAINERS_H\n\n" + note
        + "".join(defines) + "\n#define TRAINERS_COUNT %d\n\n" % (FIRST_ID + len(wanted)) + out["defines"] + "\n"
        + "".join("#define TRAINER_CLASS_%-32s 0x%X\n" % (c, FIRST_CLASS + i) for i, c in enumerate(classes)) + "\n#endif\n")
    macro = lambda name, body: "#define %s \\\n%s\n" % (name, body)
    open(root + "/src/data/trainer_graphics/kanto_front_pics.h", "w").write(
        note + out["graphics"] + "\nstatic const union AnimCmd *const sAnims_Kanto[] = {\n    sAnim_GeneralFrame0,\n};\n\n"
        + macro("KANTO_TRAINER_PIC_COORDS", out["coords"]) + macro("KANTO_TRAINER_PIC_SPRITES", out["sprites"])
        + macro("KANTO_TRAINER_PIC_PALETTES", out["palettes"]) + macro("KANTO_TRAINER_PIC_ANIMS", out["anims"]))
    open(root + "/src/data/kanto_trainer_classes.h", "w").write(
        note + macro("KANTO_TRAINER_CLASS_NAMES", "".join('    [TRAINER_CLASS_%s] = _("%s"), \\\n' % (c, names[c]) for c in classes))
        + macro("KANTO_TRAINER_CLASS_MONEY", "".join("    {TRAINER_CLASS_%s, %s}, \\\n" % (c, money.get(c, 5)) for c in classes)))
    open(root + "/src/data/kanto_trainers.h", "w").write(note + "\n".join(out_trainers))
    open(root + "/src/data/kanto_trainer_parties.h", "w").write(note + "\n".join(out_parties))
