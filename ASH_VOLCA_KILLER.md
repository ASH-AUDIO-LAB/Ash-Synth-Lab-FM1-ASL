# ASH Volca-Killer

**Independent custom-firmware project for the M-VAVE FM-1**

- Project: ASH Volca-Killer
- Author / alias: Andoni Sanmamed Hurtado — ASH (`@ash_techno`)
- Repository: https://github.com/andonisanmamedhurtado/Felucca
- Firmware base: Felucca by Leo Kuroshita / Hügelton Instruments
- Musical direction: hypnotic, dark and acid techno; external clock/transport from a Roland TR-8.

## What this commit changes

1. Replaces the stock Felucca boot splash with the ASH Volca-Killer identity.
2. Shows the project name, FM-1 / Felucca base, author name, artist alias and TR-8 musical context.
3. Makes the splash last at most 400 ms and dismisses it early when a panel button, piano key or encoder is touched. An encoder click used to dismiss the splash is consumed, so it cannot unexpectedly alter the first parameter in the synthesizer UI.
4. Keeps the existing GitHub Actions build and regression-test workflow. The new firmware package is only considered usable after the workflow has completed successfully and its artifact exists.

## Hardware limits that define the design

This fork targets the **M-VAVE FM-1 only**. The design must stay within the real panel, audio engine and flash layout.

- **Four musical parts/tracks**, not eight independent audio channels.
- The firmware's eight-voice budget is shared across the four parts. Polyphony is therefore a global resource; a design must not assume 8 voices per part simultaneously.
- Each part runs one selected engine at a time. The existing engine memory is allocated per part and reused when changing engines.
- The FM-1 has four dedicated parameter knobs plus the SELECT, ALGORITHM and PRESETS encoders (seven physical encoders total). A page system can change their roles, but cannot create six additional independent continuous controls.
- The lower key matrix is the FM-1's note keyboard and control surface; it is not an unlimited piano keyboard.
- The existing sequencer, project storage, user presets, USB MIDI and TRS MIDI facilities should be extended rather than replaced with a second parallel subsystem.

## Existing capabilities to preserve and build on

The Felucca 1.8.4 baseline already contains:

- Four parts, each with a selectable engine and a 64-step pattern.
- An eight-voice shared audio budget, sequencer, accent/slide/tie data and user pattern/project storage.
- Multiple built-in synthesis engines, including analogue, FM6, phase distortion, lo-fi, trio, granular, physical modelling, noise, sample and formant engines.
- MIDI clock and transport handling, with USB MIDI and TRS MIDI input paths.
- Flash persistence and recognition of the UC25HQ80 device (JEDEC ID `0xB36014`) in Felucca 1.8.2 and later.

These existing functions are the safe foundation for the ASH instrument. The UC25HQ80 support must remain intact; no flash layout or JEDEC handling should be changed without a device-level regression test and a verified backup/recovery path.

## Requested sound families: implementation rule

The requested DIVA-, SERUM-, DX7-, 303-, VIRUS-, PROPHET-, GRANULAR- and PLUCK-inspired sounds are **sound-design targets**, not permission to copy proprietary plug-in code, samples or trademarks. They should first be represented as clearly named ASH sound profiles/preset banks built from the engines already present. A genuinely new oscillator, filter or synthesis engine is a separate DSP change and must pass the firmware's render, CPU-budget, memory and regression tests before it is enabled on hardware.

The target is eight selectable sound families across the four available parts—not eight simultaneous synth channels.

## Requested interface: realistic mapping

The proposed five-page editor can be built as a page/macro layer over the existing parameter system. The four dedicated KNOB 1–4 controls remain the four simultaneous continuous parameter controls. SELECT / ALGORITHM / PRESETS can be used for page navigation, track selection, engine selection and preset browsing where the existing UI permits it. The exact mapping must be checked against the existing UI layer and encoder semantics before changing it.

Sound editing and user-preset storage already exist in Felucca. The ASH work should expose a quicker workflow for saving and recalling sounds and melodic patterns without breaking the existing project and preset formats.

## Roland TR-8 integration

The intended arrangement is:

- TR-8 remains responsible for drum programming.
- FM-1 supplies basses, leads, chords, pads and textures.
- MIDI Clock and Start/Stop/Continue are received by the FM-1 over supported USB MIDI or TRS MIDI input paths.
- The FM-1's internal DRUM engine remains optional; the ASH default setup should not require it.

The MIDI input and clock code already exists in the base firmware. Any changes must preserve source separation, transport behaviour and the regression tests for USB and TRS MIDI.

## Status — do not mistake branding for feature completion

| Area | Status |
|---|---|
| ASH boot identity and early-dismiss splash | Implemented in this commit; awaits the new Actions run |
| Automatic FM-1 `.fwsc` build and regression workflow | Existing workflow; verified successful on the previous baseline |
| UC25HQ80 recognition | Present in Felucca 1.8.4; preserve and verify |
| Four-part sequencer and existing user storage | Present in the baseline |
| MIDI clock / transport over existing inputs | Present in the baseline |
| Eight ASH sound-profile banks | Not yet implemented |
| New custom DSP engines | Not yet implemented |
| Five-page ASH parameter layout | Not yet implemented |
| ASH-specific quick-save/recall workflow | Not yet implemented |
| Final device-level verification on the user's FM-1 | Not yet performed |

A successful compile proves that the code builds; it does not prove that the firmware has been installed or tested on the user's physical unit. Keep the official firmware and a full project/preset backup available before installing any custom build.

## Licensing and attribution

Felucca is GPL-3.0-only. This fork must preserve the original copyright and licence notices, identify its modifications and keep all third-party licence notices. The GPL permits redistribution and charging for copies, but recipients retain the rights granted by the licence. ASH branding identifies this fork and its original contributions; it does not erase the upstream authorship or make the firmware technically unmodifiable.
