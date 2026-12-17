# ASH SYNTH LAB — BETA GOLD master target

**Release target:** one integrated **ASH SYNTH LAB — BETA GOLD** firmware for the M-VAVE FM-1.
**Development base:** continue the existing ASL repository and BETA work. BETA GOLD is the new combined target, not a second rewrite, not a replacement for BETA, and not a promise that an untested build is releasable.
**Status:** integration and validation in progress. This document is a requirements and evidence ledger; a feature is not complete merely because it is listed here or compiles.

**Scope precedence:** BETA GOLD requires at least eight independent simultaneous musical tracks, with eleven as the target. Older four-part documents describe the current code baseline only; they do not cap the Gold architecture. The eleven selectable synth motors remain separate from the track count.

**Active integration line:** `ash-synth-lab/beta-gold-integrated`, based on `ash-synth-lab/64-step-user-presets`. Draft integration PR: #24. This line preserves the four-track/64-step/user-preset work and adds the unified BETA GOLD specification, four-point track/master EQ display, tempo-control regression updates and expanded Filter Delay tempo coverage.

## 1. Non-negotiable rules

1. Preserve all working ASL BETA features, original sound work, preset/project data, UI behaviour, MIDI support and regression coverage.
2. Add the agreed advanced sampler/sequencer/performance capabilities to the same BETA GOLD target. Do not defer them to a separate future GOLD project.
3. No destructive rewrite, no silent removal of a feature, and no direct merge of divergent branches without reviewing code, storage formats, test changes and resource effects.
4. Keep original ASL implementations and sounds. Do not copy Elektron firmware, proprietary code, samples or protected presets.
5. BETA GOLD must provide at least eight independent simultaneous musical tracks, with eleven as the target. Eleven selectable synth motors are a separate feature: any supported motor must be assignable independently to any track. Track playback count, active engine instances and sounding voice count are separate resource budgets; the shared voice allocator may remain bounded, but must schedule notes fairly across all tracks.
6. No firmware is called BETA GOLD or installed until full regression, target budget, artifact integrity, recovery preflight and physical FM-1 checks have passed.
7. Keep a known-good installer and official recovery route intact. Never flash the bootloader as part of ordinary firmware testing.

## 2. BETA features to retain and finish

- At least eight independent simultaneous parts/tracks, with eleven as the Gold target (T1–T11). Each has its own engine selection, sound parameters, pattern, level/mute/pan, routing, EQ and state. Shared voices and engine runtime must be budgeted separately from track metadata and playback.
- Persistent identity for all 8–11 tracks: eleven distinguishable palette entries where possible, always accompanied by a track number/marker. Carry identity through sequencer steps, keyboard/note activity, mixer, editing, EQ and effects; colour must not be the only indication.
- Eleven selectable synth motors on the black-key workflow, for the selected one of the four tracks: 1 ANALOG, 2 FM6, 3 PHASE, 4 LOFI, 5 SAMPLE, 6 VOICE, 7 TRIO, 8 WHEEL, 9 GRAIN, 10 PHYS, 11 NOISE. DRUM remains separately available in PRESETS and existing projects; it is not one of the eleven synth choices because the live rig uses the Roland TR-8 for drums. Preserve stored engine IDs.
- Preserve normal keyboard playing with no modifier. Use the agreed Shift-style modifier behaviour for motor selection and ENV + black key for the engine enter/exit or confirmation gesture. The exact physical modifier binding must be reconciled with the FM-1 panel matrix; do not assume a dedicated SHIFT button exists and do not repurpose existing GLO/EDIT gestures without explicit mapping.
- All existing synth, PHYS, DRUM, SAMPLE, GRAIN, SLICE and SLICER engines and their existing factory/user sound data.
- Original ASH sound banks: multiple distinct presets per motor, no duplicated or merely renamed presets. The current inventory targets ten fixed synth-family banks × 24 entries (240) plus 19 generated ASH SAMPLE profiles (259 ASH synth patches total), before ten separate DRUM kits. Preserve existing factory sounds, user banks, category IDs and compatibility aliases. These are structural counts, not proof every patch has passed listening review.
- Sound-design directions: Setaoc Mas, Chlär, John Amasté, Óscar Mulero, Future.666, René Wise and Yanamaste; inspiration only, with original ASH synthesis and no copied presets or implied artist endorsement.
- Pattern lengths 16/32/48/64, accessible in 16-step pages from the actual FM-1 controls; reliable pattern selection, copy, clear, save and load.
- Live recording, step recording, note entry, drum grid, keyboard/chord/arpeggiator behaviour, song/pattern workflow, transport and live performance controls.
- Independent per-track EQ plus a separate master EQ. Track EQ must never be only a master-EQ alias.
- Dedicated Filter Delay independent of the original Delay; preserve all existing effects and routing.
- USB MIDI and TRS MIDI, MIDI clock/transport, external sync with the Roland TR-8, start/stop/continue and stable tempo following.
- Project/preset save-load, backup/restore, song chain and backward-compatible migration.
- Full physical-control coverage. Every encoder, key and modifier must have a deliberate, documented purpose; no hidden dependence on a non-existent STEP key. Preserve existing GLO + black keys 1–4 mute toggles, GLO + white keys F3–B3 held solos, GLO + C4 unmute-all, and EDIT + black-key DRUM lane mutes unless a separately agreed replacement is proven on the real panel.
- BPM is not to sit on a continuously exposed knob that can be changed accidentally. Keep general SELECT OFF by default and never map it to BPM. At rhythm creation/start, provide a contextual quick choice of 134 / 138 / 140 / 144 BPM; after that, tempo remains visible but is changed deliberately on HOME > CLOCK (KNOB 1) or by GLO + F4 TAP. GLO + SELECT must not alter tempo. Save BPM with the project and preserve external MIDI clock following.

## 3. Advanced BETA GOLD additions (Octatrack-inspired, original ASL design)

### Sequencer depth
- Parameter locks for sound, mixer, modulation and effect parameters.
- Trigless Locks: parameter changes on steps with no note/trigger, correctly displayed, saved, restored and applied during playback.
- Per-step probability and trig conditions, including fill/loop-aware conditions.
- Microtiming and per-step timing offsets, bounded to preserve timing stability.
- Retrigs/repeats, advanced swing and per-track length/division.
- Automation/motion lanes with predictable restore after probability/condition misses, pattern changes, stop/restart and undo.
- Pattern variations, fills, performance mutations and non-destructive live editing.
- Track identities remain fixed and consistent across all 8–11 tracks. Always pair colour with the track number/marker across the sequencer, keyboard/note activity, mixer, editing, EQ and effects.

### Modulation and performance
- Independent per-track LFOs with tempo-sync/free modes and useful destinations.
- A/B scenes that capture coherent performance states.
- Virtual crossfader to morph between scenes without interrupting playback.
- Scene morphing for sound parameters, filters, levels, sends and effect states.
- Performance macros and transition tools suited to long-form hypnotic/tribal techno sets.
- **Status: not implemented / not verified.** Project FUN11 already occupies the 3,840-byte storage payload ceiling and the flash map is allocated. Do not append full scene copies to projects or guess free flash addresses. Follow `BETA_GOLD_SCENE_STORAGE_DESIGN.md` for the sidecar/sparse-delta, A/B commit, CPU and compatibility gates before implementation.

### Sampling and sound transformation
- Retain and expand SAMPLE, GRAIN, SLICE and SLICER.
- Retain the existing eight-lane modeled/synthesized DRUM engine (kick, snare, clap, closed/open hats, tom, rim and bell). Keep the existing ten-kit inventory and original ASH 808/909-inspired model kits; add or refine options only where flash/RAM/CPU measurements allow. Do not describe modeled kits as WAV sample kits.
- Evaluate sample start/end, reverse, slice editing, retrigger/stutter, loop manipulation and resampling.
- Evaluate time-stretch and other heavy transformations only after proving buffer RAM, decoder CPU, flash bandwidth, latency and UI/storage costs. Do not claim full Octatrack-style time-stretch before it is implemented and measured on the FM-1.
- Current source audit: SAMPLE has ADPCM zones, tune, bit reduction, loop, cutoff and drive; GRAIN has bounded granular playback with reverse grains; SLICE/SLICES has up to 32 manual slices, START/END trim, split/join, reverse, ONE/GATE/LOOP, and saved slice tables. See `BETA_GOLD_SAMPLER_AUDIT.md`. Full-sample reverse/start-end in SAMPLE, resampling and true pitch-preserving time-stretch remain unverified/not evidenced.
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
7. Verify all 11 motor selection mappings and every real FM-1 control against the agreed interaction contract, while preserving the existing GLO mute/solo and EDIT DRUM-lane gestures.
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
- [ ] Eight-track minimum / eleven-track target scheduler, shared voice allocation and all effects remain within measured target budget.
- [ ] Project and preset formats round-trip and migrate without loss.
- [ ] USB/TRS MIDI and Roland TR-8 sync verified.
- [ ] Build and installer correspond to the exact reviewed source commit and hashes.
- [ ] Human listening review completed, including the pending PHYS pluck audition checks (including 02_PLUCK and 11_DARK_PLUCK) and the generated PHYS/DRUM review bundles.
- [ ] Physical FM-1 install, operation and recovery verified, including storage map, backup/restore and power-cycle persistence.
- [ ] The exact four-track, 64-step, per-track/master EQ, Filter Delay and project-save workflow has been exercised on the physical FM-1.
- [ ] Final installer and known-good recovery package retained separately.

**Definition:** BETA GOLD is one integrated ASL beta containing the original BETA scope plus the agreed Octatrack-inspired workflow, validated as far as the real FM-1 hardware allows. It is not a separate future project and it is not complete until the release gate is evidenced.


## 7. Source-level verification update — 14 Dec 2026

This addendum is based on the actual source and CI run on the active integration line `ash-synth-lab/beta-gold-integrated`, commit `5d79b6a956b3e11013f1a9ae0bf445c1148377d3`. It supersedes any preliminary audit made against the older `main` snapshot.

### Per-track and master EQ — implemented in this branch

- `firmware/src/fx.c` contains four independent gain controls per track in `ash_eq_track[NTRK][4]`, plus four separate master controls in `ash_eq_master[4]`.
- The four fixed bands are 60 Hz, 250 Hz, 2.5 kHz and 10 kHz. Each gain is clamped to -12..+12 dB.
- The implementation is a lightweight four-band one-pole crossover / graphic EQ, not a fully parametric EQ: the band frequencies are fixed and there are no per-band frequency or Q controls. The screen draws four response points connected as a curve; KNOBS 1–4 change the gain of their corresponding points.
- Track state is independent for all four parts and for left/right channels. It is applied after DIST/INSERT and before SLICER, level, pan and sends. The stereo-spread path applies the same per-track EQ to its mid/side buffers.
- Master EQ is independent of every track and is applied in the common `master_out()` path before the limiter. Both ordinary mixing and the performance-FX path converge through this output stage.
- Neutral settings return the input bit-for-bit and clear stale filter state when a band/track/master returns to flat.
- The UI gesture is present in `ui_input.c`: hold OCT- and OCT+ together for 1.5 seconds. From HOME / TRACKS it opens MASTER EQ; elsewhere it opens the selected track EQ. KNOBS 1–4 adjust the four band gains. The gesture's release is swallowed so it does not trigger a second octave action.
- EQ is stored in PER5 settings, with independent values for T1–T4 and master. PER4 and earlier settings migrate to flat EQ. Settings round-trip, gain clamping and old-settings migration are tested.
- Audio tests cover flat bit-transparency including int32 limits, boost/cut response around each centre frequency, full-scale boundedness, per-track isolation, stereo state independence, master stereo state, and clearing state when returning to flat.
- Target disassembly audit in the successful CI run reports `ash_eq_sample` at 40 loop instructions (budget 40) and `ash_eq_track_block` at 6 loop instructions (budget 6).

### EQ persistence gap to resolve before release

The current EQ arrays are part of PER5 global settings and the backup settings object; the FUN11 project pack/unpack path does not currently serialize the per-track/master EQ values. This means EQ is independently remembered per track in device settings, but it is not yet proven to be recalled as part of each individual project. Decide and implement the intended project-recall behaviour before calling the project workflow complete.

FUN11 is already a fixed 3,840-byte storage object and statically asserted to fit one flash sector. Do not append EQ bytes or change its layout casually. First measure the exact packed offsets and identify a compatible versioned extension/sidecar strategy that does not overlap project A/B copies, user samples, user presets, OTA, autosave, FM6 banks or settings. Add old-project migration, backup/restore and torn-write tests if project-specific EQ is adopted.

### Filter Delay — implemented in this branch

- Filter Delay has a separate 8,192-sample signed-16-bit delay buffer in the shared pool, operating at half rate (22.05 kHz). The original Delay keeps its separate 65,536-sample buffer and its existing time/feedback controls.
- Filter Delay has its own TIME divisions (1/16, 1/8, dotted 1/8) and feedback control. Its feedback path uses a low-pass state; the filter coefficient is fixed in source, not a user-adjustable cutoff.
- The existing legacy global parameter IDs are reused for compatibility and migrated safely: FUN10 projects start with Filter Delay OFF while retaining their former DRUM-part level/reverb values.
- Regression tests prove both delay buses can run together, turning Filter Delay off leaves the original Delay intact, and all three Filter Delay divisions fit and produce echoes at 134, 138, 140 and 144 BPM.
- Target disassembly and full CI passed on the active integration candidate. Physical FM-1 listening and operation are still required.

### Active-line CI evidence

At commit `5d79b6a956b3e11013f1a9ae0bf445c1148377d3`, workflow run `49189037120` completed successfully:
- Target firmware build succeeded.
- Official FM-1 V15/V16 recovery-package fingerprints were verified.
- Full host regression suite ended with `ALL HOST TESTS PASSED`.
- Target disassembly, UI reports, PHYS/DRUM listening bundles and the branded installer were uploaded.
- The installable artifact is named `ASH-SYNTH-LAB-FM1-fwsc` (569,405 bytes in that run).
- The golden-candidate upload step was skipped because that run was not invoked in golden-update mode; do not infer a fresh golden manifest from that step.
- Installer CLI validation was against a simulated device. No physical FM-1 was flashed.

This is a successful, installable engineering candidate, not physical-device certification and not final BETA GOLD approval.


## 8. EQ crossover correction and CI result — 14 Dec 2026

Validated source revision: `736f8d6b79eb9e75a6fa5e8699c62c17f9756bf1` on `ash-synth-lab/beta-gold-integrated`.

- The four EQ gain points remain 60 Hz / 250 Hz / 2.5 kHz / 10 kHz, but the DSP now uses three complementary one-pole crossovers at approximately 122 Hz, 791 Hz and 5 kHz. The four reconstructed bands are low-pass 122 Hz, 122–791 Hz, 791 Hz–5 kHz, and the remaining spectrum above 5 kHz. Their sum reconstructs the complete input, avoiding the previous uncovered 2.5–10 kHz gap.
- EQ filter state is reduced from four to three states per channel: 40 bytes less total state across four tracks plus master.
- The 5 kHz crossover regression now checks both +12 dB boost (ratio > 1.80) and -12 dB cut (ratio < 0.85).
- Both GitHub Actions runs for this exact commit completed successfully: push run 49234436824 and PR run 49234444297. The FM-1 target build, official V15/V16 recovery fingerprint checks, firmware regression tests, UI validation report generation, target disassembly report generation, PHYS/DRUM demo generation, ASH installer branding and installable firmware publication all completed successfully.
- The golden-candidate publication step was skipped in both runs. Therefore this is a successful installable engineering build, not a refreshed golden manifest and not physical-device certification.
- The newly published installer corresponds to this commit; it must not be described as physically tested. The FM-1 has not been flashed in this workflow.

## 9. Scene control must respect the actual FM-1 panel

The M-VAVE FM-1 has **no physical crossfader**. Any reference to a crossfader in older planning text means only a desired A/B scene-morph function, not a piece of hardware.

- Do not add, label, or document a non-existent crossfader control.
- Preserve A/B scene capture and recall as the goal, but expose a manual morph only through a verified existing FM-1 encoder/button gesture and a clearly visible on-screen value.
- Do not reserve a knob or steal an existing gesture until the full physical-control map and current UI page behaviour have been audited. If no safe control assignment exists, provide scene A/B recall and bounded automatic transitions rather than inventing a control.
- No touch-screen slider or new physical control is assumed.
- Keep scene storage and morphing marked as design-only until the flash sidecar, control mapping, audio-block update cost, and physical-device tests pass.

- Exact installer artifact evidence for run 49234436824: `ASH-SYNTH-LAB-FM1-fwsc`, 569,319 bytes; SHA-256 of the `.fwsc` payload: `e12829731496735c8f99ce1bc078023e6134a00e147fca397215819713623718`. The artifact is published in GitHub Actions run 49234436824 with 30-day retention. The artifact ZIP has a different SHA-256 and must not be confused with the firmware payload hash.


## BETA GOLD — performance morph requirement (14 Dec 2026)

The user has explicitly requested an Octatrack-like A/B crossfader function using an existing FM-1 button/encoder because the hardware has no physical crossfader. Current source audit: four encoders KNOB 1–4 are context-sensitive; SAVE hold currently invokes UNDO. Preferred candidate mapping is SAVE held + KNOB 1 turned = logical SCENE MORPH 0..127, consuming UNDO only for that combined gesture; SAVE hold without knob movement retains UNDO. This remains a design candidate, not implemented or verified. Keep KNOB 1 contextual everywhere else. Verify input scan priority, encoder delta consumption, scene interpolation, screen feedback, discrete parameter handling, audio-block CPU and real FM-1 behaviour before enabling.

Product goal: build an original, lower-cost FM-1 performance instrument with an Octatrack-inspired workflow, not an exact clone. Use original branding, UI, assets and implementation; do not imply affiliation with Elektron or use Octatrack branding as the product name.


## SAVE + SCENE MORPH input-order audit — 14 Dec 2026

The physical-control candidate has been refined after reading the actual input loop. SAVE hold currently fires at 700 ms before the regular encoder scan, so an immediate hold event would execute UNDO before KNOB 1 can be interpreted. The correct implementation must defer long-hold UNDO until release if no encoder movement occurs; SAVE+KNOB 1 movement consumes the combo as logical A/B morph. SAVE tap remains the SAVE-family action. This behaviour is documented as not implemented until regression and physical FM-1 validation pass.


## 10. Latest integrated CI evidence — 15 Dec 2026

Validated commit: `dc9d624ff3258cf387d5e2a08af7c228f3d3a129` on `ash-synth-lab/beta-gold-integrated`. GitHub Actions run `49533873242` completed successfully.

- FM-1 firmware build and official V15/V16 recovery-package verification passed.
- Full host suite: `ALL HOST TESTS PASSED`.
- One-core, two-core and threaded-split regression passes each reported 310 golden renders, 0 changed, 0 gone, 0 health failures, 0 voice/routing failures and 0 crashes.
- ASan/UBSan engine checks passed.
- Target disassembly instruction-loop budgets passed, including the audio ISR, part mixer, per-track EQ and Filter Delay.
- Installer safety tests passed, including refusal of short/damaged packages without erasing flash and preservation of the bootloader region in the simulated install.
- Artifact: `ASH-SYNTH-LAB-FM1-fwsc`, 569,529 bytes. Firmware payload SHA-256: `2ff7a4f1f92a344c1e9bab1457b6e16af32d3594e5afc07f833169b911547691`.
- Host instruction-count CPU checks using `proc_pid_rusage` were unavailable and skipped; target disassembly budgets did run and pass.
- No physical FM-1 was flashed. PHYS/DRUM audio bundles still require listening review.

**Scope remains explicit:** this successful artifact is the existing four-rendered-part baseline. It does not implement eight or eleven independent musical tracks. Do not install or label it as BETA GOLD. The 8-track minimum / 11-track target, versioned storage migration, UI/MIDI expansion, scenes/morph, hardware resource measurements and physical FM-1 validation remain open.


## 8. Source-level verification update — 17 Dec 2026

This addendum supersedes the older four-part/eight-voice baseline statements above where they conflict with the current source on `ash-synth-lab/beta-gold-integrated`. It records source facts, not a release certification.

### Eleven resident audio parts — implemented in source; fresh regression pending

- `firmware/src/core.h` defines `NPART=11`, `NTRK=NPART`, and `NVOICE_BUDGET=11`. Each `trk[0..10]` is a resident audio part; this is not an eleven-lane MIDI-only claim.
- `seq.c:seq_start()` initializes all eleven resident tracks together. Each track owns its own `step[64]`, sequencer cursor, selected engine, parameters, level, pan, mute and runtime state. Project save/load iterates all eleven tracks.
- The mixer and track EQ index the same eleven resident parts. The four-band per-track EQ array is `ash_eq_track[NPART][4]`; master EQ is a separate `ash_eq_master[4]`.
- The global sounding-voice budget is eleven, not eleven voices per track. Each track has four local voice slots, while the allocator arbitrates the eleven global sounding voices across tracks. This distinction must remain explicit in UI and documentation.
- Track selection is available through the TRACKS editor's KNOB 1 and the existing MIDI-follow path. Selecting a track changes the sound, pages and pattern being edited; the other resident tracks continue to own their own state.

### Engine-memory limit — bounded and enforced, not unlimited

- `engines.c` defines one shared engine-state pool of 13,344 bytes for all eleven parts. It is not 13,344 bytes per track.
- Engine state is allocated per track from that pool. If a requested engine cannot fit, the allocator marks the track's failure flag and falls back safely to ANALOG rather than allowing an out-of-bounds engine-memory access. Idle memory-free-engine regions may be reclaimed.
- Therefore eleven audio parts and eleven simultaneous voices are supported by the resident track/voice architecture, but every arbitrary combination of eleven memory-heavy engine instances is not yet certified. The release gate must test the actual supported engine combinations and confirm that allocation failures are surfaced clearly to the player. Do not silently advertise eleven simultaneous ADPCM/PHYS/GRAIN-heavy instances without a measured proof.

### New regression work in progress

- The host suite now includes an explicit test that initializes eleven ANALOG tracks with separate 64-step patterns, starts transport once, mixes blocks and checks that all eleven tracks advance and retain a sounding voice concurrently.
- The ADPCM and DRUM host tests were updated to reset and inspect the shared engine-memory pool rather than the removed legacy allocator.
- A full CI run for the exact current integration commit is required to validate these changes. The first run after the new eleven-track test was cancelled while commits were still being pushed; the replacement run is pending/in progress as this addendum is written.
- The source build and recovery-package integrity checks succeeded in the preceding workflow, but this does not substitute for the complete regression, target memory/CPU report, installer validation or physical FM-1 testing.

### Still not certified

- Physical FM-1 operation with eleven independently sequenced parts and eleven concurrent sounding voices.
- Worst-case combinations of engine-memory users, sample/ADPCM memory, CPU and effects.
- All eleven track identities/colours and every control path in a full device workflow.
- Final BETA GOLD installer and recovery test on the physical unit.

No physical FM-1 was flashed during this work. Keep PR #24 draft and do not publish an installer until the release gates above pass.


### Two-digit track identity in the device UI

- Corrected the track number rendering paths used by the main status header, clear/initialize/clean confirmation dialogs, pattern replacement/clear dialogs, automation clear dialog, REC-layer clear action, undo/redo feedback and the post-clear notification.
- Track indices 10 and 11 now render as T10 and T11 / 10 and 11 instead of punctuation characters produced by adding the index to '1'.
- This is a source change only until the next complete build, UI rendering checks and on-device interaction test pass.

- The active RGB565 identity palette contains eleven distinct colours; the previous comments describing T5–T11 as reserved have been corrected. CI now checks both two-digit track labels and uniqueness of all eleven track colours.
