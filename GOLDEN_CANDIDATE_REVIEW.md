# Golden baseline and candidate review

The checked-in `tests/golden.txt` is the authoritative render baseline. Do not rewrite it merely to silence a strict regression failure.

## Current validated baseline (2026-12-07)

- Validation commit: `d402db24b612e191ca6e8dedeae59248e818779e` (PR #5, now merged into `ash-synth-lab/next-batch` as `458b7e80e9b67544f8b91dde7d8bc0d8297b737b`).
- CI push run [#282](https://github.com/andonisanmamedhurtado/Felucca/actions/runs/47734247836) and PR run [#283](https://github.com/andonisanmamedhurtado/Felucca/actions/runs/47734255581) both completed successfully.
- The strict regression reported 296 golden renders, 0 changed, 0 gone, 0 health failures, 0 voice/routing failures and 0 crashes.
- `tests/golden.txt` contains 296 unique entries: 98 previously registered entries and 198 newly added preset renders. The 198 additions are new coverage, not 198 changed hashes.
- The four PHYS entries that previously differed now match the checked-in baseline: PLUCK `e0f744106512f7c8`, BOWED_METAL `0a1ff74a8149af40`, DRONE_STRING `809d919a2e5f66c4`, HARP `b2833b38746154a4`.
- Run #282 also published a review-only `Felucca-golden-candidate` artifact containing 296 entries (98 existing + 198 newly covered). It did not commit or replace `tests/golden.txt`; run #283 did not publish the optional candidate artifact.

To generate a fresh review artifact deliberately: open GitHub **Actions → Build FM-1 firmware → Run workflow**, select the branch to validate, and set `update_golden` to `true`. The workflow runs with `GOLDEN_UPDATE=1` and publishes the Golden candidate plus PHYS audio-review artifacts for review; it does not commit the candidate automatically. Review the artifact and the sound output before changing `tests/golden.txt`.

## PHYS audio review

Run #282 published 13 WAV demos: seven preset demos and six? model/preset examples as supplied in the artifact, all 44.1 kHz, stereo PCM, 16-bit (8 seconds for preset demos, 5 seconds for model demos). Static inspection found no full-scale clipping or meaningful DC offset. The left and right channels are sample-identical, so the files are mono duplicated to stereo, not float-vs-fixed A/B comparisons. File integrity does not establish timbre or musical approval; deliberate listening remains pending.

## PHYS float-reference regression (subsequent validation)

The later PR #12 pins DaisySP and enables a float-reference comparison that was not exercised by the earlier passing Golden run. Its CI run reported 65 failures among 72 strict StringVoice cases; all ModalVoice cases passed and the SVF comparison passed. The added empty-ModalVoice-spectrum guard did not trigger. Treat StringVoice equivalence as an open blocker; do not widen tolerances or update Golden data to mask it.

## SAMPLE decoder and target cost

- `sample_render` measured 110 against its target budget of 128 in the pi32v2 disassembly audit.
- The target audit covered 64 functions, found no missing required functions and found no function above the +10% tolerance.
- The high-pitch render path unrolls up to two source-sample advances per output, but each advance still uses scalar `sample_next` (inlined by the compiler). The `decoder_pair_equivalence()` test compares two sequential scalar advances with scalar progression at one-shot/loop boundaries; it does not prove a separate paired-nibble decoder is integrated.
- The target-cost metric is a static weighted instruction-loop estimate, not a cycle-accurate measurement on a physical FM-1.

## Candidate package

The CI artifact from run #283 identifies as `FM-1_900`, is 610,286 bytes, and has SHA-256 `358d8d9341f5075e0d9ee452d66c1bbf17cbac8a245b9541f97c2c0488619d22`. Its package structure and FELUCCA loader marker were checked. It is a CI build artifact, not a signed/public release or hardware-install approval.

## Hardware and acceptance gates

- No physical FM-1 has been flashed with this candidate.
- No full-flash backup or physical JEDEC ID has been collected from the user's unit.
- No restore/recovery cycle has been demonstrated on matching hardware.
- The M-Flasher release notes say its new-chip FM-1 path (`0xB36014`) has not been tested; do not assume restore/write compatibility for that revision.
- Keep firmware publication separate from hardware approval. Do not flash until the exact unit revision is identified, a complete original-flash backup is independently stored, and the recovery route is validated for matching hardware.

## Next actions

1. Listen to the 13 PHYS demos and review all preset banks for musical quality and balance.
2. Generate another Golden candidate only when render outputs or coverage change; review before changing the committed baseline.
3. Automated installer MIDI send-guard validation in PR #10 passed CI (run #290), including simulated failures for both UPGRADE sends and the FINISH_CHECK / FINISH_WRITE acknowledgements. Physical FM-1 installer behaviour remains unverified.
4. Complete physical backup, chip identification and matching-hardware recovery validation before any experimental installation.
