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

## Fresh verification — workflow run #364 (2026-12-10)

Source commit: `a46816e920d12a011d66bf71c446d999667d191e`. Workflow run: `48589463961`, build job: `149305000365`.

- Build, official FM-1 recovery-package verification, host regressions, target disassembly publication, PHYS audio-review publication and installable firmware publication succeeded. Host suite ended with `ALL HOST TESTS PASSED`.
- Regression summary: 296 golden renders, 0 changed, 0 gone, 0 health failures, 0 voice/routing failures, 0 CPU entries over budget and 0 crashes. This confirms equality against the currently tracked 296-entry baseline; it does not by itself approve a new baseline.
- PHYS stability: 5,760 renders passed. The current test still exempts STRING notes >= 96 from the decay gate while retaining peak, clamp and DC checks. This is a known coverage limitation, not evidence that the C7/C8 decay behavior has been fully characterized.
- DaisySP comparison: 298 cases, 0 failed, 108 informational. Informational cases are deliberately non-strict, not failures. The optional C7/C8 decay sweep is diagnostic-only.
- The diagnostic sweep uses random excitation/dispersion. Comparing different RNG seeds produces material run-to-run spread (up to about 7.3 dB in the inspected C7 cases at maximum brightness). Therefore the earlier hypothesis that the internal exciter alone causes the observed decay difference is not established. Do not alter production exciter code until the test controls or quantifies the stochastic reference variance.
- Two tracked PHYS hashes changed in this PR: `02_PLUCK` and `11_DARK_PLUCK`. The source change also changes the STRING DC-blocker coefficient to the DaisySP value. Hash changes are expected from changed DSP behavior but still require listening review of the corresponding preset renders before accepting them.
- `GOLDEN_UPDATE=0`; the “Publish golden candidate for review” step was skipped. No reviewed golden candidate was published by this run.
- Installable artifact: `Felucca-FM1-fwsc`, artifact ID `16426428269`, ZIP size 568,073 bytes, SHA-256 `6b1692bdcb70be5e7df519643674211af8e84ed332280a8366d07c6b502bf616`. This digest is for the ZIP artifact, not the inner `.fwsc`.
- PHYS audio review artifact: `ASL-PHYS-audio-review`, artifact ID `16424994085`, ZIP size 7,415,197 bytes; expires 2026-12-17. Subjective listening approval remains outstanding.
- The installable package is still a build artifact, not hardware certification. The physical FM-1 backup/restore and boot/audio gates described above remain outstanding. Keep this PR draft and unmerged.

## Review artifact refresh requested — 2026-12-10

A documentation-only commit marked `[golden-candidate]` requests a fresh Golden candidate and PHYS listening-review artifact from CI. This is a request to generate review material only: it does not approve or commit a new Golden baseline, approve the two changed PHYS presets, or authorize flashing the FM-1.


## Additional coverage added — 2026-12-10

- The reverb host test now exercises the independent Filter Delay at 134, 138, 140 and 144 BPM for all three divisions, checks the exact half-rate onset and paired output, verifies bounded decreasing echoes at maximum feedback, and confirms the original DLY echo is unchanged when Filter Delay is enabled.
- The PHYS audio-review generator now includes a dedicated `dark_pluck.wav` render for the changed ASH preset `PHYS/11_DARK_PLUCK`, using the same phrase as PLUCK but the DARK PLUCK preset itself. The existing `pluck.wav` covers `PHYS/02_PLUCK`.
- These are automated host-side checks and audition renders. The Golden baseline remains subject to review; no physical FM-1 validation is implied.


## M-Flasher cross-check — 2026-12-10

The downloaded `FM-1_900` package (inner file: 610,286 bytes; SHA-256 `0fb262b035eb6f945ec1926c42c9ceb82338c97988e73b2f07c5c8ae55098c4d`) was checked against the M-Flasher source parser and board definitions.

- FWSC identity/model resolves to `FM-1_900` / `FM-1`.
- Header CRC, file-list CRC, `flash.bin` CRC and app-table CRCs pass.
- The app-file CRC checks for `app.bin` and `cfg_tool.bin` pass (M-Flasher-equivalent status: OK).
- `flash.bin` is `0x93000` bytes; the firmware write range is `0x04000–0x92FFF`. The normal M-Flasher firmware plan preserves the boot area and does not reach the factory/MAC range. The package carries no extra resource writes.
- M-Flasher's FM-1 board definition accepts JEDEC `0x856014` and `0xB36014`; the ASL firmware boot-time storage code also recognizes both.
- **Important:** the package uses the older VM/BTIF/USR map. Official FM-1 V16 uses VM at `0xBA000`, SEQ64 at `0xDA000`, and BTIF at `0xEC000`. M-Flasher warns when the installed and package maps differ. A full-flash backup is mandatory; the actual device plan has not been run.

This is source-level/package validation, not an execution of the M-Flasher app against the user's physical unit.

## Additional test coverage

- Filter Delay host coverage now checks all three divisions at 134/138/140/144 BPM, maximum feedback boundedness/decay, and that enabling Filter Delay does not alter the original DLY echo.
- The PHYS review generator includes `dark_pluck.wav` for `PHYS/11_DARK_PLUCK` as well as `pluck.wav` for `PHYS/02_PLUCK`.
- Modulation-matrix tests now flush progress markers around the forked phrase comparisons so a slow or stalled host test can be localized in CI.
- The next full CI run must pass before these test additions are treated as closed. No physical FM-1 validation is implied.


## Golden/PHYS refresh — 2026-12-10 (run #382 follow-up)

A fresh push-triggered CI run is requested with the `[golden-candidate]` marker so the workflow publishes the generated candidate Golden file alongside the PHYS audition WAVs. This is review material only: do not replace or commit `tests/golden.txt` from generated output automatically. The reviewer must compare all registered hashes, inspect newly covered preset renders, and explicitly approve any changed PHYS output before changing the baseline. This request does not certify hardware compatibility or authorize flashing.


## Fresh verification — workflow run #383 (2026-12-10)

Source commit: `6267338185092637dfce7e7251c61c1eb30ad76f`; workflow run: `48653562018`; build job: `149535167536`.

- Full build job completed successfully and the host suite ended with `ALL HOST TESTS PASSED`.
- Golden regression: 296 renders, 0 changed, 0 new, 0 gone, 0 health failures, 0 voice/routing failures and 0 crashes. The published candidate file is byte-identical to the tracked `tests/golden.txt` (Git blob SHA-1 `f43c3f2fb35e53e3650defe1cdd8f9c64f6c5101`). This confirms repeatability against the current branch baseline; it is not subjective preset approval.
- DaisySP comparison: 298 cases, 0 failed and 108 informational. Informational cases remain non-strict; the stochastic high-note STRING diagnostics are not an approval of C7/C8 decay behavior.
- Target audit: `sample_render` 110/128; `filter_delay_block` 39/39; `lofi_render` 129/123 (within the configured +10% tolerance); `grain_block` 140/137 (within tolerance); `slicer_track` 557/556 (within tolerance). These are static weighted instruction estimates, not physical cycle measurements.
- PHYS audition artifact contains 14 WAVs: 10 preset demos plus 4 model demos. All are stereo PCM, 16-bit, 44.1 kHz; preset demos are 8 seconds and model demos 5 seconds. Static QA found no clipping and negligible DC offset. Human listening and musical approval remain outstanding.
- Install artifact: `ASH_SYNTH_LAB_FM1.fwsc`, 610,286 bytes; SHA-256 `c3008eda72e42b219b379c0e738e73a14c6a2dc4dc36185d6bf697817cb6cb6c`. This is byte-identical to the previously parsed package; its package header, file-list and file CRC checks remain valid. Identity is `FM-1_900`; the image uses the older VM/BTIF/USR layout described above.
- Physical unit now reports stock firmware `FM-1 015`, JEDEC `0x856014` and a M-Flasher full-backup result of 1 MiB. JEDEC `0x856014` identifies an 8-Mbit / 1-MiB Puya SPI NOR device. The app's `Read` and `Backup` indicators are reported complete. File-level integrity of the user's saved backup has not yet been independently verified.
- **Release gate:** do not flash until M-Flasher's `FLASH FIRMWARE` → `REVIEW & FLASH` plan has been inspected on this exact unit. Stop if it shows an unexpected map/data replacement or any bootloader write. Do not install m-bootloader as part of this firmware update. No write or physical boot/audio test has been performed.

Run #383 closes the automated build/regression gate, but not the human listening or physical-device gates. Keep PR #18 draft/unmerged until those are resolved.
