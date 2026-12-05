# Golden candidate review

The current golden baseline remains authoritative and must not be rewritten merely to silence a regression.

## PHYS mismatch investigation

The failing CI runs (#250 push and #251 PR) both built the FM-1 firmware and completed the target disassembly audit, but failed in the host regression gate. All three render configurations reported the same four changed hashes:

- `preset/PHYS/02_PLUCK`
- `preset/PHYS/03_BOWED_METAL`
- `preset/PHYS/07_DRONE_STRING`
- `preset/PHYS/08_HARP`

Each configuration reported 296 renders, 198 names absent from the current baseline, zero health failures, zero voice/routing failures, zero CPU entries over budget and zero crashes. Because the four differences also appeared in the CPU2-disabled build, they were not caused solely by the second-core scheduler.

The root cause was the per-part PHYS RNG starting state. The previous one-core path used the BSP `rng()`, an xorshift32 generator initialized with `0x01234567`. The per-part `noise32()` uses the same xorshift32 operations but had been initialized with `0x6A09E667`. The different seed changed the noise-excited PHYS renders.

A targeted correction changes each independent PHYS stream to the historical xorshift32 starting state `0x01234567`. This preserves independent per-part streams while matching the former one-core initial draw. **This correction is pending CI confirmation; it is not yet a passed regression.**

## Acceptance requirements

- Confirm the four PHYS hashes return to their existing baseline values in CPU2 ON, CPU2 OFF and C1_HOST.
- Confirm all 296 renders are accounted for in each configuration.
- Review every one of the 198 newly covered render names before accepting any new baseline entries.
- Confirm health, voices, routing, sanitizers, CPU budget and target disassembly checks pass.
- Generate and inspect the golden candidate artifact only after the regression gate succeeds. Do not update `tests/golden.txt` by assumption.
- Keep the install artifact separate from hardware approval. No FM-1 flashing is authorized by this review; a verified complete backup and recovery path are still required.
