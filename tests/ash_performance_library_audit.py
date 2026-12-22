#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Ensure curated ASH performance libraries only reference real factory patches."""
from pathlib import Path
import re
import sys

catalog = Path("docs/ASH_SOUND_LIBRARY_CATALOG.md").read_text(encoding="utf-8")
recipes = Path("docs/ASH_PERFORMANCE_LIBRARY_RECIPES.md").read_text(encoding="utf-8")
sections = re.findall(r"^## Library (\d{2}) — (.+)$", recipes, re.M)
errors = []
if len(sections) != 12 or [n for n, _ in sections] != [f"{i:02d}" for i in range(1, 13)]:
    errors.append(f"expected 12 ordered performance libraries, found {len(sections)}")
refs = 0
for line in recipes.splitlines():
    if not line.startswith("- ") or ": " not in line:
        continue
    engine, names = line[2:].split(": ", 1)
    if engine not in {"ANALOG", "TRIO", "PHASE", "LOFI", "WHEEL", "NOISE",
                      "VOICE", "PHYS", "FM6", "GRAIN"}:
        continue
    for name in (x.strip() for x in names.split(",")):
        refs += 1
        if not name or name not in catalog:
            errors.append(f"{engine}: patch reference is not present in factory catalog: {name!r}")
if refs < 80:
    errors.append(f"expected at least 80 curated factory-patch references, found {refs}")
for required in ("SAMPLE profiles (19)", "Drum programming palette", "Build and verification contract"):
    if required not in recipes:
        errors.append(f"missing library section: {required}")
if errors:
    print("ASH PERFORMANCE LIBRARY AUDIT FAILED:", file=sys.stderr)
    for e in errors:
        print(" - " + e, file=sys.stderr)
    raise SystemExit(1)
print(f"ASH performance libraries: {len(sections)} collections, {refs} factory-patch references verified")
