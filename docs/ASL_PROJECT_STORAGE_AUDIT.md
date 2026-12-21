# ASH SYNTH LAB — Project storage and flash-capacity audit

Status: the firmware keeps the legacy FUN1–FUN10 project records byte-for-byte compatible and stores tracks 5–11 in a separate, CRC-linked ASL2 sidecar. Sidecar v2 also persists the four-band EQ for all eleven tracks and the master EQ.

## Existing storage contract

- SPI NOR erase sector: 4,096 bytes.
- Standard object payload: 3,840 bytes after the 256-byte header area.
- ASL logical sidecars use two sectors per A/B copy: 7,424 payload bytes maximum. The first sector preserves the update-loader reserved tail; the second carries the overflow.
- Every save uses copy-on-write. The commit header is programmed last and the payload is read back and verified.
- FUN10 remains exactly 3,840 bytes. Its four-track wire layout is not enlarged or rewritten.
- Four project slots: 0x97000..0x9EFFF.
- User samples: 0xA0000..0xDBFFF; user presets: 0xDC000..0xDFFFF.
- OTA staging: 0xE0000..0xE4FFF; autosave: 0xE5000 and 0xE6000.
- FM6 voice bank: 0xE7000.
- ASL sidecars use the firmware-owned XDATA1 region 0xE8000..0xFBFFF: four project sidecar pairs and one autosave pair, each A/B copy occupying two sectors.
- Settings: 0xFC000 and 0xFD000; FM6 user patch bank: 0x9F000 and 0xFE000.

## Eleven-track project layout

The base project record retains the established four-track FUN10 format. A separate versioned sidecar, tagged with the CRC-32 of that exact base record, carries the remaining seven full audio tracks (T5–T11):

- Engine and preset identity, MIDI channel and all P_COUNT track parameters.
- All 64 steps, including note/chord data, velocity, drum hits/accents, probability/conditions, ratchets and microtiming.
- The track's packed FM6 patch.
- The seven additional song-chain lane selections for every chain row.

The sidecar is not a MIDI-only placeholder. It is the extension codec for the seven additional audio tracks. The current codec uses ASL2 magic and a version byte.

## Sidecar v2 — project EQ

Sidecar version 2 appends 48 signed EQ gains after the track and chain data:

- Four independent EQ gains for each of the eleven tracks (44 values).
- Four independent master EQ gains.
- Every value is validated to -12..+12 dB before writing and while reading.
- Project capture copies the live DSP EQ state into the project snapshot; project restore applies it while the audio interrupt is paused.
- Missing, corrupt or incompatible sidecars initialise extra tracks and all project EQ values safely to defaults.
- Sidecar v1 remains readable. Since it predates project EQ, it loads with all track and master EQ gains flat.

The encoded sidecar length is bounded by the two-sector 7,424-byte payload capacity. The codec checks capacity and requires an exact length on decode; it never silently truncates the final track, chain or EQ values.

## Atomic save and rollback

- The sidecar is committed first and tagged with the CRC of the new base project record.
- The normal project record is committed second.
- When replacing a project, the storage writer preserves the previous project's matching sidecar copy until the new base record commits. If the project commit fails, loading can still find the sidecar matching the old project CRC.
- The autosave uses its own fifth sidecar pair and the same CRC matching.
- A missing or corrupt matching sidecar does not prevent legacy project import; tracks 5–11 and EQ fall back to safe defaults.

## Validation requirements

- Host round-trip for every field in tracks 5–11, all 64 steps, FM6 patches, MIDI channels and song-chain lanes.
- Host round-trip for all 44 EQ values, including negative, zero and +12/-12 boundaries.
- Backward compatibility for v1 sidecars (flat EQ) and FUN1–FUN10 project records.
- Corrupt EQ byte, truncated payload, CRC mismatch, power-cut and previous-copy rollback tests.
- Full firmware regression, target memory report and physical FM-1 save/load/power-cycle validation before release.

## Hardware boundary

The project sidecar solves persistence; it does not by itself prove the runtime can render eleven fully polyphonic tracks. Musical track count, active engine/runtime state and the shared sounding-voice budget remain separate resource limits. Report and test those independently on the FM-1.
