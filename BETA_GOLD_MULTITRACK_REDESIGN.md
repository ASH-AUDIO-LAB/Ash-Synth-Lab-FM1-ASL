# ASH SYNTH LAB — BETA GOLD 8–11 track redesign gate

Status: engineering design / not yet implemented. This document supersedes the earlier four-track scope in the BETA GOLD plan. It does not claim the FM-1 can meet the target until target builds and physical-device tests prove it.

## Acceptance target

- Minimum: **8 independent simultaneous tracks**.
- Gold target: **11 independent simultaneous tracks**.
- A track is independent when it has its own engine selection, preset/parameters, 64-step pattern, transport division/length/swing, automation/locks, mute/solo, level/pan/routing, EQ, sends and project persistence.
- Voice count is a separate resource. The minimum design must guarantee at least one sounding voice for each of eight active tracks. The 11-track target must guarantee at least one per active track, with a documented and measured overflow policy for extra polyphony.
- Eleven selectable synth engines are not a substitute for eleven simultaneous tracks.
- Existing projects and engine IDs must remain readable. No bootloader changes as part of ordinary firmware testing.

## What the current code proves

Source audit of `ash-synth-lab/beta-gold-integrated`:

- `firmware/src/core.h`: `NPART=4`, `NTRK=NPART`, `NVOICE=8`, `NSTEP=64`. The current `track_t` contains `voice_t v[NVOICE]` and `step_t step[NSTEP]`; `trk` is a static `track_t trk[NTRK]`.
- `firmware/src/engines.c`: each part owns a fixed `ENG_MEM_PART` region (12,888 bytes in the normal build; 13,344 with ADPCM), stored in `.pool`. The region is sized for the largest engine, even when a selected engine needs much less.
- `firmware/src/audio.c`: voice shedding and voice scans iterate every part and each part's eight voice slots. The overload policy currently sheds voices when audio load exceeds its threshold.
- `firmware/src/fx.c`: track EQ state is indexed by `NTRK`; effect buses are shared.
- `firmware/src/eng_drum.c`: DRUM has eight lanes per part and lane ownership tied to that part's voice slots.
- `NSTEP=64` is already present; it must remain intact through the redesign.

The present code is therefore a real four-track architecture, not an eight/eleven-track implementation. Simply changing `NPART` would multiply large structures and engine memory and would invalidate several assumptions in voice allocation, DRUM, EQ, persistence, UI and MIDI.

## Required redesign: separate track identity from voice ownership

### 1. Track control/state layer

Keep one compact track-control object for each of 11 tracks. It owns:
- engine/preset identity and all per-track parameters;
- sequencer transport and 64-step data;
- held-note/arp/recording state;
- MIDI channel/routing;
- mute/solo, level, pan, sends and per-track EQ controls;
- per-track effect parameters and automation/lock references.

Do not embed eight full `voice_t` objects in every track. Do not duplicate large engine scratch buffers for engines that do not need them.

### 2. Global voice allocator

Replace the per-track fixed voice arrays with a global voice pool and explicit ownership metadata (`track_id`, note, age, gate, priority). Track note-on requests allocate a voice; note-off finds voices by owner and note. The allocator must:
- reserve one voice for every active track at the 8-track minimum and at the 11-track target;
- allocate additional voices from a shared overflow pool;
- support MONO/LEGATO/UNISON policies without stealing another track's reserved minimum voice;
- steal released/quiet/old overflow voices first;
- keep DRUM lane ownership/choke semantics correct;
- expose deterministic allocation tests and overload telemetry.

The total global voice count is a measured tuning parameter, not assumed to be eight. Candidate test points are 11, 16 and 22 voices. Do not select one until target CPU and RAM profiling show it can render the worst-case engine combination before each I2S deadline.

### 3. Variable-size engine-state arena

Replace `eng_mem[NPART][ENG_MEM_PART]` with an aligned arena allocator that reserves only the selected engine's declared state size for each active track. Each engine descriptor must declare:
- required bytes and alignment;
- whether state can be reset/reconstructed;
- whether any state can be shared safely;
- worst-case render cost per voice/block.

Keep separate state for engines whose tails or phase must continue independently. Share only immutable tables, read-only sample data and truly global buses. No two active tracks may alias mutable engine state.

The arena needs deterministic allocation at engine change/project load, no allocation in the audio ISR, bounds checks, canaries in host tests, and rollback if a requested engine cannot be allocated. A track must never silently change engine or corrupt another track when the arena is full.

### 4. Sequencer and project storage

Keep 64 steps per track. Move step data and long-lived project data out of audio-hot runtime structures where practical. Define a versioned project format for 11 tracks, with migration from existing 4-track FUN formats:
- old T1–T4 load unchanged;
- T5–T11 initialize to documented defaults;
- engine IDs, patterns, locks, swing, MIDI routing and EQ migrate safely;
- save/load, power-loss journal and backup/restore cover all 11 tracks;
- old firmware must not be expected to read new 11-track project files unless an explicit compatibility exporter exists.

Do not append data blindly to the current fixed-size project object. Audit Flash sectors and object limits first.

### 5. Mixer, EQ and effects

- Expand track EQ arrays and state to 11 tracks while keeping master EQ independent.
- Preserve shared chorus, delay, Filter Delay and reverb buses where the sonic design allows; per-track sends/parameters remain independent.
- Per-track insert DSP state must be budgeted explicitly. If a heavy insert is enabled on multiple tracks, either prove the CPU budget or provide a deterministic quality/oversampling policy; never silently disable it.
- Track order and summing must be deterministic and headroom-safe.

### 6. DRUM architecture

DRUM is a track engine, not a separate substitute for melodic tracks. Preserve eight independent lanes and choke groups for each DRUM track. If more than one DRUM track is supported, its lane state must be independent. Preserve the existing synthesized/modelled ASH 808/909 kits and expand their sound/pattern libraries with original content. Never describe these modelled kits as original Roland samples.

### 7. UI, MIDI and control surface

- Add track selection and track identity for T1–T11 without inventing physical controls absent from the FM-1.
- Keep the agreed Shift/black-key synth selection workflow separate from track selection.
- Keep per-track EQ entry and master EQ.
- MIDI IN/OUT channel mapping must support 11 tracks and avoid channel collisions; document omni/off behavior.
- All screens, editor protocol, LED/key states, automation and project operations must use the same track-count constant.

## Resource gates (mandatory before coding the full expansion)

The existing candidate reports a limited pool margin, and the engine arena currently allocates 12,888 bytes per part. The 4-part arena is 51,552 bytes; a naive 8-part arena is 103,104 bytes; 11 parts would be 141,768 bytes. These figures exclude all other state and show why the existing fixed-size allocation cannot simply be multiplied.

Before choosing the allocator and voice count, generate a target report for:
1. `sizeof(track_t)`, `sizeof(step_t)`, `sizeof(voice_t)`, `sizeof(song_t)`, all project structures and every per-track array;
2. `.data`, `.bss`, `.pool`, stack, DMA buffers and Flash object/sector map;
3. engine state size for every engine and the worst-case combination of 11 simultaneously active engines;
4. render cycles for 8 and 11 tracks, including 11 active notes, polyphony overflow, DRUM, SAMPLE/SLICE, PHYS, FM6, EQ and all shared buses;
5. audio deadline margin at the 44.1 kHz / 128-frame half-buffer and with the second core both enabled and disabled.

A compile is not a resource proof. Host timing is not target timing. A generated WAV is not physical FM-1 validation.

## Implementation sequence

1. **Inventory only:** enumerate all `NPART`/`NTRK` assumptions, fixed four-track labels, arrays, loops, MIDI maps, DRUM ownership, EQ, project layouts, UI protocol and test fixtures. Produce a dependency matrix.
2. **Measure baseline:** publish exact target `sizeof` and section reports on the current four-track commit.
3. **Prototype allocator on host:** global voice ownership, reservation guarantees, stealing policy, DRUM lane ownership and deterministic tests. Do not yet change the shipped track count.
4. **Prototype engine arena:** size/alignment descriptors and multi-track allocation tests; prove no mutable aliasing and no ISR allocation.
5. **Expand data model:** 8-track compile/test first; then 11-track. Preserve 64-step patterns and old project migration.
6. **Integrate mixer/EQ/FX/MIDI/UI/persistence** with tests per subsystem.
7. **Target profiling:** build and disassemble the exact 8-track and 11-track commits; inspect CPU, RAM, Flash and stack. If 11 cannot meet deadline, keep the 8-track minimum and report the measured limit honestly.
8. **Golden regression:** all existing tests plus 8/11-track stress, save/load, power-loss, MIDI sync, 64-step, EQ isolation, FX tails, DRUM choke and recovery.
9. **Physical FM-1:** verify controls, sync, audio, thermal/stability, power cycle, backup and recovery. No Gold label before this gate.

## Release acceptance checklist

- [ ] 8 genuinely independent tracks simultaneously active and audible.
- [ ] 11 genuinely independent tracks simultaneously active and audible (Gold target).
- [ ] At least one voice per active track without stealing another active track's reserved voice.
- [ ] Additional polyphony uses a documented shared allocator and predictable stealing.
- [ ] All tracks retain independent 64-step patterns, engine settings, automation, EQ, sends and project state.
- [ ] DRUM lanes/kits remain independent and correct.
- [ ] No cross-track mutable engine-memory aliasing.
- [ ] Target CPU deadline, RAM, stack and Flash budgets pass with documented margin.
- [ ] Old projects migrate safely; 11-track projects survive save/load/backup/power loss.
- [ ] Full regression, target build, artifact integrity and physical FM-1 tests pass.


## Additional Flash capacity discovered in the pinned FM-1 BSP

The pinned `firmware/bsp` submodule (`9670b5d34082700d0a7413eb6264abe1756c0ece`) exposes more firmware-owned data space than the current storage driver permits:

- `FL_XDATA0`: `0x93000..0x97000` = 16 KiB (four 4-KiB sectors), between the application and `FL_DATA`.
- `FL_XDATA1`: `0xE7000..0xFC000` = 84 KiB (21 sectors). The current firmware already reserves `0xE7000..0xE8000` for the FM6 voice bank, leaving at most 80 KiB (20 sectors) before other reservations.
- The BSP's `FL_XDATA_OK` explicitly marks these ranges as firmware-owned data space. However, the current `storage_hw.c` `ST_OK` only permits `FL_STORE_OK` plus the single FM6 voice-bank sector. Therefore the project store cannot use the additional ranges yet.

**Important bootloader constraint:** the BSP documents that the update loader clears/checks an update record at offset `0xF00..0xF07` in each 4-KiB XDATA sector. Any multi-sector object format using XDATA must preserve those eight bytes in every sector (keep them erased / never program them). The existing single-sector `ST_PAYLOAD_OFF=256` plus contiguous payload writer is not safe to reuse unchanged across XDATA sectors because it could cross that reserved window.

### Storage redesign direction

- Keep existing four project slots and their A/B journal untouched during the first migration stage.
- Add a separate versioned multi-sector object store in XDATA for expanded 8/11-track projects, with independent A/B copies and commit metadata.
- Map every sector explicitly; skip the loader's `0xF00..0xF07` bytes in each XDATA sector and validate all erase/program ranges against `FL_XDATA_OK`.
- Keep `0xE7000` reserved for the FM6 voice bank. Do not consume OTA staging (`0xE0000..0xE5000`), autosave (`0xE5000..0xE7000`), settings, sample banks, user presets, or the two FM6 patch copies.
- Add simulated-NOR tests for sector-boundary writes, the eight-byte loader reservation, power loss during every sector/commit phase, CRC rejection, copy selection, and legacy FUN project import.
- Only after those tests pass should `storage_hw.c` be widened to permit XDATA writes. Do not simply change `ST_OK` and reuse `st_save_to()`.

This gives the 8/11-track project format a credible Flash expansion path without deleting user sample capacity or silently sacrificing existing project slots. It does **not** yet prove that RAM, CPU or audio deadlines can support 11 tracks.


## Source-level engine-memory and voice-interface findings

A follow-up read of the pinned engine interface and implementations narrows the arena work:

- `engine_t.mem` is a 16-bit per-engine byte count. The engine interface explicitly expects the host's `track_t` to contain `voice_t v[NVOICE]`; this is an ABI contract for the existing engines, not a free-standing allocator that can be swapped underneath without changing call sites.
- In the current selectable engine descriptors, non-zero `.mem` is wired for **PHYS**, **FM6** and **GRAIN**. Other engines still have mutable state in `voice_t.s[]` or their own host-side arrays; those must be audited separately rather than assumed stateless.
- PHYS stores `PHYS_POLY=3` `phys_slot_t` objects in the part region and derives the slot index from `v - t->v`. GRAIN owns a per-part grain pool, reverse windows and ADPCM seek index in `gr_part_t`; its grain owners are voice indices. FM6 stores up to `FM6_POLY=6` `fm6_note_t` objects in the part region, and also has separate per-track patch/effective-patch/LFO arrays.
- Consequently, moving only `eng_mem` to a new arena is insufficient: PHYS slot lookup, GRAIN part lookup/owner indices, FM6 note lookup, engine-change clearing, and all engine render/note-on call sites must receive the correct track-owned region. The host/engine interface and its tests must change together.
- The current `track_t` itself embeds `voice_t v[NVOICE]`, 64 `step_t` records, held-note/arp/recording state and transport state. At present `NVOICE=8`; multiplying `track_t` by 11 therefore duplicates eight voice slots and a full sequencer pattern for every track before any engine scratch or mixer state is counted.
- The existing global voice budget is also not a global pool: it scans the per-track arrays, and the allocator assumes `NPART < NVOICE`. A correct prototype must first separate **per-track voice-slot capacity** from **maximum simultaneously sounding global voices**, then test reservation and stealing. The engine API's `NVOICE` meaning must be preserved or deliberately versioned; changing it casually would also change engine polyphony caps and engine-owned indexing.

### Consequence for the first implementation prototype

Do not start by editing `NPART`, `NTRK`, or `NVOICE` constants. The first safe code prototype is a host-only allocator model with explicit `track_id` ownership and a configurable global budget. It should test:
1. 8 and 11 tracks each receive a reserved voice;
2. a new note on one track cannot steal another track's only reserved voice;
3. released and overflow voices are stolen before reservations;
4. POLY, MONO, LEGATO, UNISON, DRUM lane reuse/choke, and engine changes preserve ownership;
5. the allocator remains deterministic under different note-on ordering.

Only after that host model passes should its ownership contract be integrated into the embedded `track_t` / engine ABI. This keeps the current firmware buildable while the allocator design is proven.
