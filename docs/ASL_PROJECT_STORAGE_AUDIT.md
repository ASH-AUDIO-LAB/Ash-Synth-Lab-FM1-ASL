# ASH SYNTH LAB — Project storage and flash-capacity audit

Status: source-derived audit for the 8–11 logical-track migration. No flash addresses are reassigned by this document.

## Verified storage contract

- SPI NOR erase sector: 4,096 bytes.
- Object header: 32 bytes; payload starts at offset 256.
- Maximum object payload: 3,840 bytes.
- Every current object uses an A/B sector pair. Save erases only the older/non-current copy, writes the payload, then writes the commit header last. On load, the newest valid sequence wins. This is the existing power-loss safety contract and must be preserved.
- FUN10 project serialization is exactly 3,840 bytes, equal to the current maximum payload. It cannot be enlarged in place.
- Four project slots consume eight sectors at `0x97000..0x9EFFF`, two sectors per project.
- User sample slots occupy `0xA0000..0xDBFFF` (three × 80 KiB).
- User preset banks occupy `0xDC000..0xDFFFF`.
- OTA staging occupies `0xE0000..0xE4FFF`; autosave uses `0xE5000` and `0xE6000`.
- FM6 voice bank uses `0xE7000`.
- Settings use `0xFC000` and `0xFD000`; FM6 user patch bank shares its legacy/current A/B pair at `0x9F000` and `0xFE000`.

## Consequences for 11-track projects

1. A single 3,840-byte FUN10-compatible record cannot contain eleven full copies of the current track payload. Do not change `PROJ_STORE_SIZE`, `ST_PAYLOAD_MAX` or the FUN10 structs to force it.
2. The four existing project A/B pairs cannot simply be expanded into multi-sector records: adjacent sectors belong to other objects (samples, user presets, OTA, autosave, FM6 banks).
3. `0xE8000..0xFBFFF` is not assigned by the current `storage.c` object map, but that alone does not prove it is free or safe to erase. Firmware image/update layout, stock firmware expectations, device flash size and recovery tooling must be checked before using any part of it.
4. The OTA writer explicitly restricts erases/programming to `OTA_AREA`; any new project region must be outside it and must not overlap the bootloader, firmware slots, recovery metadata or factory data.
5. The existing project backup wire buffer is also fixed at 3,840 bytes. A multi-chunk project needs a versioned backup protocol; silently truncating it is forbidden.

## Safe direction to investigate

- Keep FUN1–FUN10 importers unchanged and continue to reject unknown larger formats safely.
- Define a new project manifest plus independently checksummed track chunks. Each chunk must identify project generation, track ID, schema version and payload length.
- Use copy-on-write generations: write every chunk to a new generation, read back and verify all chunks, then commit a manifest last. Never destroy the only valid previous generation.
- Reserve a complete generation's worst-case capacity before enabling Save in the UI. If capacity is insufficient, refuse the save without touching the old project.
- Upgrade backup/restore to enumerate and validate all chunks; test interruption at every erase/program/commit boundary.
- Do not select physical sector addresses until the firmware/bootloader flash map and recovery package layout are independently confirmed.

## Required tests before implementation

- Exhaustive address-range collision test for every object and every project chunk.
- Power-cut simulation after each sector erase, payload page, verification read and manifest commit.
- Corrupt/missing chunk, stale generation, duplicate track ID, unknown optional/mandatory chunk and checksum mismatch cases.
- Legacy FUN1–FUN10 round-trip and four-track-to-eleven-track migration.
- Backup export/import of a maximum-size eleven-track project, including interruption and rollback.
- Device flash-size and firmware/recovery layout verification against the actual FM-1 target.

## Explicit safety decision

No new project sector is allocated in this phase. The apparent gap in the current object map is treated as unverified, not free space. This prevents a multitrack feature from overwriting user samples, presets, recovery/update data or the only copy of a project.
