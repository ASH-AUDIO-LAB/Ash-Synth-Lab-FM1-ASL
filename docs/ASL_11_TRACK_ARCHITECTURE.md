# ASH SYNTH LAB — 11-track architecture and implementation gate

Status: engineering design committed separately from the current four-part candidate. This document is a target specification, not a claim that eleven audio parts are already implemented.

## User-facing target

- Exactly eleven independent, initially empty musical tracks.
- Every track can independently select any supported synthesis engine, load/save its own patch, sequence notes for 64 steps, and retain its own level, pan, mute/solo, MIDI routing, EQ and effect settings.
- Reusing an engine type on multiple tracks is allowed. A track is not permanently assigned to a role or sound.
- The eleven synthesis families remain an engine library, not a limit or synonym for track count.
- Keep the separate master EQ and master effects.
- Save/load the complete song, including all eleven tracks, engine selections, patches, patterns, mixer state and per-track processing.
- Preserve the existing normal keyboard note-playing behavior. Track/engine selection modifiers must not collide with note entry, sequencer pages, mute/solo or drum-lane actions.

## Verified baseline at preparation commit

- `NPART=4`, `NTRK=NPART`, `NVOICE=8`, `NSTEP=64`.
- Four `track_t` records are statically allocated in `trk[NTRK]`.
- Each part has an engine-state region of 12,888 bytes in `eng_mem[NPART]`.
- Current shared sounding-voice budget is eight voices across all parts; increasing track count does not increase polyphony.
- Target memory report for the four-track candidate: .data+.bss 62,588 / 73,728 bytes (11,140 free); POOL 342,660 / 368,640 bytes (25,980 free).
- Seven extra full engine regions would add 90,216 bytes, already far beyond the current POOL headroom. Eleven full per-track engine regions therefore cannot be implemented by increasing `NPART` or copying the current part allocation.
- Existing FUN7 is a frozen 3,388-byte four-track format. FUN10 uses a 3,840-byte storage object and currently serializes `NTRK` records. Neither may be enlarged in place without a new format and migration tests.
- Per-track EQ state is indexed by `NTRK`; Filter Delay and the original delay are separate processing paths in the current candidate.
- The current UI palette has eight colours, while the actual firmware still has four tracks. The colour array and UI loops must be expanded together with the actual track model.

## Architecture decision required before implementation

Separate **musical track count** from **simultaneously rendered audio-part count** and from **sounding voice count**.

1. Musical track model: eleven lightweight persistent track records, each holding identity, engine selection, patch/settings, sequence, routing, mixer values, per-track EQ and effect parameters. All eleven exist from an empty project.
2. Runtime audio scheduler: render only tracks that are active/audible or have tails. Idle/empty/muted tracks must not reserve a full engine-state block.
3. Engine state: replace the unconditional 12,888-byte-per-track pool with a measured engine-state strategy. Investigate compact per-engine state, per-voice state, shared immutable tables, and bounded activation/deactivation pools. Engine switching must initialize/release state safely and must never alias state between two simultaneously sounding tracks.
4. Voice allocator: retain an explicit shared budget initially (currently eight voices). Make stealing deterministic and fair across eleven tracks; preserve held bass/priority behavior and tails. A track can sequence while not owning a voice.
5. Audio processing: preserve independent track EQ and effect parameters. Allocate filter/delay runtime state only where needed, and account for stereo state, tails, and worst-case active tracks in CPU/RAM measurements.
6. Storage: define a new versioned project format for eleven records. Keep all existing readers, add four-track-to-eleven-track migration with tracks 5–11 initialized empty, and test checksum, bounds, truncated data, power interruption and round-trip equality.
7. UI/input: update every selector, clamp, mask, array, LED/display view, MIDI map, mute/solo action, automation/record path and song/chain editor. Do not steal GLO/EDIT/ENV combinations until the real FM-1 matrix and existing gestures are reconciled. Preserve ordinary playing and the agreed modifier behavior.
8. Track identity: expand the palette to eleven distinct legible identities. Use text/number as well as colour; do not make colour the only signal.

### Storage sizing — first-pass calculation from current source

The current source has `P_COUNT=114` and `FM6_PACKED=128`. A current-format track record uses 114 parameter bytes, two engine/preset bytes and 64 nine-byte serialized steps: **692 bytes per track**. Eleven track records therefore use **7,612 bytes**.

The other structures also need to scale correctly:

- Song chain: each of 16 rows needs eleven track slots plus one repeat byte, so the current 84-byte four-track chain becomes **196 bytes**.
- Motion/automation: current `place` is one byte and can only encode four tracks × 64 steps. Eleven tracks × 64 steps = 704 positions, so `place` must become at least 16 bits. With the current 128-event global cap, the motion block becomes about **516 bytes** (4-byte header + 128 four-byte events). If the event cap is increased to preserve the current average density (32 per track), 352 events require about **1,412 bytes**.
- FM6 patches: eleven × 128 = **1,408 bytes**.
- Packed MIDI routing: eleven five-bit channels plus the TRACK flag require **7 bytes**.
- Header/globals 68 bytes, project name 12 bytes and checksum 4 bytes.

That gives a first-pass serialized project size of about **9,823 bytes** while retaining 128 global motion events, or **10,719 bytes** if motion capacity scales to 32 events per track. These are engineering estimates; the new serializer must establish the authoritative byte layout and assert every offset. The motion-capacity choice is still open and must be justified by the user's automation needs and flash budget.

The existing storage layer has a 3,840-byte payload limit per 4 KiB sector (`ST_PAYLOAD_MAX = ST_SECTOR - ST_PAYLOAD_OFF`). The current four project slots occupy 32 KiB total (four slots × two redundant copies × one sector). A 9.8–10.7 KiB project cannot fit in one or two sectors per copy; it needs at least three sectors per copy if the current A/B power-loss protection is retained. That implies roughly **96 KiB for four project slots**, versus 32 KiB now. The two-copy autosave also needs a larger allocation (roughly 24 KiB rather than 8 KiB) if it stores the complete eleven-track project.

Therefore, the eleven-track format is not just a larger struct: it requires a multi-sector storage implementation, a reviewed flash-map redesign, a 16-bit motion-position encoding, erase/write interruption tests and a fresh sample/user-preset/OTA collision audit. Do not change `ST_PAYLOAD_MAX` or enlarge a buffer alone; the current storage routines and sector map are one-sector-per-copy.

## Implementation sequence

### Phase A — exhaustive inventory and invariants
- Search all uses of `NPART`, `NTRK`, `trk[]`, part-index masks, fixed four-element arrays, MIDI track maps, song/chain structures and UI track loops.
- Classify each use as musical-track metadata, audio-render slot, voice, or legacy file-format count.
- Add compile-time assertions for the intended independent counts and explicit limits.
- Record per-structure `sizeof`, static RAM, POOL, stack/ISR headroom, flash and worst-case CPU.

### Phase B — lightweight eleven-track data model
- Introduce `NTRACK=11` (or an equivalently explicit name) without changing the existing render-part constant prematurely.
- Create eleven persistent track records and make all non-audio operations address those records.
- Add eleven-track UI identity, selection, mute/solo, pattern editing, MIDI routing and automation metadata.
- Add host tests proving all eleven can be independently edited and round-tripped while no extra audio engine blocks are allocated.

### Phase C — bounded audio runtime
- Implement an activation scheduler and compact engine state only after the inventory and memory layout are measured.
- Prove two tracks using the same engine retain separate patches and sequences.
- Prove different engines can be active concurrently without state corruption.
- Exercise all eleven sequencers with worst-case note density, track EQ and effects while observing CPU peaks, RAM, dropouts and voice stealing.
- Do not claim eleven simultaneous full-polyphony synths: the actual shared voice and CPU budgets must be reported honestly.

### Phase D — project format and migration
- Add a new format version for eleven tracks; never change FUN7/FUN10 sizes or offsets in place.
- Migrate old projects losslessly into tracks 1–4 and initialize 5–11 empty.
- Round-trip all eleven tracks including EQ, Filter Delay parameters, patches, patterns, routing and names/colours.
- Test malformed files, old formats, checksum errors and interrupted writes.

### Phase E — controls, sound library and release
- Verify black-key engine selection across all eleven engine families on the actual key matrix.
- Verify the agreed Shift-style selection behavior, ENV confirmation/exit behavior, normal note mode, REC hold/tap, 16-step pages and 16/32/48/64 lengths.
- Expand original ASH presets and drum models only within measured flash/RAM/CPU budgets; keep all eleven tracks initially empty.
- Run host regressions, target build, target resource audit, UI/golden tests, MIDI tests, project migration tests and physical audio/control validation.
- Release only an artifact built from the exact tested commit. No physical flash until the update plan and recovery path are reviewed.

## Acceptance checklist

- [ ] Eleven independent tracks are present in an empty project.
- [ ] Any supported engine can be selected on any track; engine choice is not fixed by track number.
- [ ] Two tracks may use the same engine with different independent patches and sequences.
- [ ] All eleven patterns, settings and routing survive save, restart and load.
- [ ] Each track has independent EQ and processing parameters; master EQ remains separate.
- [ ] Eleven-track selection, mute/solo, sequencing and MIDI routing work without modifier collisions.
- [ ] Old four-track projects migrate with tracks 1–4 preserved and tracks 5–11 empty.
- [ ] Shared voice allocation and audio scheduler remain stable under worst-case load.
- [ ] RAM, POOL, flash, CPU and stack/ISR margins are measured on the target.
- [ ] Full regression, golden/UI and recovery-package checks pass.
- [ ] Physical FM-1 controls/audio pass before any GOLD release.
