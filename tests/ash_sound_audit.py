#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Static guard for ASH's fixed preset banks; this is not an audio audition."""
from pathlib import Path
import re
import sys

EXPECTED = {
    "ASH_ANALOG_PRESETS": 21, "ASH_TRIO_PRESETS": 11,
    "ASH_PHASE_PRESETS": 11, "ASH_LOFI_PRESETS": 11,
    "ASH_WHEEL_PRESETS": 11, "ASH_NOISE_PRESETS": 11,
    "ASH_VOICE_PRESETS": 10, "ASH_PHYS_PRESETS": 15,
    "ASH_FM6_PRESETS": 17, "ASH_GRAIN_PRESETS": 9,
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

    # Preset parameter vectors must match the engine's editable control schema.
    # Otherwise a bank can load shifted/truncated values even while all values are in range.
    for bank, entries in found.items():
        engine = bank.replace("_PRESETS", "")
        descriptor = re.search(
            rf"static const engine_t {engine}\s*=\s*\{{([\s\S]*?)\n\}};",
            source,
        )
        if descriptor is None:
            continue
        edit = re.search(
            r"\.edit\s*=\s*\{([\s\S]*?)\n\s*\},\s*\.presets",
            descriptor.group(1),
        )
        if edit is None:
            errors.append(f"{engine}: editable control schema missing before preset table")
            continue
        field_bounds = re.findall(
            r'^\s*\{"[^"]+",\s*(\w+),\s*(-?\d+),\s*(-?\d+|[A-Z_]\w*(?:\s*[+-]\s*[A-Z_0-9]+)*)',
            edit.group(1),
            re.M,
        )
        control_count = len(field_bounds)
        if control_count != len(re.findall(r"^\s*\{", edit.group(1), re.M)):
            errors.append(f"{engine}: could not read every editable control's numeric bounds")
        for name, params, *_ in entries:
            if len(params) != control_count:
                errors.append(
                    f"{bank}/{name}: {len(params)} preset values for {control_count} engine controls"
                )
            for index, value in enumerate(params[:control_count]):
                try:
                    number = int(value)
                    field_type, lower_text, upper_text = field_bounds[index]
                    lower = int(lower_text)
                    upper = int(upper_text) if re.fullmatch(r"-?\d+", upper_text) else None
                    if number < lower or (upper is not None and number > upper):
                        errors.append(
                            f"{bank}/{name}: control {index} value {number} outside "
                            f"{lower}..{upper if upper is not None else 'dynamic'}"
                        )
                except ValueError:
                    # Some enum presets intentionally store symbolic constants (e.g. NZ_DUST,
                    # PM_MODAL) rather than numeric enum ordinals.
                    if index >= control_count or field_bounds[index][0] != "F_ENUM" or not re.fullmatch(r"[A-Z][A-Z0-9_]*", value):
                        errors.append(f"{bank}/{name}: invalid value for control {index}")
                except IndexError:
                    errors.append(f"{bank}/{name}: missing control bounds for {index}")
            if not name.strip():
                errors.append(f"{bank}: empty preset name")

    # A bank can be perfectly formed yet remain unreachable if its engine descriptor
    # is accidentally omitted from the persisted engine-index table. Guard both links.
    for bank in EXPECTED:
        engine = bank.replace("_PRESETS", "")
        descriptor = re.search(
            rf"static const engine_t {engine}\s*=\s*\{{([\s\S]*?)\n\}};",
            source,
        )
        if descriptor is None:
            errors.append(f"{engine}: engine descriptor missing")
            continue
        body = descriptor.group(1)
        if not re.search(rf"\.presets\s*=\s*{bank}\b", body):
            errors.append(f"{engine}: descriptor does not reference {bank}")
        if not re.search(rf"\.npresets\s*=\s*NELEM\({bank}\)", body):
            errors.append(f"{engine}: preset count is not tied to NELEM({bank})")

    registry = re.search(
        r"static const engine_t \*const ENGINES\[NENGINES\]\s*=\s*\{([\s\S]*?)\n\};",
        source,
    )
    if registry is None:
        errors.append("engine registry ENGINES[NENGINES] missing")
    else:
        registry_body = registry.group(1)
        for bank in EXPECTED:
            engine = bank.replace("_PRESETS", "")
            refs = re.findall(rf"\b&{engine}\b", registry_body)
            if len(refs) != 1:
                errors.append(f"{engine}: expected exactly one engine registry entry, found {len(refs)}")
        sample_refs = re.findall(r"\b&ENG_SAMPLE\b", registry_body)
        if len(sample_refs) != 1:
            errors.append(f"ENG_SAMPLE: expected exactly one registry entry, found {len(sample_refs)}")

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
