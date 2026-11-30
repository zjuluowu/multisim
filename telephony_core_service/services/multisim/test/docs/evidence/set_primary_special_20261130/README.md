# SetPrimarySlotId Host 专项验收

## 输入与变更

- 起始 main：`3cf42a2b3e9b4e53b8e073ef12cd0429a9150877`
- 验证代码基线：`6172c7adb1806823cfb62e92a9519c8b1477a435`
- 新增 Proxy/Stub handler 行为保持型分发 helper 和 TC-01-J/K Host 断言。
- 修复恢复状态、architecture documentation migration、compatibility/navigation
  technical gate 的当前路径，不修改冻结 `primary_inputs.json`、Golden、
  Oracle、公开 API/ABI 或生产写权。

## 新鲜验证

| 范围 | 命令 | 结果 |
|---|---|---|
| Legacy + CI | `python3 -B "$TEST/scripts/test.py" all --backend legacy --ci --out .host-out` | 159/159 PASS；Admission、execution audit、integrity、architecture、technical、mutation 全 PASS |
| Target | `python3 -B "$TEST/scripts/test.py" all --backend target --out .host-out` | 281/281 PASS；integrity、architecture、technical PASS |
| Both/Oracle | `python3 -B "$TEST/scripts/test.py" run --backend both --no-incremental-build --out .host-out` | 24/24 PASS；12 个 Scenario；Oracle/backend differences=0 |
| Direct entry | `python3 -B "$TEST/scripts/test.py" run --backend legacy --target sim_primary_slot_entry_test --out .host-out --filter 'PrimaryEntry.*' --full-evidence` | 24/24 PASS（包含 Proxy 3 项和 Stub handler 4 项） |
| LLDB | `python3 -B "$TEST/scripts/test.py" debug --backend legacy --out .host-out --filter PrimaryEntry.DirectStubDispatchNegativeSlotBypassesProxyAndReachesNoCardResult --breakpoint OHOS::Telephony::CoreServiceSim::SetPrimarySlotId` | PASS；真实 `CoreServiceSim::SetPrimarySlotId` 断点命中 |
| 恢复/Git | `python3 "$MULTISIM/tools/check_sim_refactor_recovery.py" --remote origin --fetch` | `CHECKPOINT_VERIFIED`；main reachability/digests PASS |
| 差异 | `git diff --check` | PASS |

## 结果身份

| 报告 | SHA-256 | 结论 |
|---|---|---|
| `.host-out/results/sim-gjvhqxuy/result.json` | `9ab0d26eafe7168ec53b361f4aa670fc261d24ec00ececef915332622409dcb6` | Legacy 159/159 |
| `.host-out/results/sim-6n2_zgzt/result.json` | `298e8880b07becccf0f97a3dbc2fd320a5f94764488c344dc500e0209d521a21` | Target 281/281 |
| `.host-out/results/sim-m5alurw0/result.json` | `26998897fa0fbbe0004011b1c1c48877cf8eb7755ce93e0be097c5fb542606bf` | Both 24/24，Oracle 0 |

本页保存可复核的代码基线、命令、结果摘要和报告摘要；仓外原始 XML/日志不是
唯一交付证据。代码、测试、GN/迁移护栏和命令均已提交到 `origin/main`。

## 未完成且不伪装为 PASS

- 真实 Native/Binder IPC44、Provider/参数产品事务、SA/IPC 生命周期。
- RIL/HDI 设备结束、`commandEnded/currentStateVerified/resourceReusable`。
- A/vendor mapping、厂商换位、卡就绪、vSIM/eSIM/外部编号契约。
- 真实 OHOS `hb`、SO/ABI/CFI、设备/HIL、系统重启和 WU 写权切换。
- Legacy ASan 继续受既有 Host FFRT/产品符号限制；Target ASan/TSan 16/16
  是 M9 固定证据，本轮未重跑，因为 Target/共享并发输入未变化。
