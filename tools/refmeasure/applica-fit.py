#!/usr/bin/env python3
# FCP NASTRO - scrive in engine/src/Machines.cpp i valori tarati da fit.py (misure/fit/<chiave>.json).
#   python3 -I tools/refmeasure/applica-fit.py [chiave ...]
# La compressione dinamica del nastro (tComp) va a 0: le misure non la mostrano e la taratura la tiene spenta.
# Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
import json, os, re, sys
H = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
COLS = ["ips", "hard", "jaAlpha", "jaK", "jaC", "hSat", "h2", "h2Hz", "emphUs", "bumpHz", "bumpDb", "bumpQ", "dipDb", "lfCutHz", "lfCutQ",
        "hfHz", "hfQ", "hfShelfDb", "hissDb", "hissTilt", "wowPct", "wowHz", "flutterPct", "flutterHz", "tapeComp", "inSat"]
ROUND = {"hfHz": 0, "h2Hz": 0, "bumpHz": 1, "lfCutHz": 1, "emphUs": 1}
p = os.path.join(H, "engine", "src", "Machines.cpp")
src = open(p, encoding="utf-8").read()
keys = sys.argv[1:] or [f[:-5] for f in sorted(os.listdir(os.path.join(H, "misure", "fit"))) if f.endswith(".json")]
for k in keys:
    r = json.load(open(os.path.join(H, "misure", "fit", k + ".json")))
    vals = dict(r["fr"], **r["nl"], tapeComp=0.0)
    m = re.search(r'(\{"[^\n]*?",\s*"' + re.escape(k) + r'",)([^\n]*)\},', src)
    if not m:
        sys.exit("macchina non trovata: " + k)
    nums = [x.strip() for x in m.group(2).split(",")]
    assert len(nums) == len(COLS), (k, len(nums))
    for i, c in enumerate(COLS):
        if c in vals:
            v = vals[c]
            nd = ROUND.get(c, 4 if abs(v) < 1 else 3)
            nums[i] = (f"{v:.{nd}f}" if nd else f"{v:.0f}") if not (c.endswith("Db") and v > 0) else f"+{v:.{nd}f}"
    src = src[:m.start(2)] + " " + ", ".join(nums) + src[m.end(2):]
    print(k, "aggiornata da", r["ref"])
open(p, "w", encoding="utf-8").write(src)
