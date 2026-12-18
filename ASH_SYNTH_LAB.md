# ASH SYNTH LAB — GOLD specification

**ASH AUDIO LAB — firmware project for the M-VAVE FM-1**

ASH SYNTH LAB (ASL) is an independent firmware project developed by ASH AUDIO LAB for the M-VAVE FM-1. It builds on the open-source firmware project **Felucca**; upstream attribution and licence notices must remain intact.

- **Brand:** ASH AUDIO LAB
- **Firmware:** ASH SYNTH LAB (ASL)
- **Sound-design identity:** ASH — [Instagram](https://instagram.com/ash_techno)
- **Hardware target:** M-VAVE FM-1

The musical direction is dark hypnotic techno, hardgroove, tribal percussion, deep basses, metallic stabs and evolving sequences.

## GOLD product target

The following is the intended product specification, **not a claim that every feature is already implemented**.

### 1. Eleven independent audio tracks

- Target eleven real, internally generated audio tracks, not eleven MIDI-only lanes.
- Each track must hold its own sound/engine selection, pattern, level, pan, mute/solo state, sends and performance state.
- All eleven tracks must be addressable and mixable in the instrument without a computer.
- Track selection, arming, sound selection and sequencer editing must be mapped to the FM-1's actual keys, buttons, knobs and display. Do not design around a physical crossfader or step button: the FM-1 has neither.
- Measure the actual simultaneous voice/DSP budget. If the hardware cannot render eleven complex voices at once, use an explicit, tested voice-allocation/priority strategy; do not describe MIDI lanes or silent tracks as eleven simultaneous audio tracks.

### 2. Sequencer and song construction

- Pattern lengths: 16, 32, 48 and 64 steps.
- Per-track patterns, independent mute/solo, copy/paste/clear, note editing and reliable pattern switching.
- Song/chain mode to arrange patterns into a complete performance.
- Live playing and sequencer operation must be separate, usable modes. Live recording must not be confused with step recording.
- Avoid accidental tempo changes: the Select control must not continuously alter BPM outside the Home/tempo context.
- Support external MIDI clock and transport over USB MIDI and TRS MIDI, including synchronisation with a Roland TR-8.

### 3. Sound engines and artist-reference libraries

Build original ASH presets and sound banks with distinct, non-repeating patches in the following sonic directions:

- **René Wise:** restrained, deep, hypnotic low-end, precise percussion and evolving minimal movement.
- **Chlär:** punchy hardgroove drums, rolling bass and energetic rhythmic synths.
- **Sétaoc Mas:** dark, textured, driving hypnotic techno and industrial atmosphere.
- **Yanamaste:** detailed, percussive, polyrhythmic and evolving sound design.
- **Future.666:** raw, forceful, distorted and high-energy techno textures.

These are artistic references only. Do not copy commercial presets, proprietary plug-in content or unlicensed sample packs. Create original patches and use only original, public-domain or properly licensed samples. Presets must be genuinely different rather than duplicated names or parameter variations with no audible distinction.

### 4. Drum machines and sample content

- Dedicated 808-inspired and 909-inspired drum kits.
- Individual sound categories: kicks, snares, claps, closed/open hats, rides, crashes, shakers, claps, rims, toms and additional tribal/percussive hits.
- Per-track sound assignment and parameter control; drum sounds must be playable and sequenced as part of the song.
- Prefer efficient synthesis for classic drum voices where practical; use only original or properly licensed samples for sample-based content.
- Keep sample memory, flash use, CPU cost and polyphony measured against the FM-1's actual limits.

### 5. Mixing and effects

- Per-track EQ plus a separate master EQ, with multiple adjustable bands.
- Per-track low-pass and high-pass filtering.
- Keep standard Delay and Filter Delay as separate effects; add performance-oriented modulation and spatial effects where the CPU budget permits.
- Track colours/labels must remain consistent across sequencer, mixer, volume and editing views.

### 6. Projects, presets and reliability

- Save/load/rename projects containing all supported tracks, patterns, sound assignments and automation.
- Preserve backward compatibility with existing project formats; never silently truncate a Gold project into a legacy four-track file.
- Reliable autosave and power-failure-safe storage.
- Backup/restore must cover the complete Gold project format, not only legacy projects.
- Preserve a known-good stable firmware path separately from experimental Gold development.

## Hardware constraints and release gates

The FM-1 has finite CPU, RAM, flash and physical controls. The implementation must be measured on the target hardware; software compilation alone is not proof of usable audio performance.

Before a Gold build can be called a release candidate:

1. Build the target firmware and run the complete host regression suite.
2. Test every track's audio path to the master output.
3. Measure worst-case CPU load, memory use, audio underruns and simultaneous voice behaviour.
4. Verify 64-step sequencing, song chaining, live mode, MIDI clock/transport, per-track EQ and effects.
5. Verify save/load, autosave, backup/restore and recovery after interrupted writes.
6. Test the actual firmware on a physical FM-1 and confirm the installer/recovery path.

Until these gates pass, mark features as planned, implemented-but-unverified, or verified. Never present a planned feature as complete.

## Upstream credits and licensing

ASH SYNTH LAB is an independent modification based on **Felucca**, distributed under **GPL-3.0-only**. Original copyright notices, GPL terms, third-party notices and applicable component licences must be preserved. Modified versions must be identified as modified versions.

The project also uses components with their own licences, including [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0). See [LICENSE](LICENSE), [CREDITS.md](CREDITS.md) and [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 are trademarks of their respective owners. ASH SYNTH LAB is independent and is not affiliated with, endorsed by or supported by M-VAVE.

**© 2026 ASH AUDIO LAB — ASH SYNTH LAB original contributions and branding.**
