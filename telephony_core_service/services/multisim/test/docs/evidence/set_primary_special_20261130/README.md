# SetPrimarySlotId Host 专项验收

> **2026-12-01 独立审查更正：** 本页原记录中的 7 个 Proxy/Stub Host
> helper 用例没有进入真实生产入口，且 Proxy“零 IPC”结论不成立。两个生产
> helper 已被后继修复删除，Legacy 源码恢复到变更前字节。真实 Proxy/Stub
> 断言移入既有 OHOS 原生测试目标；原生执行未由 Host 结果推定。

## 输入与变更

- 起始 main：`3cf42a2b3e9b4e53b8e073ef12cd0429a9150877`
- 审查输入基线：`bab197e9573ef9ce9c7c81faf33746b0b4ecf273`
- 独立审查前曾新增 Proxy/Stub handler helper 和 TC-01-J/K Host helper 断言；
  审查后已删除。它们不计作生产 Proxy/Stub/IPC 覆盖。
- 修复恢复状态、architecture documentation migration、compatibility/navigation
  technical gate 的当前路径，不修改冻结 `primary_inputs.json`、Golden、
  Oracle、公开 API/ABI 或生产写权。

## 新鲜验证

| 范围 | 命令 | 结果 |
|---|---|---|
| Legacy + CI | `python3 -B "$TEST/scripts/test.py" all --backend legacy --ci --out .host-out` | 恢复 Legacy 原实现后 152/152 PASS；Admission、execution audit、integrity、architecture、technical、mutation 全 PASS |
| Target | `python3 -B "$TEST/scripts/test.py" all --backend target --out .host-out` | 281/281 PASS；integrity、architecture、technical PASS |
| Both/Oracle | `python3 -B "$TEST/scripts/test.py" run --backend both --no-incremental-build --out .host-out` | 24/24 PASS；12 个 Scenario；Oracle/backend differences=0 |
| Direct entry | `primary_entry_test.cpp` 原始 `CoreServiceSim` 用例 | 2026-12-01 恢复后由完整 Legacy CI 重跑；helper 用例不再计入 |
| 原生 Proxy/Stub | `tel_core_service_native_branch_gtest` 的真实生产入口断言 | 源码已接入既有目标；当前 Host 验证不执行该 OHOS 原生目标 |
| 恢复/Git | `python3 "$MULTISIM/tools/check_sim_refactor_recovery.py" --remote origin --fetch` | `CHECKPOINT_VERIFIED`；main reachability/digests PASS |
| 差异 | `git diff --check` | PASS |

## 结果身份

| 报告 | SHA-256 | 结论 |
|---|---|---|
| `.host-out/results/sim-gjvhqxuy/result.json` | `9ab0d26eafe7168ec53b361f4aa670fc261d24ec00ececef915332622409dcb6` | 历史 helper 基线 Legacy 159/159；不作为恢复后准入证据 |
| `.host-out/results/sim-xlet6zhd/result.json` | `5974cdabd5b7704095084817cdfd815e68a9ec082ac44a28e1f65048b3744133` | 恢复后 Legacy 152/152 |
| `.host-out/results/sim-ygfusuk9/result.json` | `497e05ac2a703b798ad1ab22b4a57a46fef273bfbdb8553056b66044e8466896` | 恢复后 Target 281/281 |
| `.host-out/results/sim-9l5hxzpf/result.json` | `f45fc3948f1b82d19b99108d750e59cf5c1b864ad422127d06ac710679de0f7d` | 恢复后 Both 24/24，Oracle 0 |
| `.host-out/results/sim-6n2_zgzt/result.json` | `298e8880b07becccf0f97a3dbc2fd320a5f94764488c344dc500e0209d521a21` | Target 281/281 |
| `.host-out/results/sim-m5alurw0/result.json` | `26998897fa0fbbe0004011b1c1c48877cf8eb7755ce93e0be097c5fb542606bf` | Both 24/24，Oracle 0 |

本页保存可复核的代码基线、命令、结果摘要和报告摘要；仓外原始 XML/日志不是
唯一交付证据。审查修改提交后，代码、测试、GN/迁移护栏和命令均可由 Git
追溯。

## 未完成且不伪装为 PASS

- 真实 Native/Binder IPC44、Provider/参数产品事务、SA/IPC 生命周期；
  当前新增 OHOS 原生 Proxy/Stub 用例须单独构建运行。
- RIL/HDI 设备结束、`commandEnded/currentStateVerified/resourceReusable`。
- A/vendor mapping、厂商换位、卡就绪、vSIM/eSIM/外部编号契约。
- 真实 OHOS `hb`、SO/ABI/CFI、设备/HIL、系统重启和 WU 写权切换。
- Legacy ASan 继续受既有 Host FFRT/产品符号限制；Target ASan/TSan 16/16
  是 M9 固定证据，本轮未重跑，因为 Target/共享并发输入未变化。
