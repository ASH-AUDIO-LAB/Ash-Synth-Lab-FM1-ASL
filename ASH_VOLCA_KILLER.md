# ASH Volca-Killer

**Independent custom-firmware project for the M-VAVE FM-1**

- Project: ASH Volca-Killer
- Author / alias: Andoni Sanmamed Hurtado — ASH (`@ash_techno`)
- Repository: https://github.com/andonisanmamedhurtado/Felucca
- Firmware base: Felucca by Leo Kuroshita / Hügelton Instruments
- Musical direction: hypnotic, dark and acid techno sound design, with intended sync to a Roland TR-8.

## Current verified state

The latest inspected `main` commit (`264c058e`) builds the installable FM-1 firmware successfully, but its GitHub Actions workflow is **not green**: the regression step fails on three stale/missing LOFI golden-render names. This is not a successful full regression run and must be fixed before publishing a new installable artifact.

- Latest inspected commit: [264c058e](https://github.com/andonisanmamedhurtado/Felucca/commit/264c058e700c225e890cfa777832aa2343beb120)
- Latest inspected Actions run: [run 47394503278](https://github.com/andonisanmamedhurtado/Felucca/actions/runs/47394503278)
- Build step: passed.
- Regression step: failed because `preset/LOFI/01_WAVE_BASS`, `preset/LOFI/03_WAVE_LEAD` and `preset/LOFI/04_STEP_LEAD` have no matching current render. The run reported 120 renders, 0 changed, 3 gone, 0 health failures, 0 voice/routing failures and 0 CPU entries over budget.
- The sound goldens must not be blindly regenerated. First determine whether the render names changed, presets were removed, or the engine table/submodule changed; then update the references and add a test that prevents recurrence.
- A previous verified build exists at commit `7a9a588eaf09eec8157bbf29bd5a5177b81e35f9`; it is historical evidence, not proof that the current HEAD passes.
- The firmware has **not** yet been installed or tested on the physical FM-1. A successful CI build is not device-level validation.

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

The step editor must distinguish LIVE, REC and STEP operation, and must keep step address, pitch/event and playback position separate. The 24-key mapping must be validated against the real panel matrix; no extra physical STEP or SHIFT button may be assumed. The detailed interaction contract and acceptance tests are in [docs/ASH_CONTROLS_AND_SEQUENCER_PLAN.md](docs/ASH_CONTROLS_AND_SEQUENCER_PLAN.md).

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
| Firmware target build on latest inspected commit | Passed |
| Full automated regression workflow on latest inspected commit | Fails: 3 missing LOFI golden references |
| Historical verified build | Commit `7a9a588`; not current HEAD |
| Installable artifact for latest commit | Not published because regression failed |
| Original boot splash | Restored; no ASH splash at present |
| UC25HQ80 recognition | Present in upstream baseline; preserve and verify |
| Existing engines, sequencer, presets and storage | Present in the baseline |
| MIDI clock / transport code | Present; physical TR-8 test pending |
| ASH sound-profile banks | Not yet implemented |
| ASH-specific preset collection | Partially represented in editor mock; firmware-side bank work remains |
| Five-page ASH parameter layout | Not yet implemented |
| ASH quick-save / recall workflow | Not yet implemented |
| LIVE / REC / STEP key-matrix workflow | Specified; implementation and hardware mapping pending |
| 16/32/48/64-step loop-length selection | Specified; implementation pending |
| Final device-level verification on the user's FM-1 | Not yet performed |

## Licensing and attribution

Felucca is GPL-3.0-only. This fork must preserve original copyright and licence notices, identify modifications and keep third-party licence notices. The GPL permits redistribution and charging for copies, but recipients retain the rights granted by the licence. ASH branding identifies this fork and its original contributions; it does not erase upstream authorship or make the firmware technically unmodifiable.
