# SIM Host GUI Debug 与 Legacy Primary 证据最终审查

基线：`63dffa7e185a017a4734706b8d6bb3904323d80f`。
运行时交付：`668adde4769e7a64ae06047dc50c4c3fae7a0a51`。

## 一、轨道 A：GUI Debug

### 已有修复

GUI Debug 修复提交
`63dffa7e185a017a4734706b8d6bb3904323d80f` 仍可达，当前 HEAD/origin
保持一致。历史 G2a
`test/framework/internal/host/g2a_reference/core_service_sim.cpp` 与真实
production `services/core/src/core_service_sim.cpp` 同名但属于不同 ELF。
旧 GUI 失败的根因是断点可能放在 G2a 参考源码，而测试运行
`sim_primary_slot_real_test`。

已有且重新核实的自动化能力保持不变：

- `.host-out` 的调试索引仅保留 production Core source；
- G2a reference 从日常 files/search 索引排除；
- Prepare 使用 LLDB 精确核对当前仓库 CompileUnit 绝对路径；
- Core 源码行断点必须解析到预期 Symbol；
- Legacy/Target 的调试产物、cwd、环境及目标映射保持独立。

### GUI 人工验收

工程关闭阶段，架构负责人明确确认约定的 Windows VS Code 人工验收通过：

- `GUI_MANUAL_VALIDATION = PASS`
- `GUI_VALIDATION_SOURCE = ARCHITECTURE_OWNER_MANUAL_CONFIRMATION`

确认范围限于
`RealSimPrimary.C0CoreToRealManagerAndController`：在真实
`telephony_core_service/services/core/src/core_service_sim.cpp` 设置源码行
断点，从 Testing 面板 Debug Test 启动，命中
`CoreServiceSim::SetPrimarySlotId`，Call Stack/Variables 可观察，可单步进入
`SimManager::SetPrimarySlotId` 和
`MultiSimController::SetPrimarySlotId`，Continue 后测试结束。

这项结果来自架构负责人人工确认，不是 Copilot 自动化执行，也不包含此前
未提供的截图、GUI 日志或操作时间。原始
`sim_host_gui_debug_20261130` 采集记录中当时的 `GUI_NOT_RUN` 保持不变。

自动化证据仍为：

- Core 函数与源码行断点 PASS；
- CLI LLDB 观察 `slotId=1`；
- Step Into SimManager 后 `isUserSet=true`；
- Step Into MultiSimController PASS；
- 十个生产阶段断点、正常退出 0 PASS；
- Legacy/Target `test.py debug` PASS；
- Prepare Legacy/Target、符号/源码行 provenance PASS。

最终 GUI 结论：

**`GUI_DEBUG_READY`**

普通开发人员可按
[GUI Debug root cause report](SIM_Host_GUI_Debug_Root_Cause_and_Fix.md)
执行最终人工验收。必须从
`telephony_core_service/services/core/src/core_service_sim.cpp` 设置断点，
不能使用 G2a reference。

## 二、轨道 B：Legacy Primary 证据真实性加固

### 修改前缺口

三个 Reload 测试原先存在两项不足：

1. Provider Query 使用任意 URI matcher；虽然 action 中可观察 URI，旧
   `PrimaryEnvironment` 宽 `Query(_,_,_,_)` expectation 仍可能接住错误
   URI，不能 fail closed。
2. Controller 以 `nullptr` RIL 构造，随后仅
   `VerifyAndClearExpectations(rig.ril.get())`，不能证明“真实注入 RIL
   后 Reload 不发请求”，且 PrimaryEnvironment 已允许若干 RIL 方法。

### 修复

只修改
`cases/internal/primary_initialization_test.cpp`：

- 在测试具体 Query expectation 前显式清除 fixture 的宽 Provider
  expectations；
- `Query` 第一参数只匹配
  `datashare:///com.ohos.simability/sim/sim_info`；
- 三个 Controller 均接收 `rig.ril`；
- `controller->Init()` 完成 RIL 注册后，在 Reload 窗口为 PrimaryEnvironment
  预允许的六类 RIL 方法安装 `Times(0)`：
  `RegisterCoreNotify`、`UnRegisterCoreNotify`、`SetActiveSim`、
  `GetSimIO`、`SimStkIsReady`、`GetSimStatus`；
- 其余 RIL 方法仍由 `StrictMock` 在无 expectation 时立即失败；
- Reload 结束后核验零调用并记录 `ril_call_count_during_reload=0`；
- 随后只允许 Controller Shutdown 的 2 次 `UnRegisterCoreNotify`，再分别
  验证 teardown；
- Provider URI 及验证结果写入 XML。

测试身份、原业务断言、`legacy_provider_reload` Profile 绑定、
`ci_gate.py` 分类机制、`PrimaryEnvironment` 整体初始化、Golden、Oracle
及生产代码均未修改。

### 三项定点结果

| Test | Provider URI | Query 数 | Reload RIL |
| --- | --- | ---: | ---: |
| `FreshAccountReloadKeepsViewsIndependent` | PASS | 4 | 0 |
| `SparseAccountReloadPreservesLegacyObservation` | PASS | 6 | 0 |
| `SparseAccountsKeepTheirIdentityAfterProviderSlotRebind` | PASS | 5 | 0 |

三项均保持原测试名、原 Admission Profile 和原业务断言。

最终 Legacy Primary 证据结论：

**`LEGACY_PRIMARY_EVIDENCE_HARDENED`**

## 三、统一工程验收

| Gate | Result |
| --- | --- |
| Three Reload focused | 3/3 PASS |
| Legacy raw Host | 152/152 PASS |
| Legacy CI Admission | PASS，Missing Evidence 0 |
| integrity | PASS |
| architecture/technical/device-static/migration/mutation/profile-safety | PASS |
| Target retained from unchanged/shared-boundary regression | 281/281 PASS |
| Both retained | 24/24 PASS |
| Oracle | differences 0 |
| Production/Golden/Oracle/G2a immutable changes | none |
| GUI actual Testing Debug Test | PASS，架构负责人人工确认；仅 C0 约定场景 |

本轮不重跑 Target/Both，因为变化仅位于 Legacy
`primary_initialization_test.cpp`；不涉及 Target、共享 Scenario、构建图、
runner、Admission 或 production source。保留的 Target/Both 记录来自上一轮
GUI Debug 修复工作树。

原始证据见
[sim_host_gui_debug_and_primary_evidence_20261130](../../../services/multisim/test/docs/evidence/sim_host_gui_debug_and_primary_evidence_20261130/README.md)。

## 四、未完成与最终状态

- 已完成：Windows VS Code Testing panel 的人工 C0 Debug Test、Call
  Stack/Variables 观察及沿 Core → Manager → Controller 的单步；来源为
  架构负责人确认。
- 未重新开启：Legacy O0/no-LTO 调试构建；仍受既有产品符号闭包限制。
- 未更改：Legacy Admission、Profile 语义、生产业务、Golden、Oracle、G2a
  immutable reference。

最终双轨结论：

```text
GUI_DEBUG_READY
+
LEGACY_PRIMARY_EVIDENCE_HARDENED
```

统一专项结论：

```text
GUI_DEBUG_AND_LEGACY_PRIMARY_EVIDENCE_COMPLETE
```

该结论仅关闭两个测试工程专项，不表示 M9 Architecture Ready、产品构建、
真实设备或 HIL 已验收。

