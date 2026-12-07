# FM-1 candidate build audit — 2026-12-07

**Scope:** automated host/CI and static target-disassembly checks for commit `d402db24b612e191ca6e8dedeae59248e818779e` (PR #5). This is not a hardware-install approval or a published release.

## CI provenance

- Workflow run: [#283 — pull request](https://github.com/andonisanmamedhurtado/Felucca/actions/runs/47734255581)
- Matching push run: [#282](https://github.com/andonisanmamedhurtado/Felucca/actions/runs/47734247836)
- Build, official recovery-package verification, host regression suite, target-disassembly publication, and firmware artifact publication completed successfully in both runs.
- The host suite reported 296 golden renders with 0 changed and 0 gone, 0 health failures, 0 voice/routing failures, 0 crashes, and `ALL HOST TESTS PASSED`.
- The host runner has no instruction counter, so its runtime CPU budget was not measured. The separate target disassembly budget check did run and pass.
- Run #282 published a review-only Golden candidate (296 entries) and the 13-file `ASL-PHYS-audio-review` artifact. Neither artifact was committed to the source tree. Run #283 did not publish those optional artifacts; no PHYS listening approval is claimed.

## Firmware package identity

| Field | Verified value |
|---|---:|
| Artifact | `Felucca-FM1-fwsc` from run #283 |
| Package identity | `FM-1_900` |
| Package size | 610,286 bytes |
| Logical image after removing 20 identity-marker bytes | 610,266 bytes |
| FELUCCA loader marker | Present |
| Package SHA-256 | `358d8d9341f5075e0d9ee452d66c1bbf17cbac8a245b9541f97c2c0488619d22` |
| Target disassembly size | 6,566,239 bytes |
| Target disassembly SHA-256 | `14f5c012b887734ba2ccc230697bbb73fd8c25e268822a231ee7d036bac68ff1` |

The artifact ZIP passed its CRC check and the package identity/marker structure was independently re-read from the downloaded artifact. The package checksum matches the previously reviewed candidate artifact; this confirms reproducibility of the bytes, not correctness on physical hardware.

## Subsequent PHYS reference check

A later PR #12 CI run pins DaisySP and enables a float-reference comparison not exercised by the runs above. It reported 65 failing strict StringVoice cases out of 72; all ModalVoice cases passed and the SVF comparison passed. The new empty-ModalVoice-spectrum guard did not trigger. This later result does not invalidate the historical Golden hashes, but it blocks claiming full StringVoice reference equivalence until investigated and corrected.

## Target CPU budget audit

The published pi32v2 disassembly was processed with the repository's `tests/target_budget.py` algorithm and the committed `tests/target_budget.txt` baseline. The parser fixtures also passed in CI.

**Result: 64 target functions found, zero required functions missing, zero functions over the +10% budget tolerance.**

| Function | Measured cost | Baseline | Difference |
|---|---:|---:|---:|
| `lofi_render` | 129 | 123 | +4.9% |
| `sample_render` | 110 | 128 | -14.1% |
| `grain_block` | 140 | 137 | +2.2% |
| `fm6_render` | 362 | 364 | -0.5% |
| `slicer_track` | 557 | 556 | +0.2% |
| `fm1_alnk0_irq` | 4,057 | 4,196 | -3.3% |
| `fm1_timer5_irq` | 13,887 | 14,959 | -7.2% |
| `mix_part` | 1,642 | 1,754 | -6.4% |
| `perf_block` | 815 | 854 | -4.6% |

All other measured functions were at their existing baseline or within tolerance. The target-cost metric is a static weighted instruction-loop estimate, not a measured real-time cycle count.

For SAMPLE specifically, the render loop is unrolled for up to two source-sample advances per output and is measured below its existing cost baseline. Each advance still uses the scalar `sample_next` path (inlined by the compiler); the `decoder_pair_equivalence()` test compares two sequential scalar advances with scalar progression at one-shot/loop boundaries. It does **not** establish that a separate paired-nibble decoder has been integrated.

## Explicitly not verified

- No physical FM-1 has been flashed with this candidate.
- No full-flash backup or physical JEDEC ID has been collected from the user's unit.
- No restoration/recovery has been demonstrated on matching hardware.
- The CI artifact is not a signed/public release and must not be treated as approved for installation.
- A passing host regression suite does not establish hardware audio quality, control behaviour, USB/TRS MIDI reliability, or recovery safety.

## Next gates

1. PR #10's CLI and WebMIDI installer-send guards passed CI run #290, including simulated failures for both UPGRADE sends and the FINISH_CHECK / FINISH_WRITE acknowledgements. This is host-side protocol validation only; physical installer behaviour remains unverified.
2. Review/approve the golden baseline and PHYS listening artifacts if/when explicitly generated.
3. Obtain and independently store the physical unit's full-flash backup and record its actual flash identity.
4. Publish release-specific recovery instructions and verify the recovery path on matching hardware before any experimental installation.
