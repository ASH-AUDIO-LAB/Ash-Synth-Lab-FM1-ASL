# ASH SYNTH LAB

**ASH AUDIO LAB — custom firmware and sound-design project for the M-VAVE FM-1**

- Project: **ASH SYNTH LAB**
- Brand: **ASH AUDIO LAB**
- Artist / sound-design identity: **ASH** (`@ash_techno`)
- Firmware base: Felucca by Leo Kuroshita / Hügelton Instruments
- Musical direction: dark hypnotic techno, hardgroove, tribal rhythm, deep bass, metallic stabs and evolving textures.

## Goal

Deliver one complete, stable ASH firmware build. Development should be grouped into coherent blocks, integrated, then compiled and regression-tested together. Automated validation and physical FM-1 validation are separate acceptance gates.

Serum, Diva and contemporary underground techno are sonic references only. ASH presets must be original designs; do not copy proprietary code, samples or protected presets.

## Verified implementation snapshot

Current development branch: `ash-synth-lab/next-batch`. PR #5 (SAMPLE high-pitch path, target-budget parser, PHYS RNG compatibility and the 296-entry golden baseline) was merged into it on 2026-12-07 as `458b7e80e9b67544f8b91dde7d8bc0d8297b737b`. PR #3 remains draft against `main`; its current head `458b7e80` passed its pull-request CI (run #47736372650). It remains draft because automated validation is not physical FM-1 validation; the backup, hardware-identification and matching-recovery gates are still open.

- **Build:** CI push run #282 and PR run #283 passed on commit `d402db24`; the `FM-1_900` package and target disassembly were published. The firmware package SHA-256 is recorded in `docs/FM1_CANDIDATE_AUDIT_2026-12-07.md`.
- **Regression:** the full host suite reported 296 golden renders, 0 changed, 0 gone, 0 health failures, 0 voice/routing failures, 0 crashes and `ALL HOST TESTS PASSED`.
- **Golden baseline:** the committed `tests/golden.txt` has 296 unique entries and the strict golden check passed. Run #282 published a review-only candidate with 296 entries (98 existing + 198 newly covered); it did not commit or replace the baseline. Run #283 did not publish that optional artifact.
- **PHYS compatibility:** the four previously changed hashes match the checked-in baseline: PLUCK, BOWED METAL, DRONE STRING and HARP. The per-part RNG seed correction is validated by the regression suite.
- **Target CPU audit:** 64 functions were found, no required function was missing and none exceeded the +10% tolerance. `sample_render` measured 110 against 128; this static weighted estimate is not a physical FM-1 cycle measurement.
- **SAMPLE decoder:** exhaustive single-nibble equivalence passes. The paired-advance test is a standalone simulation, not proof of a paired decoder integrated into `sample_render()`; the production path still advances via `sample_next()`.
- **PHYS demos:** run #282 published 13 WAV files (stereo PCM, 16-bit, 44.1 kHz; 8 s preset demos and 5 s model demos). Static inspection found no clipping or meaningful DC offset; the two channels are identical, so these are mono demos duplicated to stereo, not A/B comparisons. Listening and musical approval remain pending.
- **PHYS float-reference gate:** the later PR #12 CI, which pins DaisySP for the first time in this workflow, exposed 65 failing strict StringVoice comparisons out of 72; all ModalVoice comparisons passed and the SVF comparison passed. The new empty-ModalVoice-spectrum guard did not trigger. This is a separate, unresolved PHYS validation gate; the earlier Golden pass does not prove float-reference equivalence.
- **Installer:** PR #10's CLI and WebMIDI send-guard changes passed full CI run [#290](https://github.com/andonisanmamedhurtado/Felucca/actions/runs/47736473910). Both simulated failure suites passed for the two UPGRADE sends and the FINISH_CHECK / FINISH_WRITE acknowledgements. These simulations are not physical hardware validation.
- **Backup and recovery:** backup/restore protocol tests are host-simulated. The protocol documentation says full backup commands 65–67 have host coverage only; they have not been verified on physical hardware.
- **Hardware:** no firmware has been flashed to the user's FM-1. Do not flash until a complete real-device backup has been captured and validated, a known-good stock recovery package is available, and the recovery procedure is checked on hardware.

## Target sound families

The intended 11 main sound families reuse existing Felucca engines:

1. ANALOG — basses and leads
2. FM6 — metallic and digital tones
3. PHASE — hypnotic phase-distortion sounds
4. TRIO — three-oscillator basses, stabs and sync textures
5. LOFI — degraded digital tones and textures
6. GRAIN — granular atmospheres and evolving textures
7. PHYS — plucks, resonances and physical-model sounds
8. VOICE — synthetic formants and vocal-like tones
9. WHEEL — harmonic and organ-like layers
10. NOISE — noise, drones and transitions
11. SAMPLE — sample-based sounds, limited to samples actually present in the firmware

DRUM, SLICE and ADPCM remain utility engines/features where enabled; do not delete them merely to make the main list contain eleven entries.


## ASH step-sequencer (implemented; automated host validation passed, hardware validation pending)

The pitched-track step grid is implemented as an explicit extension of Felucca's existing sequencer. It uses only the FM-1's existing controls and does not add imaginary STEP/LIVE buttons.

- LIVE remains the normal playing state when STEP REC is not active.
- SEQ keeps its existing navigation behaviour. In the piano-roll page, the existing SEQ + REC gesture explicitly activates STEP REC.
- While STEP REC is active on a pitched track, the original cursor/chord note-entry behaviour remains the default. Press the existing ACC black key to switch to the 16-step grid; the 16 white keys then toggle the last note played in LIVE at each step. Press ACC again to return to note entry.
- Existing black page-navigation keys move through the pattern. P_SLEN supports up to 64 steps, shown as up to four pages of 16.
- The footer shows the selected mode and loop length; LEDs show the selected note's hits and the page's playhead.
- The selected track owns its own step data. The FM-1 has four simultaneous parts/tracks; the eleven ASH engines are selectable sound engines, not eleven simultaneous sequencer tracks.
- This first grid pass uses one selected LIVE note at a time. Chords and detailed pitch editing remain available in the original piano roll.
- The original DRUM lane grid, piano-roll workflow, REC tap/hold behaviour, SEQ tools, parameter locks, detail editing, undo and project format must remain intact.

### Regression coverage

- Explicit STEP REC entry and return to normal keyboard mode.
- Toggling a note on/off at a step.
- Navigation through pages 2, 3 and 4 for 32-, 48- and 64-step patterns, including page wrap.
- Per-track isolation, including independent LIVE-note memory and footer display.
- Exact loop length for all ten stored divisions.
- Fixed preset-count checks for the ten static ASH banks; SAMPLE is checked as a data-driven bank. Host regression also walks every ASH preset's engine parameter ranges, ADSR, FX sends, filter-envelope and voice-mode values, verifies FM6 factory-patch references, checks GRAIN/SAMPLE sample sources and checks category-table lengths.
- ENGINE preset-browser scope: only the selected engine's factory and user presets appear, the filter follows engine changes, and its 0xFF settings sentinel survives a PER5 round trip while unknown values still normalize safely.
- EQ numeric-boundary checks at INT32 signal limits with all four bands at maximum cut/boost.
- Full regression coverage of the original Felucca recording and DRUM-grid behaviours.

The full host regression suite passed on commit `d402db24`, including the step-grid, per-track isolation, loop-length, preset-bank, EQ-boundary and DRUM-grid interaction checks. This is automated host validation only; do not describe the grid as hardware-validated until it has been exercised on an FM-1.

## Physical control mapping audit

The FM-1 has no dedicated SHIFT button. Do not invent one or reassign a control without checking the existing firmware gestures.

- **EDIT held / locked:** existing engine-selection layer. The white keys select engines in the displayed PRESETS order; KNOB 1 changes engine, KNOB 2 changes preset, and KNOB 3 changes favourite. The ASH regression test now checks that all eleven ASH engines are reachable this way and that changing one track does not alter another.
- **EDIT tap:** continues to navigate the EDIT pages; preserve this behaviour.
- **SEQ layer:** existing sequence tools and LEN / DIV / SWING / GATE controls remain in place.
- **REC layer:** existing recording shortcuts and click / count-in controls remain in place.
- **OCT+ + OCT- held for 1.5 s:** opens the four-band EQ for the selected track, or MASTER EQ from HOME. The four knobs set 60 Hz, 250 Hz, 2.5 kHz and 10 kHz from -12 to +12 dB. Repeat the hold to close; other controls also leave the EQ screen.
- **ENV + black key:** selects one of the eleven ASH engines using the black-key positions in the ASH bank order. Repeating the gesture for the currently selected engine returns to MASTER. A regression test covers all eleven selections and verifies other tracks stay unchanged.
- In pitched STEP REC, the ACC black key switches between original note entry and the ASH 16-step grid.
- **LIVE / REC / STEP:** the footer indicators and sequencer gestures are separate from physical button labels; do not add fictional dedicated mode buttons.

This is an audit of existing mappings plus a regression test, not a claim that the final ASH control layout is complete.

## Work remaining

- Listen to the complete preset banks and the PHYS demos. Static hashes and WAV integrity do not establish musical quality or preset balance.
- Obtain the user's physical FM-1 revision and JEDEC ID, then make and independently verify a full original-flash backup. M-Flasher's latest release notes say its new-chip FM-1 path has not been tested; do not assume restore/write compatibility for `0xB36014` without matching-hardware validation.
- Complete the installer MIDI send-guard PR and run its full regression suite.
- Run a deliberate golden-candidate generation and review if new renders are added; do not rewrite the baseline simply to silence a strict test.
- Validate the complete install/recovery path on matching hardware before any experimental installation. No hardware validation has yet occurred.

## Hardware constraints

- Target: M-VAVE FM-1 only.
- Four musical parts/tracks; each part runs one selected engine at a time.
- The engine interface exposes up to eight voices per part, subject to allocator and engine polyphony limits.
- Seven physical encoders: four parameter knobs plus SELECT, ALGORITHM and PRESETS. Pages/macros can remap them but cannot create extra controls.
- Preserve sequencer, project storage, user presets, USB MIDI, TRS MIDI and editor SysEx protocol.
- GRAIN and some effects have high CPU cost; measure combined worst-case use.
- SAMPLE depends on the actual sample set; do not claim a sound is available unless its sample exists.
- Do not change flash layout, JEDEC handling, bootloader or update behaviour without physical regression tests and a verified recovery route.

## Tempo targets

Common working tempos are **134, 138, 140 and 144 BPM**. Keep the firmware's supported tempo range; do not restrict it to only these four values.

## Release criteria

ASH SYNTH LAB is complete only when:

1. All 11 banks contain varied, valid presets and matching categories.
2. Preset navigation and save/recall work without damaging existing projects or user data.
3. Gestures do not interfere with notes, sequencer, EDIT layers, DRUM quick actions or MIDI.
4. EQ and sound processing pass CPU, memory and audio regression tests.
5. The full automated build and regression suite pass on the release commit.
6. The installable firmware artifact is published and verified.
7. Once the user's FM-1 is available, installation, controls, sound, MIDI sync and recovery are physically tested.

An automated build is not proof of device-level operation. Until the last item is complete, hardware validation remains pending.

## Licensing and attribution

Felucca is GPL-3.0-only. Preserve upstream copyright and licence notices, identify modifications, and retain third-party notices. ASH branding identifies this fork and original contributions; it does not erase upstream authorship or restrict rights granted by the GPL.


## Golden candidate review (2026-12-05)

A golden candidate is generated only by an explicitly marked `[golden-candidate]` push or a manual workflow dispatch with `update_golden=true`. The generated file is an artifact for review; it is not automatically committed or accepted as the new sound baseline.
