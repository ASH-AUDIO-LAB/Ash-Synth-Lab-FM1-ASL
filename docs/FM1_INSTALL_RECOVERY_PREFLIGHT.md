# FM-1 installation and recovery preflight

**Status: safety checklist only — not a recovery procedure.**

This document records the gates that must be met before installing an experimental ASH SYNTH LAB build on a physical M-VAVE FM-1. It does not claim that recovery has been demonstrated on hardware, and it must not be used as a substitute for device-specific recovery instructions.

## Hard stop conditions

Do **not** flash an experimental build if any of the following is true:

- A complete backup of the unit's original flash has not been made and independently checked.
- The backup files cannot be opened, are incomplete, or have not been copied to a second location.
- The exact hardware revision and flash JEDEC identity of the physical unit have not been recorded.
- The matching firmware release and its recovery instructions have not been published.
- The recovery route has not been validated for the same hardware revision.
- The USB connection is unstable or the device is being powered through an unreliable hub.

A successful host test, package hash check, or CI build is **not** evidence that the physical FM-1 can be recovered.

## Before any installation

1. Close M-UPGRADE and any other application using the FM-1's MIDI ports. Connect the powered-on unit directly with a USB data cable, not through a hub.
2. Start the upstream [M-Flasher project](https://github.com/jvitkauskas/m-flasher) and follow its [step-by-step guide](https://jvitkauskas.github.io/m-apps/flasher/guide/). On a normally running stock unit, use its **DOWNLOAD MODE** action; do not improvise key combinations or bootloader changes.
3. Click **BACKUP FULL FLASH**, then **SAVE FULL BACKUP**. The guide says this saves the complete 1 MiB flash image and its accompanying `.json` metadata file. This is the read-only backup operation.
4. Preserve both files unchanged. Verify the `.bin` is exactly 1,048,576 bytes, the `.json` is present and readable, and the backup is visible after closing/reopening the folder. Copy both files to a second storage location.
5. Record the device identity, physical hardware revision if known, and the flash JEDEC ID reported by the tool. FM-1 units sold from late 2026 may use `0xB36014`; earlier units use `0x856014`. Do not infer the ID from the firmware source. The latest M-Flasher release notes identify both chip IDs but explicitly say an FM-1 with the new chip has not been tested; therefore a successful read/backup must not be treated as proof that a restore or firmware write is safe on that revision.
6. Keep the exact official stock package(s) intended for recovery and verify their published SHA-256 values before relying on them.
7. Read the recovery instructions for the exact release and hardware revision before proceeding. A backup being successfully saved does not by itself prove that restoration has been tested.

**Do not install an additional bootloader as a precaution.** In particular, decline or leave untouched any prompt to install m-bootloader when the task is only to make a backup. The M-Flasher guide recommends it for some recovery workflows, but it changes the boot area and is not required for a read-only full-flash backup. Evaluate it separately only after confirming compatibility with the exact chip revision and recovery plan.

## What is and is not currently established

- The CLI and browser installers have host-side protocol simulations. These can test package validation, simulated communication failures, and expected state transitions.
- Automated builds and regression tests can validate the source and generated package, but cannot prove a successful flash or restoration on a real FM-1.
- The firmware source contains checks for flash JEDEC IDs 0x856014 and 0xB36014. This is source-level support only; it does not establish which chip is fitted to a particular unit or prove that either path has been tested on that unit.
- No physical full-flash backup, physical JEDEC reading, experimental installation, or restoration test is claimed by this document.

## Release gate

An experimental build must remain marked **not approved for hardware installation** until all of these are available:

- A matching, identifiable release artifact with verified checksum.
- A complete, independently stored original full-flash backup.
- Recorded hardware revision and flash identity.
- A documented recovery procedure for that exact hardware.
- Evidence that the recovery procedure has been validated on matching hardware.
- A final installation checklist covering firmware identity, controls, audio, USB/TRS MIDI, and post-install verification.

Until then, the safe action is to keep the current working firmware installed.

## Post-install acceptance checklist

Only use this checklist after the release gate above has been met and an installation has been explicitly approved for the exact hardware revision.

- Confirm the unit starts normally and reports the expected firmware identity.
- Check every physical control: keys, knobs, encoder, EDIT / SEQ / REC / ACC interactions and track selection.
- Check all four parts, preset selection, favourite recall, settings persistence and a full power cycle.
- Exercise LIVE, REC, STEP and the original DRUM-grid workflows; verify page navigation, loop length and track isolation.
- Audition the main engines and utility paths: ANALOG, FM6, PHASE, TRIO, LOFI, GRAIN, PHYS, VOICE, WHEEL, NOISE, SAMPLE, DRUM and SLICE.
- Check audio for dropouts, stuck notes, clipping, unexpected level jumps and channel imbalance during multi-part playback.
- Verify USB MIDI and TRS MIDI input/output, channel routing, note-off behaviour and reconnect behaviour.
- Check preset/project save and recall, user sample-slot upload/reload and settings migration where applicable.
- Record the firmware checksum, device identity, flash JEDEC ID, test results and any failure before calling the build hardware-validated.

Do not use the user's only FM-1 as an unverified recovery experiment. A real restore test requires a recovery route already validated on matching hardware.

## References

- [M-Flasher source and releases](https://github.com/jvitkauskas/m-flasher)
- [M-Flasher usage and backup guide](https://jvitkauskas.github.io/m-apps/flasher/guide/)
- [M-Flasher release notes (chip-revision test status)](https://github.com/jvitkauskas/m-flasher/releases)
- [Felucca build instructions](../BUILDING.md)
- [ASH SYNTH LAB implementation and release criteria](../ASH_SYNTH_LAB.md)
