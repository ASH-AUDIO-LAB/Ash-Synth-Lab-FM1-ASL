# ASL multi-track integration inventory (source audit)

Status: source audit / implementation gate. This document does not claim that 8–11 independent tracks are implemented.

## What the current firmware actually does

The current `core.h` defines `NPART` as 4 by default and aliases `NTRK` to it. `track_t` embeds `voice_t v[NVOICE]`, and the complete `trk[NTRK]` array is placed in `.pool`. The struct also carries per-track parameters, 64-step sequence state, held-key/arp state, modulation and runtime state. This is not a small metadata-only track object.

`voice.c` already enforces a shared sounding-voice budget across parts (`voices_busy()` / `voice_victim()` / `voice_room()`). However, the physical voice objects remain embedded in each track's `v[NVOICE]` array. The existing policy is therefore a shared active-voice limit, not a compact global voice-object pool. The C prototype in `tests/global_voice_pool.h` is a policy model and has not replaced the production `voice_t` objects.

`engines.c` reserves `ENG_MEM_PART` bytes per part in `eng_mem[NPART]` (12,888 bytes per part in the standard build; 13,344 with ADPCM). This is another direct per-part multiplier. `engine_t.mem` points into the selected part's region. A variable-size arena planner can describe a compact layout, but it does not yet redirect the engine registry or render path to one shared arena.

The audio ISR (`audio.c`) scans tracks for overload shedding and calls `shed_voice()`, which directly walks every `trk[p].v[i]`. `voice.c` also directly indexes `t->v[i]` throughout allocation, envelopes and render handling. Moving voices requires changing all of these paths coherently, not just changing the allocation function.

## Integration blockers that must be resolved together

1. **Track storage:** measure `sizeof(track_t)` and separate persistent/per-track sequencer state from voice runtime storage. Preserve 16-byte alignment assumptions used for fast `trk[]` indexing, or measure the target cost of a new indexing strategy.
2. **Voice objects:** replace embedded arrays with stable handles or bounded per-track voice-index lists into one global `voice_t` pool. Update note-on/off, repeated-note ownership, mono/legato/unison, glide, release tails, overload shedding, and `t->m_vi` / `voice_start()` pointer-to-index assumptions. No allocation or relocation is allowed in the audio ISR.
3. **DRUM ownership:** preserve the eight lane-to-voice mapping, same-lane retrigger/choke, and the rule that a drum lane cannot accidentally release or steal another track's lane.
4. **Engine memory:** replace `eng_mem[NPART]` with measured engine-specific state sizes and descriptors. Keep state stable while an engine is rendering; switching engines must reset/reinitialize only the selected track's region. No compaction/memmove during audio rendering.
5. **Two-core and shared state:** audit `C1_NP` / `C1_PI()`, modulation, formant and SPREAD state, and any engine globals for assumptions that one part maps to one private memory bank.
6. **Mixer and effects:** audit every `NPART` loop, per-track EQ state, inserts, sends, mute/solo, MIDI learn, and overload code. Track count alone does not create independent mixer channels.
7. **Persistence and UI:** version project storage, migrate legacy four-track projects, and audit all serialized sizes, MIDI routing, bitmasks, track selection, screen lists, and backup/restore paths for 8 and 11 tracks.
8. **Target gates:** enforce pool/BSS headroom, stack headroom, 44.1 kHz / 128-frame ISR deadline, second-core deadline, no allocation in ISR, and full host/target regressions. Finish with physical FM-1 testing before calling the result Gold.

## Measured memory constraints already recorded

The target disassembly audit for the current four-part build found approximately 17,232 bytes free in `.pool`, with 8,192 bytes reserved as mandatory headroom. That leaves only about 9,040 bytes of discretionary growth. Increasing `eng_mem` from four to eleven parts would add about 90,216 bytes in the standard build alone, before the larger track array and other state. Simply compiling with `NPART=11` is therefore not a valid solution.

## Prototype status

- `tests/global_voice_pool.h`: host-side allocation policy prototype; no production `voice_t` integration.
- `tests/engine_state_arena.h`: host-side layout planner; no production `engine_t.mem` integration.
- Both prototypes are intended to be tested by `tests/run_tests.sh`. Passing these tests validates the prototypes only, not the FM-1 audio engine or 8–11 track operation.
