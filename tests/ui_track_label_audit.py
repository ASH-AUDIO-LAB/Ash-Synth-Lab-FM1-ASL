#!/usr/bin/env python3
"""Guard the eleven-track UI, LEVELS bank and ENV/black-key synth selector."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCES = (
    "firmware/src/ui_draw.c",
    "firmware/src/ui.c",
    "firmware/src/ui_layer.c",
    "firmware/src/ui_input.c",
)
BAD = (
    "(char)('1' + song.sel)",
    "(char)('1' + trk_index(t))",
    "(char)('1' + ui.confirm_trk)",
    "(char)('1' + k % NTRK)",
)
errors = []
for relative in SOURCES:
    path = ROOT / relative
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        if any(token in line for token in BAD):
            errors.append(f"{relative}:{number}: single-character track number")

# HOME > LEVELS exposes a rolling four-track window, not only tracks 1-4.
ui = (ROOT / "firmware/src/ui.c").read_text(encoding="utf-8")
draw = (ROOT / "firmware/src/ui_draw.c").read_text(encoding="utf-8")
if "return home_levels() ? &trk[(song.sel + k) % NTRK] : TSEL;" not in ui:
    errors.append("HOME LEVELS is not offset from the selected track")
if "uint32_t ti = (uint32_t)(home_trk(c) - trk);" not in draw or "asl_track_color_theme(ti)" not in draw:
    errors.append("HOME LEVELS cards do not follow the selected track and its identity colour")

# ENV + each of the eleven black keys selects one distinct ASH synth engine.
inputs = (ROOT / "firmware/src/ui_input.c").read_text(encoding="utf-8")
seq = (ROOT / "firmware/src/seq.c").read_text(encoding="utf-8")
line = next((line for line in inputs.splitlines() if "ash_engine_key[11]" in line), "")
if not line or "{" not in line or "}" not in line:
    errors.append("eleven-engine black-key map missing")
else:
    engine_ids = [int(v) for v in re.findall(r"\d+", line.split("{", 1)[1].split("}", 1)[0])]
    if engine_ids != [0, 12, 2, 3, 4, 5, 6, 7, 8, 9, 11] or len(set(engine_ids)) != 11:
        errors.append("black-key engine map is not the eleven unique ASH synths")
if "0x54Au >> ((k + 5u) % 12u)" not in seq or sum((0x54A >> ((k + 5) % 12)) & 1 for k in range(27)) != 11:
    errors.append("expected eleven physical black keys")
if "panel.btn[B_ENV]" not in inputs or "key_black(k)" not in inputs or "select_engine(engine)" not in inputs:
    errors.append("ENV + black-key engine selection gesture missing")

if errors:
    print("\n".join(errors), file=sys.stderr)
    raise SystemExit(1)
print("Eleven-track labels, LEVELS navigation, colours and synth-key map: OK.")
