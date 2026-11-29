# WP-02 UnlockPuk 2026-11-29

## Baseline and scope

This work starts from latest converged main
`fec9db65b4f9175a63c660c4ed1435a500305a16`, not from the original D05 branch.
Production PUK work was first restored from
`c1914548c654588498628edef19a4c2667430ab3`, then adapted and completed on
`work/wp02-puk-mainline`.

The independent implementation adds:

- `CardCommandKind::UnlockPuk`
- `PinRouteResult` with `NoCard` and `Unavailable`
- PUK submit and completion through the original PIN queue
- `PinCredentialKind::PinEnable` and `PinAlter` success hooks
- PUK/ PIN session and resource isolation
- exact Legacy error mapping for NoCard, wait timeout and RIL failure

This branch does not modify `services/sim/`, existing Oracle values or production
Legacy PUK/PII paths.

## Test evidence

| Check | Result | Artifact |
| --- | --- | --- |
| Target PIN/PUK suite | 9/9 PASS | [target.json](target.json) |
| Target PUK-only suite | 3/3 PASS | [target-puk-only.json](target-puk-only.json) |
| Legacy PUK wrong-then-success | 1/1 PASS | [legacy.json](legacy.json) |
| ASan PIN/PUK suite | 9/9 PASS | [asan.json](asan.json) |
| TSan PIN/PUK suite | 9/9 PASS | [tsan.json](tsan.json) |
| Controlled mutation and recovery | PASS | [mutation.json](mutation.json) |
| LLDB PUK entry breakpoint | PASS | [lldb.json](lldb.json) |
| Integrity | PASS | 317 exact originals, 299 dispositions, 8 immutable live contracts |
| Architecture and migration | PASS | structure 109 files/193 includes/25 targets; migration, layout and directory gates PASS |
| GN skeleton | PASS | 27 targets and all skeleton objects built |
| 23 boundary guards | PASS | open/closed, GN, visibility and source-drift guards |

Ordinary build and test logs are [target-build.log](target-build.log),
[target.log](target.log) and [legacy.log](legacy.log).

## Environment limitations

The WP-02 Host slice was executable with controlled card and PIN ports.
It does not establish real RIL/HDI, physical card, phone product, SA/IPC,
GUI, SO/ABI or vendor platform credential storage behavior.
Those boundaries remain product/device gates.
