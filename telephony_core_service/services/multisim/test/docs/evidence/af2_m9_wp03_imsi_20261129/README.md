# WP-03 IMSI 2026-11-29

## Baseline and scope

This work starts from stable WP-02 branch
`work/wp02-puk-mainline` at `e4355e2d665286da41322cd305d7e3212efbfff4`.
The original IMSI implementation was restored from
`8a4af0e7be8de20544da3a2afafe47b4b702d8d7`, then adapted on
`work/wp03-imsi-mainline`.

Implemented scope:

- transparent EF `0x6F07` GET RESPONSE and READ BINARY
- strict 9-byte IMSI length, identity type, parity and filler decoding
- first-digit and leading-zero preservation
- field-owned Records cache and explicit Refresh invalidation
- separate card session and generation isolation
- replacement and Stop late-evidence isolation
- MCC first 3 digits and MNC 2-digit compatibility projection
- Legacy IMSI result fixture and original `ProcessReloadImsi` Host contract
- Legacy notification seam for a successfully accepted original IMSI result

Three-digit MNC table qualification is not asserted as product verified;
it remains a separate MCC/MNC table gate. The implementation does not create
Account or Binding effects.

## Test evidence

| Check | Result | Artifact |
| --- | --- | --- |
| Target IMSI suite | 4/4 PASS | [target.json](target.json) |
| Legacy real Imsi contract | 1/1 PASS | [legacy.json](legacy.json) |
| ASan IMSI suite | 4/4 PASS | [asan.json](asan.json) |
| TSan IMSI suite | 4/4 PASS | [tsan.json](tsan.json) |
| LLDB AcceptRead breakpoint | PASS | [lldb.json](lldb.json) |
| Integrity | PASS | 317 exact originals, 299 dispositions, 8 immutable live contracts |
| Architecture and migration | PASS | structure 109 files/193 includes/25 targets; migration, layout and directory gates PASS |
| GN skeleton | PASS | 27 targets and all skeleton objects built |
| 23 boundary guards | PASS | open/closed, GN, visibility and source-drift guards |

Ordinary build and test logs are [target-build.log](target-build.log) and
[target.log](target.log).

## Environment limitations

The WP-03 Host slice is executable for Records decoding, refresh, cache,
session and replacement isolation. It does not prove MCC/MNC three-digit
tables, country-code RDB writes, MCC/MNC product query consumers, real RIL/HDI,
physical EF, SA/IPC, GUI or device behavior.
