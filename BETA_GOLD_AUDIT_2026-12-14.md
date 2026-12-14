# ASH SYNTH LAB — BETA GOLD engineering audit
Date: 2026-12-14
Branch: asl-beta-gold/audit-dec14

## Purpose
This audit preserves the existing ASH SYNTH LAB BETA and records the additional Octatrack-inspired workflow as an extension of that project. It is not a replacement project, a rewrite, or a claim that the features below are already implemented.

The target remains the real M-VAVE FM-1. Existing Felucca storage formats, boot/update path, MIDI, audio path, and four-part architecture must remain intact.

## Verified repository baseline
- Repository: ASH-AUDIO-LAB/Ash-Synth-Lab-FM1-ASL
- Default branch at audit: main
- Main HEAD at audit: 7d3906b03c53ee2925ddf9fd526d1bf961ef7685
- Latest workflow for that commit: run 49164170502, build job 151239732414.
- The firmware package build step passed.
- The host regression step failed; artifact publication was skipped.
- Failure is specifically a stale sound-render golden manifest: 25 renders are missing from tests/golden.txt and 3 old LOFI renders are no longer produced. The log reports 120 golden renders, 0 changed, 3 gone, 0 health failures, 0 voice/routing failures, 0 CPU entries over budget, and 0 crashes. Do not mask this by blindly updating golden hashes; first review the changed preset inventory and intentional sound changes, then regenerate and review the manifest.
- Existing tests cover project/user-preset persistence, backup/restore, MIDI and UART recovery, USB audio, installer/update loader, engines, FX, sequencer, ratchet, conditions, microtiming/nudge, automation, 64-step operations, sample editing, slicing, UI layout and editor protocol.
- The existing firmware has four simultaneous tracks/parts. Its engine table currently includes ANALOG, PHASE, LOFI, SAMPLE, VOICE, TRIO, WHEEL, GRAIN, PHYS, DRUM, NOISE, FM6 and optional SLICE (with retired DIGITAL reserved in the index). The desired 11 sound engines must not be confused with 11 simultaneous parts; DRUM/SLICE are specialized engines and the four-part audio architecture remains the hardware baseline.
- Existing effects include per-track DIST and INSERT, shared chorus/tempo-delay/reverb buses, and master performance effects. Current INSERT types are SOFT, HARD, FOLD, FUZZ, CRUSH, PHASR, FLANG and CHOR. The master has a limiter/soft clipper and optional low-cut/bass enhancement.
- There is currently no general four-band per-track EQ or separate four-band master EQ in the inspected parameter and FX architecture. ANALOG's LP/BP/HP filter and the performance LPF/HPF are not substitutes for the requested EQ.

## BETA GOLD requirements — preserve existing work

### Existing ASL core
1. Four independent musical parts with per-part engine, sound, level, pan, sends, insert and sequencing.
2. Eleven intended sound-design engines selected through the physical black-key workflow; specialized DRUM and SLICE facilities remain available without turning the instrument into eleven simultaneous voices/parts.
3. Per-track EQ with four editable points/bands and independent stored settings per track; separate master EQ with its own four points/bands. Preserve all existing filters and inserts.
4. Distinct tempo delay and Filter Delay effect paths; do not silently conflate Filter Delay with the existing delay or swept INSERT effects.
5. Existing reverb, chorus, modulation, distortion, inserts, performance layer and master processing retained.
6. LIVE / REC / step-entry workflows, patterns and lengths 16/32/48/64 where the current sequencer supports them, undo, automation, locks, ratchets, conditions, nudge/microtiming, swing and song/chain workflow.
7. USB MIDI and TRS MIDI clock/transport integration with the Roland TR-8; preserve USB audio and existing routing.
8. BPM presets/options 134, 138, 140 and 144, without breaking external clock.
9. Actual FM-1 physical control map only: no imaginary STEP button or controls absent from the hardware. Respect the agreed Shift / ENV / OCT+OCT- interactions and display/knob limits.
10. Preserve preset/project compatibility and reliable backup/restore.

### Octatrack-inspired additions to integrate into ASL
1. Eight logical/virtual sequencer lanes as a control/arrangement layer over the existing four hardware audio parts. Do not pretend this creates eight simultaneous independent DSP tracks. Define a deterministic voice/part allocation and clearly show which lanes share a sound part.
2. 64-step pattern workflow, pattern banks and fast pattern manipulation, only within measured flash/RAM limits.
3. Per-lane/per-step mutes and parameter locks, with bounded storage and backward-compatible project serialization.
4. Trigger conditions, retrigger, microtiming, probability and automation as first-class sequencer operations, reusing existing sequencer primitives where possible.
5. Two scene snapshots (A/B) for a defined, bounded set of safe performance parameters, plus a virtual crossfader that interpolates those parameters without allocating another audio engine.
6. Performance-oriented sequence transforms and effect interaction, with safe undo/restore and no stuck notes or stale locks.

## Hardware and architecture guardrails
- Four actual audio parts remain the hard baseline. Any eight-lane concept is logical sequencing/arrangement, not a claim of eight simultaneous independent synth voices.
- The build targets the AC79/JieLi platform and uses a shared pool memory region. Do not add large per-track buffers or duplicate delay/reverb lines without a measured memory plan.
- The existing INSERT allocates 580 bytes per track in the pool. Any EQ should prefer compact coefficient/state storage and must be budgeted for all four parts plus master.
- Preserve the track_t alignment/multiple-of-16 invariant and second-core ownership rules. Any new per-track state must be assigned to one renderer/core only and covered by the dual-core regression.
- Keep audio ISR work bounded; avoid heap allocation, blocking calls, flash writes, or expensive coefficient calculation inside the audio interrupt. Smooth parameter changes to avoid clicks.
- Append parameter IDs and storage fields; never reorder persisted IDs or silently change old project/preset formats.
- No sampling/resampling capability should be advertised as available until the real FM-1 input, memory, throughput and persistence paths are verified. The current browser emulator does not emulate USB/MIDI, TRS MIDI or user sample slots.

## Work order / acceptance gates
1. Restore a green baseline: review the current preset inventory; update tests/golden.txt only for intentional sound/preset changes; rerun the complete host suite and target build. Do not publish an artifact while regression is red.
2. Freeze a hardware resource baseline: capture RAM, pool, flash, CPU/instruction budgets and worst-case four-part audio load with the current engines and effects.
3. Implement per-track + master EQ: compact fixed-point design, four user-adjustable bands/points, per-track independent state, safe coefficient smoothing, UI access using the agreed physical controls; tests for response, gain limits, DC, clipping, state isolation, CPU, memory, preset/project save/load and dual-core rendering.
4. Implement Filter Delay as a distinct effect: define signal path, filter topology, feedback limits, sync divisions, parameter smoothing, per-track/master placement and CPU/RAM budget; tests for bounded feedback, no runaway/DC, correct clock sync, silence/decay and stereo behaviour.
5. Integrate the eight logical lanes and scene system: serialization versioning, lane-to-part mapping, lock/condition storage, A/B snapshots and crossfader interpolation; tests for deterministic mapping, undo, persistence, old projects, no stuck notes and CPU/memory bounds.
6. Complete control/UI integration: audit every physical key, button, encoder, knob and screen state; string audit and UI render/layout tests; no phantom controls.
7. Final release gate: full build, complete regression suite, installer package integrity/SHA-256, license/source completeness, recovery instructions, and real-device validation. Only after physical testing may a build be called GOLD.

## Immediate blockers and next engineering actions
- The latest main build compiles but cannot publish because the regression gate is red on stale golden render inventory.
- First resolve and review the golden manifest mismatch; do not change unrelated DSP while the baseline is untrusted.
- After green baseline, implement the EQ as the next contained DSP feature, then Filter Delay, then the logical eight-lane/scene layer.
- No physical FM-1 test is implied by a successful CI build. Keep all unvalidated builds marked experimental.


## Addendum — source-level findings (2026-12-14)

### Golden regression mismatch: cause narrowed down
The failed CI log has now been checked against the actual source and the regression harness:
- The regression harness creates one golden render for every current factory preset by iterating `ENGINES[e]->npresets`; the render name is made from the preset name (slugged).
- The current source contains expanded ASH factory banks, including additional ANALOG, TRIO, PHASE and LOFI presets. The 25 missing entries are new preset renders, not evidence that 25 existing renders changed.
- The three “gone” LOFI entries are name/slug drift: the source currently calls those presets `WAVE BS`, `WAVE LD` and `STEP LD`, while the old manifest names them `WAVE_BASS`, `WAVE_LEAD` and `STEP_LEAD`. Their indices still exist in the LOFI preset array. This is a manifest naming mismatch, not proof that those sounds were removed.
- The existing 120 renders all report unchanged hashes; the run also reports zero health failures, zero voice/routing failures and zero crashes. This substantially narrows the blocker to the golden inventory, but does not itself produce the missing new hashes.
- Safe next action: run the existing deterministic regression harness with `GOLDEN_UPDATE=1` in an isolated CI job, retain the generated manifest as a review artifact, compare the complete diff, then commit only the reviewed `tests/golden.txt`. Do not modify the golden manifest by guessing hashes. The main build workflow currently has no dedicated golden-review input/artifact path.

### Audio-path facts confirmed in source
- `mix_part()` renders each track, applies DIST, then INSERT, then SLICER, then performance mute, then level/pan/sends. The INSERT state is 580 bytes per track in the shared pool.
- The track signal is mono before pan; its EQ can use one filter-state chain per band and track, then feed the existing pan/send logic.
- The stereo master is assembled after the four parts and shared FX buses. The performance-FX path uses `perf_master()`; the normal path goes directly through the master stage.
- Both paths converge on `master_out()`, which currently performs DC blocking, optional speaker low-cut/bass enhancement, limiter gain and soft clipping. Therefore the safest common master-EQ insertion point is immediately before `master_out()` in both paths (or inside a common pre-limiter stage), not only in the normal-mix branch.
- The current `NLANE=8` constant in `core.h` describes the eight DRUM kit lanes/hit bits. It is not an existing eight-lane melodic sequencer. The actual audio parts remain `NTRK/NPART=4`; the requested eight logical sequencer lanes are still new work.
- The current track structure has a strict 16-byte size-alignment invariant, and the second core renders independent parts. Do not repurpose its padding or add mutable EQ state without updating the ownership and dual-core tests.

### Consequence for the implementation order
1. Add a reproducible golden-review CI path and recover a reviewed, deterministic baseline.
2. Record the target memory/pool and instruction budget from the successful target build.
3. Implement EQ in the verified signal path, with neutral defaults and old projects loading neutral.
4. Only then add Filter Delay and the eight-lane/scene layer.


## Addendum — sequencer and project-format limits confirmed

- The current sequencer already uses `NSTEP=64` per each of the four audio tracks. The 16/32/48/64 length selector is therefore a UI/workflow requirement on top of existing 64-step storage, not a reason to duplicate step memory.
- The eight `NLANE` drum lanes are a separate feature: they represent kick/snare/hat/etc. hit bits inside a DRUM part. They are not eight independent melodic lanes.
- The current project format is FUN10 (`FUNA`), a fixed 3840-byte storage object. The source documents only 44 bytes of spare room after its current parameter/motion/chain/patch layout. Adding four extra full 64-step lanes or widening lock addresses cannot safely be squeezed into those spare bytes.
- Existing parameter locks and automation share the 128-record motion store. Each motion record is 3 bytes and its `place` byte encodes one of four tracks × 64 steps. Eight independent lanes need a wider address or a separate lane-event store; simply doubling lane count would collide with the current address encoding.
- Therefore the eight-lane/scene extension needs an explicit new storage version or a separately checksummed extension object, plus backup/restore and power-cut tests. It must not silently change FUN10 or make older projects unreadable.
- Existing 64-step sequencing, 128 motion records, ratchets, conditions, nudge, swing, song chain and MIDI clock are valuable foundations to reuse. The new lane layer should not reimplement those primitives unnecessarily.
- Runtime scheduling currently runs in the audio ISR. The eight-lane design must account for the added per-block scheduling/lock arbitration cost and preserve the existing voice budget of eight shared voices across four parts.


### Preset-bank provenance and project branding
- Git history confirms the analogue ASH preset bank was introduced on 2026-12-04, followed by the TRIO / PHASE / LOFI banks later that day. This matches the timing and type of the stale golden inventory.
- The current LOFI factory array still contains the original three sound definitions at indices 1, 3 and 4; the visible preset names are shortened to fit the device UI. The old golden manifest still uses the former longer slugs.
- The ASH preset-bank source comment has been corrected on this work branch to say **ASH SYNTH LAB**, removing the obsolete “ASH Volca-Killer” working title. This is comment-only and does not change compiled DSP or firmware behaviour.
