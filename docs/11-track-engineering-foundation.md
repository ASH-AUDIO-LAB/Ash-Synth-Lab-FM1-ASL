# ASL GOLD — 11-track engineering foundation

**Status:** source audit and implementation design; no firmware behaviour is changed by this document.  
**Target:** M-VAVE FM-1  
**Working branch:** `asl-gold-11-track-foundation`

## Objective

Investigate eleven genuinely independent audio tracks: each track owns a sound/engine selection, pattern, level/pan/mute, track processing and automation. These must be audio-producing tracks, not eleven MIDI-output lanes and not eleven aliases for the existing four parts.

The existing four-part BETA remains the compatibility reference. Do not change the default branch or replace its installer while this work is experimental.

## What the current source actually enforces

The current `firmware/src/core.h` defines:

- `NPART 4` and `NTRK NPART`: track count and synth-part count are the same constant.
- `NVOICE 8`: eight voice slots per part, with the comment explicitly stating that the sounding-voice budget is shared across all parts.
- Each `track_t` owns its engine/preset, parameter array, voice slots, 64-step pattern, sequencer runtime, LFO, arp, mix/insert state and modulation state.
- The song chain stores one project-slot selection per `NTRK` track.
- MIDI channel routing and multiple four-channel input banks are written around four-part blocks.

The current `project.c` formats serialize four track records. FUN10's motion store is a fixed 388-byte structure with 128 events; its own comments describe four tracks × 64 steps. The project format has reserved capacity for parameter growth, but that is not evidence that eleven complete track records fit or that older formats can be expanded in place.

The sequencer in `seq.c` iterates the `trk[]` collection and performs note scheduling in the audio interrupt. Changing the constant alone would therefore alter every array, loop, index, MIDI route, UI assumption, song-chain row and persistence layout that depends on `NTRK`.

## Resource implications

A step record is currently 11 bytes (`note[4]` plus seven scalar fields), so 64 steps consume 704 bytes per track before alignment and runtime state. Moving from four to eleven tracks adds at least 4,928 bytes of raw step storage alone.

The existing eight-voice shared budget is a separate constraint. Eleven independent track sequencers do not automatically provide eleven simultaneous pitched voices. A viable design must explicitly decide and test voice allocation, stealing, mono fallback, drum voice accounting and release tails across all eleven parts. No code may silently imply that eleven tracks each receive eight simultaneous voices.

The current host baseline records `cpu/mix/3parts_full_drums = 1574` instructions per sample in its host measurement, while `tests/target_budget.txt` records a target loop-cost budget for the audio interrupt. Neither file measures an eleven-track worst case. The four-part baseline cannot be extrapolated linearly: idle-track overhead, engine-specific DSP, inserts, modulation, reverbs and voice stealing interact.

## Work committed on the Gold branch

The branch now contains these preparatory code changes (runtime track count remains four):

- Voice busy/victim scans, per-track MIDI arp clocks, arp stop handling and MIDI input routing use the runtime track dimension (`NTRK`).
- Engine state pools and CPU2 render-state copies are sized by `NTRK`, rather than the old fixed part macro.
- FUN1..FUN10 track arrays, FM6 patch offsets, MIDI metadata and the FUN10 chain record have explicit frozen four-track layouts. Old projects initialise any additional runtime tracks with safe defaults; the FUN10 writer refuses a non-four-track runtime instead of silently truncating data.
- Project storage can now carry a payload up to 12,032 bytes in a power-safe three-sector A/B copy. The extra sectors are allocated per project slot at 0xE8000..0xF7FFF; 0xF8000..0xFBFFF remains reserved. Legacy project writes still erase/write only their original first sector.
- A compile-time size assertion checks that the proposed eleven-track Gold project schema fits that expanded payload. A host regression for extended readback and torn-write recovery has been added, but has not yet been executed.

## Resource implications

The naive eleven-times-largest engine pool would reserve 141,768 bytes in the default build (146,784 with ADPCM), versus 51,552 bytes at four tracks. The Gold allocator now reserves 44,064 bytes by default (44,976 with ADPCM), with at most two tracks holding large engine states simultaneously. The Gold linker map shifts the SRAM split to 108 KiB RAM / 324 KiB pool while leaving the stable 72/360 KiB map untouched. The target build must retain at least 8 KiB of pool headroom and 4 KiB of .bss headroom.

The FUNB serializer and motion wire schema now exist, but they are not yet connected to the project save/load UI, retained slot cache or autosave path. The current firmware still runs four tracks; the Gold codec is an isolated, testable schema foundation, not a claim that eleven audio tracks are already playable.

## Required implementation sequence

1. **Track-count dependency inventory:** find every `NPART`, `NTRK`, literal 4, four-channel MIDI block, fixed four-track loop, UI track selector and serialized four-record assumption. Classify each as audio, UI, MIDI, storage, editor or test.
2. **Runtime separation:** introduce an explicit track count (11) without conflating it with the voice budget. Keep a single bounded global voice allocator and define deterministic voice ownership/stealing across tracks. Preserve the old four-track configuration as a compile-time regression target.
3. **Sequencer:** make all eleven patterns independent, retaining 64-step length, per-track LEN/DIV/SWING/GATE, conditions, probability, ratchets, nudge and motion. Ensure transport scheduling remains bounded inside the audio interrupt.
4. **Mix and DSP:** render/mix eleven track states with per-track level, pan, mute, sends and inserts. Measure worst-case combinations on the actual target; do not enable expensive engines on every track by default without evidence.
5. **Persistence migration:** define a new versioned project format for eleven records. Read old four-track projects unchanged and initialise tracks 5–11 to safe defaults. Add round-trip, corruption, downgrade/refusal and flash-capacity tests. Extend song-chain and motion storage deliberately.
6. **Controls/UI:** expose all eleven tracks using the existing physical controls and display; no imaginary buttons or crossfader. Track selection must not accidentally alter BPM.
7. **Verification:** host tests, target build, map/stack/RAM/flash review, CPU stress tests and physical FM-1 checks. Publish no installer as GOLD until all gates pass.

## Acceptance tests for a real eleven-track result

- Eleven independently selectable engine/preset states and eleven independent 64-step patterns exist in one project.
- All eleven tracks can be armed, sequenced and mixed at once; no track is merely a MIDI destination.
- A test pattern with a distinct audible event on every track proves that all eleven audio paths reach the master in the same playback window.
- Voice allocation and stealing are deterministic and documented under overload.
- Save, power-cycle, reload and backup/restore preserve all eleven track states.
- Existing four-track projects and the known-good BETA installer remain intact.
- Worst-case target CPU, RAM, flash and audio-underrun measurements pass on a physical FM-1.

## Honest status

The current mainline is a four-part firmware. Eleven real audio tracks are **not implemented** by changing `NPART` or `NTRK`, and the existing eight-voice shared budget is not proof of eleven simultaneous synth voices. This branch records the engineering work required to make the expansion real without disguising MIDI lanes as audio tracks or breaking existing projects.
