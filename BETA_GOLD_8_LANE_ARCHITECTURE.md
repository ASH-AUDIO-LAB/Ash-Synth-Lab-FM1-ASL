# ASL BETA GOLD — eight-lane sequencer and scene architecture
Date: 2026-12-14
Status: source-informed architecture proposal; not implemented yet.

## Non-negotiable model

- Keep the FM-1 at four actual audio parts and the existing shared eight-voice budget.
- Add eight independent logical sequencer lanes as a control/arrangement layer.
- A lane is not an extra synth engine or an extra audio output. Each lane sends note events to one of the four existing audio parts.
- Each audio part keeps its own engine, preset, synthesis parameters, per-track EQ, insert chain, pan and sends.
- Existing four-track projects must load and play exactly as before when the new lane extension is absent.

## What already exists and should be reused

- `NSTEP=64`: every current audio track already has a 64-step pattern.
- Step data already carries up to four notes, velocity, tie/rest, accent/slide, drum hits, chance/conditions, ratchet and nudge.
- The motion store already supports 128 automation/parameter-lock records.
- The transport already supports internal/USB/TRS clock, polymetric track lengths/divisions, swing and song chain.
- Existing voice stealing and note lifecycle tests enforce eight shared voices across the four parts.

Do not build a parallel replacement for these systems. Extract the reusable scheduling primitives and route them through logical lanes.

## Proposed runtime data model

```c
#define ASL_LANES 8

typedef struct {
    uint8_t enabled;        // lane active
    uint8_t target_part;    // 0..3, selects one of the four real audio parts
    uint8_t mute;
    uint8_t pattern_id;     // future pattern-bank selector
    uint8_t length;         // 1..64
    uint8_t division;
    uint8_t swing;
    uint8_t flags;
    step_t step[NSTEP];     // reuse existing step semantics
} asl_lane_t;

typedef struct {
    uint32_t seq_pos;
    uint16_t seq_idx;
    uint8_t sounding_notes[4 + NLANE];
    uint8_t sounding_count;
    uint8_t ratchet_left;
    uint32_t seq_off;
    uint32_t nudge_early;
    uint32_t nudge_late;
    uint8_t early_fired;
    // remaining live-record / tie / arp state required by the existing sequencer
} asl_lane_runtime_t;
```

This is a conceptual shape, not code ready to compile. The actual implementation must avoid duplicating fields that can safely be shared and must be sized with the target compiler.

### Default routing proposal

- Lane 1 → Part 1 (bass)
- Lane 2 → Part 2 (pad)
- Lane 3 → Part 3 (lead)
- Lane 4 → Part 4 (drums)
- Lanes 5–8 → user-assignable, initially disabled

Any lane can be reassigned to any part. Multiple lanes may target the same part; their notes then share that part's sound and the existing global voice budget. The UI must always show the target part so the user is never led to believe a lane has an independent synth voice.

### Same-block collisions

When two lanes target the same part and fire together:
1. Note-on/off events are processed in stable lane-index order.
2. Parameter-lock conflicts are resolved by a documented deterministic rule (proposed: highest lane index wins for that block).
3. Each lane owns its own active-note ledger; stopping/muting one lane releases only notes started by that lane.
4. A lane's temporary locks must restore the value that was active before the lock, not blindly reset a parameter to its factory default.
5. Panic/STOP releases all lane-owned notes and clears temporary locks, ratchets and early/late triggers.

These rules need dedicated tests before the eight-lane scheduler is merged.

## Pattern and step storage

The existing FUN10 project is 3840 bytes and the source documents only 44 bytes of spare room. Eight complete 64-step lanes cannot be added to FUN10 safely.

Recommended direction:
- Keep FUN10 byte-for-byte compatible and continue loading it.
- Add a versioned sidecar object (working name `ASLX`) for lane metadata, extra lane patterns, scenes and crossfader state.
- Give the sidecar its own magic, version, byte length, CRC, project-slot identity and generation counter.
- Save the sidecar first, verify it, then commit the main project record with the matching sidecar generation. On power loss or a mismatched generation, ignore the incomplete extension and load the legacy project safely.
- Include the sidecar in full backup/restore, erase, copy and project-slot migration tests.
- A project without ASLX migrates its four existing track patterns to lanes 1–4 using the default mapping; lanes 5–8 start empty/disabled. The migration must be idempotent and must not rewrite the original FUN10 record until the user explicitly saves in the new format.

A full eight-lane step store using the current packed 9-byte step representation is approximately 8 × 64 × 9 = 4608 bytes before lane metadata, runtime state, scene snapshots and checksums. This is a storage estimate only; verify the actual packed representation and flash-sector layout before implementation.

## Scenes A/B and crossfader

Scenes must snapshot a whitelist, not raw memory:
- Per-part: selected sound-shaping parameters, filter/EQ values, insert mix, send levels and pan.
- Global: master EQ and selected performance FX values.
- Optional per-lane: mute and a small set of lane performance values.

Do not snapshot engine identity, project pointers, storage state, transport ownership, voice pointers or arbitrary internal state.

Crossfader position 0..127 interpolates only whitelisted numeric values. Enum values must either switch at a defined midpoint or be excluded. Parameter locks and automation take precedence over scene interpolation for the duration of their event, then return to the interpolated scene value. A/B capture, recall and crossfade must never allocate audio buffers or create new synth parts.

## Implementation stages and acceptance tests

1. **Refactor boundary:** move sequence ownership from the four audio tracks into a lane abstraction without changing the existing four-lane playback. Golden renders must remain identical.
2. **Lane 1–4 compatibility:** old projects map to lanes 1–4; run project migration, live record, STOP, ratchet, condition, nudge, automation and dual-core tests.
3. **Lanes 5–8:** add target assignment, mute, independent note ownership, and deterministic same-block collision tests.
4. **ASLX persistence:** torn-write, CRC, stale-generation, backup/restore, erase, slot-copy and old-format migration tests.
5. **Scenes:** A/B capture/recall, numeric interpolation, enum policy, lock/automation precedence, undo and no stuck-note tests.
6. **Performance:** measure worst-case 8-lane scheduling with all four parts sounding, maximum ratchets, motion events, external MIDI clock and both cores enabled/disabled.
7. **UI:** lane selection and target-part indication must fit the actual FM-1 keys, buttons, knobs and display. No phantom STEP control.

## Explicit non-goals for this layer

- Eight independent simultaneous synth engines.
- Eight independent stereo audio outputs.
- Unbounded per-lane delay buffers.
- Claiming Octatrack sampling/resampling equivalence before the FM-1's physical input, RAM, throughput and flash path are proven.
