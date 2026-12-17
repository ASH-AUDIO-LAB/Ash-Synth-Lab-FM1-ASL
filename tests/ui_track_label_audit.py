#!/usr/bin/env python3
"""Guard the 11-part UI against single-character track-number rendering."""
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
# These forms silently turn tracks 10/11 into punctuation instead of 10/11.
BAD = re.compile(
    r"\\(\\s*char\\s*\\)\\s*\\(\\s*'1'\\s*\\+\\s*"
    r"(?:song\\.sel|trk_index\\(t\\)|ui\\.confirm_trk|k\\s*%\\s*NTRK)"
)
errors = []
for relative in SOURCES:
    path = ROOT / relative
    source = path.read_text(encoding="utf-8")
    match = BAD.search(source)
    if match:
        line = source.count("\\n", 0, match.start()) + 1
        errors.append(f"{relative}:{line}: single-character track number")
if errors:
    print("\\n".join(errors), file=sys.stderr)
    raise SystemExit(1)
print("UI track labels: two-digit track numbers are not truncated.")
