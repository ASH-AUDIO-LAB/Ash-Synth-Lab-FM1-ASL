# ASH SYNTH LAB — BETA GOLD master target

**Release target:** one integrated **ASH SYNTH LAB — BETA GOLD** firmware for the M-VAVE FM-1.
**Development base:** continue the existing ASL repository and BETA work. BETA GOLD is the new combined target, not a second rewrite, not a replacement for BETA, and not a promise that an untested build is releasable.
**Status:** integration and validation in progress. This document is a requirements and evidence ledger; a feature is not complete merely because it is listed here or compiles.

## 1. Non-negotiable rules

1. Preserve all working ASL BETA features, original sound work, preset/project data, UI behaviour, MIDI support and regression coverage.
2. Add the agreed advanced sampler/sequencer/performance capabilities to the same BETA GOLD target. Do not defer them to a separate future GOLD project.
3. No destructive rewrite, no silent removal of a feature, and no direct merge of divergent branches without reviewing code, storage formats, test changes and resource effects.
4. Keep original ASL implementations and sounds. Do not copy Elektron firmware, proprietary code, samples or protected presets.
5. BETA GOLD is fixed at four simultaneous parts/tracks with the shared eight-voice sounding budget. Do not expand this beta to eight or eleven simultaneous tracks. Eleven selectable synth motors are not eleven simultaneous audio tracks. More than four parts is outside the BETA GOLD scope; keep stability and the four-part architecture.
6. No firmware is called BETA GOLD or installed until full regression, target budget, artifact integrity, recovery preflight and physical FM-1 checks have passed.
7. Keep a known-good installer and official recovery route intact. Never flash the bootloader as part of ordinary firmware testing.

## 2. BETA features to retain and finish

- Exactly four independent simultaneous parts/tracks (T1–T4), each with its own engine selection, sound parameters, pattern, level/mute/pan, routing and state. Keep the shared eight-voice sounding budget; no 8-track/11-track expansion in BETA GOLD.
- Persistent track identity: T1 red, T2 amber, T3 green, T4 blue, always accompanied by a track number/marker. Carry the identity through sequencer steps, keyboard/note activity, mixer, editing, EQ and effects; colour must not be the only indication.
- Eleven selectable synth motors, with the agreed physical black-key selector interaction. Preserve the normal keyboard playing behaviour; SHIFT selects the synth motor, and ENV + black key enters/exits the selected synth workflow as specified in the control contract.
- All existing synth, PHYS, DRUM, SAMPLE, GRAIN, SLICE and SLICER engines and their existing factory/user sound data.
- Original ASH sound banks: multiple distinct presets per motor, no duplicated or merely renamed presets. Preserve the current bank and its compatibility aliases.
- Pattern lengths 16/32/48/64, accessible in 16-step pages from the actual FM-1 controls; reliable pattern selection, copy, clear, save and load.
- Live recording, step recording, note entry, drum grid, keyboard/chord/arpeggiator behaviour, song/pattern workflow, transport and live performance controls.
- Independent per-track EQ plus a separate master EQ. Track EQ must never be only a master-EQ alias.
- Dedicated Filter Delay independent of the original Delay; preserve all existing effects and routing.
- USB MIDI and TRS MIDI, MIDI clock/transport, external sync with the Roland TR-8, start/stop/continue and stable tempo following.
- Project/preset save-load, backup/restore, song chain and backward-compatible migration.
- Full physical-control coverage. Every encoder, key and modifier must have a deliberate, documented purpose; no hidden dependence on a non-existent STEP key.
- BPM is not to sit on a continuously exposed knob that can be changed accidentally. Tempo must be deliberately selected/edited in the appropriate clock/pattern workflow and be easy to reach without being a permanent accidental control.

## 3. Advanced BETA GOLD additions (Octatrack-inspired, original ASL design)

### Sequencer depth
- Parameter locks for sound, mixer, modulation and effect parameters.
- Trigless Locks: parameter changes on steps with no note/trigger, correctly displayed, saved, restored and applied during playback.
- Per-step probability and trig conditions, including fill/loop-aware conditions.
- Microtiming and per-step timing offsets, bounded to preserve timing stability.
- Retrigs/repeats, advanced swing and per-track length/division.
- Automation/motion lanes with predictable restore after probability/condition misses, pattern changes, stop/restart and undo.
- Pattern variations, fills, performance mutations and non-destructive live editing.

### Modulation and performance
- Independent per-track LFOs with tempo-sync/free modes and useful destinations.
- A/B scenes that capture coherent performance states.
- Virtual crossfader to morph between scenes without interrupting playback.
- Scene morphing for sound parameters, filters, levels, sends and effect states.
- Performance macros and transition tools suited to long-form hypnotic/tribal techno sets.

### Sampling and sound transformation
- Retain and expand SAMPLE, GRAIN, SLICE and SLICER.
- Retain the existing eight-lane modeled/synthesized DRUM engine (kick, snare, clap, hats, toms, rim, bell and percussion). Add compact original 808/909-inspired percussion options only where flash/RAM/CPU measurements allow; do not describe modeled kits as WAV sample kits.
- Evaluate sample start/end, reverse, slice editing, retrigger/stutter, loop manipulation and resampling.
- Evaluate time-stretch and other heavy transformations only after proving buffer RAM, decoder CPU, flash bandwidth, latency and UI/storage costs. Do not claim full Octatrack-style time-stretch before it is implemented and measured on the FM-1.
- Larger WAV banks must be original or properly licensed and must fit measured flash/RAM/CPU. Synthesized DRUM kits must not be described as WAV sample kits.

## 4. Current evidence snapshot (13 Dec 2026)

### Candidate branch `ash-synth-lab/library-multitrack-prep`
The recent successful candidate report records:
- FM-1 target build and installer package generation successful; official V15/V16 recovery package SHA-256 fingerprints verified.
- Host regression passed.
- 302 golden renders: 0 changed, 0 gone, 0 health failures, 0 voice/routing failures, 0 CPU entries over budget, 0 crashes.
- PHYS reference comparison: 298 cases, 0 failed (108 informational).
- UI validation: 0 lint findings, 0 alignment errors across 3,573,488 measurements, 0 GREY/MONO violations.
- Target resources: image 533,184 B; RAM .data+.bss 62,588 / 73,728 B (11,140 B free); pool 342,660 / 368,640 B (25,980 B free).
- Disassembly budget checks passed, including per-track EQ and Filter Delay.
- Installer CLI tested against a simulated FM-1; no physical device was flashed.
- Audio demo bundles were generated but still require human listening review.

This is strong candidate evidence, not physical-device certification and not a BETA GOLD release.

### Candidate branch `ash-synth-lab/64-step-user-presets`
The 13 Dec run built the target firmware and passed the recovery-package fingerprint check, but the workflow failed during host regressions. Follow-up test/protocol maintenance now addresses the confirmed groups:
- UI category/engine-browser boundary expectations were stale because artist categories were appended after PERC.
- The BPM control test needed to respect the documented 250 ms encoder quiet window after releasing a layer; tempo remains off default SELECT and available deliberately on HOME > CLOCK / GLO+F4 TAP.
- Editor INFO offsets now account for the appended `64 01 40` user-preset capability tag, which is also documented in the web protocol.
- The robustness test now uses compact 64-step preset accessors instead of removed `note` / `flags` fields.

The latest full workflow rerun is still required; this branch is not a release candidate until it passes and its divergence is reconciled.

### Architecture and memory constraint
Current evidence is four parts and a shared eight-voice budget. The eight-track prep document estimates engine state at 12,888 bytes per part: 51,552 bytes for four parts and 103,104 bytes for eight, before other memory costs. The measured pool has only 25,980 bytes free. Do not change NPART from four as a one-line shortcut. Eight-/eleven-track expansion is explicitly out of BETA GOLD scope.

## 5. Integration sequence

1. Freeze the known-good four-part candidate, source SHA, submodule SHAs, installer, hashes, regression outputs and recovery packages.
2. Keep this `ash-synth-lab/beta-gold` integration line as the single BETA GOLD coordination branch.
3. Audit each open/draft PR and development branch against the known-good base. Classify each commit as required, already present, superseded, conflicting or experimental.
4. Integrate the successful four-part sound-bank/UI/effect work without merging incompatible history wholesale.
5. Reconcile 64-step user presets with current record layout; repair robust tests and all editor protocol/UI regressions before treating it as integrated.
6. Keep tempo off the default SELECT encoder; retain the deliberate HOME > CLOCK tempo control and GLO+F4 TAP, with regression coverage for the post-layer quiet window.
7. Verify all 11 motor selection mappings and every real FM-1 control against the agreed interaction contract.
8. Complete Trigless Locks, scenes/crossfader, LFOs, performance macros and sample manipulation in compatible groups, each with tests and measured resource costs.
9. Preserve four-part/eight-voice safety unless a measured, fully tested alternative is demonstrated.
10. Run the full host suite, golden renders, UI tests, sanitizer tests, target build, disassembly budget, resource report and artifact hash on the exact release commit.
11. Review generated audio demos by listening; automated render stability is not a substitute for sound quality review.
12. Run physical FM-1 validation: boot, all four parts, 11 motor selection, 64-step patterns, save/load/power cycle, EQ, Filter Delay, scenes, samples, worst-case audio load, MIDI USB/TRS, TR-8 sync and recovery/update path.
13. Publish one clearly labelled **ASH SYNTH LAB — BETA GOLD** installer only after all required gates pass. Mark any residual unverified behaviour explicitly.

## 6. BETA GOLD release gate

- [ ] Every retained BETA requirement has an implementation status and regression evidence.
- [ ] All agreed advanced sequencer/performance/sample features are implemented or explicitly documented as blocked by measured hardware limits; no false completion claims.
- [ ] No regression failures; no unexplained golden-render changes.
- [ ] No UI clipping, unreachable controls or accidental BPM changes.
- [ ] Four-part voice allocation and all effects remain within measured target budget.
- [ ] Project and preset formats round-trip and migrate without loss.
- [ ] USB/TRS MIDI and Roland TR-8 sync verified.
- [ ] Build and installer correspond to the exact reviewed source commit and hashes.
- [ ] Human listening review completed, including the pending PHYS pluck audition checks (including 02_PLUCK and 11_DARK_PLUCK) and the generated PHYS/DRUM review bundles.
- [ ] Physical FM-1 install, operation and recovery verified, including storage map, backup/restore and power-cycle persistence.
- [ ] The exact four-track, 64-step, per-track/master EQ, Filter Delay and project-save workflow has been exercised on the physical FM-1.
- [ ] Final installer and known-good recovery package retained separately.

**Definition:** BETA GOLD is one integrated ASL beta containing the original BETA scope plus the agreed Octatrack-inspired workflow, validated as far as the real FM-1 hardware allows. It is not a separate future project and it is not complete until the release gate is evidenced.
