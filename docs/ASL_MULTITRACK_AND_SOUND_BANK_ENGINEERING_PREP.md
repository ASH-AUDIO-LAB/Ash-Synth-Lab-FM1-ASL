# ASH SYNTH LAB — Multitrack and sound-bank engineering prep

Status: engineering preparation only. This document records source-verified constraints and a staged implementation plan. It does not claim that 11 tracks or new sound banks are already implemented.

## 1. Source-verified hardware/software constraints

- Current firmware defines `NPART=4`, `NTRK=NPART`, and `NSTEP=64` in `firmware/src/core.h`.
- The retained FUN7 serialized layout is fixed at 3388 bytes (`PROJ_STORE_V7`, statically matched to the frozen FUN6-era struct size) and contains four track records. The current storage object is 3840 bytes for FUN10; that newer envelope is not a license to enlarge the historical FUN7 layout in place. Eleven-track projects need a new versioned format and explicit migration tests.
- `firmware/src/engines.c` allocates one `ENG_MEM_PART=12888` byte state region per part in the default build. Four parts reserve 51,552 bytes; eleven would reserve 141,768 bytes (+90,216 bytes), before considering other RAM pools and stack/ISR headroom.
- The voice allocator uses a shared total budget of `NVOICE=8` sounding voices across parts. Increasing track count must not be presented as increasing simultaneous polyphony.
- The DRUM engine is already a synthesized/modelled 8-lane engine: KICK, SNARE, CLAP, closed hat, open hat, TOM, RIM and BELL. It includes STD and model-kit options (including DEEP, TIGHT and PERC). This is not a full sampled 808/909 WAV library.
- Existing sample storage and flash usage must be mapped from the target linker output before adding sample assets. The FM-1 flash device is 1 MiB; package size is not a valid proxy for free sample space.

## 2. Eleven-track architecture — required work before changing NPART

1. Inventory every array, loop, bit mask, MIDI channel map, UI selector, track-index clamp, engine-state pool, audio render path, song/chain structure and save/load format that assumes four parts.
2. Introduce a versioned project format for eleven tracks. Preserve FUN1–FUN7 readers and add explicit migration tests. Do not enlarge a buffer or change `NPART` without recalculating the complete flash/RAM layout.
3. Separate track count from sounding voice count. Keep the eight-voice shared pool initially; benchmark voice stealing, fairness and priority with eleven active sequencers.
4. Calculate RAM budget at 4/11 tracks, including engine memory, track structs, step arrays, MIDI/automation state, EQ and effects. Include worst-case stack and ISR headroom.
5. Calculate flash/project-slot budget for four vs eleven track patterns and motion data. FUN7 is a frozen four-track format; create a new versioned format for eleven tracks and preserve FUN1–FUN7 readers.
6. Only after host tests pass, benchmark 11-track worst-case audio on the FM-1. Consider 12/16 metadata/sequencer tracks only after 11 is stable; distinguish sequencer tracks from simultaneously sounding voices.
7. Keep the 4-track release candidate isolated until the expanded architecture is tested. No unverified multiptrack build should replace the known candidate.

### 2.1 First-pass source inventory (current four-track implementation)

The first source pass confirms that an eleven-track change is cross-cutting; it is not a one-line constant change:

- `firmware/src/core.h`: `NPART=4`, `NTRK=NPART`, `NSTEP=64`; each track struct contains its own `NVOICE` voice slots. The audio allocator still enforces a shared total of eight simultaneously sounding voices across all parts.
- `firmware/src/engines.c`: engine-state pools and ownership are allocated as `eng_mem[NPART]`; power-on engine defaults are a fixed `TRK_DEF[NPART][3]`.
- `firmware/src/voice.c`: global voice allocation scans all parts and their voice slots; per-track spread and MIDI bend state also scale with `NTRK`.
- `firmware/src/project.c`: every retained FUN project reader/writer has track-sized records, FM6 patch data, MIDI channel data and size/offset calculations tied to `NTRK`; the stored `parts` field is validated against the current `NPART`. The historical FUN7 layout is fixed at 3388 bytes and stores four track records; the current FUN10 storage object is 3840 bytes. Eleven-track records require a new versioned layout and recalculated storage/flash budget, not an in-place FUN7 edit.
- `firmware/src/seq.c` and `firmware/src/song_chain.c`: held-key state, last-note memory, MIDI grids, note ownership, per-track steps, section timing and chain slots are track-indexed. Some paths intentionally use `NPART` for audio parts and others use `NTRK` for sequencer/MIDI tracks; these distinctions must remain explicit.
- `firmware/src/fx.c`, `motion.c`, `mod.c`, `settings_persist.c`: per-track EQ, insert state, CPU cost, automation, modulation and saved settings all allocate arrays by track count; the cross-core audio split also uses `NPART`.
- `firmware/src/midi_control.c` and `midi_clock.c`: held-note ownership, channel routing and transport fan-out iterate across tracks/parts.
- `firmware/src/ui.c`, `ui_input.c`, `ui_graph.c`, `ui_draw.c`: UI state, pattern signatures, meters, piano-roll/grid views, HOME/MIXER and EQ titles have track-indexed state.
- `firmware/src/ui_layer.c`: the current GLO mute gesture is explicitly mapped to black keys 1–4, and the `B_NOTE[NTRK]` initializer contains exactly four note names. This is a confirmed hard-coded four-track keyboard assumption; do not expand or repurpose it until the physical modifier/key gesture is agreed.
- `firmware/src/perform.c`: the live-performance stereo buffer and mute-gain state scale with `NTRK`; memory and latency need to be measured after expansion.

This inventory is a first pass across the main audio, persistence, sequencing, MIDI, effects and UI paths. Before implementation, the remaining firmware sources and all host/target tests still need a full search for fixed track indices, four-element initializers, bit masks, project-size constants and assumptions hidden behind helper macros.

## 3. Sound-bank inventory — current source tables

The current firmware contains ten fixed synth-family preset tables with 24 entries each (240 entries total). Existing factory entries are retained alongside original ASH additions; this is not a claim that all 240 entries are newly authored ASH patches.

| Bank | Entries | Representative names in the current table |
|---|---:|---|
| ANALOG | 24 | ASH 303, TRIBE SUB, HYPNO PLS, DARK STAB, SHAMAN PAD, IRON VEIL |
| TRIO | 24 | ASH SUB, TRIBE, DARK STB, TRIBAL ENGINE, PHASE CLANG |
| PHASE | 24 | ASH STB, DARK VECTOR, BLACK PRISM, COLD MACHINE |
| LOFI | 24 | ASH CHIP, DUST, TAPE GHOST, BIT ROTOR, GLITCH CHOIR |
| WHEEL | 24 | ASH RITUAL, DARK ROTR, IRON BARS, BONE ORGAN, RITUAL ROTOR |
| NOISE | 24 | ASH DUST, DARK AIR, SUB STATIC, CONCRETE, DIGITAL FOG |
| VOICE | 24 | ASH HYPNO, DARK CHOIR, TRIBE FORM, FORMANT KNIFE, VOCAL SUB |
| PHYS | 24 | ASH IRON, RITUAL BELL, TRIBE SKIN, BASALT BELL, DARK RESONATOR |
| FM6 | 24 | GLASS FM, DARK FM, TRIBE FM, SHAMAN FM, FM PRESSURE |
| GRAIN | 24 | ASH MIST, DARK DUST, TRIBE AIR, VOID RAIN, METAL GRAINS |

The static audit in `tests/ash_sound_audit.py` checks that all ten tables exist and contain 24 entries, with unique names and parameter vectors. It also checks ADSR and FX ranges, voice-mode flags, phrase indices, and that each preset vector matches the engine's editable control schema. The separate SAMPLE audit checks 19 ASH profiles and their source-set indices.

These checks validate structure and safe parameter mapping, not sound quality. Each bank still needs listening review on rendered demos and, ultimately, on the FM-1.

The sound-design references requested for the ASH banks are Setaoc Mas, Chlär, John Amasté, Óscar Mulero, Future.666 and René Wise (with Yanamaste retained as an additional spatial/hypnotic reference). These are creative directions only: all patches remain original, with no copied released presets, no artist endorsement implied and no sound-alike marketing. User-preset category filters now expose dedicated Setaoc Mas, Chlär, Yanamaste, Mulero, René Wise, Future.666 and John Amasté folders; category IDs are append-only so existing saved preset categories retain their meaning.

## 4. 808/909-inspired drum-kit plan

Use the existing modelled DRUM engine first, because it avoids spending scarce flash on large sample libraries. Prepare and audition original kits using the existing STD/DEEP/TIGHT/PERC models and per-lane LEVEL, TUNE, TONE, DECAY, SNAP, ACC and DRIVE controls.

| Kit | Kick | Snare | Hats | Other lanes | Character |
|---|---|---|---|---|---|
| ASH-808 DEEP | round/sub | soft body | smooth closed/open | low tom, rim, bell | deep, sparse, warm |
| ASH-909 CLUB | punch/attack | bright snap | sharp closed/open | tuned tom, metallic rim, ride-like bell | firm, driving |
| ASH HARDGROOVE | tight short | dry clap/snare | crisp shuffled hats | high/low tom, rim | fast, percussive |
| ASH TRIBAL | deep muted | hand-drum-like model | light closed/open | toms, rim, bell | syncopated, organic |
| ASH INDUSTRIAL | distorted punch | noisy crack | abrasive hats | metallic tom/rim/bell | dark, aggressive |
| ASH MINIMAL | short low kick | restrained snap | sparse ticks | muted tom/rim | reduced, hypnotic |

Implementation status on this branch: the original four DRUM presets (ASH 808, ASH 909, ASH TRIBE, ASH IND) are already appended to the existing model-kit table. ASH GROOVE and ASH MINIMAL are now appended as the fifth and sixth original model-kit starting points. All six use the existing synthesized DRUM models; none is a WAV/sample kit. They still require the complete regression run and physical audio audition before their sound quality can be accepted.

## 5. Sample library strategy

- Do not add a WAV pack until the exact firmware image, VM/project storage, sample slots and recovery areas are measured from target build outputs.
- Prefer a compact curated set of original/licensed one-shots over a large library. Trim silence; use mono where appropriate; choose sample rate/bit depth based on audible quality and decoder cost.
- Keep modelled synthesis for kick/snare/hat categories where it gives adequate results without flash consumption.
- If sample slots remain limited, prioritize a small set of distinctive kicks, snares, claps, hats, rides and tribal percussion rather than attempting an Ableton-scale library.
- Every sample must have a license/source record and a clear in-device browser/category.

## 6. Acceptance gates

- [ ] 8 independent tracks are selectable, editable, sequenced, mixed and saved.
- [ ] Existing four-track projects migrate without loss.
- [ ] Shared voice budget and worst-case CPU load are measured and documented.
- [ ] All track-aware screens and keyboard gestures work on physical FM-1.
- [ ] Original ASH synth patches are programmed, rendered, auditioned and categorized.
- [ ] Drum kits are implemented and auditioned; they are not merely category labels.
- [ ] Sample assets are added only after verified flash/RAM/CPU budget and licensing review.
- [ ] Full regression suite and target budget checks pass.
- [ ] Physical FM-1 test passes before release.

### Regression-candidate note

The static ASH sound audit now invokes the DRUM model-kit table check and verifies that the DRUM category map contains one entry per model kit. It also locks the expected names of all four upstream and six ASH kits. Golden hashes for the six new DRUM presets are being generated as a review candidate, not accepted as final until the audio is auditioned.
