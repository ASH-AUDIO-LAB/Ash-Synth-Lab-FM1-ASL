# ASH SYNTH LAB — BETA GOLD sampler capability audit

**Status:** source audit of the integrated branch; not a claim of physical FM-1 validation.

## Existing SAMPLE engine (`firmware/src/eng_sample.c`)

- IMA ADPCM sample playback with native-rate zones and key zones across the keyboard.
- Per-zone loop start/end and stored decoder state at the loop start.
- Tune / pitch transposition.
- Bit-depth reduction (`BITS`), loop on/off, low-pass cutoff and drive.
- Three user sample slots, each 80 KiB, at `0xA0000..0xDBFFF`.
- User samples are scanned and validated outside the audio ISR; invalid or missing sample data has a bounded sine fallback.
- The current SAMPLE engine does **not** expose dedicated sample START, END or REVERSE controls.

## Existing GRAIN engine (`firmware/src/eng_grain.c`)

- Granular playback over the same sample zones.
- Grain size 10–390 ms, density 1–98 grains/second, pitch, spread/position, random detune and reverse-grain share.
- Hann windowing and overlap-level compensation.
- Bounded per-part grain pool (12 grains), reverse windows (128 source samples), and a global decode-load cap.
- Short zones shorten the grain; missing sample data uses a bounded sine fallback.
- This is granular resynthesis, not time-stretch with preserved pitch.

## Existing SLICE engine and SLICES editor (`eng_slice.c`, `ui_slice.c`, `slice_store.c`)

- Built-in BREAK and PIANO sources plus the three user sample slots.
- DIV modes include equal divisions, AUTO transient slices and MAN hand-edited slices.
- Up to 32 manual slices.
- START trims the head / selects the starting slice; END trims the tail.
- SPLIT and JOIN edit the slice table.
- ONE, GATE and LOOP playback modes.
- REV plays a slice backwards using bounded decode windows.
- STUTTER and CHOP are existing original patterns/presets.
- Manual slice tables are saved with the user sample slot and restored when that material is present.

## Remaining sampler work for BETA GOLD

- Full-sample reverse and non-destructive start/end controls in SAMPLE itself, if they can be added without breaking existing sample zones and loops.
- More performance-oriented stutter/retrigger controls and safe live slice manipulation.
- Resampling / recording internal audio back into a user sample slot: **not evidenced in the current source audit**.
- Time-stretch independent of pitch: **not evidenced in the current source audit**. Do not equate GRAIN's variable-rate granular playback with true time-stretch.
- Confirm whether the FM-1 flash write path can record a new sample without corrupting existing slots, and measure ADC/input availability, buffer RAM, flash write latency and audio continuity before promising resampling.
- Add host tests for every new transform, storage interruption tests, and physical FM-1 listening/recording checks.

## Resource and safety rules

- Keep ADPCM decode and grain reverse windows bounded; no unbounded work in the audio ISR.
- Do not overwrite an existing user sample without explicit slot selection and confirmation.
- Do not write flash while a sample slot is actively being read unless the storage design proves it safe.
- A failed upload/recording must leave the previous valid sample and slice table recoverable.
- Keep user sample slots separate from projects, presets, OTA staging, autosave and scene storage.


## Octatrack-inspired workflow gap audit — 14 Dec 2026

The aim is to reproduce useful performance concepts in an original ASH interface, not copy Elektron's product identity or proprietary design.

### Evidence already present in the integrated source

- Four simultaneous parts and one transport; each track has its own LEN / DIV / SWING / GATE, so independent track cycle lengths (polymeter) are present.
- 64-step sequencer and parameter locks / step automation are present; the bounded motion store supports 128 records and restores a lock at the next step while automation holds until the next event/loop/stop.
- MIDI clock and transport support are present; external clock uses fractional carry to avoid accumulated timing drift.
- SAMPLE playback, GRAIN resynthesis, SLICE playback, manual slice editing (up to 32 slices), AUTO transient divisions, reverse slices, stutter/chop patterns and user sample upload are present.
- Four-track / master graphic EQ, Filter Delay and scene storage are separate work items; scene A/B and morph are not yet implemented or release-verified.

### Gaps that must not be marketed as existing features

- Full-sample reverse and dedicated SAMPLE START / END controls are not exposed in SAMPLE itself (SLICE already has trim and reverse-slice behaviour).
- Internal resampling / recording the running mix into a user sample slot is not evidenced in source.
- Pitch-preserving time-stretch is not evidenced; GRAIN is granular playback and must not be marketed as true time-stretch.
- A/B scene capture/recall and continuous scene morph are not implemented yet.
- The current project object is at the 3,840-byte storage payload ceiling. The storage map audit and slice_store.c both state that all available flash sectors are already allocated; do not invent a free scene sidecar sector. Any future solution must first prove a safe compact project-format migration or a fully audited flash-map redesign.

### BETA GOLD implementation order

1. Finish A/B scene data model and a bounded morphable-parameter allowlist; exclude engine changes, transport, project/sample identity and unsafe discrete values.
2. Solve scene persistence without growing FUN11 blindly or overwriting sample/preset/OTA/autosave data. If a safe bounded sparse project extension cannot be proven, ship no persistent scenes rather than risk user projects.
3. Implement and test the SAVE + KNOB 1 morph candidate documented in BETA_GOLD_SCENE_STORAGE_DESIGN.md; preserve SAVE-hold undo when the knob is not moved.
4. Add safe SAMPLE start/end/reverse controls, then improve live slice/retrigger performance using bounded buffers and existing decode limits.
5. Treat internal resampling and pitch-preserving time-stretch as separate feasibility investigations requiring RAM/flash/ADC/CPU measurements; do not promise either until proven on the FM-1.
6. Run host regressions, target CPU/RAM/disassembly review, UI validation, sample/flash interruption tests and physical-device listening/recording checks.
