# ASH SYNTH LAB — Beta final implementation plan

Status: preparation branch. RGB565 palette is integrated into the existing four-track MIXER, HOME track lanes, melodic piano roll, DRUM grid and per-track EQ title. Eleven-track architecture, dedicated track-select keyboard modifier, remaining track-aware UI and expanded sample banks remain incomplete. No missing feature is being represented as finished.

Base candidate: `d0fe6c44a5d29f4083aaaaeb90c19c75b5dff4b7`
Preparation branch: `ash-synth-lab/beta-final-prep`

## Required work

### 1. Eleven independent tracks
- Expand the full application model from four to eleven: engine state, sequencer, MIDI routing, mixer, song/chain, recording, automation, preset/project save/load and all UI selectors.
- Every track needs its own engine, patch, parameters, 64-step pattern, level/mute/pan, EQ and effect settings.
- Keep the total sounding-voice budget explicit and measured. Eleven tracks must not imply eight independent full voice banks.
- Preserve old four-track projects through explicit versioned migration.
- Audit every NPART/NTRK-dependent allocation and loop. At baseline NPART=4, NTRK=NPART, and engine state is allocated per part; changing a constant alone is unsafe.

### 2. Persistent track colours
The RGB565 palette is prepared in `firmware/src/track_colors.h` for the FM-1 LCD:
- T1 red #E65353
- T2 amber #E6A23C
- T3 green #39A879
- T4 blue #438DDB
- T5 violet #A678D4
- T6 cyan #36BFC4
- T7 pink #D96A9B
- T8 lime #A5B84A

Integrated so far: track identity marker, icon and label tint in the four-track MIXER and HOME lanes; per-track colour for melodic piano-roll notes and slides; DRUM grid lane labels and hits; and the per-track EQ title. Still to integrate: remaining track-aware editing/effects/song screens, multi-track overlap visualization, selected-track identity across all views and tracks 5–11 after the architecture expansion. Selected/inactive states must remain legible; colour must not be the only indication of track identity. Add render/golden tests for all track-aware screens and all eleven tracks.

### 3. Drum and sample expansion
- Retain the current eight-lane DRUM engine and its synthesized/modelled sound options.
- Audit actual firmware flash layout, sample region allocation, RAM and CPU before adding a larger 808/909-inspired sample bank.
- If the full palette does not fit, prioritize a compact curated set of original or properly licensed kick, snare, clap, closed/open hat, tom, rim and percussion sounds.
- Do not claim a full Ableton-style sampled library unless samples, storage, playback and on-device selection are implemented and tested.
- Preserve all required licensing and attribution.

### 4. Features in the integrated candidate that must remain
- Independent EQ per track plus separate master EQ.
- Independent Filter Delay while preserving the original Delay.
- 64-step sequencer, four pages of 16, reachable from physical controls.
- Reliable save/load of the complete project state.
- MIDI USB/TRS clock and transport.
- ASH SYNTH LAB / ASH AUDIO LAB identity, while preserving upstream copyright, notices and licences.

## Implementation order
1. Keep the current four-track candidate separate while it is validated.
2. Map all track-count assumptions, arrays, static pools, serialization formats, MIDI routing and UI selectors.
3. Produce RAM/flash/CPU budgets for eleven tracks, engine pools, EQ, sequencer, automation and shared voices.
4. Implement eleven-track state/routing and backward-compatible project migration.
5. Integrate the prepared eleven-colour palette throughout the UI and add render/golden tests.
6. Audit flash/sample capacity and implement only the sample expansion that fits.
7. Run host regressions, migration tests, MIDI/routing tests, UI render/golden tests, target build and target budget checks.
8. Validate controls/audio on the physical FM-1. Review the exact M-Flasher write plan before any write; do not flash the bootloader.
9. Publish one release candidate only after all checks pass and its artifact matches the exact source commit.

## Acceptance checklist
- [ ] Eleven tracks independently selectable, editable, sequenced, mixed, muted and playable within measured shared voice budget.
- [ ] All eleven tracks preserve patterns/settings through save, power cycle and load.
- [ ] Four-track projects migrate without loss.
- [ ] MIDI routing and transport/clock work for all eleven tracks.
- [ ] Eleven colours are consistent and legible throughout track-aware UI (palette has eleven entries; current firmware uses four, integrated in MIXER, HOME, piano roll, DRUM grid and per-track EQ title).
- [ ] Per-track EQ/master EQ and Filter Delay/original Delay remain independent.
- [ ] 64-step patterns work from physical controls.
- [ ] Drum/sample palette fits measured flash, RAM and CPU and has a usable selection workflow.
- [ ] All regressions pass; no missing golden renders or unexplained target-budget regressions.
- [ ] Exact release artifact matches the tested source commit.
- [ ] Physical update plan reviewed before any write.
