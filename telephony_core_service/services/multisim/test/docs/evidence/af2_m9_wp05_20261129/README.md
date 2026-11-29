# WP-05 unified integration and test report

## Candidate

- Integration branch: `integration/af2-m9-wp05`
- Final integration candidate with evidence handoff:
  `92604e0d2fa416942990b9405f730848e4420a70`
- Input main: `fec9db65b4f9175a63c660c4ed1435a500305a16`
- WP-02: `e4355e2d665286da41322cd305d7e3212efbfff4`
- WP-03: `86eac9a8095615dce3f4356afd3262a49666438a`
- WP-04: `927466b8c62875db58588b238f434d0def62c0a7`

## Integrated implementation

WP-02 adds PUK routing and credential compatibility, WP-03 adds transparent EF IMSI
records and refresh isolation, and WP-04 provides the shared B/C1/ICCID scenario
body. The candidate retains the existing M9 Radio, Owner, Store and lifecycle
mechanisms and does not change the legacy `services/sim/` writer.

## Verification

| Gate | Status | Evidence |
| --- | --- | --- |
| G01-G04 Git and test integration | PASS | Three merges, no unresolved conflict markers, 64-file integration diff |
| G05 Legacy full Host | PASS | [legacy-full.json](legacy-full.json) |
| G06 Target full Host | PASS | [target-full.json](target-full.json) |
| G07 Frozen Both Oracle | PASS | [differential.json](differential.json), 12/12 scenarios, 0 differences |
| G08 ASan | PASS | [asan.json](asan.json), 16/16 selected cases |
| G09 TSan | PASS | [tsan.json](tsan.json), 16/16 selected cases |
| G10 negative controls | PASS | Mutation and capability controls included in full reports |
| G11 Stop/Drain | PASS | Architecture and lifecycle reports |
| G12 Owner | PASS | Original ticket, C1 and Radio lifecycle tests |
| G13 Store | PASS | Store/evidence and discovery tests |
| G14 post-destruction/lifecycle | PASS | [target-lifecycle.json](target-lifecycle.json), [legacy-lifecycle.json](legacy-lifecycle.json) |
| G15 architecture/docs | PASS | Architecture logs and source evolution |
| G16 origin/main publication | PASS | Fast-forwarded to `4887472ffb16b8cd1de6adca3cbaa9886325d975`, pushed normally; no force push |

The full Target and Legacy reports also pass architecture, migration,
integrity, mutation and device-static checks. Product SA/IPC, real RIL/HDI,
physical card, SO/ABI and GUI gates remain independently blocked.

The dual-active Legacy admission attempt is recorded separately:
dual-init rich shutdown lifecycle has a test precondition mismatch
(`SetPrimarySlot`/`GetRadioProtocol` expected never by a single-active test),
not an approved production behavior change. The frozen 12-scenario matrix
passes under the repository's supported dual-active Primary0 model.

## Evidence

- [Target full](target-full.json)
- [Legacy full](legacy-full.json)
- [Both frozen Oracle](both-frozen.json)
- [Oracle differential](differential.json)
- [ASan](asan.json)
- [TSan](tsan.json)
- [Target architecture](target-architecture.log)
- [Legacy architecture](legacy-architecture.log)
- [Target lifecycle](target-lifecycle.json)
- [Legacy lifecycle](legacy-lifecycle.json)
