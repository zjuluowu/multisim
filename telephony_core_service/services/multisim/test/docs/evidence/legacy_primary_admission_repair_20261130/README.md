# Legacy Primary admission evidence repair (2026-11-30)

## Conclusion

**`LEGACY_ADMISSION_REPAIR_COMPLETE`**

Baseline: `c289dfb6808f05ee16e917de08c10b8cda91528e`.

The four real GTests had never lost their business, strict RIL, or teardown
properties. Their only common missing property was
`initialization_ready_idle`. The actual defect was that `ci_gate.py` classified
every `RealSimPrimary.*` test as a full `SimManager` initialization scenario,
even when a test exercised a narrower real Legacy component graph.

The repair adds an explicit, exact-identity evidence profile for real Legacy
component tests. A profile must name the precise GTest, the exact component
initialization scope, the actual external boundary, real component shutdown and
object-release evidence, scheduler idle, and a positive boundary-call count.
Unclassified `RealSimPrimary` tests retain the original four full-Primary PASS
requirements. There is no test-name-prefix whitelist, and all four classified
test IDs remain mandatory.

No SIM production source, frozen Golden, known-failure signature, or public
interface was changed.

## Per-test analysis

| Test | Actual production path | External boundary | Business assertions | Lifecycle evidence | Original missing reason | Repair |
| --- | --- | --- | --- | --- | --- | --- |
| `RealSimPrimary.ImsiRecordsValueContract` | Real `SimStateManager::Init/SetModemInit`, `SimFile::ProcessEvent/ObtainIMSI`, IMSI parser, `SimFile::Shutdown`, `SimStateManager::Shutdown` | Strict `MockTelRilManager::GetImsi`; request owner and completion event validated | Three EF shapes plus empty-before-load through `ExerciseImsiRecords` | `SimFile` and `SimStateManager` weak owners expire, scheduler ready-idle, workers 0, RIL references 1 | Full Manager `StartLockedCard` was not run, so this component path never generated the Manager-specific initialization field | `legacy_sim_records`; three real `GetImsi` calls; actual modem-init and component drain evidence |
| `RealSimPrimary.FreshAccountReloadKeepsViewsIndependent` | Real `MultiSimController::Init`, `GetListFromDataBase`, `GetAllListFromDataBase`, account queries and cache replacement | Real Host `SimRdbHelper` DataShare query bridge with strict Provider rows | Independent current/historical cache values across successive reloads | Controller `Shutdown`, exact weak-owner expiry, scheduler ready-idle, workers 0, no RIL calls | No full SimManager initialization; suite name caused a false full-Primary classification | `legacy_provider_reload`; four Provider queries, strict Provider verification, no-RIL scope |
| `RealSimPrimary.SparseAccountReloadPreservesLegacyObservation` | Same real Controller/Provider reload graph | Strict sparse Provider row ordering and current/historical filtering | Approved CD-04 Legacy observation, sparse row deletion, stable account ID | Same real Controller shutdown/expiry evidence | Same incorrect full-Primary classification | `legacy_provider_reload`; six Provider queries and exact no-RIL/Provider scope |
| `RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind` | Real `MultiSimController` reload and `GetSlotId` cache identity mapping | Strict two-row Provider query while physical slots are swapped | Both identities preserve SIM ID and follow slot rebinding; ID 42 absent | Same real Controller shutdown/expiry evidence | Same incorrect full-Primary classification | `legacy_provider_reload`; five Provider queries and exact no-RIL/Provider scope |

The Host platform behavior is explicit: the Provider is controlled relational
storage, and the RIL is a strict transport boundary. Neither is claimed as a
real product Provider, IPC/HDI, or physical modem.

## Evidence model

### Full Primary profile

Unclassified `RealSimPrimary` tests continue to require:

- `business_assertions_before_cleanup=PASS`
- `strict_ril_expectations_verified=PASS`
- `object_lifetime=PASS`
- `initialization_ready_idle=PASS`

The reviewed `InitializesReal` exception remains unchanged.

### `legacy_sim_records`

Exact admitted test: `RealSimPrimary.ImsiRecordsValueContract`.

Required evidence is the full identity and:

- real component initialization scope `sim_state_manager`;
- real strict GetImsi boundary scope;
- business assertions completed before teardown;
- strict GetImsi expectations verified;
- `get_imsi_call_count > 0`;
- full test-environment object lifetime PASS;
- `SimFile` plus `SimStateManager` component lifetime PASS after shutdown;
- scheduler ready-idle PASS.

### `legacy_provider_reload`

Exact admitted tests are the three Account Reload / Sparse Rebind identities
listed above.

Required evidence is the full identity and:

- database initialization scope `multi_sim_controller_database`;
- Provider-query/no-RIL boundary scope;
- business assertions completed before teardown;
- strict Provider expectations verified;
- `provider_query_count > 0`;
- strict RIL mock verifies no unexpected calls;
- full test-environment object lifetime PASS;
- Controller component lifetime PASS after Shutdown and weak-owner expiry;
- scheduler ready-idle PASS.

The profile is checked both from XML and from an exact reviewed identity table.
An omitted mandatory case, missing profile, unknown profile, identity mismatch,
profile/test binding mismatch, failed status, SKIP/UNSUPPORTED, invalid XML,
unsafe runtime, missing counter, or failed evidence causes Admission failure.

## Negative controls

`test_ci_gate.py` now proves:

- missing business evidence fails;
- missing Provider evidence fails;
- `component_object_lifetime=FAIL` fails;
- initialization `NOT_RUN` fails;
- failed and unsupported executions fail;
- invalid XML fails;
- identity mismatch fails;
- unknown profile fails;
- renaming the test leaves the mandatory original missing and cannot satisfy
  its identity;
- existing skip/block/XML/duplicate/known-signature controls remain active.

`test_legacy_primary_contract.py` remains 13/13; `test_ci_gate.py` is 22/22.

## Fresh validation

| Gate | Result |
| --- | --- |
| Four focused Legacy tests | 4/4 PASS with expected exact profiles |
| Legacy raw Host / CI admission | 152/152 PASS / Admission PASS, reasons 0 |
| Target full | 281/281 PASS |
| Frozen Both + Oracle | 24/24 PASS, differences 0 |
| Target ASan / TSan | 16/16 each PASS |
| Architecture / technical / integrity / mutation / profile safety | PASS |
| Source inventory / GN and production boundary | PASS |
| Legacy ASan | BLOCKED by existing Host FFRT double-join; no product-symbol stubs added |
| GUI | NOT_RUN |

The `-O0` Legacy ASan link remains blocked by the established unsupported Host
Parcel/TelProfile/OSAccount symbols. A Full-LTO Legacy ASan link succeeds but
aborts in the existing Host FFRT stub with
`Joining already joined thread`; all four cases are recorded as blocked unsafe
runtime, not PASS.

Raw evidence:

- [focused-four.json](focused-four.json)
- [legacy-full.json](legacy-full.json)
- [final-sha-legacy-full.json](final-sha-legacy-full.json) — rerun after
  publishing runtime commit `67dbbb4be1942b17d0a54996d31d682e8a01333c`
- [target-full.json](target-full.json)
- [both-oracle.json](both-oracle.json)
- [asan.json](asan.json)
- [tsan.json](tsan.json)
- [legacy-asan-blocked.json](legacy-asan-blocked.json)
- [validation-summary.json](validation-summary.json)

## Independent review

A read-only independent review of the implementation diff found no significant
issues. It specifically checked real XML evidence ordering, exact identity and
profile binding, lifecycle and external-boundary truth, preservation of the
original Primary policy, rename/skip/XML bypasses, and Target coupling.

No production behavior changed. Future Primary tests without a reviewed exact
classification still receive the original full-Primary evidence requirements.
The project remains a Host test-only repair and does not claim product Provider,
SA/IPC, RIL/HDI, device, or SO/ABI acceptance.

