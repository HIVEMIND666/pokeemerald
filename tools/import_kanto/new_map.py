#!/usr/bin/env python3
"""Makes data/maps for maps of FireRed that aren't in this game yet.

usage: python3 tools/import_kanto/new_map.py PATH_TO_POKEFIRERED MAP...

This is only a start: the events, scripts and texts are FireRed's, with the names changed to
this game's. It leaves existing maps alone. Afterwards add the maps to maps.txt, map_groups.json and
event_scripts.s, and go through the scripts by hand. Doors to maps that aren't in maps.txt
lead back to themselves, so block the way there.
"""

import glob
import json
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
COMMON = {"EventScript_PkmnCenterNurse": "Common_EventScript_PkmnCenterNurse", "EventScript_BagIsFull": "Common_EventScript_ShowBagIsFull",
          "Text_MayIHelpYou": "gText_HowMayIServeYou", "Text_PleaseComeAgain": "gText_PleaseComeAgain"}


def main():
    fr, names = sys.argv[1], sys.argv[2:]
    read = lambda path: open(path).read()
    here = os.path.dirname(os.path.abspath(__file__))
    maps = [l.split()[0] for l in read(here + "/maps.txt").splitlines() if l and l[0] != "#"]
    ids = {json.loads(read("%s/data/maps/%s/map.json" % (fr, m)))["id"] for m in maps}
    songs = set(re.findall(r"#define (MUS_\w+)", read(ROOT + "/include/constants/songs.h")))
    common = "".join(read(f) for f in sorted(glob.glob(fr + "/data/scripts/*.inc") + glob.glob(fr + "/data/text/*.inc")))
    blocks = {m.group(1): m.group(0) for m in re.finditer(r"^(\w+)::?\n.*?(?=^\w+::?\n|\Z)", common, re.M | re.S)}

    def song(match):
        return match.group(0) if "MUS_RG_" + match.group(1) not in songs else "MUS_RG_" + match.group(1)

    def rename(text):
        text = re.sub(r"\bOBJ_EVENT_GFX_(?!VAR_|KANTO_)", "OBJ_EVENT_GFX_KANTO_", text)
        text = re.sub(r"\bMUS_(\w+)", song, text)
        text = re.sub(r"\bFLAG_(?!TEMP_|SYS_|KANTO_)", "FLAG_KANTO_", text)
        text = re.sub(r"\bVAR_MAP_SCENE_", "VAR_KANTO_", text)
        return text

    for name in names:
        out = ROOT + "/data/maps/" + name
        if os.path.exists(out):
            print(name, "exists")
            continue
        source = json.loads(read("%s/data/maps/%s/map.json" % (fr, name)))
        new = {}
        for key, value in source.items():
            if key == "floor_number":
                continue
            if key == "layout":
                value = value.replace("LAYOUT_", "LAYOUT_KANTO_")
            if key == "connections" and value:
                value = [c for c in value if c["map"] in ids]
            new[key] = value
        new["connections"] = new.get("connections") or None
        for i, warp in enumerate(new["warp_events"]):
            if warp["dest_map"] not in ids and warp["dest_map"] != "MAP_DYNAMIC":
                print("%s: warp %d at %d,%d to %s is closed" % (name, i, warp["x"], warp["y"], warp["dest_map"]))
                warp["dest_map"], warp["dest_warp_id"] = new["id"], str(i)
        for event in new["bg_events"]:
            for key in ("quantity", "underfoot"):
                event.pop(key, None)
        scripts = "".join(read(f) for f in ("%s/data/maps/%s/%s.inc" % (fr, name, part) for part in ("scripts", "text")) if os.path.exists(f))
        wanted = {e.get("script") for kind in ("object_events", "coord_events", "bg_events") for e in new[kind]}
        while True:  # what the map uses from the shared files
            defined = set(re.findall(r"^(\w+)::?", scripts, re.M))
            wanted |= set(re.findall(r"\b(%s_\w+)" % name, scripts))
            missing = [w for w in sorted(w for w in wanted if w) if w not in defined and w in blocks and w.startswith(name + "_")]
            if not missing:
                break
            scripts += "\n" + "\n".join(blocks[w].rstrip() + "\n" for w in missing)
        # rematches, the Fame Checker, the quest log and FireRed's text colors aren't in this game
        scripts = re.sub(r"\tspecialvar VAR_RESULT, ShouldTryRematchBattle\n\tgoto_if_eq VAR_RESULT, TRUE, \w+\n", "", scripts)
        scripts = re.sub(r"^\w+Rematch::\n.*?\tend\n\n?", "", scripts, flags=re.M | re.S)
        scripts = re.sub(r"^\w+_Text_\w+Rematch\w*::\n(?:\t\.string .*\n)+\n?", "", scripts, flags=re.M)
        scripts = re.sub(r"^\t(?:famechecker|textcolor|goto_if_questlog|signmsg|normalmsg|setworldmapflag|special QuestLog|"
                         r"call EventScript_RestorePrevTextColor).*\n", "", scripts, flags=re.M)
        scripts = re.sub(r"^\tgiveitem_msg \w+, (\w+), 1.*", r"\tgiveitem \1", scripts, flags=re.M)
        scripts = re.sub(r"\bTRAINER_(?!KANTO_)", "TRAINER_KANTO_", scripts)
        scripts = re.sub(r"^(\tmsgbox \w+)$", r"\1, MSGBOX_DEFAULT", scripts, flags=re.M)
        scripts = re.sub(r"\b(%s)\b" % "|".join(COMMON), lambda m: COMMON[m.group(1)], scripts)
        os.makedirs(out)
        open(out + "/map.json", "w").write(rename(json.dumps(new, indent=2, ensure_ascii=False)) + "\n")
        open(out + "/scripts.inc", "w").write(rename(scripts))


if __name__ == "__main__":
    main()
