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

1. Confirm that the device is running normally and is recognised over a direct USB data cable.
2. Use the upstream [M-Flasher project](https://github.com/jvitkauskas/m-flasher) and follow its current instructions for BACKUP FULL FLASH and SAVE FULL BACKUP.
3. Preserve both backup files produced by the tool (the flash image and its accompanying metadata). Keep the original untouched.
4. Check that the files exist, have plausible non-zero sizes, can be read back, and are copied to a second storage location.
5. Record the device identity, physical hardware revision if known, and flash JEDEC ID using a documented, read-only method. Do not guess the ID from the firmware source.
6. Keep the exact official stock package(s) intended for recovery and verify their published SHA-256 values before relying on them.
7. Read the recovery instructions for the exact release and hardware revision before proceeding.

**Do not install an additional bootloader as a precaution.** In particular, do not accept a prompt to install an M-Flasher bootloader when the task is only to make a backup.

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

## References

- [M-Flasher source and releases](https://github.com/jvitkauskas/m-flasher)
- [Felucca build instructions](../BUILDING.md)
- [ASH SYNTH LAB implementation and release criteria](../ASH_SYNTH_LAB.md)
