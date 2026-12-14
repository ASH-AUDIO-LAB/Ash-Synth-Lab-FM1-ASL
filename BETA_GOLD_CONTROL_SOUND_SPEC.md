# ASH SYNTH LAB — BETA GOLD control and sound specification

**Applies to:** the single integrated ASH SYNTH LAB — BETA GOLD release for M-VAVE FM-1.
**Authority:** `BETA_GOLD_MASTER_PLAN.md` and `BETA_GOLD_MULTITRACK_REDESIGN.md`. This specification's former four-track assumptions describe the current baseline only; the acceptance target is 8 independent simultaneous tracks minimum and 11 target.

## 1. Audio architecture — redesign required

- Acceptance minimum: 8 independent simultaneous tracks. Gold target: 11 independent simultaneous tracks.
- Every track needs independent engine, pattern, parameters, level, mute/solo, pan, routing, EQ, effects and project state.
- Eleven synth motor choices remain a separate selector dimension; they do not substitute for eleven simultaneous tracks.
- The current NPART=4 / shared NVOICE=8 code is a non-compliant baseline. The voice policy must guarantee at least one sounding voice per active track at the 8-track minimum, with a measured 11-track policy at the Gold target. See `BETA_GOLD_MULTITRACK_REDESIGN.md`.
- DRUM remains a separate engine, accessible through the normal engine/preset browser and retained in existing projects. The Roland TR-8 remains the user's main drum machine.

## 2. Eleven synth motor selector order

The following is a UI order only. Stored engine IDs remain unchanged.

| Black-key slot | Synth motor | Stored engine ID |
|---:|---|---:|
| 1 | ANALOG | 0 |
| 2 | FM6 | 12 |
| 3 | PHASE | 2 |
| 4 | LOFI | 3 |
| 5 | SAMPLE | 4 |
| 6 | VOICE | 5 |
| 7 | TRIO | 6 |
| 8 | WHEEL | 7 |
| 9 | GRAIN | 8 |
| 10 | PHYS | 9 |
| 11 | NOISE | 11 |

DRUM is stored engine ID 10 and is deliberately separate from these eleven synth motors. Optional SLICE/ADPCM engines remain available through their existing browser path; they are not added to the eleven-key synth map without a later explicit decision.

## 3. Keyboard and modifier contract

- With no modifier held, the keyboard remains a normal playable keyboard and sends notes to the selected track.
- Holding the agreed Shift-style modifier changes the black-key function to select one of the eleven synth motors for the selected track.
- ENV + black key enters/exits or confirms the selected motor's editing workflow as agreed.
- Selecting a motor must not mute a track. Muting must not change the selected track.
- The source panel enum lists FX, SCL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC, OCT- and OCT+; it does not expose a dedicated SHIFT button. The physical modifier binding is therefore not certified. Audit the real FM-1 button/key matrix and all existing layers before implementation. Do not guess that SEL, GLO or ENV alone is the modifier.
- Preserve the existing gestures until a physical replacement is mapped and tested:
  - GLO + black keys 1–4: mute/unmute T1–T4.
  - GLO + white keys F3–B3: solo T1–T4 while held.
  - GLO + C4: unmute all.
  - EDIT + black keys: existing DRUM engine lane-mute quick actions.
- Show the selected track, mute/solo state and selected engine clearly on screen and LEDs. Colour is supplemental, never the only identifier.
- Test simultaneous key presses, modifier release, key-matrix ghosting, accidental note prevention and save/load persistence on the real device.

## 4. Sequencer and pattern controls

- Keep the 64-step sequencer, with four 16-step pages.
- Support the intended pattern lengths 16 / 32 / 48 / 64 and make page navigation reachable from the real controls.
- Preserve live recording, step recording, note entry, drum grid, pattern copy/clear/load/save, and all existing sequencer data.
- The 16 white keys remain the step grid on the current page; track/motor selection and drum-lane selection must not collide with page navigation.
- Preserve parameter locks, Trigless Locks, probability, trig conditions, microtiming, retrigs, swing and automation as part of BETA GOLD.

## 5. BPM workflow

- General SELECT defaults to OFF and must never change BPM during normal browsing, sound editing or page navigation.
- At rhythm creation/start, provide a contextual quick choice: **134 / 138 / 140 / 144 BPM**.
- Once playback/work begins, tempo stays visible in the header but changes only through the deliberate HOME > CLOCK control (KNOB 1) or GLO + F4 TAP.
- GLO + SELECT must not change BPM.
- Respect the 250 ms encoder quiet window after a layer is released; do not let the first post-layer encoder movement bleed into the underlying page.
- Save BPM with the project. External USB/TRS MIDI clock and Roland TR-8 sync must remain reliable.

## 6. Track identity colours

| Track | Colour | RGB |
|---|---|---|
| T1 | Red | #E65353 |
| T2 | Amber | #E6A23C |
| T3 | Green | #39A879 |
| T4 | Blue | #438DDB |

Apply these consistently to sequencer steps, keyboard/note activity, mixer, editing, EQ and effects. Always retain a track number/marker for accessibility and in case the display palette is changed.

## 7. Original ASH sound-bank inventory

- Ten fixed synth-family banks × 24 entries = 240 synth entries.
- 19 generated ASH SAMPLE profiles.
- Inventory total: 259 ASH synth patches, before separate DRUM kits.
- Ten separate DRUM kits are in the current inventory (existing modeled kits plus original ASH additions).
- User presets and kits must be saveable, browsable by category, renameable and preserved through backup/restore and project migration.
- Counts describe the static inventory, not proof every sound has passed listening review.

Creative directions for original ASH sound design: Setaoc Mas, Chlär, John Amasté, Óscar Mulero, Future.666, René Wise and Yanamaste. These are inspiration references only, not copies, endorsements or exact soundalikes. Preserve original ASH patches and all upstream credits/licences.

## 8. DRUM and sample strategy

- Retain the existing eight-lane modeled/synthesized DRUM engine: KICK, SNARE, CLAP, closed hat, open hat, TOM, RIM and BELL.
- Keep the existing ten-kit inventory, including the original ASH 808/909-inspired model kits. These are synthesized/modelled kits, not WAV sample kits.
- Prefer modeled/procedural percussion where it provides the required sound without consuming scarce sample flash.
- Any additional 808/909-style sample content must be original or properly licensed and must pass flash-map, RAM-buffer, decoder-CPU and playback tests.
- Retain SAMPLE, GRAIN, SLICE and SLICER; evaluate reverse, start/end, slicing, stutter/retrigger, loop manipulation and resampling.
- Do not claim full Octatrack-style time-stretch until its latency, memory, flash bandwidth and CPU costs are implemented and measured on the FM-1.

## 9. Source implementation status (14 Dec 2026)

- **8 tracks minimum / 11 target:** required redesign. Existing four-track/eight-voice architecture is baseline only; see `BETA_GOLD_MULTITRACK_REDESIGN.md`.
- **64-step sequencer and 16/32/48/64 lengths:** source and host-test evidence present; physical controls still require FM-1 verification.
- **Per-track EQ and master EQ:** implemented in source, settings migration tests and OCT-pair hold tests present. The integrated branch now draws the four gains as four connected points on the response curve.
- **Track colours:** T1 red, T2 amber, T3 green, T4 blue are already represented in the current four-track UI work; complete screen-by-screen visual regression remains required.
- **SELECT OFF / deliberate tempo:** current source defaults SELECT to OFF; HOME > CLOCK / KNOB 1 is the deliberate BPM control and GLO + F4 TAP is tap tempo. GLO + SELECT must not change BPM.
- **134 / 138 / 140 / 144 quick-choice menu at rhythm creation:** required but not yet evidenced as implemented. Do not claim this menu exists yet; implement it without making BPM a permanently exposed knob.
- **Eleven synth motors on black keys with a Shift-style modifier:** engine inventory is specified, but the exact modifier-to-panel mapping and complete physical selection workflow are not yet certified. Do not invent a SHIFT button or break GLO mute/solo / EDIT DRUM-lane gestures.
- **A/B scenes and crossfader:** not implemented; see `BETA_GOLD_SCENE_STORAGE_DESIGN.md`.
- **SAMPLE / GRAIN / SLICE:** see `BETA_GOLD_SAMPLER_AUDIT.md`; true resampling and pitch-preserving time-stretch are not evidenced.

## 10. Acceptance on physical FM-1

- [ ] Eight independent simultaneous tracks minimum; eleven-track target validated against measured CPU/RAM/Flash budgets.
- [ ] All eleven synth motors select correctly with the agreed modifier.
- [ ] Normal keyboard play is unchanged with no modifier.
- [ ] Existing GLO mute/solo/unmute and EDIT DRUM lane-mute gestures remain intact.
- [ ] ENV + black-key enter/exit/confirm workflow works.
- [ ] 16/32/48/64 lengths and all four 16-step pages work from physical controls.
- [ ] BPM quick choice, CLOCK control and GLO + F4 TAP work; SELECT and GLO + SELECT cannot alter BPM.
- [ ] Four track colours remain consistent across every track-aware screen.
- [ ] Sound banks, user presets, DRUM kits and sample slots save/load/backup/restore.
- [ ] EQ per track, master EQ and Filter Delay remain independent.
- [ ] USB/TRS MIDI and Roland TR-8 clock/transport work.
- [ ] Storage map, power-cycle persistence, recovery and update path are verified.
