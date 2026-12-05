#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Static guard for ASH's fixed preset banks; this is not an audio audition."""
from pathlib import Path
import re
import sys

EXPECTED = {
    "ASH_ANALOG_PRESETS": 20, "ASH_TRIO_PRESETS": 10,
    "ASH_PHASE_PRESETS": 10, "ASH_LOFI_PRESETS": 10,
    "ASH_WHEEL_PRESETS": 10, "ASH_NOISE_PRESETS": 10,
    "ASH_VOICE_PRESETS": 9, "ASH_PHYS_PRESETS": 14,
    "ASH_FM6_PRESETS": 16, "ASH_GRAIN_PRESETS": 8,
}
ARRAY = re.compile(r"static const preset_t\s+(\w+)\[\]\s*=\s*\{([\s\S]*?)\n\};")
ENTRY = re.compile(
    r'^\s*\{"([^"]+)",\s*\{([^}]*)\},\s*\{([^}]*)\},\s*(-?\d+),'
    r'\s*(\d+),\s*FX\(([^)]*)\),\s*PAT\((\d+)\)\},?\s*$'
)


def split(value):
    return tuple(part.strip() for part in value.split(","))


def numbers(value):
    return tuple(int(part) for part in split(value))


def main():
    source = Path("firmware/src/engines.c").read_text(encoding="utf-8")
    found, errors = {}, []
    for match in ARRAY.finditer(source):
        bank, body = match.groups()
        if bank not in EXPECTED:
            continue
        entries = []
        for line in body.splitlines():
            if not re.match(r'^\s*\{"', line):
                continue
            item = ENTRY.match(line)
            if not item:
                errors.append(f"{bank}: unparsed preset initializer: {line.strip()}")
                continue
            label, params, env, transpose, mono, fx, pattern = item.groups()
            entries.append((label, split(params), numbers(env), int(transpose),
                            int(mono), numbers(fx), int(pattern)))
        found[bank] = entries

    for bank, count in EXPECTED.items():
        entries = found.get(bank)
        if entries is None:
            errors.append(f"{bank}: bank missing")
            continue
        if len(entries) != count:
            errors.append(f"{bank}: expected {count} presets, found {len(entries)}")
        names = [e[0] for e in entries]
        params = [e[1] for e in entries]
        if len(set(names)) != len(names):
            errors.append(f"{bank}: duplicate preset name")
        if len(set(params)) != len(params):
            errors.append(f"{bank}: duplicate engine parameter vector")
        for name, _, env, _, mono, fx, pattern in entries:
            if len(env) != 4 or any(v < 0 or v > 127 for v in env):
                errors.append(f"{bank}/{name}: ADSR must be four values in 0..127")
            if len(fx) != 4 or any(v < 0 or v > 127 for v in fx):
                errors.append(f"{bank}/{name}: FX sends must be four values in 0..127")
            if mono not in (0, 1):
                errors.append(f"{bank}/{name}: voice mode flag must be 0 or 1")
            if not 0 <= pattern <= 15:
                errors.append(f"{bank}/{name}: phrase index outside 0..15")
        print(f"{bank}: {len(entries)} presets, {len(set(params))} unique engine vectors, "
              f"{len(set(e[5] for e in entries))} FX profiles, "
              f"{len(set(e[6] for e in entries))} phrase suggestions")

    if errors:
        print("ASH SOUND AUDIT FAILED:", file=sys.stderr)
        for error in errors:
            print(" - " + error, file=sys.stderr)
        return 1
    print("ASH fixed-bank static audit passed. SAMPLE is data-driven and covered by sample/runtime tests.")
    print("Distinct parameters do not prove sound quality; hardware audition remains required.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
