#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Static guard for ASH's fixed preset banks; this is not an audio audition."""
from pathlib import Path
import ast
import re
import sys

EXPECTED = {
    "ASH_ANALOG_PRESETS": 24, "ASH_TRIO_PRESETS": 24,
    "ASH_PHASE_PRESETS": 24, "ASH_LOFI_PRESETS": 24,
    "ASH_WHEEL_PRESETS": 24, "ASH_NOISE_PRESETS": 24,
    "ASH_VOICE_PRESETS": 24, "ASH_PHYS_PRESETS": 24,
    "ASH_FM6_PRESETS": 24, "ASH_GRAIN_PRESETS": 24,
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



def audit_sample_generator(source, errors):
    """Validate the data-driven SAMPLE bank independently of the fixed C preset arrays."""
    sets_match = re.search(r"^CC0_SETS\s*=\s*(\[[^\n]*\])", source, re.M)
    profiles_match = re.search(r"^\s*ash\s*=\s*(\[[\s\S]*?^\s*\])", source, re.M)
    if sets_match is None or profiles_match is None:
        errors.append("SAMPLE: generator set list or ASH profile table missing")
        return
    try:
        sample_sets = ast.literal_eval(sets_match.group(1))
        profiles = ast.literal_eval(profiles_match.group(1))
    except (SyntaxError, ValueError) as exc:
        errors.append(f"SAMPLE: generator profile table is not literal data: {exc}")
        return

    if len(profiles) != 19:
        errors.append(f"SAMPLE: expected 19 ASH profiles, found {len(profiles)}")
    names = [entry[0] for entry in profiles if isinstance(entry, tuple) and len(entry) == 7]
    if len(names) != len(profiles):
        errors.append("SAMPLE: every ASH profile must contain exactly seven fields")
        return
    if len(set(names)) != len(names):
        errors.append("SAMPLE: duplicate ASH profile name")

    signatures = set()
    for entry in profiles:
        name, set_index, tune, bits, loop, cut, drive = entry
        if not isinstance(name, str) or not name.strip():
            errors.append("SAMPLE: empty or invalid profile name")
            continue
        if not isinstance(set_index, int) or not 0 <= set_index < len(sample_sets):
            errors.append(f"SAMPLE/{name}: source SET index {set_index!r} is unavailable")
        elif set_index not in (0, 2, 3):
            errors.append(f"SAMPLE/{name}: ASH profiles must use PIANO / FLUTE / SAX source sets, not SET {set_index}")
        if not isinstance(tune, int) or not -24 <= tune <= 24:
            errors.append(f"SAMPLE/{name}: TUNE outside -24..24 semitones")
        for field, value in (("BITS", bits), ("CUT", cut), ("DRV", drive)):
            if not isinstance(value, int) or not 0 <= value <= 127:
                errors.append(f"SAMPLE/{name}: {field} outside 0..127")
        if loop not in (0, 1):
            errors.append(f"SAMPLE/{name}: LOOP must be OFF or ON")
        signature = (set_index, tune, bits, loop, cut, drive)
        if signature in signatures:
            errors.append(f"SAMPLE/{name}: duplicate synthesis parameter profile")
        signatures.add(signature)

    if not re.search(r"SMP_NPRESETS \{browsable_base \+ 19\}", source):
        errors.append("SAMPLE: generated preset count is not tied to the nineteen ASH profiles")
    if len(sample_sets) <= 3 or sample_sets[0][0] != "PIANO" or sample_sets[2][0] != "FLUTE" or sample_sets[3][0] != "SAX":
        errors.append("SAMPLE: ASH profile source indices no longer map to PIANO / FLUTE / SAX")
    print(f"SAMPLE generator: {len(profiles)} ASH profiles, "
          f"{len(signatures)} unique parameter profiles, {len(sample_sets)} source-set slots")



def audit_drum_bank(errors):
    """Validate the original ASH model kits separately from the synth preset arrays."""
    source = Path("firmware/src/eng_drum.c").read_text(encoding="utf-8")
    match = re.search(r"static const preset_t\s+DRUM_PRESETS\[\]\s*=\s*\{([\s\S]*?)\n\};", source)
    if match is None:
        errors.append("DRUM: preset table missing")
        return
    core = Path("firmware/src/core.h").read_text(encoding="utf-8")
    defaults = re.search(r"^#define\s+DRUM_KIT_E\s+\{([^}]*)\}", core, re.M)
    if defaults is None:
        errors.append("DRUM: legacy default kit vector missing")
        return
    default_vector = split(defaults.group(1))
    entries = []
    for line in match.group(1).splitlines():
        if not re.match(r'^\s*\{"', line):
            continue
        normalized = line.split("/*", 1)[0].replace("DRUM_KIT_E", "{" + ", ".join(default_vector) + "}").rstrip()
        item = ENTRY.match(normalized)
        if item is None:
            errors.append(f"DRUM: unparsed preset initializer: {line.strip()}")
            continue
        label, params, env, transpose, mono, fx, pattern = item.groups()
        entries.append((label, split(params), numbers(env), int(transpose),
                        int(mono), numbers(fx), int(pattern)))

    if len(entries) != 18:
        errors.append(f"DRUM: expected 18 presets (4 original + 6 ASH model kits + 8 808/909 profiles), found {len(entries)}")
    names = [entry[0] for entry in entries]
    vectors = [entry[1] for entry in entries]
    expected_names = {"DRUM KIT", "DEEP KIT", "TIGHT KIT", "PERC KIT", "ASH 808", "ASH 909", "ASH TRIBE", "ASH IND", "ASH GROOVE", "ASH MINIMAL", "808 CLASSIC", "808 DEEP", "808 DUB", "808 INDUSTRIAL", "909 CLASSIC", "909 HARD", "909 DRY", "909 HYPNO"}
    if set(names) != expected_names:
        errors.append(f"DRUM: preset names differ from the approved ten-kit set: {sorted(names)}")
    if len(set(names)) != len(names):
        errors.append("DRUM: duplicate preset name")
    if len(set(vectors)) != len(vectors):
        errors.append("DRUM: duplicate kit parameter vector")

    allowed_kits = {"0", "DK_DEEP", "DK_TIGHT", "DK_PERC", "DK_80", "DK_55"}
    for name, params, env, transpose, mono, fx, pattern in entries:
        if len(params) != 8 or params[0] not in allowed_kits:
            errors.append(f"DRUM/{name}: expected an existing model kit and eight engine parameters")
            continue
        try:
            values = [int(value) for value in params[1:]]
        except ValueError:
            errors.append(f"DRUM/{name}: non-numeric parameter outside the model-kit selector")
            continue
        if any(value < 0 or value > 127 for value in values):
            errors.append(f"DRUM/{name}: engine parameter outside 0..127")
        if len(env) != 4 or any(value < 0 or value > 127 for value in env):
            errors.append(f"DRUM/{name}: ADSR must be four values in 0..127")
        if len(fx) != 4 or any(value < 0 or value > 127 for value in fx):
            errors.append(f"DRUM/{name}: FX sends must be four values in 0..127")
        if not -64 <= transpose <= 63 or mono not in (0, 1) or not 0 <= pattern <= 15:
            errors.append(f"DRUM/{name}: invalid transpose, voice mode or phrase index")
    category_source = Path("firmware/src/category.c").read_text(encoding="utf-8")
    category_match = re.search(r'"([D]+)"\s*,\s*/\*\s*18 DRUM', category_source)
    if category_match is None or len(category_match.group(1)) != len(entries):
        actual = len(category_match.group(1)) if category_match else 0
        errors.append(f"DRUM: category map has {actual} entries for {len(entries)} model kits")
    print(f"DRUM: {len(entries)} model kits, {len(set(vectors))} unique parameter vectors")



def audit_fm6_factory(source, errors):
    """Check original FM6 voice definitions and their ten-character device labels."""
    match = re.search(r"^PATCHES = \[([\s\S]*?)^\]\s*$", source, re.M)
    if match is None:
        errors.append("FM6: factory patch table missing")
        return
    names = re.findall(r'^\s*\("([^"]+)",\s*voice\("([^"]+)"', match.group(1), re.M)
    if len(names) != 16:
        errors.append(f"FM6: expected 16 original factory voices, found {len(names)}")
    slot_labels = [slot for slot, _ in names]
    voice_labels = [voice for _, voice in names]
    if len(set(slot_labels)) != len(slot_labels):
        errors.append("FM6: duplicate factory browser slot label")
    if any(not label or len(label) > 10 for label in slot_labels + voice_labels):
        errors.append("FM6: browser and packed voice labels must be non-empty and fit ten characters")
    # The first eight browser labels intentionally abbreviate the longer packed
    # voice names (e.g. BELL -> GLASS BELL); F9..F16 use matching ASH labels.
    if any(slot != voice for slot, voice in names[8:]):
        errors.append("FM6: ASH factory labels F9..F16 must match their packed voice names")
    print(f"FM6 factory: {len(names)} original six-operator voices")


def audit_fm6_preset_browser(errors):
    """Ensure every generated FM6 factory voice is reachable from the preset browser."""
    source = Path("firmware/src/eng_fm6.c").read_text(encoding="utf-8")
    match = re.search(r"static const preset_t FM6_PRESETS\[\] = \{([\s\S]*?)\n\};", source)
    if match is None:
        errors.append("FM6: browser preset table missing")
        return
    entries = re.findall(r'^\s*\{"([^"]+)",\s*\{([^}]*)\}', match.group(1), re.M)
    if len(entries) != 16:
        errors.append(f"FM6: expected 16 browser presets for F1..F16, found {len(entries)}")
    labels = [name for name, _ in entries]
    if len(set(labels)) != len(labels):
        errors.append("FM6: duplicate browser preset label")
    slots = []
    for name, params in entries:
        values = split(params)
        if len(values) != 8:
            errors.append(f"FM6/{name}: expected eight engine parameters")
            continue
        try:
            slots.append(int(values[7]))
        except ValueError:
            errors.append(f"FM6/{name}: SLOT must be a literal factory index")
    if slots != list(range(16)):
        errors.append(f"FM6: browser SLOT values must map in order to F1..F16, got {slots}")
    print(f"FM6 browser: {len(entries)} presets mapped to {len(set(slots))} factory slots")


def main():
    source = Path("firmware/src/engines.c").read_text(encoding="utf-8")
    sample_source = Path("tools/gen_samples.py").read_text(encoding="utf-8")
    found, errors = {}, []
    audit_sample_generator(sample_source, errors)
    fm6_source = Path("tools/gen_fm6_patches.py").read_text(encoding="utf-8")
    audit_fm6_factory(fm6_source, errors)
    audit_fm6_preset_browser(errors)
    audit_drum_bank(errors)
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
            refs = re.findall(rf"&{engine}\b", registry_body)
            if len(refs) != 1:
                errors.append(f"{engine}: expected exactly one engine registry entry, found {len(refs)}")
        sample_refs = re.findall(r"&ENG_SAMPLE\b", registry_body)
        if len(sample_refs) != 1:
            errors.append(f"ENG_SAMPLE: expected exactly one registry entry, found {len(sample_refs)}")

    # Artist-reference libraries: every ASH bank exposes the same twelve
    # browseable collections without changing preset payloads or engine storage.
    category_source = Path("firmware/src/category.c").read_text(encoding="utf-8")
    code_match = re.search(r'static const char L\[\] = "([^"]*)";', category_source)
    artist_codes = "rSCYMfmazilq"
    artist_names = ("SETAOC MAS", "CHLAR", "YANAMASTE", "MULERO", "RENE WISE",
                    "FUTURE.666", "MYTHON", "MARCAL", "ZISKO", "IGNEZ", "LARA", "JKS")
    if code_match is None or len(code_match.group(1)) != 31 or len(set(code_match.group(1))) != 31:
        errors.append("LIBRARIES: category code table must have 31 unique entries")
    if len(set(artist_codes)) != 12:
        errors.append("LIBRARIES: artist category codes are not unique")
    names_match = re.search(r"CAT_NAME\[CAT_N\] = \{([\s\S]*?)\};", category_source)
    if names_match is None:
        errors.append("LIBRARIES: category name table missing")
    else:
        category_names = re.findall(r'"([^"]*)"', names_match.group(1))
        for name in artist_names:
            if name not in category_names:
                errors.append(f"LIBRARIES: browser category {name} missing")
    maps_match = re.search(r"PRESET_CAT\[16\] = \{([\s\S]*?)\n\};", category_source)
    if maps_match is None:
        errors.append("LIBRARIES: factory preset category map missing")
    else:
        category_maps = re.findall(r'"([^"]*)"', maps_match.group(1))
        for engine_index in (0, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12):
            if engine_index >= len(category_maps):
                errors.append(f"LIBRARIES: engine {engine_index} category map missing")
                continue
            mapping = category_maps[engine_index]
            if len(mapping) != 24 or any(mapping[-12:].count(code) != 1 for code in artist_codes):
                errors.append(f"LIBRARIES: engine {engine_index} must expose each of the twelve artist collections once")

    # Eleven-track identity palette: catch duplicate/missing RGB565 colours and
    # accidental regressions back to the four-track UI. Static guard only;
    # renderer pixel/layout tests remain the visual verification.
    colors_source = Path("firmware/src/track_colors.h").read_text(encoding="utf-8")
    count_match = re.search(r"#define ASL_TRACK_COUNT (\\d+)u", colors_source)
    palette_match = re.search(
        r"ASL_TRACK_COLOR_RGB565\\[ASL_TRACK_COUNT\\]\\s*=\\s*\\{([\\s\\S]*?)\\};",
        colors_source,
    )
    palette = re.findall(r"0x([0-9A-Fa-f]{4})u", palette_match.group(1)) if palette_match else []
    if count_match is None or int(count_match.group(1)) != 11:
        errors.append("TRACK COLORS: ASL_TRACK_COUNT must remain 11")
    if len(palette) != 11 or len(set(palette)) != 11:
        errors.append("TRACK COLORS: eleven distinct RGB565 entries are required")
    if not re.search(r"track < ASL_TRACK_COUNT \\? track : 0u", colors_source):
        errors.append("TRACK COLORS: out-of-range track fallback must remain bounded")
    graph_source = Path("firmware/src/ui_graph.c").read_text(encoding="utf-8")
    if '#include "track_colors.h"' not in graph_source:
        errors.append("TRACK COLORS: graph renderer must include the shared palette")
    if len(re.findall(r"asl_track_color_theme\\(trk_index\\(t\\)\\)", graph_source)) < 2:
        errors.append("TRACK COLORS: piano roll and drum grid must retain per-track identity")
    if len(re.findall(r"asl_track_color_theme\\(c\\)", graph_source)) < 2:
        errors.append("TRACK COLORS: mixer / track views must retain per-track identity")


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
