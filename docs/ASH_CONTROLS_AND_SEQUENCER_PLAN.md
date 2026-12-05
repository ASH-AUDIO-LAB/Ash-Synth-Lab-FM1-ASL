# ASH controls and sequencer implementation plan

This document turns the ASH Volca-Killer interaction requirements into an implementation contract. It is a design/acceptance specification, not a claim that the controls below are already implemented.

## Non-negotiable constraints

- Target only the M-VAVE FM-1.
- Preserve the existing four parts, engine selection, preset formats, projects, user banks, MIDI, storage, boot/update path and the existing 64-step sequencer.
- Do not invent extra physical buttons. The panel has 14 matrix buttons, seven encoders and a 24-key note matrix; the printed labels and actual matrix IDs must be confirmed against the panel calibration.
- Keep the four parameter knobs useful at all times. Page changes may change their assignments, but must never silently change a sound parameter just because a page was opened.
- All new settings must have safe defaults for projects created by older firmware. Persistent format changes must be append-only or versioned and tested for old-project round trips.
- No change to flash layout, bootloader, JEDEC handling or update protocol as part of the control/UI work.

## Interaction model

The instrument must expose three clearly distinct operating states:

1. **LIVE** — the 24-key matrix plays notes on the selected part. Existing scale, octave, chord and arp behaviour remains available.
2. **REC** — transport-running notes are recorded into the selected part's pattern using the existing quantisation, swing, gate and tie rules. Recording must not accidentally enter step-edit mode.
3. **STEP** — the key matrix becomes a step-entry surface. It edits the selected pattern without triggering live note preview while the transport is running. A step tap toggles the selected note/event at that step; it must not move the playhead or alter another track.

State must be visible on screen at all times. Switching state must not start/stop transport or arm/disarm recording as an undocumented side effect.

## Step-entry surface

The requested workflow is a 16-step view that uses the FM-1's 24 note keys as a compact programming surface. The UI must clearly separate:

- **Step address**: which of the 16 positions is being edited.
- **Pitch/event**: what note or drum event is placed at that position.
- **Playback position**: where the running sequencer currently is.

Do not conflate these three concepts. The 16-step grid must show active/inactive steps, the current playhead and the selected step with visually different states. A selected step must remain selected when the playhead advances.

### Pattern lengths

Expose four loop lengths as a first-class choice:

| Choice | Steps | Musical length at 16th-note resolution |
|---|---:|---|
| 1 bar | 16 | 1 bar |
| 2 bars | 32 | 2 bars |
| 3 bars | 48 | 3 bars |
| 4 bars | 64 | 4 bars |

The existing 64-step storage remains the backing store. Shorter lengths loop at their selected boundary; changing length must preserve notes outside the visible range. The editor must show the selected length and must not silently erase steps when shortening a loop.

### 24-key mapping requirement

The exact physical key-to-function mapping must be finalised from the FM-1 matrix calibration and verified on the device before implementation is considered complete. The mapping must satisfy all of these conditions:

- All 16 step addresses can be reached directly without an on-screen STEP button.
- The remaining eight keys have a clearly labelled, context-sensitive role (for example pitch/octave or event editing); no key may have two simultaneous meanings.
- The key legend changes with LIVE / REC / STEP and reflects the actual active mapping.
- SHIFT, if implemented, is a modifier state with a visible indicator and reliable press/release handling. It must not be assumed to be a physical printed button until calibration proves which matrix key is suitable.
- A stuck or missed modifier release must time out safely and return to the unshifted mapping.
- Key combinations must not trigger unwanted notes while navigating.

## Engine and preset workflow

- Keep engine selection, preset browsing and sound editing as separate actions.
- The SELECT / ALGORITHM / PRESETS encoders and four KNOB encoders must retain their calibrated physical mapping.
- Add an ASH sound-bank layer using existing engines first. Sound-family labels are editorial groupings, not new synthesis engines.
- Provide bank categories for the intended dark techno palette: SUB/BASS, HYPNOTIC, STAB, LEAD, RITUAL/TEXTURE and PERCUSSION.
- A preset recall must load the full sound state and clearly indicate whether it is a factory preset, an ASH preset or a user preset.
- Quick-save must never overwrite a factory preset. It must show the destination slot and require confirmation before replacing an occupied user slot.
- Keep existing user-preset and project compatibility. Do not repurpose reserved engine IDs.

## Five-page macro editor

The five pages are a macro layer over existing engine parameters, not five independent parameter systems.

1. **OSC / SOURCE** — oscillator, source, wave or algorithm controls appropriate to the selected engine.
2. **FILTER / TONE** — cutoff, resonance, filter type and tone controls where supported.
3. **ENV** — amplitude and modulation envelope controls, with unsupported controls visibly disabled.
4. **MOD** — LFO, modulation depth, routing and performance modulation.
5. **FX / MIX** — sends, effects, part level and pan.

Each page exposes four deterministic macro assignments to KNOB 1–4. A macro must have a documented parameter mapping, range, scaling and default. Unsupported engine parameters must not be written. Page switching must not reset values. The UI must display the actual parameter name/value and indicate when a macro controls more than one parameter.

## MIDI and TR-8

- Retain the current MIDI clock and Start/Stop/Continue implementation.
- Keep TR-8 drum duties external by default; the internal DRUM engine remains optional.
- Verify clock stability, start/stop behaviour and recording quantisation with a physical TR-8 connection before declaring hardware support.
- MIDI input, USB MIDI and the internal keyboard must feed the same note/recording path so behaviour does not diverge by input source.

## Required automated acceptance tests

1. Legacy projects load with unchanged sound, pattern, tempo and track selection.
2. 16/32/48/64-step loop lengths wrap at the correct step and preserve hidden steps.
3. Changing length never truncates the 64-step backing pattern.
4. LIVE plays notes and does not edit pattern data.
5. REC records only when armed and transport is running; disarmed REC does not write.
6. STEP toggles only the selected step/event and never emits a live preview note while transport is running.
7. Step selection, playhead and active-step visual states remain independent.
8. All 16 step addresses are reachable on the physical key matrix; all 24 keys have unambiguous legends in each state.
9. SHIFT press, release, cancellation, disconnect and timeout paths all restore the correct key map.
10. Each of the five macro pages is deterministic across every engine; unsupported parameters are never written.
11. Preset save/recall, project save/load and power-cycle preserve the expected state.
12. MIDI clock and transport tests pass without changing existing timing regressions.
13. Existing DSP golden renders, health, CPU, memory, UI-layout, persistence and package tests remain green.

## Implementation order

1. Resolve the current regression gate and establish a green baseline.
2. Add and test loop-length selection using the existing 64-step data model.
3. Implement explicit LIVE / REC / STEP state and separate step selection from playhead.
4. Implement and calibrate the 24-key mapping and modifier behaviour.
5. Add the five macro pages using the existing parameter descriptors.
6. Integrate ASH bank categories and safe quick-save/recall.
7. Run the full host suite, target build, UI render/lint and package tests.
8. Perform physical FM-1 and TR-8 verification. A successful CI build alone is not device validation.

## Definition of done

A feature is complete only when its code, automated tests, UI behaviour and compatibility checks are committed and the CI workflow passes. Physical controls and MIDI timing remain marked as unverified until tested on the actual FM-1 and TR-8.
