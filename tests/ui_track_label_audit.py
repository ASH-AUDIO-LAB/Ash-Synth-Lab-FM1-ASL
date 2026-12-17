#!/usr/bin/env python3
"""Guard the 11-part UI against single-character track-number rendering."""
from pathlib import Path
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
if errors:
    print("\n".join(errors), file=sys.stderr)
    raise SystemExit(1)
print("UI track labels: two-digit track numbers are not truncated.")

# HOME > LEVELS must expose a rolling four-track window, not strand the
# controls on tracks 1-4. The cards use the same track identity colours.
ui = (ROOT / "firmware/src/ui.c").read_text(encoding="utf-8")
draw = (ROOT / "firmware/src/ui_draw.c").read_text(encoding="utf-8")
if "return home_levels() ? &trk[(song.sel + k) % NTRK] : TSEL;" not in ui:
    errors.append("firmware/src/ui.c: HOME LEVELS is not offset from the selected track")
if "uint32_t ti = (uint32_t)(home_trk(c) - trk);" not in draw or "asl_track_color_theme(ti)" not in draw:
    errors.append("firmware/src/ui_draw.c: HOME LEVELS cards do not follow track identity")

# ENV + each of the eleven black keys selects one distinct ASH synth engine.
import re
inputs = (ROOT / "firmware/src/ui_input.c").read_text(encoding="utf-8")
seq = (ROOT / "firmware/src/seq.c").read_text(encoding="utf-8")
mapping = re.search(r"ash_engine_key\\[11\\]\\s*=\\s*\\{([^}]*)\\}", inputs)
if not mapping:
    errors.append("firmware/src/ui_input.c: eleven-engine black-key map missing")
else:
    engine_ids = [int(v) for v in re.findall(r"\\d+", mapping.group(1))]
    if engine_ids != [0, 12, 2, 3, 4, 5, 6, 7, 8, 9, 11] or len(set(engine_ids)) != 11:
        errors.append("firmware/src/ui_input.c: black-key engine map is not the eleven unique ASH synths")
mask = re.search(r"0x([0-9A-Fa-f]+)u\\s*>>\\s*\\(\\(k \\+ 5u\\) % 12u\\)", seq)
if not mask or sum((int(mask.group(1), 16) >> ((k + 5) % 12)) & 1 for k in range(27)) != 11:
    errors.append("firmware/src/seq.c: expected eleven physical black keys")
if "panel.btn[B_ENV]" not in inputs or "key_black(k)" not in inputs or "select_engine(engine)" not in inputs:
    errors.append("firmware/src/ui_input.c: ENV + black-key engine selection gesture missing")
