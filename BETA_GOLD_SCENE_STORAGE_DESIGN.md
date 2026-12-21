# ASH SYNTH LAB — BETA GOLD scene and crossfader storage design

**Status:** engineering design only; A/B scenes and manual scene morph are not yet implemented or release-verified. The M-VAVE FM-1 has no physical crossfader.
**Target:** the eleven-track / eleven-shared-voice M-VAVE FM-1 architecture.
**Do not change:** the existing project format, flash map, or audio ISR path until the storage and CPU gates below are satisfied.

## 1. Verified constraints from the current source

- Exactly eleven simultaneous parts in the current Gold source: `NPART = NTRK = 11`; `NVOICE_BUDGET = 11` is a shared global sounding-voice budget, not eleven voices per track.
- Current parameter bank is bounded below 128 IDs; user-preset storage currently reserves 114 parameter positions.
- Existing project format FUN11 uses the 3,840-byte storage payload ceiling (`ST_PAYLOAD_MAX = 4096 - 256`). The earlier FUN10 comment documents the packed project layout reaching that 3,840-byte limit.
- Existing flash map is already allocated:
  - project A/B sectors: `0x97000..0x9EFFF`;
  - FM6 patch copies: `0x9F000` and `0xFE000`;
  - user sample slots: `0xA0000..0xDBFFF`;
  - user preset banks: `0xDC000..0xDFFFF`;
  - OTA staging: `0xE0000..0xE4FFF`;
  - autosave A/B: `0xE5000..0xE6FFF`;
  - FM6 voice bank: `0xE7000`;
  - settings A/B: `0xFC000..0xFDFFF`.
- The storage writer uses A/B sector copies and commit headers with payload CRC. A scene store must preserve this power-loss safety.
- The measured target pool has only about 25,980 bytes free in the cited candidate report. No unmeasured full-track copies or dynamic allocation may be introduced.

## 2. Scene content contract

Each scene A/B should capture only performance-morphable state for the eleven existing tracks:

- Continuous sound parameters that are safe to interpolate.
- Per-track four-band EQ and master four-band EQ.
- Track level, pan, sends and supported effect parameters.
- Selected performance macro values and scene metadata.

Do not capture or morph:
- Engine identity / engine switching.
- Project or sample-slot identity, sample loading, sample-bank writes or other flash operations.
- Sequencer steps, pattern length, song chain, transport state or note-held state.
- Parameters that are discrete, unsafe to interpolate, or require engine reinitialization. Those remain scene recall actions with a defined safe transition, not continuous crossfade values.

Scene A and B must be independently editable and recallable. Scene morph is a logical 0..127 parameter (A at 0, B at 127), not a physical crossfader. It may be exposed manually only through an existing FM-1 control after the complete control map and current gesture conflicts have been audited. Do not invent a slider, knob, button, or touchscreen. If no safe existing control is available, retain A/B recall with a bounded automatic transition and omit continuous manual morph.

## 3. Storage design gate

Do not append two full copies of all eleven tracks to FUN11: the project payload is already at its storage ceiling.

Before implementation, select and prove one of these approaches:

1. **Versioned scene sidecar object:** one independently committed object associated with each project slot, using an explicitly reserved flash region confirmed against the complete FM-1 flash map and sample-slot allocator. Use the existing A/B sector commit pattern, sequence number and CRC. A project without a sidecar loads with scenes A/B initialized from its current track state.
2. **Sparse bounded scene delta:** store only values that differ from the project baseline, with fixed maximum entry counts, strict overflow reporting, and a versioned schema. Prove worst-case size for all eleven tracks and both scenes; never silently truncate a scene.
3. **Hybrid:** a compact sidecar stores scene metadata and sparse deltas; the existing project remains the base state. This is the preferred direction only if the flash map and worst-case encoded size prove it.

No scene storage may overlap user sample slots, user presets, OTA staging, autosave, FM6 banks, or settings. No flash address may be assumed free because it appears unused by one source file.

## 4. Audio and morph implementation gate

- Keep interpolation out of per-sample processing.
- The FM-1 has no physical crossfader. The current source audit confirms four context-sensitive KNOB 1–4 encoders and a SAVE-hold undo gesture. Candidate mapping for implementation: hold SAVE and turn KNOB 1 to set logical morph 0..127; if KNOB 1 moves during SAVE hold, consume that combo as SCENE MORPH and suppress UNDO for that gesture only. If SAVE is held without a KNOB 1 turn, preserve the existing undo behaviour. Show A/B labels and the numeric morph value on-screen. This is a proposed mapping, not implemented or hardware-verified. Keep KNOB 1 fully contextual everywhere else; do not reserve it globally.
- Do not steal EQ, octave, GLO, EDIT, transport, mute/solo, or pattern controls. The control-map audit must demonstrate that the chosen gesture is reachable and non-conflicting before implementation.
- Precompute or update morph targets at a bounded audio-block/control boundary.
- Use fixed-point arithmetic and bounded work; no heap allocation.
- Do not disable interrupts while copying a whole four-track parameter bank.
- Maintain per-track isolation: moving the crossfader cannot write one track's state into another.
- A discrete parameter must not pass through invalid intermediate enum values.
- Preserve external MIDI clock, TR-8 transport, automation, locks and pattern playback during morphing.
- Test scene changes during playback, scene changes while recording, repeated rapid crossfader movement, stop/start, power loss during sidecar write, and recovery from a corrupt newest copy.

## 5. Acceptance tests required before calling scenes complete

- Save/load A and B independently for all eleven tracks.
- Scene sidecar CRC and A/B fallback after simulated power cuts.
- Backward compatibility: old projects with no scene object still load unchanged.
- Round-trip all captured parameter classes with negative, zero and maximum values.
- Confirm discrete parameters are excluded from interpolation.
- Logical scene-morph 0 / 64 / 127 exact endpoint and midpoint tests, if a safe physical control mapping is approved.
- Verify the chosen existing control on the real FM-1; otherwise verify A/B recall and automatic transition without a manual morph.
- No note drop, timing drift, lock loss, MIDI clock drift, audio discontinuity or voice-routing regression during a morph.
- Worst-case CPU, RAM, flash and encoded-size measurements on the FM-1 target.
- Physical FM-1 testing before release approval.

## 6. Current status

- Four-track engine, 64-step sequencer, parameter locks/automation, per-track LFO, per-track EQ and master EQ already have source/test evidence in the integrated branch.
- A/B scenes and manual scene morph remain **not implemented / not verified**. There is no physical FM-1 crossfader; any future manual morph must be assigned to an existing verified control, never to imaginary hardware.
- This document deliberately records the storage and ISR constraints before code is added, to avoid breaking project compatibility or risking the FM-1 flash layout.


## 7. Physical control audit note — 14 Dec 2026

The current `ui_input.c` source confirms that KNOBS 1–4 are context-sensitive, not four globally free controls:

- HOME and sound/FX pages edit the selected track or global parameters.
- MIXER uses the four knobs for LEVEL, PAN, REV send and MUTE.
- Sequencer grid uses the knobs for STEP, LANE, HIT and ACC.
- STEP piano-roll supports holding steps and turning knobs to create parameter locks.
- The LFO-held MOMENTARY gesture temporarily edits values with knobs and can keep them with OCT+.

Therefore no knob is reserved globally. The preferred candidate is the SAVE+KNOB 1 combo described in Section 4: it is context-limited, retains ordinary SAVE undo when the knob is not moved, and avoids stealing KNOB 1 from HOME, MIXER, sound pages, sequencer locks and LFO MOMENTARY. Before implementation, the input scan must prove that the combo is detected before undo fires, consumes the encoder delta exactly once, and cleanly releases both controls. If that cannot be guaranteed, use a dedicated SCENE layer gesture instead. Until the input/UI and physical-panel tests pass, continuous manual morph remains not implemented.


## 8. Crossfader-style performance control — candidate mapping, 14 Dec 2026

The requested Octatrack-style crossfader function is retained as a logical A/B scene morph, not a physical fader. The preferred FM-1 mapping is:

- Hold SAVE and turn KNOB 1: move the morph from A (0) through the midpoint (64) to B (127).
- Source audit detail: `btn_hold()` currently fires SAVE/UNDO immediately after 700 ms, before the later knob scan. Therefore the combo cannot simply be layered on top of the existing event order.
- Required implementation: replace the immediate SAVE-hold action with a pending gesture. While SAVE is down, monitor KNOB 1; if it moves, consume that encoder delta and enter SCENE MORPH, suppressing UNDO. If SAVE is released without knob movement, execute the existing UNDO action on release. A tap still opens SAVE as before.
- The only UX change is that long-hold UNDO is committed on release rather than at the 700 ms threshold; provide clear on-screen pending feedback so the user knows what will happen.
- Release returns KNOB 1 to its ordinary page-contextual role. No persistent knob reservation.
- Screen feedback must show SCENE A, SCENE B, and the numeric morph value; endpoint values must recall the exact stored scene values.
- The morph must be smooth for continuous parameters, with discrete engine/effect modes switched only through safe, explicit scene recall rules.
- Do not use the PRESETS encoder, SELECT, ALGORITHM, transport, OCT buttons, or the LFO momentary gesture for morph.

This is a DESIGN CANDIDATE ONLY. It must not be described as implemented until the deferred-SAVE gesture, undo-on-release behaviour, encoder-delta handling, scene interpolation, audio-block update, and real-device operation are tested. If SAVE+KNOB 1 cannot be made race-free in the current scan order, implement a dedicated scene performance layer instead; do not silently change the SAVE gesture.

## 9. Product identity and compatibility

ASH SYNTH LAB may offer a comparable performance workflow—scenes, crossfader-style morph, parameter locks, sample/slice performance, pattern chaining and live resampling where the FM-1 hardware can support them—but must retain its own UI, naming, code and sound design. Do not copy Octatrack trademarks, graphics, exact screen layouts, manuals or proprietary implementation. Product positioning should describe it as an original, Octatrack-inspired performance instrument/firmware, not as an Elektron product or an exact clone.


## 10. Flash allocation finding — 14 Dec 2026

The deeper audit of firmware/src/slice_store.c confirms that the last sector of each user sample slot is already conditionally used for its MAN slice-table record, and explicitly states that every free sector in the current map is taken. The storage.c map also assigns the project A/B pairs, three user sample slots, preset banks, FM6 patch/voice banks, OTA staging, autosave and settings. Therefore a new scene sidecar must not be allocated from an apparently blank address range. The current safe direction is a bounded compact extension/migration of project data only if a rigorous worst-case encoding, compatibility and power-loss proof fits the existing project object; otherwise scene persistence stays blocked.


## 11. Revised persistence candidate — bounded per-slot scene bank in SETTINGS

A new flash sidecar is blocked because the current map has no free sectors. A more promising candidate is to append a fixed-size scene bank to the existing OBJ_SETTINGS / persist_t object, which already uses a power-loss-safe A/B journal and is included in backup object ID 1. This is a design direction, not yet implemented.

### Capacity estimate

- Current persist_t fields are approximately 592 bytes: 16 bytes of scalar header fields, 32-byte panel_t, 4-byte bold, 520-byte favorites block, and 20 bytes of track/master EQ.
- The storage payload ceiling is 3,840 bytes, leaving approximately 3,248 bytes before extension.
- Four project slots × two scenes × eleven tracks × 80 one-byte morphable parameter values = 7,040 bytes.
- Per-scene eleven-track EQ plus master EQ adds 48 bytes × two scenes × four project slots = 384 bytes.
- This exceeds the 3,840-byte storage payload ceiling by at least 3,584 bytes before metadata. The earlier 528-byte headroom estimate was based on a four-track assumption and is invalid for the current eleven-track source.

Parameter values can use the existing signed -64..127 one-byte representation only after each allowlisted parameter's actual range is verified. Do not serialize engine IDs, preset/sample identities, transport, sequence data, or unsafe discrete values as interpolated values.

### Required integration points

- Version and migrate persist_t with appended scene data; old PER5 settings must load with empty/initialized scene banks.
- Save/load must associate the two scene snapshots with the correct project slot. Loading a project restores that slot's scenes; an empty legacy slot initializes A and B from the loaded project state.
- Save As to a different slot must explicitly copy or initialize the scene pair; renaming preserves it; erasing a project clears its scene pair; creating a new project must not leak the previous slot's scenes.
- Backup object ID 1 must export/import the appended scene bank and accept documented older settings lengths safely. The current backup validator requires the exact current persist_t length, so it must be revised and regression-tested for legacy archives.
- Settings A/B journal CRC and fallback protect the scene bank together with settings; a torn write must leave the previous scene bank intact.
- Prove the full persist_t size remains <= ST_PAYLOAD_MAX (3,840 bytes) with a compile-time static assert and a host test that fills all four slots and both scenes with maximum values.

This candidate avoids claiming a free flash sector and avoids changing FUN11's 3,840-byte project payload. It does mean scene snapshots are stored in the global settings object but keyed by project slot; that coupling must be documented and tested through project save/load/erase and backup restore before acceptance. If the measured allowlist or metadata exceeds the remaining capacity, reduce the allowlist or block persistent scenes—never truncate silently.


## 12. SAVE gesture ordering correction — source verified

`firmware/src/ui_input.c` calls `btn_hold(&ui.save_t0, B_SAVE, now, ...)` before the normal encoder scan. The helper emits `BT_HOLD` after 700 ms and `undo_swap()` is executed later in the same pass. Thus a naive SAVE+KNOB 1 implementation would undo before it can recognize the encoder turn. The morph feature must explicitly defer the SAVE hold action until release or until the encoder combo is resolved, and consume the relevant encoder delta before normal page editing. The normal SAVE tap must continue to open the SAVE family; SAVE held with no knob turn must still undo. This ordering is now a mandatory regression case.

## 13. Corrected Gold architecture audit — 21 Dec 2026

The current `asl-gold-feature-integration` source has eleven resident audio parts, not four:

- `firmware/src/core.h` defines `NPART 11`, `NTRK NPART`, `NVOICE_BUDGET 11u` and `NSTEP 64`.
- `track_t` contains per-track sequencer, LFO and engine state; `project_t` stores `proj_trk_t t[NTRK]` and the eleven-track chain.
- The eleven-track design uses eleven independently rendered audio parts sharing eleven sounding voices globally. It does **not** provide eleven simultaneous polyphonic voices per track.
- `persist_t` stores `eq_track[NTRK][4]`, so the existing EQ settings are sized for eleven tracks.

This corrects the four-track statements and capacity estimates in Sections 1–6 and 11–12. Those earlier estimates must not be used for implementation or release claims.

### Scene persistence consequence

For the proposed 80-byte allowlist per track, two scenes across all eleven tracks and all four project slots require:

- Parameter values: 4 × 2 × 11 × 80 = **7,040 bytes**.
- Per-track four-band EQ plus master EQ: 4 × 2 × (11 × 4 + 4) = **384 bytes**.
- Total before headers, metadata, global parameters or alignment: **7,424 bytes**.

That cannot fit in the existing settings object's 3,840-byte payload. A full fixed-size scene bank for every project slot is therefore **blocked**.

A valid implementation must first design and prove a sparse delta representation, a smaller allowlist, or another storage strategy within the existing flash map. It must include exact worst-case size and `sizeof(persist_t)` checks, backup compatibility, project-slot lifecycle tests and power-loss-safe A/B writes. Do not silently truncate scenes or reserve unallocated flash.

### Current implementation status

- Eleven audio tracks and 64-step patterns: present in source; CI/target and physical-device validation are separate gates.
- Per-track/master EQ and independent Filter Delay: present in source; regression and target-budget gates remain.
- Parameter locks, chance/conditions, ratchets, nudges and automation: present in source paths; individual behaviours still require full regression coverage.
- A/B scenes and manual SAVE+KNOB 1 morph: **not implemented**. SAVE hold currently fires UNDO before the normal encoder scan, so the proposed gesture needs an explicit deferred-SAVE state machine before it can be safely enabled.
- Full Octatrack-equivalent time-stretch/resampling: **not evidenced**; do not claim it.
- Eleven-track source configuration is not proof of acceptable worst-case audio load on the physical FM-1.
