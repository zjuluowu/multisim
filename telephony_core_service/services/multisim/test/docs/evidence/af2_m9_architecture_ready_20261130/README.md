# AF-2 M9 Architecture Ready final candidate

Fixed implementation candidate: `c2480eb29b18ec8a214096f9ad120f80e2715a4d`.
This is a Host Architecture Ready candidate. Production Provider, RIL/HDI,
Core/SA/IPC, device/HIL, SO/ABI and WU cutover remain separate product gates.

## Fresh candidate verification

| Gate | Result |
| --- | --- |
| Legacy full Host + CI admission | `152/152 PASS`; `Missing Evidence=0` |
| Target full Host | `281/281 PASS` |
| Frozen Both + Oracle | `24/24 PASS`; 12 scenarios; 0 differences |
| Architecture / GN / migration | PASS |
| Integrity / technical / production execution audit | PASS |
| Dual-backend editor discovery | PASS |
| Runtime mutation controls | PASS; mutations detected and normal binary restored |
| `git diff --check` | PASS |

Raw per-case reports, repeated source hashes and coverage files were used during
the run, then reduced to immutable aggregate evidence to avoid committing about
986 MB of duplicate material. The retained aggregates preserve candidate SHA,
commands, status, case identities, timings, binary/source hashes and audit data.

## Evidence

- [Legacy full](legacy-full.json.gz)
- [Target full](target-full.json.gz)
- [Both and Oracle](both-oracle.json.gz)
- [Oracle differential](differential.json)
- [Editor locations](editor-locations.json.gz)
- [Current inventory](inventory.json)
- [Final 62 SIM / 9 WU / 32 package ledger](task-inventory-final.json)
- [Runtime mutation controls](mutation.json)
- [Production execution audits](execution/)
- [Architecture log](architecture.log)

The final commands and outcomes are also retained in `legacy.log`,
`target.log`, `both.log`, `editor.log`, `integrity.log` and
`git-diff-check.log`.

## Retained valid evidence

Target ASan and TSan remain valid from the Host repair candidate
`c289dfb6808f05ee16e917de08c10b8cda91528e`: both selected 16/16 cases PASS.
From that candidate through `c2480eb2`, Target production source, shared
production source, Target tests and sanitizer execution inputs are unchanged;
the intervening changes are the Legacy-only Primary evidence repair and
documentation/evidence updates. The retained reports are
[ASan](../legacy_primary_admission_repair_20261130/asan.json) and
[TSan](../legacy_primary_admission_repair_20261130/tsan.json).

Legacy ASan is not promoted to PASS. The established Host FFRT double-join abort
and the unsupported `-O0` production-symbol closure remain explicitly BLOCKED in
[Legacy ASan evidence](../legacy_primary_admission_repair_20261130/legacy-asan-blocked.json);
they do not replace or invalidate Target architecture sanitizer coverage.

## H08 measured inventory

The five production domains contain 109 C/C++ files with 14,088 physical and
11,176 effective lines. Target Host actually compiles 30 CPP objects; seven
additional production CPP files are logical-GN declarations. Test `cases/` and
`framework/` contain 178 files with 28,944 physical and 24,618 effective lines.
Legacy and Target register 152 and 281 tests respectively; 14 reviewed common
semantics are deduplicated rather than added as 433 independent scenarios.

The 32 post-Architecture-Ready packages retain a center estimate of 19,050 net
production LOC and 294 new cases, with planning ranges of 14,300–23,800 LOC and
235–353 cases. The final 62-function/9-WU/32-package ledger keeps every product
writer on Legacy until the applicable WU gate is independently accepted.
