# ASH SYNTH LAB — Keyboard, track control and sound-library specification

Status: design specification for beta-final preparation. Do not treat proposed key combinations or sound banks as implemented until integrated and tested on the physical FM-1.

## 1. Keyboard modes and black-key workflow

The normal keyboard must remain a playable keyboard: with no modifier held, keys send notes to the selected track.

### Existing behavior in the current firmware (verified in source)
- GLO layer + black keys 1–4 toggles MUTE for tracks 1–4.
- GLO layer + white keys F3–B3 solos tracks 1–4 while held.
- GLO + C4 unmutes all tracks.
- EDIT layer + black keys are engine-specific quick actions. At present, the implemented action set is the DRUM engine's eight lane mutes; the other synth engines do not yet expose a general 11-engine selector there.
- The current project has only four tracks. The current GLO mute map is therefore limited to four tracks.
- These existing GLO/EDIT gestures must not be silently repurposed.

### User-requested behavior to implement
- Preserve ordinary note playing when no modifier is held.
- Add a dedicated modifier gesture for selecting tracks with black keys, with one key per track. The user's target is eleven independent tracks; expand the map if 12/16 tracks pass the hardware budget.
- Keep MUTE/UNMUTE separate from SELECT: selecting a track must never mute it, and muting must never change the selected track.
- Add the agreed Shift-style engine-selection mode: while the modifier is held, black keys 1–11 select one of the 11 requested synthesis engines for the selected track. ENV + a black key enters/exits the selected synth's editing/selection mode as agreed. The normal keyboard remains playable when the modifier is not held.

#### Proposed black-key map: eleven synth engines, DRUM kept separate

The current registry has eleven synth families suitable for this selector. Keep the existing stored engine IDs unchanged; this is a UI order only:

| Black key | Engine | Stored engine ID |
|---:|---|---:|
| 1 | ANALOG | 0 |
| 2 | FM6 | 12 |
| 3 | PHASE | 2 |
| 4 | LOFI | 3 |
| 5 | SAMPLE | 4 |
| 6 | VOICE | 5 |
| 7 | TRIO | 6 |
| 8 | WHEEL | 7 |
| 9 | GRAIN | 8 |
| 10 | PHYS | 9 |
| 11 | NOISE | 11 |

DRUM (stored engine ID 10) is deliberately not one of the eleven synth choices because the live rig uses the Roland TR-8 for drums. Keep DRUM available in the existing PRESETS/engine browser and preserve old projects and presets that use it; do not delete or renumber it. Optional SLICE/ADPCM engines remain outside this eleven-key synth map unless a later hardware-budget and workflow decision changes it.

The sound-bank audit currently expects ten fixed ASH C preset banks of 24 patches each (240), plus 19 generated ASH SAMPLE profiles: 259 ASH synth patches in total, before the separate ten DRUM kits. This is a static inventory, not a claim that every patch has been auditioned on the physical FM-1.
- The exact physical modifier/button binding must be reconciled with the FM-1 button matrix and existing GLO/EDIT layers before implementation. Do not assign a nonexistent SHIFT button or guess that SEL/GLO/ENV is the correct physical binding.
- Show selected track, mute state and selected engine clearly on screen and LEDs; prevent modifier combinations from generating accidental notes.
- In the 64-step sequencer, keep the 16 white keys as the step grid on the current page; page navigation and drum-lane selection must remain available without colliding with track/engine selection.

Acceptance:
- Demonstrate every track's selection and mute independently on the physical FM-1.
- Demonstrate all 11 engine choices on the black keys with the agreed modifier behavior.
- Verify that normal keyboard playing is unchanged when no modifier is held.
- Test simultaneous presses, modifier release, key-matrix ghosting and accidental-note prevention.
- Verify track selection/mute/engine states survive the intended save/load workflow where applicable.


## 2. Track count and performance target

- The user's target is eleven independent tracks; consider 12/16 only after the eleven-track target is stable.
- Do not treat eleven as a proven hardware maximum. First implement and validate the eleven-track target, then benchmark 12- and 16-track metadata/sequencing/mixer configurations.
- Track count and simultaneous sounding polyphony are separate budgets. Eleven or sixteen tracks do not mean that all tracks can render full independent polyphony at once.
- Use a shared, measured voice pool with deterministic voice stealing/priority, per-track mute/solo/level/pan, and CPU-load telemetry or a documented safety margin.
- Choose the highest stable track count only after worst-case engine/effect combinations, MIDI, sequencing, and UI tests on the target. If 12/16 tracks fit as sequencer/mixer tracks but not as simultaneous synth voices, make that distinction explicit.

## 3. Original ASH sound-bank structure

Create banks as original ASH patches and/or sample kits, not copies of other artists' released sounds or proprietary presets.

### Artist-reference folders (inspiration only)
- Setaoc Mas — dark, hypnotic, restrained pressure and evolving textures.
- Chlär — driving, tight, percussive hardgroove and rolling bass.
- John Amasté — rhythmic, groove-led techno with strong low-end movement.
- Óscar Mulero — dark, restrained, atmospheric and industrial-leaning techno.
- Future.666 — raw, forceful, hypnotic and industrial-leaning energy.
- René Wise — deep, minimal, hypnotic groove, precise percussion and rolling low-end.
- Yanamaste — deep, hypnotic, spatial and evolving textures.

These are descriptive creative directions, not artist-endorsed packs and not exact soundalikes. Use original synthesis, parameter design and properly licensed/original samples.

### Drum and percussion folders
- KICKS: deep/sub, punchy, hard, distorted, rumble-friendly, short/tight.
- SNARES: acoustic-style, electronic, clap-layered, rim/snare hybrids.
- CLAPS.
- CLOSED_HATS.
- OPEN_HATS.
- RIDES.
- SHAKERS.
- TOMS: low, mid, high, tuned and industrial.
- RIMS / CLAVES.
- PERCUSSION: tribal, metallic, hand drums, bells, congas.
- FX / RISERS / IMPACTS / NOISE.
- DRUM_KITS: curated combinations in 808/909-inspired directions, without claiming to reproduce a full commercial sample library.

### Synth folders
- BASS / SUB / RUMBLE.
- HYPNOTIC_SEQUENCES / ARPEGGIOS.
- STABS / CHORDS.
- LEADS / MONO.
- PADS / DRONES / ATMOSPHERES.
- METALLIC / PERCUSSIVE_SYNTHS.
- FM / PLUCKS / BELLS.
- TEXTURES / NOISE / FIELD-STYLE FX.

Each bank should include sensible naming, tempo/key tags where relevant, category tags, and a consistent save/load/copy workflow. Users must be able to save their own patches and kits into user banks.

## 4. Memory and sound-library strategy

- The FM-1 platform research identifies 1 MiB SPI NOR flash and no SD card. The exact usable space depends on the firmware image, boot/recovery areas, VM/project storage and sample allocation.
- Do not assume a folder of WAVs can simply be copied onto the device. Sample data consumes flash and may also require RAM buffers and CPU for decoding/playback.
- Prefer compact, original, loopable one-shots; mono where appropriate; trim silence; use appropriate sample rates/bit depths and compression only if the decoder's CPU cost is measured.
- Use procedural synthesis/modelled percussion for categories that can be generated without storing large samples.
- First produce a flash map and measure remaining space after the release firmware, presets, projects and recovery-safe regions. Then decide how many sample slots/kits can be resident.
- Keep category/folder metadata small; load/stream samples only if the actual firmware architecture supports it safely.
- Do not claim a complete 808/909 sample collection or Ableton-scale library until the assets, storage, playback, browsing and performance are actually implemented and tested.

## 5. Existing features that must remain

- Eleven-track target with a measured path to 12/16 if stable.
- Eleven requested engine families accessible from the black-key workflow.
- Independent per-track EQ and separate master EQ.
- Independent Filter Delay and original Delay.
- 64-step sequencer.
- Reliable complete-project save/load and migration of four-track projects.
- USB/TRS MIDI clock/transport as supported by the hardware and firmware.
- Track colour identity, mute/solo, selection and clear status.
- ASH SYNTH LAB / ASH AUDIO LAB branding and all required upstream legal notices.

## 6. Required engineering checks

- Audit the actual FM-1 hardware matrix and the existing firmware's key event mapping before binding modifiers.
- Audit CPU, RAM, flash and voice allocation; include worst-case tests with all tracks active, per-track EQ and effects.
- Test project versioning and migration.
- Add automated tests for key-combo handling, track selection/mute, engine assignment, save/load, bank navigation and render/golden UI states.
- Physical device review required before calling the workflow complete.


## 4. Tempo workflow — contextual, never an always-on SELECT function

- Keep the general SELECT control OFF by default. It must not change BPM while browsing sounds, editing synth parameters or navigating pages.
- Do not map the general SELECT encoder to BPM. This was confusing during performance and caused accidental tempo changes.
- At rhythm creation/start, provide a quick contextual tempo choice for **134 / 138 / 140 / 144 BPM**. The exact physical entry gesture must be reconciled with the FM-1 matrix; it must not occupy a permanent knob assignment.
- After the quick choice, the tempo remains visible in the header but is changed deliberately from the dedicated CLOCK page (KNOB 1) or the agreed explicit tap-tempo gesture.
- GLO + SELECT must not silently change BPM. The UI hint must identify the dedicated CLOCK control.
- Save the selected BPM with the project and keep external MIDI clock/transport behavior consistent with the chosen tempo.
- Regression tests must prove all four quick choices, BPM persistence, CLOCK-page adjustment, external clock behavior, and no BPM change from SELECT turns on ordinary pages or while changing engines/presets.
