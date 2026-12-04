# ASH SYNTH LAB

**ASH AUDIO LAB — custom firmware and sound-design project for the M-VAVE FM-1**

- Project: **ASH SYNTH LAB**
- Brand: **ASH AUDIO LAB**
- Artist / sound-design identity: **ASH** (`@ash_techno`)
- Firmware base: Felucca by Leo Kuroshita / Hügelton Instruments
- Musical direction: dark hypnotic techno, hardgroove, tribal rhythm, deep bass, metallic stabs and evolving textures.

## Goal

Deliver one complete, stable ASH firmware build before the user's FM-1 arrives. Development should be grouped into coherent blocks, integrated, then compiled and regression-tested together. A physical FM-1 is still required for final hardware validation.

Serum, Diva and contemporary underground techno are sonic references only. ASH presets must be original designs; do not copy proprietary code, samples or protected presets.

## Verified implementation snapshot

Current development branch: `ash-synth-lab/next-batch` (validation PR #3 is draft; do not merge until CI is clean).

- ASH preset wrappers are present for all **11 target families**: ANALOG (20), PHASE (10), LOFI (10), TRIO (10), WHEEL (10), NOISE (10), VOICE (9), PHYS (14), FM6 (16), GRAIN (8) and SAMPLE (13 after preserving the retired PERC compatibility slot). These are source-code preset counts, not a claim that every sound has been auditioned on an FM-1.
- The sequencer footer now identifies LIVE / REC / STEP on the piano roll and displays loop steps plus exact 4/4 bar length using all ten stored divisions. Existing Felucca recording gestures are preserved; the added tests cover the mode labels, step recording and loop arithmetic.
- The editor mock is being synchronised with the firmware preset banks.
- Recent regression fixes preserve SAMPLE's legacy PERC index and update the PHYS / NOISE wrapper checks. The current GitHub run has completed firmware compilation and is in the regression-test stage; its final result and detailed failures are still pending. No installable artifact is approved yet.
- The firmware has not been installed or physically tested on the user's FM-1.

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


## ASH step-sequencer target (design agreed; not implemented yet)

The intended workflow is a step grid usable with the FM-1's existing keys and controls only. Do not add imaginary STEP/LIVE buttons or change the physical panel.

- LIVE remains the normal playing state when the step grid is not active.
- SEQ opens the sequencer using its existing navigation behaviour; it must not be repurposed as a new physical mode button.
- In the ASH step-grid view, the playable keys represent 16 steps at a time. A step toggles the selected sound on/off at that position.
- Pattern length is selectable as 16, 32, 48 or 64 steps (one to four 16-step pages). The visible page is selected with an existing key/control mapping; no new page button is introduced.
- Each selected track/sound has its own step positions. Selecting another track/engine/sound must not overwrite the previous sequence.
- The current page and total pattern length must be visible, and the playhead must follow playback across page boundaries.
- Preserve the original piano-roll note-entry workflow, DRUM lane grid, REC tap/hold behaviour, SEQ tools, parameter locks, detail editing, undo and project compatibility. The new grid must be an explicit, reversible view, not a replacement that silently removes these features.
- The FM-1 has four simultaneous parts/tracks. The eleven ASH engines are selectable sound engines, not eleven simultaneous sequencer tracks. Each of the four tracks can select an engine and retain its own sequence.

### Implementation constraint confirmed in source audit

Felucca already has a 16-step paged grid for DRUM tracks (grid_on currently returns true only for drum_track(TSEL)). Its key mapping includes page navigation and lane selection. Pitched tracks currently use the piano roll instead. Therefore the ASH feature is an extension of the existing grid/input/rendering path to pitched tracks, with a safe way to select the step-grid view; it is not a new sequencer engine and must not be implemented by changing drum_track globally. Add regression tests for all four lengths, page navigation, hit toggling, per-track isolation, playback LEDs and returning to piano-roll/live playing.

## Work remaining

- Create and curate ASH sound banks for FM6, SAMPLE, VOICE, WHEEL, GRAIN, PHYS and NOISE.
- Validate preset values against each engine's parameter ranges and category table.
- Make preset browsing stay within the selected engine's bank while preserving factory presets, user presets, project compatibility and editor protocol.
- Finalise control gestures. Preserve existing EDIT-held engine selection unless a tested replacement is ready. ENV + black-key entry/exit is a proposal and must be checked against existing layers and quick actions.
- Implement a genuine user-facing EQ only after defining its signal path, bands, ranges and CPU cost. OCT+OCT− long press (~1.5 s) is a proposed gesture, not an existing EQ feature.
- Add automated tests for bank boundaries, engine switching, gesture timing, simultaneous key presses, preset recall and backwards compatibility.
- Update the editor/mock and documentation consistently to ASH SYNTH LAB / ASH AUDIO LAB.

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
