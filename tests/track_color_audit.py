#!/usr/bin/env python3
"""Verify the eleven audio tracks have eleven distinct identity colours."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "firmware/src/track_colors.h").read_text(encoding="utf-8")
marker = "ASL_TRACK_COLOR_RGB565[ASL_TRACK_COUNT] ="
if marker not in source:
    print("track colour table not found", file=sys.stderr)
    raise SystemExit(1)
table = source.split(marker, 1)[1].split("};", 1)[0]
colours = re.findall(r"0x[0-9A-Fa-f]{4}u", table)
if len(colours) != 11 or len(set(colours)) != 11:
    print(f"expected 11 distinct RGB565 colours, found {len(colours)} entries / {len(set(colours))} unique", file=sys.stderr)
    raise SystemExit(1)
print("Track identity palette: 11 distinct RGB565 colours.")
