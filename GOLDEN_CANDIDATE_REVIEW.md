# Golden candidate review

The checked-in `tests/golden.txt` remains authoritative. Do not rewrite it merely to silence a strict regression failure.

## PHYS RNG compatibility

The earlier CI runs (#250 push and #251 PR) reported four changed PHYS hashes. The root cause was the per-part PHYS RNG starting state: the old one-core path used the BSP `rng()`, an xorshift32 generator initialized with `0x01234567`; the per-part `noise32()` used the same xorshift32 steps but had been initialized with `0x6A09E667`.

Commit `6b1595987e40131afff866f987a4c34c3feffe0e` changed each independent PHYS stream to the historical starting state `0x01234567`, without reverting per-part isolation.

## Latest CI results (2026-12-07, commit 05573e0)

- Push run #270: all host tests passed; target disassembly audit passed; installable FM-1 package, Golden candidate and PHYS audio review artifacts were published.
- PR run #271: strict host regression failed only because 198 render names are not yet in the checked-in Golden baseline. This is expected for the PR's strict gate; it is not a sound-hash mismatch.
- Across CPU2 ON, CPU2 OFF and C1_HOST: 296 renders, 0 changed, 0 gone, 0 health failures, 0 voice/routing failures, 0 CPU entries over budget and 0 crashes. The 198 unregistered names are the newly added preset coverage.
- All 98 previously registered Golden entries remain unchanged. The four PHYS entries that previously differed now match: PLUCK `e0f744106512f7c8`, BOWED_METAL `0a1ff74a8149af40`, DRONE_STRING `809d919a2e5f66c4`, HARP `b2833b38746154a4`.
- The target disassembly audit reports `sample_render` cost 110 against budget 128. No render-loop entry was reported over budget. The audit also labels a few budget adjustments as notes; retain those as review items rather than silently changing budgets.
- The paired high-pitch decoder equivalence test remains a standalone simulation; it does not prove a paired decoder is active inside `sample_render()`.

## Candidate coverage review

The candidate contains 296 unique render names: 98 already registered and 198 new preset renders. The 198 additions expand the existing preset banks; they are not 198 changed hashes. The candidate-generation run reports zero changed and zero missing baseline entries. Keep `tests/golden.txt` unchanged until the new presets have received a deliberate sound review.

## PHYS audio artifact: static QA

The audio-review artifact contains 13 WAV files. All are readable PCM, stereo, 16-bit, 44.1 kHz. Durations are 8 seconds for the preset demos and 5 seconds for the four model demos. Static inspection found no full-scale clipping and no meaningful DC offset. This validates file integrity and basic signal hygiene only; it is not a substitute for listening and judging timbre, musical usefulness or preset balance.

## Install package and hardware gate

The published `felucca.fwsc` package is 610,286 bytes and identifies itself as `FM-1_900`. Its SHA-256 is `358d8d9341f5075e0d9ee452d66c1bbf17cbac8a245b9541f97c2c0488619d22`. Package structure and loader marker were checked.

The package is a valid build artifact, not hardware certification. Do not flash the user's FM-1 until a complete backup has been captured and independently validated, a known-good stock recovery package is available, and the recovery procedure has been checked. The current install tests use a simulated device; they do not prove a real backup/restore cycle on this particular unit.

## Acceptance policy

1. Preserve the checked-in Golden baseline until the new preset coverage has been auditioned and approved.
2. Listen to the 13 PHYS demos; the static WAV checks above do not provide subjective approval.
3. Investigate the paired SAMPLE decoder integration separately; do not claim the paired fast path is active.
4. Keep firmware publication separate from hardware approval. No flashing is authorized by this review.


## Candidate artifact refresh request (2026-12-07)

A documentation-only push marked `[golden-candidate]` requests a fresh CI review artifact. The generated `tests/golden.txt` and PHYS WAVs are review outputs only; neither is accepted or committed as a new baseline by this workflow. The firmware source and install package are not changed by this documentation update.

## Fresh verification — workflow run #301 (2026-12-07)

Source commit: `512644766d11e34719539022dd96ce86a8293629` (documentation-only request for fresh review artifacts). Workflow run: `47807886584`.

- Build, official V15/V16 recovery-package fingerprint checks, firmware regressions and all four artifact publications completed successfully. Host suite ended with `ALL HOST TESTS PASSED`.
- Golden regression: 296 renders, 0 changed, 0 gone, 0 health failures, 0 voice/routing failures, 0 CPU entries over budget and 0 crashes. The checks ran for the normal build, a `FELUCCA_CPU2=0` build and the C1_HOST configuration; CPU was not separately measured for the threaded second-core host configuration.
- The published 296-entry `golden.txt` is byte-identical to the tracked `tests/golden.txt` at this source commit (Git blob SHA-1 `a34c6ccde515a07df28d1c2b9a3d948815059e40`). The candidate-generation run did not introduce or commit a new Golden baseline.
- Target pi32v2 disassembly audit: all required render-loop symbols were present. The static cost estimator reports `sample_render` 110/128; review notes remain for `lofi_render` 129/123 (+4.9%), `grain_block` 140/137 (+2.2%) and `slicer_track` 557/556 (+0.2%). These are within the configured +10% tolerance, not exact equality with the nominal budgets. This is a static weighted instruction-loop estimate, not a physical cycle measurement.
- PHYS host test: 5,760 stability renders across four models and parameter/pitch corners passed; the six-second-per-model torture render passed; 9 preset demos and 4 model demos were produced. The optional DaisySP float-reference comparison was skipped because DaisySP was not installed. That cross-implementation check remains outstanding.
- The 13 WAVs were inspected as PCM stereo, 16-bit, 44.1 kHz; no full-scale samples were present and DC offsets were negligible. This is static signal QA only; subjective listening approval is still outstanding.
- The installable package remains 610,286 bytes, identity `FM-1_900`, SHA-256 `358d8d9341f5075e0d9ee452d66c1bbf17cbac8a245b9541f97c2c0488619d22`. The target disassembly remains SHA-256 `14f5c012b887734ba2ccc230697bbb73fd8c25e268822a231ee7d036bac68ff1`.

The installer tests are simulated host-side tests. No physical USB-MIDI update, full-flash backup, JEDEC identification, restore test or FM-1 boot/audio test has been performed. This run does not authorize flashing. Preserve the Golden baseline and keep the hardware gate closed until the matching unit has a verified full backup and a validated recovery path.
