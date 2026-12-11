# ASH SYNTH LAB

**ASH AUDIO LAB — firmware project for the M-VAVE FM-1**

ASH SYNTH LAB is an independent firmware project developed by ASH AUDIO LAB for the M-VAVE FM-1. It builds on the open-source firmware project **Felucca**.

- **Brand:** ASH AUDIO LAB
- **Firmware:** ASH SYNTH LAB (ASL)
- **Sound-design identity:** ASH — [Instagram](https://instagram.com/ash_techno)
- **Hardware target:** M-VAVE FM-1
- **Upstream project and required attribution:** [Hügelton Instruments / Felucca](https://github.com/hugelton/Felucca)

The musical direction is dark hypnotic techno, hardgroove, tribal textures, deep basses, metallic stabs and evolving sequences. Artist and instrument references are sound-design inspiration only.

## Hardware and architecture

The project targets the real FM-1 hardware and must respect its audio, CPU, RAM, flash and physical-control limits.

- Four simultaneous musical tracks/parts.
- The 11 synth engines are sound-generation choices, not 11 simultaneous tracks.
- Preserve the existing sequencer, project storage, user-preset storage, USB MIDI and TRS MIDI facilities.
- Extend the existing firmware architecture rather than replacing working storage, bootloader or update paths.
- Any additional DSP or effects must be measured against CPU and memory budgets and covered by regression tests.

## Product goals

- Independent sound design on each of the four tracks.
- Per-track EQ, alongside a separate master EQ.
- Usable performance effects, retaining both Delay and Filter Delay as separate effects.
- Reliable preset and project save/recall, without breaking existing formats.
- Pattern lengths of 16, 32, 48 and 64 steps where supported by the complete sequencer path.
- MIDI clock and transport synchronisation with external hardware, including the Roland TR-8.
- A clear interface mapped to the actual FM-1 controls and display.

These are project goals; their presence in this document does not mean every item is already implemented or verified.

## Sound design

The target is original ASH sound design: dark, hypnotic techno, hardgroove, tribal percussion and evolving textures. References to commercial instruments or artists describe sonic direction only. Do not copy proprietary plug-in code, samples or protected presets.

## Testing and installation safety

A successful automated build is not proof of correct operation on a physical FM-1. Before treating any build as a release candidate:

1. Run the full build and regression suite.
2. Inspect the generated firmware package and its integrity.
3. Check CPU, RAM and flash constraints.
4. Verify MIDI, storage, sequencer, effects and audio behaviour.
5. Make and retain a complete device backup and a known-good recovery path.
6. Test on physical FM-1 hardware before calling the firmware stable.

Experimental builds must not be presented as GOLD or stable releases until these checks are complete.

## Upstream credits and licensing

ASH SYNTH LAB is an independent modification based on **Felucca**, distributed under **GPL-3.0-only**. Original Felucca copyright notices, GPL terms, third-party notices and applicable component licences must be preserved. Modified versions must be identified as modified versions.

The project also uses components with their own licences, including [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0). See [LICENSE](LICENSE), [CREDITS.md](CREDITS.md) and [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 are trademarks of their respective owners. ASH SYNTH LAB is independent and is not affiliated with, endorsed by or supported by M-VAVE.

**© 2026 ASH AUDIO LAB — ASH SYNTH LAB original contributions and branding.**
