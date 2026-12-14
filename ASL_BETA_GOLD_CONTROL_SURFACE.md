# ASH SYNTH LAB — Beta Gold control-surface and workflow specification

Status: required UI design for the 8–11-track Beta Gold redesign. This document records the operating contract; it does **not** claim that the expanded UI is already implemented.

## Non-negotiable operating goals

The FM-1 must remain playable without a computer or Wi-Fi. Every operation must use controls that physically exist on the FM-1. Do not add imaginary buttons, a crossfader, a touchscreen gesture, or a hidden control that cannot be performed on the hardware.

The UI must always make these four things unambiguous:
1. Which track (T1–T11) is selected.
2. Which synth engine and preset/sound that track uses.
3. Whether the user is in LIVE performance, SEQ editing, or a recording sub-mode.
4. Whether a key press will play a note, place/edit a step, select an engine, or operate a performance shortcut.

Track selection is independent of synth-engine selection. Eleven engine choices do not imply eleven tracks.

## Operating model

### LIVE — default performance state
- On boot and after leaving the sequencer editor, return to LIVE for the selected track.
- The keyboard plays the selected track's current engine. The other tracks' sequencers continue when transport is running.
- LIVE must not silently overwrite steps. Live note recording is armed explicitly with REC.
- REC tap arms/disarms live recording for the selected track. If stopped, arming may request transport start through the existing count-in/clock path.
- Live recording captures notes, note lengths/ties, velocity and supported performance data to the selected track only.
- Changing selected track must not redirect note-off events for keys already held; preserve per-key track ownership.

### SEQ — pattern editing state
- SEQ tap opens the sequencer/pattern editor for the selected track. It must not stop playback or change the selected sound.
- The editor exposes the selected track's 64-step pattern, length (16/32/48/64), division, swing, gate, automation/locks, probability, ratchets and microtiming where supported.
- The 27-key keyboard is repurposed only while the sequencer editor is active: white keys address the visible step page; black keys perform the documented lane/page/utility roles. On pitched tracks, provide a clear distinction between cursor note entry and the 16-step grid.
- The page/bank indicator must make the current 16-step window obvious. For 64 steps, all four banks must be reachable with the existing physical keys and/or existing octave controls; do not assume dedicated PAGE buttons exist.
- Track changes while editing must load that track's own pattern, cursor, bank and automation context. No pattern data may leak between tracks.

### STEP REC and LIVE REC
- Preserve the existing REC tap live-arm behavior.
- Preserve the agreed SEQ + REC gesture as the explicit STEP REC / LIVE REC toggle on the selected pitched track.
- STEP REC writes held keyboard notes to the cursor step while transport is stopped or running according to the selected step-entry mode; it must never accidentally write live notes at the playhead.
- LIVE REC records played notes into the running pattern at the playhead.
- The screen and LEDs must visibly distinguish LIVE REC armed, STEP REC, ordinary LIVE, SEQ edit, transport running and count-in.
- Leaving SEQ returns to LIVE without clearing the pattern, disarming another track, or unexpectedly stopping transport.
- REC hold remains the recording-settings quick layer; its existing CLICK / COUNT-IN / CLICK LEVEL controls must not conflict with a short REC tap.

## Selecting tracks T1–T11

- Provide a dedicated, visible TRACKS view reachable from HOME.
- The list must show all 11 tracks, with selected track, engine/preset identity, mute/solo and level status. It must scroll or page through T1–T11; do not truncate the display to T1–T4.
- The existing HOME > TRACKS selection interaction (KNOB 1) is the baseline. Extend it to select any of the 11 tracks and make the selected row unmistakable.
- Track selection must be possible without changing the engine, preset, pattern, mute state or transport.
- The currently selected track remains the target for sound editing, preset loading, sequencer editing, EQ and live recording.
- GLO mute/solo controls, engine quick actions and the 11 black-key engine-selection gesture are separate functions. Do not repurpose one as another without a complete documented mapping.

## Selecting a synth engine and sound

- Preserve the agreed separation: normal keyboard presses play notes; the Shift gesture enables synth-selection behavior; ENV + one of the 11 black keys selects the corresponding engine, and repeating the selected engine gesture returns to MASTER as designed.
- Engine selection changes only the selected track. It must not change the selected track number or any other track's engine.
- Selecting an engine and selecting a preset are two separate steps:
  1. choose one of the 11 engine types;
  2. open PRESETS / the engine's sound browser and choose the sound for the selected track.
- The sound browser must show engine name, preset name and category, and provide a clear indication of the currently loaded sound.
- Loading a preset changes sound parameters only; it must preserve the track's 64-step pattern, automation, track routing, mute/solo and other track identity data unless the user explicitly chooses an INIT/CLEAR operation.
- Original ASH sound banks must be identified as original ASH designs. Artist names are sonic references only, not claims of endorsement or copied presets.

## Navigation and feedback

- HOME is the safe return to the main LIVE overview; leaving a page must not stop transport unless the user explicitly presses PLAY/STOP.
- SEQ opens the sequencer editor; a clear exit action returns to LIVE. The exit action must be discoverable on-screen and must not commandeer an absent button.
- PLAY/STOP controls transport globally. Live keyboard performance remains possible while the sequencer plays.
- The top/header area must show selected track number/name, engine, preset, BPM and mode. The footer must show the current function of the physical keys/knobs.
- LEDs must agree with the screen. A key must never be shown as an engine selector while the UI is actually accepting it as a note or step.
- Short press, hold and chord gestures must have non-overlapping timing and visible hints. Destructive operations require confirmation or a reliable undo path.

## Hardware mapping and implementation constraints

- Audit the actual FM-1 panel definition and firmware input map before changing any gesture. Do not assume a SHIFT control or dedicated STEP/PAGE control unless it exists in the pinned FM-1 BSP and physical unit.
- The current upstream-derived UI contains explicit four-track assumptions: HOME TRACKS rows, HOME LEVELS KNOB 1–4, GLO mute/solo and track-selection display, plus arrays and labels sized for four tracks. All must be expanded together with NTRK.
- The current UI already has REC tap live-arm, SEQ + REC step/live toggle, a REC settings layer, and an ENV + black-key engine gesture. These behaviors are the starting point to preserve and test, not proof of the complete Beta Gold workflow.
- The current engine gesture in ui_input.c is implemented as ENV + black key. Reconcile this with the agreed Shift-enabled selection mode in a single explicit state machine; do not silently change the gesture or let the same key trigger a note and an engine switch.
- Keep engine selection, track selection, preset selection, LIVE/SEQ state and recording state as distinct state variables. Avoid overloading song.sel or seq_mode to represent multiple concepts.
- Add host tests for every gesture and transition, including simultaneous button/key presses, key release after track switch, mode exit during playback, REC tap vs hold, SEQ + REC, engine selection while notes are held, and all 11 track indices.
- Add UI tests for all 11 tracks, screen labels, key LED masks, four 16-step banks, and state restoration after navigation.
- Do not claim completion until the control mapping works on the physical FM-1.

## Acceptance checklist

- [ ] T1–T11 can each be selected and visibly identified.
- [ ] Each track can independently select one of the 11 engines and its own preset.
- [ ] A preset load never clears that track's pattern unless explicitly requested.
- [ ] LIVE keyboard playing works on every selected track.
- [ ] REC tap records live notes to only the selected track.
- [ ] SEQ opens and exits cleanly while transport behavior remains predictable.
- [ ] STEP REC and LIVE REC are distinct, visible and tested.
- [ ] 64-step patterns and all four banks work from the actual FM-1 controls.
- [ ] The same key cannot be interpreted as note, step and engine-selection input simultaneously.
- [ ] LEDs, screen and physical control behavior agree in every mode.
- [ ] The full workflow is tested on a physical FM-1 before Beta Gold certification.
