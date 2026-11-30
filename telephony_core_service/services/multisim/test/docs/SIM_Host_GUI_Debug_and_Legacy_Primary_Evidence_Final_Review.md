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

### GUI 实际验收

本轮能够发现真实 Windows Code 窗口，但无法可靠控制目标窗口：同名
`core_service_sim.cpp` 的已有 G2a tab、Quick Open 与窗口焦点交互会落到
错误标签/前台窗口，继续发送键存在改变用户断点的风险。因此停止 UI
自动化，没有把截图、CLI 或 command palette 输出冒充 Testing panel Debug
Test。实际 GUI Run/Debug、Call Stack/Variables 面板及按钮 Step/Continue
均标记 **`GUI_NOT_RUN`**。

自动化证据仍为：

- Core 函数与源码行断点 PASS；
- CLI LLDB 观察 `slotId=1`；
- Step Into SimManager 后 `isUserSet=true`；
- Step Into MultiSimController PASS；
- 十个生产阶段断点、正常退出 0 PASS；
- Legacy/Target `test.py debug` PASS；
- Prepare Legacy/Target、符号/源码行 provenance PASS。

最终 GUI 结论：

**`GUI_DEBUG_FIX_READY_PENDING_GUI_VALIDATION`**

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
| GUI actual Testing Debug Test | NOT_RUN |

本轮不重跑 Target/Both，因为变化仅位于 Legacy
`primary_initialization_test.cpp`；不涉及 Target、共享 Scenario、构建图、
runner、Admission 或 production source。保留的 Target/Both 记录来自上一轮
GUI Debug 修复工作树。

原始证据见
[sim_host_gui_debug_and_primary_evidence_20261130](evidence/sim_host_gui_debug_and_primary_evidence_20261130/README.md)。

## 四、未完成与最终状态

- 未完成：Windows VS Code Testing panel 的人工 Debug Test、Call
  Stack/Variables 面板观察、按钮 Step/Continue。
- 未重新开启：Legacy O0/no-LTO 调试构建；仍受既有产品符号闭包限制。
- 未更改：Legacy Admission、Profile 语义、生产业务、Golden、Oracle、G2a
  immutable reference。

最终双轨结论：

```text
GUI_DEBUG_FIX_READY_PENDING_GUI_VALIDATION
+
LEGACY_PRIMARY_EVIDENCE_HARDENED
```

