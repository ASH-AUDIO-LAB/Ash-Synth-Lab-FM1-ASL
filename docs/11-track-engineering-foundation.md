# ASL GOLD — 11-track engineering foundation

**Status:** experimental eleven-track target configured; build, host regressions and physical FM-1 validation are still pending.  
**Target:** M-VAVE FM-1  
**Working branch:** `asl-gold-11-track-foundation`

## Objective

Eleven genuinely independent audio tracks. Each track owns its engine/preset, parameters, 64-step pattern, mix state and automation. These are internal audio tracks, not MIDI-output lanes.

The stable `main` build and existing beta remain four-track and untouched. The Gold pull-request build selects eleven tracks through `FELUCCA_TRACKS=11`.

## Source and runtime changes

- `NPART` remains four for legacy project formats and the four factory power-on sound defaults. `NTRK` is now independently configured by `FELUCCA_TRACKS`; the Gold target sets it to eleven.
- Runtime audio, voice allocation, FX, MIDI, engine state, sequencer, song chain and track UI loops identified in the source audit now use `NTRK`.
- All tracks share the existing global eight-voice sounding budget. Eleven tracks do not mean eight voices per track.
- Runtime motion addresses now use 16-bit track/step locations and an 11-bit track enable mask. FUN7..FUN9 and FUN10 keep explicit frozen legacy wire structures and conversion paths.
- The FUNB codec describes eleven tracks × 64 steps, eleven song-chain lanes, eleven MIDI channel selectors, eleven FM6 patches, names, CRC and up to 128 automation/lock events. Runtime conversion is gated to an eleven-track build and refuses truncation.
- Old FUN1..FUN10 track arrays, FM6 offsets, MIDI metadata and chain records remain fixed at four tracks. Loading a legacy project initializes tracks 5–11 with safe defaults; legacy writing is refused when runtime NTRK is not four.
- Project flash storage supports up to 12,032-byte payloads in power-safe three-sector A/B copies, using 0xE8000..0xF7FFF. Existing one-sector saves retain their old behavior.
- FUNB is now connected to project save/load, slot inspection, rename, song-chain source loading and autosave. Gold slots retain a compact marker in the legacy NOINIT slot table and are reloaded from flash into a shared project workspace on demand; the four legacy NOINIT caches are not expanded. FUNB backup/restore through the editor transfer protocol remains outstanding.

## Memory and DSP limits

The naive engine-state pool would reserve 141,768 bytes for eleven tracks in the default build (146,784 with optional ADPCM). The Gold allocator instead reserves 44,064 bytes by default (44,976 with ADPCM): two large blocks and nine compact 2,032-byte blocks. PHYS, GRAIN and optional ADPCM require large blocks; DRUM, FM6 and SLICE have compile-time compact-slot checks. A third simultaneous large-state engine request is refused, leaving that track on its previous engine.

The SLICER's eleven per-track recording buffers would consume 90,112 bytes. Gold now uses a shared two-slot 16 KB pool: two tracks can use STUT recording/repeat simultaneously; other tracks retain GATE mode and safely fall back to GATE if both slots are occupied. The performance loop borrows the same contiguous pool for a 186 ms stereo loop.

The Gold linker map shifts the SRAM split to 108 KiB RAM / 324 KiB pool; stable `main` keeps its original 72/360 KiB split. The target build must retain at least 4 KiB of .bss headroom and 8 KiB of pool headroom. The previous naive eleven-track build exceeded both regions; the compact engine and SLICER pools address the largest identified overages, but the new target build must confirm the final numbers.

## Verification still required

1. Successful eleven-track target build with the Gold linker map and required RAM/pool headroom.
2. Host test of the two-large/nine-compact engine allocator, including refusal and reuse; FUNB round-trip through the eleven-track runtime, including track 11 / step 64 automation.
3. Existing FUN7..FUN10 migration and storage regressions.
4. FUNB backup/restore through the editor transfer protocol, plus verification of save/load/autosave/rename and power-cycle behavior with the shared project workspace.
5. Audio CPU worst-case and underrun tests on target; physical FM-1 save, power-cycle and reload.
6. Only after those checks: a friend-testable GOLD firmware artifact. Do not replace the stable beta before then.

## Acceptance criteria

- Eleven independently selectable internal audio tracks and eleven independent 64-step patterns in one project.
- A distinct audible event on every track reaches the master in the same playback window.
- Voice stealing and the two-large-engine-state limit are deterministic and visible rather than silently corrupting state.
- Save, power-cycle, reload and backup/restore preserve all eleven track states.
- Existing four-track projects and the known-good beta remain intact.
- Target RAM, pool, CPU and audio-underrun measurements pass on a physical FM-1.
