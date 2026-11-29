# WP-04 B/C1/ICCID Shared Scenarios 2026-11-29

## Baseline and scope

This independent work starts from latest converged main
`fec9db65b4f9175a63c660c4ed1435a500305a16`, not from PUK or IMSI D05 branches.
The shared contract is added under
`test/cases/shared/primary_b_c1_iccid_scenario.h`.

It provides:

- ICCID EF raw/full/decimal contract values
- B reply-before-role/receipt gate
- C1 phase 1/2/4 member order
- Target ICCID shared fixture and formal B/C1 assertions

No production interface or Legacy/Target production implementation was changed.

## Test evidence

| Check | Result | Artifact |
| --- | --- | --- |
| Target shared B/C1/ICCID | 3/3 PASS | [target.json](target.json) |
| Legacy formal B/C1 | 2/2 PASS | [legacy.json](legacy.json) |
| ICCID/C1 negative | 2/2 PASS | [negative.json](negative.json) |
| ASan shared suite | 3/3 PASS | [asan.json](asan.json) |
| TSan shared suite | 3/3 PASS | [tsan.json](tsan.json) |
| LLDB ICCID AcceptRead | PASS | [lldb.json](lldb.json) |
| Integrity | PASS | 317 exact originals, 299 dispositions, 8 immutable live contracts |
| Architecture and migration | PASS | structure 109 files/192 includes/25 targets; migration, layout and directory gates PASS |
| GN skeleton | PASS | 27 targets and all skeleton objects built |
| 23 boundary guards | PASS | open/closed, GN, visibility and source-drift guards |

## Environment limitations

This package proves formal Host B/C1 and ICCID EF behavior with controlled
RIL/Radio/EF ports. It does not prove product RIL/HDI, real device resources,
SA/IPC, SO/ABI, GUI or physical card behavior.
