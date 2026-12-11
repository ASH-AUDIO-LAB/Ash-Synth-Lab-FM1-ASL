# ASH SYNTH LAB — Keyboard, track control and sound-library specification

Status: design specification for beta-final preparation. Do not treat proposed key combinations or sound banks as implemented until integrated and tested on the physical FM-1.

## 1. Keyboard modes and black-key workflow

The FM-1 has 27 keys: 16 white and 11 black. Normal playing must remain available: when no modifier is held, all playable keys send notes to the selected track.

Separate two concepts so they do not get conflated:
- Track selection/activation: chooses which of the eight-or-more musical tracks is being edited or played.
- Engine selection: chooses which synthesis engine/family is assigned to the selected track. The user previously requested 11 engine families, mapped to the 11 black keys.

Proposed functional mapping to validate against the real button matrix:
- Hold SEL as the modifier and press black key 1–8: select track 1–8. Selection changes the active edit/record target but does not mute it.
- Hold GLO and press black key 1–8: mute/unmute that track. Provide a clear on-screen and LED state.
- Hold ENV and press black key 1–11: choose/assign one of the 11 sound engines to the currently selected track; show engine name and track number on screen.
- Normal keyboard mode remains note playing. Modifier + black key actions must not trigger stray notes.
- If the user-approved historical modifier differs from SEL/GLO/ENV, preserve the intended behavior and adjust the physical binding; do not silently repurpose the controls.
- The remaining black-key combinations can be assigned to track pages/bank navigation only after the eight-track workflow is proven.
- The 16 white keys in sequencer mode remain the 16 step positions for the current page; 64-step patterns remain four pages of 16. The 11 black keys can be contextual tools only when a modifier is held.

Acceptance:
- Select every track using the physical black keys without entering notes.
- Mute/unmute each track without changing selection.
- Assign each of the 11 engines to the selected track.
- Return to ordinary keyboard playing with one release/exit action.
- UI and key LEDs clearly show selected track, mute state and engine.
- Test modifier combinations, simultaneous presses, key matrix ghosting and accidental-note prevention on the actual FM-1.

## 2. Track count and performance target

- The user's target is to exploit the FM-1 as far as the hardware allows, preferably beyond eight tracks if measurements support it.
- Do not hard-code eight as a proven hardware maximum. First implement and validate eight tracks as the minimum requested architecture target, then benchmark 12 and 16-track metadata/sequencing/mixer configurations.
- Track count and simultaneous sounding polyphony are separate budgets. Eight or sixteen tracks do not mean that all tracks can render full independent polyphony at once.
- Use a shared, measured voice pool with deterministic voice stealing/priority, per-track mute/solo/level/pan, and CPU-load telemetry or a documented safety margin.
- Choose the highest stable track count only after worst-case engine/effect combinations, MIDI, sequencing, and UI tests on the target. If 12/16 tracks fit as sequencer/mixer tracks but not as simultaneous synth voices, make that distinction explicit.

## 3. Original ASH sound-bank structure

Create banks as original ASH patches and/or sample kits, not copies of other artists' released sounds or proprietary presets.

### Artist-reference folders (inspiration only)
- Staoc Mas — dark, hypnotic, tribal/industrial textures.
- Chlär — driving, tight, percussive hardgroove and rolling bass.
- Yanamaste — deep, hypnotic, spatial and evolving textures.
- Óscar Mulero — dark, restrained, atmospheric and industrial-leaning techno.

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

- Eight-track minimum target with a measured path to 12/16 if stable.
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
