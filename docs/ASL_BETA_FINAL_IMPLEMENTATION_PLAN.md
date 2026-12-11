# ASH SYNTH LAB — Beta final implementation plan

Status: preparation specification only. This document does not claim that the features below are implemented.

Base candidate: `d0fe6c44a5d29f4083aaaaeb90c19c75b5dff4b7`
Preparation branch: `ash-synth-lab/beta-final-prep`

## Release goal

Deliver one integrated ASH SYNTH LAB beta for the M-VAVE FM-1 that includes the agreed workflow and features, while preserving boot/recovery safety, existing project compatibility, and the target's CPU, RAM, and flash limits.

## Required feature set

### 1. Eight independently playable tracks

- Raise the current four-track model to eight tracks across the complete application, not only the UI.
- Each track must retain independent engine selection, preset, parameters, sequencer pattern (64 steps), mute/level/pan, EQ, effects sends, and save/load state.
- Update MIDI input routing, MIDI clock/transport, track selection, song/chain playback, recording, automation/motion data, and project serialization consistently.
- Preserve the existing four-track project format through an explicit migration path. Never reinterpret old project bytes as an eight-track project.
- Keep the total voice budget explicit and bounded. Eight tracks must not imply eight full voice banks if the hardware budget cannot sustain that; voice allocation policy must be measured and documented.
- Audit per-track engine state allocation before increasing arrays. Current source uses NPART to size engine memory pools and several runtime structures; simply changing NPART from 4 to 8 risks doubling RAM use.

### 2. Persistent track identity colours

Use the agreed palette:
- Track 1: red #E65353
- Track 2: amber #E6A23C
- Track 3: green #39A879
- Track 4: blue #438DDB
- Tracks 5–8: choose distinct, readable colours with sufficient contrast, and document them before implementation.

Apply track identity consistently to sequencer notes/steps, track selection, mixer/volume, editing, EQ and effects views, and any track-labelled status UI. Multiple tracks visible together must remain distinguishable. Use the FM-1 RGB565 display path and retain readable text/selection contrast.

### 3. Drum and sample expansion

- Retain the current eight-lane DRUM engine and its existing synthesized/modelled sound options.
- Audit actual firmware flash layout, sample region allocation, RAM and CPU before adding a larger 808/909-inspired sample bank.
- If the full sample palette does not fit safely, prioritize a compact, curated set of original or properly licensed kick, snare, clap, closed/open hat, tom, rim and percussion sounds.
- Do not claim a full Ableton-style sampled library unless the samples, storage, playback, and user-facing selection workflow are actually present and tested.
- Preserve attribution and licensing for all third-party assets.

### 4. Existing beta features to retain

- Independent EQ for each track plus separate master EQ.
- Independent Filter Delay while preserving the original Delay.
- 64-step sequencer with all pages reachable on the physical FM-1 controls.
- Save/load behavior that reliably stores and restores the complete project state.
- Existing MIDI USB/TRS clock and transport behavior.
- ASH SYNTH LAB / ASH AUDIO LAB branding; do not reintroduce Felucca as the product identity. Preserve upstream legal notices and attribution.

## Implementation order

1. Freeze and validate the current four-track candidate separately; do not modify its branch or artifacts while the final-beta work proceeds.
2. Map every four-track assumption and every NPART/NTRK-dependent allocation, serialization field, loop, MIDI route, UI selector, and song structure.
3. Produce RAM/flash/CPU budget estimates for eight tracks, including engine memory pools, per-track EQ, sequencer/motion state, and shared voice allocation.
4. Implement the eight-track data model and backward-compatible project migration.
5. Implement end-to-end eight-track routing and UI selection; add automated tests for all eight tracks.
6. Implement and test the eight-colour track identity system across all track-aware screens.
7. Audit flash and sample capacity; implement only the sample expansion that fits measured limits.
8. Run host regressions, project migration tests, MIDI/routing tests, UI render/golden tests, target build, static target budget checks, and physical-device audio/controls review.
9. Produce one release candidate only after all checks pass; do not distribute intermediate builds as final.

## Acceptance checklist

- [ ] Eight tracks can be independently selected, edited, sequenced, mixed, muted, and played at once within the declared shared voice budget.
- [ ] Each track's 64-step pattern and settings survive save, power cycle, and load.
- [ ] Existing four-track projects migrate without losing their original four tracks or global settings.
- [ ] MIDI channels/routes address all eight tracks correctly; transport/clock remains stable.
- [ ] Each track colour is consistent on every relevant screen and remains legible.
- [ ] Per-track EQ and master EQ remain independent.
- [ ] Filter Delay and original Delay remain independent.
- [ ] Drum/sample expansion fits measured flash, RAM, and CPU limits and has a usable selection workflow.
- [ ] All automated regressions pass; no missing golden renders or unexplained target-budget regressions.
- [ ] The exact release artifact is validated against the exact source commit.
- [ ] Physical FM-1 update plan is reviewed before any write; bootloader is not flashed as part of the firmware update.

## Known architecture constraint at the preparation baseline

At the base candidate, `firmware/src/core.h` defines `NPART=4` and `NTRK=NPART`. `firmware/src/engines.c` allocates engine memory as `eng_mem[NPART]`. The track structure also contains per-track voices and a 64-step pattern. Therefore, an eight-track change must be a measured architecture refactor, not a cosmetic change to the track-count constant.
