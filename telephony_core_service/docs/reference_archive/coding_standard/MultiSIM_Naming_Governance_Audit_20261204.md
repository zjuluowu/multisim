# MultiSIM 命名治理审计（2026-12-04）

## 范围与基线

- 基线：`da77b54c0631c99df8ae284c5851342532c0e5d4`
- 生产范围：`services/multisim/` 下 109 个 C++ 头/源文件。
- 测试范围：`services/multisim/test/` 下活动测试、Fixture、Fake/Mock、Host 端口和架构脚本。
- 排除：历史 `test/docs/archive/`、`test/docs/evidence/`、Legacy 生产源码以及冻结 GoogleTest/Oracle ID。

治理为纯标识符重构；控制流、条件、锁域、所有权、状态机、调用顺序、错误码、通知顺序和协议字段不变。

## 业务语义映射

| 历史代号 | 实际含义 | 最终代码名称 |
| --- | --- | --- |
| C0 | 目标已在主 modem 上时的 Primary 参数/通知投影；记录原请求、逐键参数效果、通知阶段和未完成责任，不是 Radio 切换回执。 | `SimPrimaryProjectionReceipt`、`SimPrimaryProjectionStage` |
| `C0ParameterKey/Operation/Outcome/Evidence` | Primary 与默认 Data 参数逐键写入的原操作关联及效果证据。 | `SimTrackedParameterKey`、`SimTrackedParameterOperation`、`SimTrackedParameterOutcome`、`SimTrackedParameterEvidence` |
| C1 | `CHECK -> UPDATE -> COMPLETE` Radio 协议轮次、成员集合、重试、超时和关闭恢复。 | `SimRadioProtocolRoundRecovery`、`AdvanceProtocolPhase`、`RecoverProtocolRound`、`HasCompletedProtocolReceipts` |

完整旧名到新名映射见
[`multisim_naming_governance_20261204_map.json`](../../../services/multisim/test/cases/architecture/multisim_naming_governance_20261204_map.json)。
生产源码指纹见
[`multisim_naming_governance_20261204_source_evolution.json`](../../../services/multisim/test/cases/architecture/multisim_naming_governance_20261204_source_evolution.json)。

## 统计

统计由基线声明扫描、Clang 语义字段清单及实际 Diff 得出。类型行统计按声明位置，成员统计同时保留唯一标识符数和发生次数。

| 类别 | 原有问题 | 已整改 | 保留例外 |
| --- | ---: | ---: | ---: |
| 类 | 78 个声明位置 | 78 | 5 个 Legacy/OpenHarmony 前置声明 |
| 结构体 | 170 个声明位置 | 170 | 0 |
| 枚举 | 53 个声明位置 | 53 | 0 |
| 类型别名 | 16 个声明位置 | 16 | 2 个仅限 G2a 不可变 Host 参考源的受保护条件别名 |
| 类成员 | 163 个唯一旧标识符，2465 次引用 | 全部 | 0 |
| 结构体字段及嵌套字段 | 1746 个语义数据成员 | 全部 | 外部第三方/平台桩字段不纳入 Target |
| 全局变量 | 0 个现存问题 | 0 | 0 |
| 内部阶段标识符 | 50 个唯一标识符，504 次生产/测试引用 | 全部 | 文档、历史证据、冻结测试 ID |
| 局部变量/参数/函数名 | 代表性高风险上下文全部整改 | 含 `AdmitModuleCall`、`WritePrimaryPreferenceBeforeDedicatedSwitch`、Primary Radio/Receipt 路径 | 1456 个候选短作用域局部名按类型、锁对象及相邻调用人工分类后保留 |

按目录修改文件数：

| 目录 | 文件数 |
| --- | ---: |
| `account` | 33 |
| `card` | 25 |
| `device` | 4 |
| `infrastructure` | 26 |
| `role_assignment` | 19 |
| `test` | 98 |

## 代表性整改

```cpp
// Before
std::optional<ModuleCall> SimModule::AdmitModuleCall(bool originalOnly);
std::lock_guard<std::mutex> guard(admissionMutex_);

// After
std::optional<SimModuleCallLease> SimModule::AdmitModuleCall(
    SimModuleCallAdmission simModuleCallAdmission);
std::lock_guard<std::mutex> simModuleAdmissionGuard(simModuleAdmissionMutex_);
```

```cpp
// Before
std::optional<bool> AssignmentService::WritePreferenceBeforeDedicatedSwitch(
    PrimarySwitchStartContext &context, StepRef &step, ... &guard);

// After
std::optional<bool> SimAssignmentService::WritePrimaryPreferenceBeforeDedicatedSwitch(
    SimPrimarySwitchStartContext &simPrimarySwitchContext,
    SimStepRef &simPrimaryPreferenceStep,
    std::unique_lock<std::recursive_mutex> &simPrimaryCommitGuard);
```

`C0Receipt` 原先记录的是“目标 Primary 参数和通知投影”的执行收据，不表示设备切换收据，最终名称为
`SimPrimaryProjectionReceipt`。对应 `ReadC0Receipt`、`ReconcileC0Parameter`、`SupportsTrackedC0`、
`WriteC0Parameter` 等完整映射到 `ReadPrimaryProjectionReceipt`、`ReconcileTrackedParameter`、
`SupportsTrackedParameterEvidence`、`WriteTrackedParameter`。

## 自动化与例外

- `check_cpp_naming.py` 检查生产类型 `Sim` 前缀、数据成员 `sim..._`、`g_sim...` 全局变量及
  C0/C1/G1/M1 阶段代号。
- 该检查器已接入 `check_test_integrity.py`。
- `check_structure.py` 与 `check_directory_migration.py` 使用批准的旧名映射，将当前源码逐 token
  规范化回修改前版本，并要求令牌顺序和布局完全一致。
- 5 个 OpenHarmony/Legacy 外部前置声明保持原名。
- 2 个 `SIM_G2A_REFERENCE_COMPAT` 条件别名仅供不可变 G2a Host 参考源编译，不参与生产语义。
- 冻结测试 ID、Oracle 场景、IPC/持久化字段和历史文档保留 C0/C1 追溯标签。

## 验证

- Target Host：287/287 PASS；完整 `all --backend target` PASS。
- Legacy Host：164/164 PASS；完整 `all --backend legacy` PASS。
- Both：Target Host 287/287、Legacy Host 164/164，合计 451/451 PASS；完整
  `all --backend both`、冻结 Oracle、Legacy/Target differential 和迁移等价检查全部 PASS。
- ASan Target：287/287 PASS。
- TSan Target：287/287 PASS。
- 架构：结构、语言、迁移、目录、独立规则、独立 109 单元语法及 GN 64 actions PASS。
- 命名、完整性、测试追溯、technical：PASS。
- 独立反审：初次发现同名 inline 字段和架构豁免过宽；二者已修复并二次复审，结论为无剩余高置信问题。

## Legacy 生命周期专项收口

Both 的剩余失败被确定为 Host Fixture 复用缺陷，而非 Legacy 生产代码、业务断言或 Oracle
差异：

- `ShutdownContract.HDestroyAndCreateNewGraph` 在 `single-active` 下隔离执行与整组均通过；
  `dual-active-primary0` 下首次完整初始化会在 `StartLockedCard` 结束时安装严格的
  `SetPrimarySlot`、`GetRadioProtocol`、`SetRadioProtocol` 零调用约束。
- 同一测试随后销毁首个真实 graph 并创建 replacement graph。第二代正常 bootstrap I/O
  命中第一代残留的零调用约束，导致 `StartLockedCard()` 在 replacement 初始化时失败；同时触发
  迁移基线中已记录的 `FAIL -> PASS` 批准修复检查失败。
- `PrimaryEnvironment` 现按 graph generation 重新配装仅限 bootstrap 阶段的 RIL
  expectations，并在每次 `StartLockedCard` 入口重置 account、slot、status queue 和 update
  generation-local evidence。首次与 replacement 准备完成后仍立即安装相同零调用约束，业务测试的
  严格边界、GoogleTest ID 和 Oracle 断言均未削弱。
- 收口矩阵：单模 `ShutdownContract.*` 8/8 PASS；双模 `ShutdownContract.*` 8/8 PASS；
  完整 Both 451/451 PASS；Oracle differences 0；migration-equivalence、profile-safety、
  architecture、technical、integrity、device-static 和 mutation 全部 PASS。
- 修复仅涉及 `test/framework/internal/host/primary/primary_environment.h` 与
  `test/cases/internal/shutdown_test.cpp`，未修改 Legacy 或 Target 生产源码。
