# ASH SYNTH LAB — ASL GOLD master plan and source audit

**Status:** working specification and preliminary source audit  
**Target:** M-VAVE FM-1  
**Development line:** continue the existing ASL development repository and its BETA work. GOLD is the eventual complete, validated release target — not a replacement project and not permission to discard existing work.

## 1. Non-negotiable project rules

1. Preserve all existing ASL BETA work, features, presets, projects, storage formats, hardware support and regression coverage.
2. Add the complete ASL GOLD feature set below. New features must not silently replace or remove existing capabilities.
3. Do not start a parallel rewrite or change the current development line without an explicit decision. This plan is committed to the existing `main` development line.
4. Do not copy Elektron firmware, proprietary code, samples or protected presets. Study the workflow and design original ASL implementations.
5. The FM-1 is the hard constraint: four simultaneous parts/tracks, actual controls/display, CPU, RAM, flash, audio timing and update/recovery behaviour.
6. A design note is not an implementation. Source presence is not proof of correct behaviour. A passing host build is not proof of physical-hardware operation.
7. Every change must preserve old project/preset compatibility or include a safe, tested migration. No installer is GOLD until the complete release gate is passed.

## 2. Original ASL BETA scope — retain all of it

- Four simultaneous musical parts/tracks and their existing routing, voice allocation, sound controls and mix.
- The complete existing engine and drum-engine set, including all current factory/user preset banks and sound-design work.
- The 11-motor selection concept and its physical-key interaction must be reconciled against the actual engine indices and current firmware before implementation; do not mistake 11 selectable sound engines for 11 simultaneous tracks.
- Sequencer, live recording, step recording, keyboard/chord/arpeggiator behaviour, drum grid, transport and song/pattern workflow.
- Pattern lengths 16/32/48/64, per-track timing and all existing step data.
- Independent per-track sound shaping, EQ for every track, plus a separate master EQ.
- All existing effects and sends. Keep the original Delay and the requested Filter Delay as two distinct effects.
- MIDI over USB and TRS, MIDI clock/transport, external sync with the Roland TR-8, and existing MIDI routing/control behaviour.
- Project save/load, user presets, backup/restore, song chain and compatibility with older stored data.
- Existing display, menus, physical control mappings, shift/layer behaviour and safe access to all functions.
- Existing sample, grain, slice and slicer facilities, user sample slots and their storage workflows.
- Existing ASL sound identity and the requirement for many genuinely distinct presets, without duplicated/relabelled sounds.

## 3. ASL GOLD additions — complete target

### Sequencer and per-step control
- Advanced parameter locks, including locks on steps without note triggers (Trigless Locks).
- Trig Conditions and per-step probability.
- Microtiming and per-step timing offsets.
- Retrigs/repeats with controllable behaviour.
- Advanced swing.
- Independent pattern length and timing per track.
- Automation lanes for sound, mix and effect parameters.
- Reliable lock/automation restore behaviour when steps fail probability/conditions, when patterns change, and on stop/restart.
- Pattern variations, fills, performance mutations and safe live editing.

### Modulation and performance
- Independent LFOs per track, with useful destinations and sync/free behaviour.
- A/B scenes that store coherent performance states.
- A virtual crossfader that morphs between scenes.
- Scene morphing for sound parameters, filters, levels, sends and effect states.
- Performance macros and transitions that can be used without interrupting playback.
- Pattern variation and transition tools suitable for live techno performance.

### Audio and sample manipulation
- Preserve and expand the current SAMPLE, GRAIN, SLICE and SLICER workflow.
- Investigate sample start/end, direction/reverse, slicing, retrigger/stutter, resampling/loop manipulation and time-domain transformations where feasible.
- Do not promise full Octatrack-style sampling or time-stretch until RAM/flash bandwidth, decoder cost, buffer size, latency and UI/storage requirements are measured on the FM-1.
- Add the dedicated Filter Delay as an independent effect, not as a renamed or destructive replacement for the existing Delay.
- Add per-track EQ and master EQ as distinct processing stages, with safe headroom and measurable CPU cost.

## 4. Preliminary audit of the current main source

This is a source-level observation of commit `33dc47e29459731965d92cc09d4624efd93c3116`, not a claim that every feature has been verified on the device.

### Already present in source / covered by named host tests
- Four tracks/parts (`NTRK = NPART`); 64-step storage (`NSTEP = 64`).
- Each track has its own LEN, DIV, SWING and GATE; source describes polymetric track loops.
- Per-step probability and conditions, including loop-count conditions and FILL / !FILL.
- Ratchets x1–x4.
- NUDGE/microtiming with a per-step offset and QUANTIZE control. Existing comments/tests describe bounded timing offsets; this is not yet a claim of full-resolution microtiming.
- Sparse per-track motion/automation and parameter locks; current store is bounded at 128 motion records.
- Per-track LFO/modulation facilities and modulation matrix.
- Song chain and project formats with migration paths; project source documents FUNA/FUN10 and older formats.
- Existing performance layer: repeat, reverse, LPF/HPF, tape stop, freeze, octave up/down, flanger, phaser, reverb throw and echo throw, plus track mutes/macros.
- Existing track distortion and insert effects, shared chorus/delay/reverb buses, slicer and sample/grain/slice engines.
- USB/TRS MIDI clock/transport and MIDI control tests are present in the suite.
- A broad host regression suite exists, including sequencer, motion, conditions, ratchets, nudge, swing, MIDI, storage, samples, effects, CPU cost and UI tests.

### Not yet evidenced as complete in the inspected main source
- Dedicated per-track EQ plus separate master EQ. The current test suite contains a SPEAKER EQ test; that alone does not establish four independent track EQs.
- A dedicated Filter Delay distinct from the existing tempo delay bus.
- A/B scenes and a virtual scene crossfader.
- Full Trigless Lock behaviour on genuinely empty/rest steps across UI, storage, playback, probability and undo.
- Full sample-manipulation workflow equivalent to the intended GOLD feature set (especially resampling/time-stretch); existing SAMPLE/GRAIN/SLICE/SLICER is not by itself proof of all these operations.
- The exact 11-motor physical selector and its agreed key/SHIFT/ENV interaction must be checked against the current engine registry and actual FM-1 panel.
- The complete intended 16/32/48/64 pattern-length user workflow must be checked end-to-end, not inferred from 64-step storage alone.
- The agreed BPM workflow: BPM must not sit on a knob where it is easy to change accidentally; it should be deliberately selected/edited in the appropriate tempo or pattern-creation workflow.
- Physical FM-1 verification of the full combined workload.

## 5. Hardware and resource gates

- Establish the exact FM-1 CPU, RAM and flash limits from the target linker map, firmware build output, current budget scripts and physical hardware.
- Keep the existing per-engine and mixed-part CPU baselines. Re-measure after each DSP addition and under worst-case four-part playback with effects, modulation and sequencing active.
- Treat the current static target-budget figures as loop-cost checks, not as a complete real-time CPU percentage.
- Pay particular attention to expensive grain/sample decoding, physical modelling, reverb, insert effects and any new EQ/filter-delay stages.
- Measure RAM for delay lines, scene snapshots, sample buffers, automation and project structures before allocating them.
- Prefer bounded fixed-size storage, fixed-point DSP, shared buffers and parameter/state reuse where appropriate. Avoid dynamic allocation in the audio interrupt.
- If a requested feature exceeds the measured budget, optimise or redesign it and document the trade-off; do not silently delete another requested feature.

## 6. Work sequence

1. Freeze a known-good reference of the current BETA source and record its exact commit, submodule SHAs, artifacts and test results. Never overwrite the user's known-good installer.
2. Complete a source inventory: engine registry, all parameters, UI pages/controls, project/preset formats, DSP routing, MIDI, tests and build outputs.
3. Produce an implemented / partial / missing / unverified matrix for every item in Sections 2 and 3.
4. Establish reproducible build, host-test and target-budget baselines before changing DSP or storage.
5. Implement in compatible, testable groups: sequencer extensions; scenes/performance; per-track/master EQ; Filter Delay; sample workflow; UI/control mapping; persistence and editor integration.
6. Add tests for each feature and regression tests for interactions between features. Update golden renders only for intentional, reviewed sound changes.
7. Run the complete build and regression suite after integration. Inspect the `.fwsc`, app binary, loader, hashes and recovery path.
8. Test the final candidate on a real FM-1: boot, audio, all four tracks, worst-case polyphony, patterns, effects, MIDI/TR-8 sync, storage, backup/restore and update/recovery.
9. Only after all gates pass, label and publish ASL GOLD.

## 7. Definition of done

ASL GOLD is complete only when every retained BETA requirement and every GOLD addition has a recorded implementation status, automated test evidence where testable, resource measurements, storage compatibility evidence and physical FM-1 verification. Anything not physically verified must be explicitly labelled unverified; no feature may be called complete merely because it appears in a plan or compiles.
