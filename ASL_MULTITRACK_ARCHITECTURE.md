# ASL Beta Gold: 8–11-track firmware architecture

Status: engineering plan, not an implementation claim. The current firmware remains a four-part build until every phase below is implemented and validated.

## Non-negotiable behavior

- Support 8 independent tracks as the first acceptance target and 11 as the full target.
- A track owns its engine, preset, 64-step pattern, automation/locks, mute/solo, level, pan, routing, per-track EQ and FX sends.
- Track count is not engine count. The 11 engine selectors remain a separate control.
- All tracks can run their own sequencers at once. Pattern lengths remain 16/32/48/64.
- Preserve the master EQ and all existing per-track EQ settings.
- Keep old four-track projects readable. Never reinterpret an old project as an 8/11-track project.

## Findings in the current branch

1. `core.h` defines `NPART=4`, `NTRK=NPART`, and embeds `voice_t v[NVOICE]` in every `track_t`.
2. `voice.c` allocates voices by scanning every track's embedded voice array. Its hard-steal policy relies on the old part-count assumptions.
3. `engines.c` reserves a fixed 12,888-byte (13,344-byte with ADPCM) engine-state region per part. Naively changing four parts to eleven would reserve roughly 141.8–146.8 KiB for this one pool alone.
4. PHYS, GRAIN and FM6 derive engine-state addresses from the voice's index inside its owning track. A global voice pool therefore requires an explicit owner-track + voice-slot mapping; moving only the allocator is insufficient.
5. `project.c` writes a 3,840-byte FUN10 object sized for four tracks. The current project object and four-slot cache cannot simply be enlarged in place without breaking old project parsing and storage assumptions.
6. `storage.c` writes one payload per sector-sized object. `storage_hw.c` only authorizes the existing store ranges and the FM6 bank sector. Any expanded project store needs an explicit, reviewed flash map and power-loss-safe writes.
7. UI and MIDI code contain fixed four-track assumptions, including the HOME level selector and MIDI CC track mapping. These must be converted to bounded track-index helpers, not scattered numeric substitutions.

## Required architecture

### A. Track model and voice ownership

- Separate `ASL_TRACKS_MAX=11` from the voice budget. Do not equate tracks with synth engines.
- Replace the assumption that every track owns a full `NVOICE` array with a bounded shared voice-slot pool. Each active slot must carry owner track, note, velocity, priority, age, gate/release state and engine-local slot identity.
- Guarantee a reserved monophonic voice opportunity for each enabled track before allocating extra polyphony. Released tails are reclaimed first; then lowest-priority overflow voices. Never steal the only held voice of another track.
- Make note-off, sustain, mono/legato, unison, drum lane reuse, live recording, sequencer note-offs and engine-switch fades owner-aware.
- Keep per-track note bookkeeping separate from global voice-slot indices. Validate duplicate notes and overlapping note-ons on the same track.

### B. Engine-state memory

- Replace the fixed `eng_mem[NPART]` reservation with a measured, bounded arena allocator or compact per-engine state pool.
- Engine descriptors must report their actual state bytes and required voice slots. Share immutable tables; never share mutable per-track DSP state.
- Convert PHYS, GRAIN, FM6 and DRUM state lookup to explicit owner-track/engine-slot handles. Engine switches must release old allocations safely after the fade completes.
- Define deterministic fallback when the arena is full: reduce optional polyphony/voices for the requesting track without corrupting another track. A track's reserved mono slot must remain playable.
- Record target RAM and worst-case CPU budgets for worst-case engine combinations, including 11 simultaneous tracks. Host success alone is not target proof.

### C. Projects and persistence

- Freeze FUN1–FUN10 parsing and preserve the existing four-slot project format as legacy input.
- Introduce a versioned extended project container for up to 11 tracks, with explicit track count, per-track records, independent 64-step data, automation, FM6 patches, MIDI channels, chain data and checksums.
- Store extended objects in a separately allocated multi-sector area with A/B copies, generation numbers, CRC, and power-loss recovery. Preserve the bootloader's reserved bytes in every sector.
- Do not enable writes to any flash address until the BSP memory map and all existing sample, preset, update, and voice-bank regions are checked for overlap.
- Test legacy import, extended round-trip, truncated/corrupt objects, sector boundaries, interrupted erase/program, and recovery choosing the newest valid copy.

### D. UI, MIDI and sequencing

- Introduce one validated track-selection API for indices 0..10. All UI, MIDI, automation, scenes, song-chain and storage code must use it.
- Track selection must not alter engine selection. Engine selection must not alter track identity or pattern data.
- Preserve 64-step editing using four 16-step pages on the actual FM-1 controls; do not invent hardware buttons.
- Test all 11 tracks for independent pattern playback, live note entry while transport runs, mute/solo, EQ, MIDI routing and persistence.

## Implementation gates

1. **Inventory gate:** enumerate every track/voice index and every fixed-four assumption; add compile-time bounds and host tests.
2. **Voice gate:** integrate the shared voice-slot allocator into C; run sequencer, MIDI, mono/poly, drum, engine-switch and audio regression tests.
3. **Engine gate:** integrate owner-aware engine state and prove RAM/CPU budgets on the actual target build.
4. **Storage gate:** implement the versioned multi-sector store and power-loss/legacy tests.
5. **UI/MIDI gate:** expose T1–T11 and validate the physical control workflow.
6. **Golden gate:** full host regression, target disassembly/budget, installer/recovery validation, reproducible artifact and final hardware test. No installer is called Golden before these gates pass.

## Acceptance matrix

| Test | 8 tracks | 11 tracks |
|---|---:|---:|
| Independent sequencers running | required | required |
| One held note per track | required | required |
| 64-step patterns and four pages | required | required |
| Independent engine/preset and per-track EQ | required | required |
| Note-off, release tails, voice stealing | required | required |
| Save, reboot, load, checksum recovery | required | required |
| MIDI track routing and TR-8 clock | required | required |
| Target RAM/CPU worst-case budget | required | required |

A host-side allocator model is only a policy test. It is not evidence that the C firmware, DSP memory, flash layout, target CPU budget or physical FM-1 supports the feature.
