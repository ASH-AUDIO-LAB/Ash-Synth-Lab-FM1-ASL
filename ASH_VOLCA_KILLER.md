# ASH Volca-Killer

**Independent custom-firmware project for the M-VAVE FM-1**

- Project: ASH Volca-Killer
- Author / alias: Andoni Sanmamed Hurtado — ASH (`@ash_techno`)
- Repository: https://github.com/andonisanmamedhurtado/Felucca
- Firmware base: Felucca by Leo Kuroshita / Hügelton Instruments
- Musical direction: hypnotic, dark and acid techno sound design, with intended sync to a Roland TR-8.

## Current verified state

The `main` branch builds an installable FM-1 firmware package and passes the repository's automated regression workflow.

- Verified commit: `7a9a588eaf09eec8157bbf29bd5a5177b81e35f9`
- GitHub Actions run: https://github.com/andonisanmamedhurtado/Felucca/actions/runs/47351320870
- Result: build, regression tests and artifact publication all succeeded.
- Artifact: `Felucca-FM1-fwsc` (about 558 KB; temporary GitHub Actions artifact).
- The ASH boot splash was deliberately reverted to the original Felucca splash while stabilising the build.
- The firmware has **not** yet been installed or tested on the user's physical FM-1. A successful automated build is not device-level validation.

## Hardware limits that define the design

This fork targets the **M-VAVE FM-1 only**. The design must stay within the real panel, audio engine and flash layout.

- Four musical parts/tracks.
- Eight voices per part in the engine interface, subject to the firmware's actual allocator and engine-specific polyphony limits. Do not assume every engine can use all voices simultaneously.
- Each part runs one selected engine at a time. Existing engine memory is allocated per part and reused when changing engines.
- The FM-1 has four dedicated parameter knobs plus SELECT, ALGORITHM and PRESETS encoders (seven physical encoders total). A page system can change their roles, but cannot create extra physical controls.
- The lower key matrix is the FM-1's note keyboard and control surface.
- The existing sequencer, project storage, user presets, USB MIDI and TRS MIDI facilities should be extended rather than replaced.

## Existing capabilities to preserve and build on

The Felucca baseline already contains:

- Four parts, each with a selectable engine and a 64-step pattern.
- Multiple built-in synthesis engines, including analogue, FM6, phase distortion, lo-fi, trio, granular, physical modelling, noise, sample and formant engines.
- MIDI clock and transport handling, with USB MIDI and TRS MIDI input paths.
- Flash persistence and recognition of the UC25HQ80 device (JEDEC ID `0xB36014`) in Felucca 1.8.2 and later.
- User preset storage and a web-editor SysEx protocol.

Preserve the known-good build and regression workflow. Do not change flash layout, JEDEC handling, bootloader or update behaviour without a device-level regression test and a verified backup/recovery path.

## Requested sound families: implementation rule

The requested DIVA-, SERUM-, DX7-, 303-, VIRUS-, PROPHET-, GRANULAR- and PLUCK-inspired sounds are **sound-design targets**, not permission to copy proprietary plug-in code, samples or trademarks. First implement ASH sound profiles and preset banks using the engines already present. New oscillator, filter or synthesis DSP is a separate change and must pass render, CPU-budget, memory and regression tests before it is enabled on hardware.

These are sound families and presets, not eight additional simultaneous synth channels.

## Requested interface: realistic mapping

The proposed five-page editor should be built as a page/macro layer over the existing parameter system. The four dedicated KNOB 1–4 controls remain the four simultaneous continuous parameter controls. SELECT / ALGORITHM / PRESETS can be used for page navigation, track selection, engine selection and preset browsing only where the existing UI semantics permit it.

Sound editing and user-preset storage already exist. ASH work should expose a quicker workflow for saving and recalling sounds and melodic patterns without breaking existing project and preset formats.

## Roland TR-8 integration

The intended arrangement is:

- TR-8 remains responsible for drum programming.
- FM-1 supplies basses, leads, chords, pads and textures.
- MIDI Clock and Start/Stop/Continue are received by the FM-1 over supported USB MIDI or TRS MIDI input paths.
- The FM-1's internal DRUM engine remains optional.

The base firmware already contains MIDI clock and transport code. Preserve source separation and transport behaviour; actual TR-8 synchronisation still needs a physical test with the user's connections.

## Project status

| Area | Status |
|---|---|
| Baseline firmware build | Verified successful in GitHub Actions |
| Automated regression tests | Passed on commit `7a9a588` |
| Installable `.fwsc` artifact | Published by GitHub Actions |
| Original boot splash | Restored; no ASH splash at present |
| UC25HQ80 recognition | Present in upstream baseline; preserve and verify |
| Existing engines, sequencer, presets and storage | Present in the baseline |
| MIDI clock / transport code | Present; physical TR-8 test pending |
| ASH sound-profile banks | Not yet implemented |
| ASH-specific preset collection | Not yet implemented |
| Five-page ASH parameter layout | Not yet implemented |
| ASH quick-save / recall workflow | Not yet implemented |
| Final device-level verification on the user's FM-1 | Not yet performed |

## Licensing and attribution

Felucca is GPL-3.0-only. This fork must preserve original copyright and licence notices, identify modifications and keep third-party licence notices. The GPL permits redistribution and charging for copies, but recipients retain the rights granted by the licence. ASH branding identifies this fork and its original contributions; it does not erase upstream authorship or make the firmware technically unmodifiable.
