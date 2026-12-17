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
