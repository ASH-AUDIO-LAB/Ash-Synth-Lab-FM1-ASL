# ASH SYNTH LAB — Project storage and flash-capacity audit

Status: the eleven-track MIDI sidecar allocation and project/autosave integration are implemented in the firmware branch. Legacy FUN1–FUN10 project records remain unchanged.

## Existing storage contract

- SPI NOR erase sector: 4,096 bytes.
- Object header: 32 bytes; payload starts at offset 256.
- Existing object payload maximum: 3,840 bytes.
- Every stored object uses an A/B sector pair. Save writes the non-current copy, commits the header last, and verifies the result. A torn write must leave the previous copy loadable.
- FUN10 project serialization remains exactly 3,840 bytes. It is not enlarged or rewritten.
- Four project slots: 0x97000..0x9EFFF.
- User samples: 0xA0000..0xDBFFF; user presets: 0xDC000..0xDFFFF.
- OTA staging: 0xE0000..0xE4FFF; autosave: 0xE5000 and 0xE6000.
- FM6 voice bank: 0xE7000.
- Settings: 0xFC000 and 0xFD000; FM6 user patch bank: 0x9F000 and 0xFE000.

## Verified firmware-owned XDATA allocation

The pinned FM-1 BSP (hugelton/felucca-bsp, fm1_flash.h) defines firmware-owned XDATA1 as 0xE7000..0xFBFFF, separate from the stock store and OTA window. The update loader only writes below 0x93000. It also reserves bytes 0xF00..0xF07 within every 4 KiB sector for its update-record scan; those bytes must remain erased or must not resemble a valid record.

ASH SYNTH LAB uses only 0xE8000..0xF1FFF for five A/B sidecar pairs:

| Sidecar | Copy A | Copy B |
|---|---:|---:|
| Project A | 0xE8000 | 0xE9000 |
| Project B | 0xEA000 | 0xEB000 |
| Project C | 0xEC000 | 0xED000 |
| Project D | 0xEE000 | 0xEF000 |
| Autosave | 0xF0000 | 0xF1000 |

Each sidecar has a 3,584-byte maximum payload. It starts at sector offset 0x100 and ends before offset 0xF00, leaving the loader-reserved tail erased. storage_hw.c permits erase/program only in this exact sidecar region in addition to the pre-existing storage windows.

## Eleven-track sidecar format

- The old project payload stays byte-for-byte at its existing 3,840-byte size.
- A separate versioned sidecar stores logical MIDI tracks 5–11: 64 steps each, independent MIDI channel, pattern length, division, gate, flags, level/pan/EQ metadata, engine/preset identifiers.
- Each step is packed into seven bytes: four 7-bit notes, note count, step time, flags, velocity, and probability/condition. Drum hit/acc lanes are not used by these pitched MIDI tracks.
- Payload size is 3,256 bytes: 8-byte header + seven 16-byte track metadata records + 7×64×7-byte steps.
- The storage commit header tags the sidecar with the CRC-32 of the corresponding project record and the sidecar schema.
- Save writes the sidecar first, preserving the previous project's matching A/B copy, then commits the normal project record. If the project commit fails, loading searches both sidecar copies for the CRC matching the still-current project.
- Project rename refreshes the sidecar's project-CRC tag without losing its contents.
- Autosave has its own fifth sidecar pair and follows the same copy-on-write and CRC matching rules.
- If no matching sidecar exists (older project, empty slot, damaged sidecar), the logical tracks are initialized safely. FUN1–FUN10 importers remain unchanged.

## Validation requirements

- Storage host test verifies all five A/B pairs, address boundaries, CRC matching, rollback to the previous project's sidecar, size rejection, and the erased loader-reserved sector tail.
- Host simulator round-trip verifies all seven 64-step patterns, four-note chords, step flags, velocity, probability/conditions, channel and pattern length.
- Full firmware regression must pass before producing a GOLD installer.
- Hardware validation must confirm the FM-1's JEDEC flash ID is one of the supported 1 MiB parts and that save/load survives power interruption. Do not test by flashing an unverified candidate.

## Remaining separation of concerns

The sidecar persists the seven additional MIDI sequencers. It does not magically create seven additional internal audio engines: the four resident audio render parts and shared eight-voice sounding budget remain separate hardware/runtime limits. The next audio-engine stage must use bounded engine-state allocation and a fair shared voice scheduler; NPART must not simply be raised to eleven.
