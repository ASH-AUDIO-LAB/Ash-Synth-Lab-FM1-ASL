# Golden candidate review

The current golden baseline remains authoritative and must not be rewritten merely to silence a regression.

## PHYS mismatch investigation

The earlier CI runs (#250 push and #251 PR) reported four changed PHYS hashes. The root cause was the per-part PHYS RNG starting state: the old one-core path used the BSP `rng()`, an xorshift32 generator initialized with `0x01234567`; the per-part `noise32()` used the same xorshift32 steps but had been initialized with `0x6A09E667`.

Commit `6b1595987e40131afff866f987a4c34c3feffe0e` changed each independent PHYS stream to the historical starting state `0x01234567`, without reverting per-part isolation.

## Latest regression results (CI run #269, commit bbfb411)

- FM-1 installable firmware build: passed.
- Target pi32v2 disassembly budget audit: passed; no render-loop entries over budget.
- SAMPLE ADPCM nibble decoder exhaustive equivalence: passed for all 89 step indices, 16 codes and predictor boundaries.
- Paired high-pitch advance equivalence simulation: passed at one-shot and loop boundaries. This is a standalone simulation, not proof that the paired path is active inside sample_render.
- All three regression configurations (CPU2 ON, CPU2 OFF, C1_HOST): 296 renders, 0 changed, 0 gone, 198 names not yet in the checked-in baseline, 0 health failures, 0 voice/routing failures, 0 CPU entries over budget and 0 crashes.
- The two previously changed PHYS presets now match their checked-in hashes: PLUCK `e0f744106512f7c8` and HARP `b2833b38746154a4`. BOWED_METAL and DRONE_STRING also match.
- The strict regression command exits nonzero only because the 198 new render names are not yet in tests/golden.txt. Do not treat them as accepted until a candidate artifact is reviewed.

The earlier PHYS RNG compatibility concern is resolved in this run: all four named PHYS hashes match the current baseline in each configuration. The remaining Golden work is coverage review of the 198 new render names, not an unexplained audio mismatch.

## Candidate policy

- Keep `tests/golden.txt` unchanged until the candidate is inspected.
- Generate a candidate artifact for all 296 renders, including the 198 newly covered names and the two changed PHYS hashes.
- Review the candidate before deciding whether the two deterministic PHYS changes are acceptable.
- Confirm health, voices, routing, sanitizers, CPU budget and target disassembly checks pass.
- Keep the install artifact separate from hardware approval. No FM-1 flashing is authorized by this review; a verified complete backup and recovery path are still required.


## Candidate generation gate

The strict regression gate now treats previously unlisted renders as failures; they are not silently ignored. A candidate-generation CI run may populate a temporary `tests/golden.txt` in the runner and publish it as an artifact, but that artifact is review material only and does not change the checked-in baseline. Do not copy it into the repository until all 296 renders have been inspected and the two PHYS differences have been approved. The paired-decoder equivalence test in `tests/sample_test.c` is currently a standalone simulation and does not execute a paired path in `sample_render`; it must not be used as evidence that such an optimization is active.
