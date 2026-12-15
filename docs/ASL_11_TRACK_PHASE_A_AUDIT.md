# ASH SYNTH LAB — 8–11 track Phase A implementation audit

Status: source audit of `ash-synth-lab/beta-gold-integrated` at commit `bee9ea9996c289660e6127db9b0f6f55fc6ebdfc`. This is an engineering gate, not a claim that the multitrack firmware is implemented.

## Verified baseline

- `NPART=4`, `NTRK=NPART`, `NVOICE=8`, `NSTEP=64` in `firmware/src/core.h`.
- `trk[NTRK]` is the actual musical track array. The current source comment explicitly calls it four parts.
- `track_t` is not a lightweight metadata record. It contains patch parameters, eight voice records, 64 full `step_t` records, sequencer/arp/recording runtime, modulation, mix/insert state and engine-switch state.
- `song_t` contains per-track MIDI channel state and selected track state indexed by `NTRK`.
- `eng_mem[NPART]` is a second, separate allocation: each audio part receives a fixed `ENG_MEM_PART` region (12,888 bytes normally; 13,344 with ADPCM). The region is reused between engines on that part, but not shared between parts. It is explicitly in `.pool`.
- The current sounding voice budget is eight total voices shared across all four parts. Each part still has eight voice slots in its `track_t`; those are not eight additional sounding voices per track.
- `project_t` serializes `NTRK` tracks, `chain_row_t.slot[NTRK]`, `fm6[NTRK]` and `mch[NTRK]`. The current FUN10 object is fixed at 3,840 bytes and is already at the storage-object ceiling.
- Per-track EQ state in `fx.c` is indexed by `NTRK`; MIDI ownership, held-key tracking, last-note state, sequencer masks, automation, song chains and UI paths also use the current track count.

## Why changing one constant is unsafe

Changing `NPART` or `NTRK` from four to eight/eleven would simultaneously multiply or enlarge:

1. The full `track_t` array, including eight voice records and 64 steps per track.
2. Engine-state regions in `.pool` (fixed 12,888/13,344 bytes per rendered part).
3. Voice victim scans, render loops, FX/EQ state and the second-core part scheduler.
4. MIDI note ownership, controller masks, per-track channel maps and key/arp held-note state.
5. Project serialization, chain rows, FM6 patch blocks, MIDI data and all old-format migration code.
6. UI selection bounds, key gestures, LEDs, track colours, sequencer pages, mute/solo, recording and automation masks.

The earlier target memory report for the four-part candidate showed only about 25 KB of `.pool` headroom and about 11 KB of `.data + .bss` headroom. Seven more fixed engine regions alone would need approximately 90 KB extra, before counting the larger track records, EQ, MIDI, UI and scheduler state. Therefore the current layout cannot be expanded by simply allocating seven more copies.

## Required separation

The implementation must distinguish three independent limits:

- **Musical tracks:** eleven persistent tracks, each with its own 64-step pattern, engine choice, patch, mixer, MIDI routing, EQ and automation.
- **Audio runtime slots:** bounded engine instances currently rendering or carrying tails. These need a measured allocation strategy; they cannot be assumed to equal the number of musical tracks.
- **Sounding voices:** the shared voice allocator. The current limit is eight total voices, and any change to it requires its own CPU/RAM/audio validation.

The Gold acceptance target remains at least eight independent simultaneous tracks, with eleven as the target. An eight-voice cap does not reduce the number of patterns or track identities, but the scheduler must make all active tracks advance and must not silently starve tracks. If eight or eleven tracks can run their sequences while only a bounded subset owns sounding voices at any instant, the UI and documentation must show that distinction honestly.

## Safe implementation order

### A1 — lightweight track model
- Introduce an explicit `NTRACK=11` for persistent musical data, without changing the existing render-part constant.
- Move the 64-step pattern and persistent patch/mixer/EQ/MIDI state into a versioned track record that can be stored compactly.
- Keep audio-only voice, envelope, arp and insert runtime out of persistent records.
- Add host tests for eleven independent patterns, parameters, engine selections, EQ values and MIDI channels.

### A2 — audio runtime allocation
- Replace the fixed full-size `eng_mem[NPART]` assumption with a bounded allocator based on the actual `engine_t.mem` size and lifetime.
- Measure each engine's true state requirement, alignment, simultaneous-instance requirements and tail lifetime.
- Prove two tracks using the same engine never share mutable state.
- Prove different engine families can coexist without memory aliasing.
- Establish deterministic allocation failure behaviour and voice-stealing priority; no audio-ISR heap allocation.

### A3 — scheduler and voices
- Make all eleven sequencers advance from the common transport, including muted/inaudible tracks where required by recording/automation semantics.
- Schedule eligible tracks into bounded audio runtime slots; preserve note-offs, tails, per-track EQ and effects.
- Retain and test the eight-voice global cap initially. Measure worst-case simultaneous track load and expose fair, deterministic voice allocation.
- Add tests with 8 and 11 tracks armed, dense 64-step patterns, ratchets, probability, conditions, microtiming and external MIDI clock.

### A4 — storage migration
- Keep FUN1–FUN10 readers frozen. Do not enlarge FUN10 in place.
- Define a new format and a storage strategy that respects the 3,840-byte object limit and flash-sector allocation.
- Old four-track projects must load losslessly into tracks 1–4, with tracks 5–11 initialized empty.
- Test checksum failures, truncation, power loss, backup/restore and round trips for all eleven tracks.
- Confirm whether multiple storage objects or compressed pattern/patch records are needed before choosing the final layout.

### A5 — controls and release
- Inventory and adapt every UI/MIDI/automation/chain path before enabling 11-track selection.
- Preserve the agreed FM-1 control gestures and ordinary keyboard playing; no nonexistent hardware controls.
- Test all 11 track identities on the real key matrix and screen.
- Run host regressions, target build, target memory/CPU/stack audits, recovery package checks and physical hardware validation. The installer must come from the exact tested commit.

## Latest CI result for commit dc9d624

The target firmware build and recovery-package validation completed successfully. The host regression job failed for a specific golden-file reason:

- 310 existing renders: 0 changed, 0 gone.
- 8 additional renders are now generated but are not yet listed in `tests/golden.txt`; the regression correctly exits non-zero until their hashes are reviewed and added.
- Health checks: 0 failures.
- Voice/routing checks: 0 failures.
- The CI Linux host has no `proc_pid_rusage` instruction counter, so host instruction-based CPU budgets were not checked in that run. The separate target disassembly audit remains necessary.
- The initial pinned SDK fetch attempt retried, but the SDK was subsequently obtained and the firmware build completed; this was not the final cause of the failed job.

Do not set `GOLDEN_UPDATE=1` blindly. First identify and review the eight new render cases, then regenerate their hashes on a supported host and commit the reviewed golden additions. A new preset being present is not by itself proof that its sound is correct.

## Gate

No 8–11-track firmware claim, Gold publication, or physical flash until A1–A5, the reviewed golden additions, target resource budgets, recovery checks and physical FM-1 validation pass.


## Earlier integrated CI confirmation — 15 Dec 2026

Commit `dc9d624ff3258cf387d5e2a08af7c228f3d3a129`, workflow run `49533873242`, completed successfully.

- FM-1 target firmware build: passed.
- Official V15/V16 recovery-package fingerprint verification: passed.
- Full host regression: `ALL HOST TESTS PASSED`.
- Three regression render passes (one-core, two-core, threaded split): each reported 310 golden renders, 0 changed, 0 gone, 0 health failures, 0 voice/routing failures and 0 crashes.
- ASan/UBSan engine checks: passed, including 122 golden renders.
- Target disassembly budget: all required render/ISR functions passed their stored instruction-loop budgets, including `fm1_alnk0_irq` 4089 / 4196, `mix_part` 1642 / 1754, `ash_eq_sample` 40 / 40, `ash_eq_track_block` 6 / 6 and `filter_delay_block` 39 / 39.
- Installer/package safety tests: passed; short, damaged and invalid packages were refused without erasing flash, and simulated installation preserved the bootloader area.
- Installable artifact: `ASH-SYNTH-LAB-FM1-fwsc`, 569,529 bytes. Firmware payload SHA-256: `2ff7a4f1f92a344c1e9bab1457b6e16af32d3594e5afc07f833169b911547691`.
- The host did not expose `proc_pid_rusage`; host instruction-count CPU measurement was skipped. The target disassembly budget did run and pass.
- No physical FM-1 was flashed. Audio demo bundles remain subject to human listening review.

This is a green four-part engineering candidate, not the 8–11-track Gold release. The track architecture, storage migration, scene/morph work, hardware operation and physical validation remain release gates.


## Follow-up validation — commit bee9ea9

Workflow run `49538343911` completed successfully on 15 Dec 2026 (job `152520556499`).

- `ALL HOST TESTS PASSED`.
- ASan/UBSan tests passed, including project-format, backup, robustness, FUN10, FM6 bank, MIDI drift and fuzz suites for SysEx/USB-MIDI, project import/restore/render, and user sample slot scanning/playback.
- Target disassembly budgets passed, including `sample_render` 110/128, `grain_render` 1723/1723, `fm1_alnk0_irq` 4089/4196, `fm1_timer5_irq` 13887/14959, `mix_part` 1642/1754, track EQ and Filter Delay.
- Installer tests passed, including refusal of modified official packages and validation of unmodified V15/V16 recovery packages.
- Web editor and backup web tests passed.
- The firmware payload hash and size are unchanged from the prior successful build: `2ff7a4f1f92a344c1e9bab1457b6e16af32d3594e5afc07f833169b911547691`, 569,529 bytes.

The successful run validates the existing four-rendered-part candidate only. It does not validate or implement the 8–11-track expansion.


## Storage-layout finding — verified on 15 Dec 2026, branch beta-gold-integrated

The flash map makes the storage migration a first-order design constraint, not a later cleanup:

- `ST_SECTOR` is 4096 bytes and `ST_PAYLOAD_MAX` is 3840 bytes after the 256-byte header area.
- Project objects occupy `0x97000..0x9EFFF`: exactly eight sectors.
- `OBJ_PROJECT0` through `OBJ_PROJECT0+3` are four project slots. Each slot owns an A/B sector pair, so the existing design supports four independently power-safe project saves.
- `PROJ_STORE_SIZE` is exactly 3840 bytes. FUN10/FUN11 consume the entire payload; the packed format cannot grow in place.
- `project_t` and `project_store_t` both size their track arrays with `NTRK`; the capture, pack, unpack, import, checksum and UI paths all assume the same count.

Consequences for the 11-track implementation:

1. The existing project-sector allocation cannot simply be doubled per project while retaining four slots and A/B atomic saves. The eight sectors are already fully assigned.
2. The old project reader must remain able to load four-track projects. A new version must explicitly migrate tracks 1–4 and initialize 5–11, without modifying FUN1–FUN11 readers.
3. Before coding a new wire format, the project-storage policy must be selected and budgeted against the real map: either reduce the number of project slots, relocate/reclaim flash regions after auditing every owner, or use a more compact split/banked representation with a power-fail-safe commit protocol. Reusing the autosave, user sample, user preset, FM6, or recovery/OTA sectors without proving ownership and migration safety is prohibited.
4. The runtime track bank and the persistent project bank must be designed together. A RAM-only eleven-track array would appear to work until save/load and would not meet the user's requirement for independent saved patterns and patches.

This finding is based on the current source definitions in `firmware/src/storage.c` (`ST_SECTOR`, `ST_PAYLOAD_MAX`, `st_sector`, object enum and flash map) and `firmware/src/project.c` (`PROJ_STORE_SIZE`, `project_t`, `proj_pack`, `proj_fetch`, `project_capture`). It is a verified capacity constraint, not an implementation claim.


## Runtime dependency map — verified against the current source

A source-level pass over `core.h`, `seq.c`, `project.c`, and `ui.c` confirms that the current track index is also used as an audio-part index in multiple subsystems. The following are integration blockers, not cosmetic references:

- `core.h`: `trk[NTRK]` is the actual heavy `track_t` runtime array; `TSEL`, `C1_PI(t)`, `mch_get/set`, swing helpers and track-pointer arithmetic derive identity from that array. `C1_NP` and `C1_PI` are specifically render-copy selectors and must remain tied to rendered parts, not logical track IDs.
- `seq.c`: the sequencer ticks a `track_t *`; `trk_index(t)` indexes per-track MIDI clock grids, while `held_key[NTRK][16]`, `held_dt[NTRK][16]`, `last_note[NTRK]`, MIDI channel routing and key ownership are sized/indexed from `NTRK`. These cannot simply be changed to 11 unless their owners become logical-track state and the scheduler maps logical tracks to bounded audio runtimes.
- `project.c`: the packed project structure, FM6 patch arrays, MIDI channel arrays, checksum, capture, pack, unpack, import and bounds passes all iterate `NTRK`. The current fixed 3840-byte wire representation is already full. A migration must version both the logical track count and the storage layout while keeping old four-track imports safe.
- `ui.c` and `ui_input.c`: selection, parameter editing, key gestures, display and navigation use `song.sel` as a direct `trk[]` index. They must be changed to edit logical track records and request runtime activation, rather than silently selecting one of four audio slots.

### Required boundary between the two kinds of track

The implementation must introduce two explicit identities:

- **Logical musical track (11):** owns its patch selection, 64-step pattern, sequencer position/conditions, MIDI channel, per-track EQ/mix state and saved project data.
- **Audio runtime slot (bounded by the measured FM-1 budget):** owns engine working memory, active voice/render state and DSP scratch. Logical tracks are scheduled/loaded into these slots; they are not aliases for the same array.

The shared sounding-voice allocator remains a separate global budget. A logical track may retain its pattern and patch while not occupying an audio runtime slot; scheduling and voice-stealing policy must be explicit when several logical tracks need sound at once.

### Unsafe shortcuts explicitly ruled out

- Do not set `NTRK=11` while it aliases `NPART`.
- Do not set `NPART=11` to obtain eleven UI tracks; engine pools and render copies scale with it.
- Do not enlarge `track_t trk[]` to eleven without measuring RAM/.pool, stack, CPU and ISR timing.
- Do not make a UI-only eleven-track selector over four hidden patterns.
- Do not claim eleven independent saved tracks if project pack/load still serializes only four.
- Do not reuse flash sectors belonging to samples, presets, FM6 voice banks, autosave or OTA/recovery.

A correct first implementation slice is therefore a logical-track data model plus explicit logical-to-runtime scheduling and storage migration, followed by UI/MIDI routing. Merely adding the new model without wiring all three paths is not a feature and must not be presented as one.
