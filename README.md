# ASH SYNTH LAB

[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0-only-blue.svg)](LICENSE)

ASH SYNTH LAB is custom synthesizer firmware for the **M-VAVE FM-1**, developed by **ASH AUDIO LAB** and built on the open-source Felucca project.

## ASH AUDIO LAB — ASH SYNTH LAB

This repository contains the independent **ASH SYNTH LAB** project by **ASH AUDIO LAB**, built on Felucca for the M-VAVE FM-1.

- Artist / project identity: **ASH** ([`@ash_techno`](https://instagram.com/ash_techno)).
- Musical direction: dark hypnotic techno, hardgroove, tribal textures, basses, stabs and evolving sequences.
- Firmware base: [Hügelton Instruments / Felucca](https://github.com/hugelton/Felucca). Original copyright notices, third-party notices and licences remain in force.
- Current implementation, verified build state and hardware limitations: [ASH_SYNTH_LAB.md](ASH_SYNTH_LAB.md).

ASH sound profiles are original designs using the synthesis engines already present in Felucca. Commercial instruments are sonic references only; no proprietary code, samples or factory presets are copied.

## Install

The upstream [Felucca web installer](https://hugelton.github.io/Felucca/) is not the installer for ASH builds. ASL packages are `.fwsc` files intended for M-Flasher. **Do not install an ASH package until its matching release and recovery instructions are published.** Before any installation, make a full-flash backup and inspect M-Flasher’s plan. If it reports a data-layout mismatch (notably with official FM-1 V16), stop and review before writing.

## Resources

- [Upstream web editor](https://hugelton.github.io/Felucca/webapp/editor/)
- [Upstream browser demo](https://hugelton.github.io/Felucca/webapp/try/)
- [Manual and release notes](https://github.com/hugelton/Felucca/wiki/Home)
- [Building from source](BUILDING.md)
- [ASH SYNTH LAB implementation status](ASH_SYNTH_LAB.md)

The firmware uses [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0). Their licences remain applicable.

## Development and licensing

ASH SYNTH LAB targets the M-VAVE FM-1 only. Preserve the upstream storage, sequencer, MIDI and hardware behaviour unless a change is separately tested and documented. Sound-bank work must not alter flash layout, JEDEC handling, bootloader or update behaviour.

Felucca is GPL-3.0-only. Preserve upstream copyright and third-party licence notices and identify modifications. M-VAVE and FM-1 are trademarks of their respective owners; this independent project is not affiliated with or endorsed by M-VAVE.

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments. ASH contributions and branding are identified separately.
