# SIM 多卡业务迁移与开发任务

从[迁移总览](reference_archive/tasks/SIM_Multisim_Migration_Development_Guide.md)选择业务领域。各领域按业务职责列出任务，并保留已批准的父包归属和任务编号。

<a id="business-tasks"></a>

## 使用任务卡

1. 在[任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)定位 `tasks[任务编号]`。卡片给出开工所需的入口。完整业务契约、代码范围、阶段、依赖、证据、用例和命令按该条目及关联 `behavior_facts`、`writer_units` 核对。
2. **范围。** “Target”列出 Owner、计划位置和可复用实现，计划位置可能尚未建目录。生产和测试只改 `permitted_scope` 及获授权的相关部分，证据与状态登记回 JSON 和变化报告。共享文件交 `shared_file_ownership` 指定维护者。Legacy 生产代码、冻结输入和 Golden 按 [AGENTS.md](../AGENTS.md) 保护。
3. **依赖。** 前置是 `depends_on` 的硬边，约束进入实现或验收（个别 T1/T2 门禁看任务记录）。后续列直接消费任务。并行候选只表示可协调的工作，实际在各自硬前置、接口冻结、共享文件和当前授权允许时推进。Wave 用于排期，无新增硬前置的任务复用 M9 基础。
4. **测试。** 用 `commands` 确认现有 Legacy/Target 的实际后端、Fixture、ELF 和用例。现有样板的证明范围按证据使用。按卡片验收断言检查正常、失败、边界与适用的并发和关闭；优先用同输入验证 Legacy 外在行为及 Target 正式对象图。只有已注册且适用的 Scenario 才能执行 Both/Oracle；记录无入口或覆盖的缺口，批准差异使用对应 CD。拟新增测试在实现与注册后才用 `proposal_commands`。
5. **完成。** 逐项满足卡片断言，按任务提交最小修改、适用的构建/静态检查、真实入口回归、差分和原始证据；产品门禁各自验收。适用的 T4 由独立审查人复核整个 Diff。记录执行 SHA、环境、命令、后端、输入与输出。详见[完成标准](#delivery-checks)。

源码锚点按 JSON 的固定基线给出，当前工作树打开链接后以符号和调用关系复核。选择任务后直接使用[统一 AI 提示词](reference_archive/tasks/SIM_Multisim_Migration_Development_Guide.md#ai-task-prompt)。构建、验证和调试入口见[测试工程](../services/multisim/test/README.md)。

<a id="account-tasks"></a>

## 账户、绑定、资料与 IMS 偏好

旧流程由 SimManager、MultiSimController 和 MultiSimMonitor 查询、建行、更新资料并重载。Target 由 Account 接纳 Binding、账户资料和逐字段持久化，通过 Card 观察识别卡和通过 Role Assignment 取得角色投影。重点覆盖稀疏身份、读写次序、原票恢复和换卡。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#topology)和[测试入口](../services/multisim/test/README.md)。

任务 · [P1.1-T01](#p11-t01) · [P1.1-T02](#p11-t02) · [P1.1-T03](#p11-t03) · [P1.2-T01](#p12-t01) · [P1.2-T02](#p12-t02) · [P1.3-T01](#p13-t01) · [P1.3-T02](#p13-t02) · [P1.4-T01](#p14-t01) · [P1.4-T02](#p14-t02)

<a id="p11-t01"></a>

### P1.1-T01 GetSlotId/GetSimId/GetTargetSimId 与历史查询

- **目标。** 迁移并验证 GetSlotId/GetSimId/GetTargetSimId 与历史查询的兼容行为。
- **Legacy。** 按缓存顺序取首个 active 匹配。历史记录可无当前绑定，持久 simId 不从索引推导。 [`CoreServiceStub::OnGetSlotId`（基线 820 行）](../services/core/src/core_service_stub.cpp)、[`MultiSimController::GetTargetSimId`（基线 1270 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account`](../services/multisim/account)。`account/`，复用 AccountRegistry、BindingIndex、TopologyService、AccountStoreAdapter。 [`account_registry.cpp`](../services/multisim/account/account_registry.cpp)、[`topology_service.cpp`](../services/multisim/account/topology_service.cpp)
- **修改范围。** 生产限 `account/account_registry.cpp`、`account/binding_index.cpp`、`account/topology_service.cpp`、`account/legacy_entry.h`。测试拟新增 `cases/target/migration/p1_1_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P1.2-T01](#p12-t01)、[P1.2-T02](#p12-t02)、[P6.6-T01](#p66-t01)、[P7.3](#p73)。并行候选为 `P2.1-T01`、`P2.1-T02`、`P2.2-T01`、`P2.2-T02`、`P2.4-T01`、`P2.4-T02`、`P6.3-T01`、`P6.4-T01`、`P6.5-T01`。
- **验证与完成。** 可先查看 `RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind`。当前任务无登记 Both，按后端保留断言和缺项。验收项为用 7/101 验证活动槽、首命中、历史无绑定、Reload 前后及原槽被占时的持久身份。比较 GetSimId 的卡/槽/ICCID 顺序、GetTargetSimId 的 ARGUMENT_INVALID/out=0、列表业务与传输返回、读路径副作用及 CD-04 批准差分。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json) · [专项契约](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-04)

<a id="p11-t02"></a>

### P1.1-T02 单字段 Store CRUD

- **目标。** 迁移并验证 单字段 Store CRUD。
- **Legacy。** 旧入口按权限、租约、卡态和槽解析顺序进入单列写；Provider 返回 0 仍进入缓存阶段，稀疏 ID 有写后错误待裁决。 [`MultiSimController::SetShowName`（基线 1836 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account`](../services/multisim/account)。`account/`，复用 AccountRegistry、BindingIndex、TopologyService、AccountStoreAdapter。 [`account_store_adapter.cpp`](../services/multisim/account/account_store_adapter.cpp)
- **修改范围。** 生产限 `account/account_store_adapter.cpp`、`account/account_store_adapter.h`、`account/account_store.h`、`account/topology_metadata.cpp`。测试拟新增 `cases/target/migration/p1_1_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P1.1-T03](#p11-t03)、[P1.3-T01](#p13-t01)、[P1.3-T02](#p13-t02)、[P3.2-T01](#p32-t01)、[P3.2-T02](#p32-t02)、[P7.3](#p73)。并行候选为 `P2.1-T01`、`P2.1-T02`、`P2.2-T01`、`P2.2-T02`、`P2.4-T01`、`P2.4-T02`、`P6.3-T01`、`P6.4-T01`、`P6.5-T01`。
- **验证与完成。** 可先查看 `AccountProviderHost.AdapterFailedWriteWithMatchingReadBackStaysUnknown`。Both 见 `SIM023-LEGACY-ACCOUNT-METADATA-DUAL` 及 JSON 的适用范围。验收项为分别观察 Provider 调用与实际提交、Current/Historical、业务回调和通知。验证前置零写、原始 -1/0/1、101@1 且 Historical 长度 2 的写后错误及重试、读/建行的 identity 和 Close/Release、不覆盖角色列。兼容差异等裁决。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json) · [专项契约](reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)

<a id="p11-t03"></a>

### P1.1-T03 身份未知的原票恢复

- **目标。** 迁移并验证 身份未知的原票恢复。
- **Legacy。** 按同 ICCID 复用身份或写入后重载；加载通知和查询结果要与 Provider 真实效果分别观察。 [`MultiSimController::InitIccId`（基线 425 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account`](../services/multisim/account)。`account/`，复用 AccountRegistry、BindingIndex、TopologyService、AccountStoreAdapter。 [`topology_service.cpp`](../services/multisim/account/topology_service.cpp)、[`discovery_observation_ledger.cpp`](../services/multisim/account/discovery/discovery_observation_ledger.cpp)
- **修改范围。** 生产限 `account/topology_service.cpp`、`account/topology_service.h`、`account/discovery/discovery_observation_ledger.cpp`、`account/discovery/discovery_observation_ledger.h`。测试拟新增 `cases/target/migration/p1_1_t03_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.1-T02](#p11-t02)。后续为 [P7.3](#p73)。并行候选为 `P2.3-T01`、`P2.3-T02`、`P2.5-T01`、`P3.4-T01`、`P4.3-T01`、`P4.3-T02`、`P5.1-T01`、`P6.6-T01`。
- **验证与完成。** 可先查看 `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding`。当前任务无登记 Both，按后端保留断言和缺项。验收项为验证 Unknown 重复观察写数 1 且可查原票、正确证明后仍有效的原 Session 恰好发布一次 Binding、失效只结原票不覆盖新身份、读/汇合不伪造归因，以及 A 预留、CloseReceipt 和实际 Drain 状态。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p12-t01"></a>

### P1.2-T01 探测与缺卡投影

- **目标。** 迁移并验证 探测与缺卡投影。
- **Legacy。** 旧匹配使用持久身份，空槽继续提供默认展示；展示占位与接纳 Binding 各按原条件处理。 [`MultiSimController::InitIccId`（基线 425 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account/discovery`](../services/multisim/account/discovery)。`account/discovery/`，复用根部 Registry/Store 与 DiscoveryObservationLedger。 [`discovery_observation_ledger.cpp`](../services/multisim/account/discovery/discovery_observation_ledger.cpp)
- **修改范围。** 生产限 `account/discovery/`。测试拟新增 `cases/target/migration/p1_2_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.1-T01](#p11-t01)、[P2.1-T02](#p21-t02)。后续为 [P1.2-T02](#p12-t02)、[P7.3](#p73)。并行候选为 `P2.3-T01`、`P2.3-T02`、`P2.5-T01`、`P3.4-T01`、`P4.3-T01`、`P4.3-T02`、`P5.1-T01`、`P6.6-T01`。
- **验证与完成。** 可先查看 `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding`。当前任务无登记 Both，按后端保留断言和缺项。验收项为有行/无行/可信 ABSENT，区分占位展示与已接纳绑定。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p12-t02"></a>

### P1.2-T02 当前/历史 Reload 原子接纳

- **目标。** 迁移并验证 当前/历史 Reload 原子接纳。
- **Legacy。** 旧当前和全量缓存分别读取排序；重载并发下保留合法新字段和角色。 [`MultiSimController::InitData`（基线 235 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account/discovery`](../services/multisim/account/discovery)。`account/discovery/`，复用根部 Registry/Store 与 DiscoveryObservationLedger。 [`account_registry.cpp`](../services/multisim/account/account_registry.cpp)
- **修改范围。** 生产限 `account/discovery/`。测试拟新增 `cases/target/migration/p1_2_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.1-T01](#p11-t01)、[P2.1-T02](#p21-t02)、[P1.2-T01](#p12-t01)。后续为 [P3.2-T01](#p32-t01)、[P3.2-T02](#p32-t02)、[P6.4-T02](#p64-t02)、[P7.3](#p73)。并行候选为 `P2.5-T02`、`P2.6-T01`、`P2.6-T02`、`P2.6-T04`、`P3.4-T02`、`P5.1-T02`。
- **验证与完成。** 可先查看 `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding`。当前任务无登记 Both，按后端保留断言和缺项。验收项为乱序读、源用户切换、探测写与快照竞争，保留合法新字段/角色。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p13-t01"></a>

### P1.3-T01 在位、历史标签和 eSIM 资料

- **目标。** 迁移并验证 在位、历史标签和 eSIM 资料。
- **Legacy。** 读取区分在位与历史资料；历史标签不要求当前 Binding，未知 ICCID 按 CD-01。 [`MultiSimController::SetShowName`（基线 1836 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account`](../services/multisim/account)。`account/profile/`（按实际职责从现有根部实现迁出，根部预算为净值）。 [`set_show_number_use_case.cpp`](../services/multisim/account/number/set_show_number_use_case.cpp)、[`topology_metadata.cpp`](../services/multisim/account/topology_metadata.cpp)
- **修改范围。** 生产限 `account/`。测试拟新增 `cases/target/migration/p1_3_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.1-T02](#p11-t02)。后续为 [P7.3](#p73)。并行候选为 `P2.3-T01`、`P2.3-T02`、`P2.5-T01`、`P3.4-T01`、`P4.3-T01`、`P4.3-T02`、`P5.1-T01`、`P6.6-T01`。
- **验证与完成。** 已取证入口 legacy `RealSimPrimary.UnknownIccidLabelCanSucceedWithoutChangingAccount`、target `AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding`，用例边界和命令见 JSON。验收项为已知历史 ICCID 无 Binding 可写标签。未知 ICCID 遵守 CD-01。资料字段不覆盖角色。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json) · [专项契约](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-01)

<a id="p13-t02"></a>

### P1.3-T02 IMS 偏好接口回归

- **目标。** 复用样板并验证 IMS 偏好接口回归。
- **Legacy。** 读写按当前 ICCID 和 Provider 返回；无 Binding 按 CD-02，绑定切换保持原字段目标。 [`MultiSimController::SaveImsSwitch`（基线 1956 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account`](../services/multisim/account)。`account/profile/`（按实际职责从现有根部实现迁出，根部预算为净值）。 [`set_show_number_use_case.cpp`](../services/multisim/account/number/set_show_number_use_case.cpp)、[`legacy_account_entry.cpp`](../services/multisim/infrastructure/compatibility/api/legacy_account_entry.cpp)
- **修改范围。** 生产限 `account/`。测试先复用既有 Host 回归，新增项按 JSON 条件，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.1-T02](#p11-t02)。后续为 [P7.3](#p73)。并行候选为 `P2.3-T01`、`P2.3-T02`、`P2.5-T01`、`P3.4-T01`、`P4.3-T01`、`P4.3-T02`、`P5.1-T01`、`P6.6-T01`。
- **验证与完成。** 已取证入口 target `AF2ImsPreference.MissingBindingDoesNotAddressEmptyIccid`、legacy `RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource`，用例边界和命令见 JSON。验收项为无 Binding 返回 CD-02 双值且零 Provider。绑定切换后旧写只归原字段。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json) · [专项契约](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-02)

<a id="p14-t01"></a>

### P1.4-T01 初始化号码与顺序回退

- **目标。** 迁移并验证 初始化号码与顺序回退。
- **Legacy。** 先读卡号码，再回退账户缓存及 IMS 电话号；保留空值和实际来源优先级。 [`MultiSimController::GetShowNumber`（基线 1731 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account/number`](../services/multisim/account/number)。`account/number/`，复用 已有 ShowNumber 用例、查询和 RuntimePort，卡侧写入归 P2。 [`set_show_number_use_case.cpp`](../services/multisim/account/number/set_show_number_use_case.cpp)、[`show_number_query.cpp`](../services/multisim/account/number/show_number_query.cpp)
- **修改范围。** 生产限 `account/number/`。测试拟新增 `cases/target/migration/p1_4_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.6-T02](#p26-t02)。后续为 [P2.7-T01](#p27-t01)、[P7.3](#p73)。并行候选为 `P2.6-T03`、`P3.2-T01`、`P3.2-T02`、`P4.1-T01`、`P4.1-T02`、`P4.2-T01`、`P4.2-T02`、`P4.4-T01`、`P4.4-T02`、`P4.5-T01`、`P4.5-T02`、`P4.6-T01`、`P4.6-T02`、`P5.2-T01`、`P5.2-T02`、`P5.3-T01`、`P5.3-T02`、`P6.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.AccountMetadataUsesLegacyPredicatesAndFieldCaches`。Both 见 `SIM023-LEGACY-ACCOUNT-METADATA-DUAL` 及 JSON 的适用范围。验收项为EF/MSISDN/IMPU/库值用不同值，断言被读分支、优先级和空串行为。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p14-t02"></a>

### P1.4-T02 后台号码回写

- **目标。** 迁移并验证 后台号码回写。
- **Legacy。** 旧号码先写卡后写库，失败可能已有部分效果；后台写按 CD-03 固定原目标。 [`MultiSimController::SetShowNumberToDB`（基线 1785 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account/number`](../services/multisim/account/number)。`account/number/`，复用 已有 ShowNumber 用例、查询和 RuntimePort，卡侧写入归 P2。 [`set_show_number_use_case.cpp`](../services/multisim/account/number/set_show_number_use_case.cpp)
- **修改范围。** 生产限 `account/number/`。测试拟新增 `cases/target/migration/p1_4_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.6-T02](#p26-t02)。后续为 [P2.7-T01](#p27-t01)、[P7.3](#p73)。并行候选为 `P2.6-T03`、`P3.2-T01`、`P3.2-T02`、`P4.1-T01`、`P4.1-T02`、`P4.2-T01`、`P4.2-T02`、`P4.4-T01`、`P4.4-T02`、`P4.5-T01`、`P4.5-T02`、`P4.6-T01`、`P4.6-T02`、`P5.2-T01`、`P5.2-T02`、`P5.3-T01`、`P5.3-T02`、`P6.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.AccountMetadataUsesLegacyPredicatesAndFieldCaches`。Both 见 `SIM023-LEGACY-ACCOUNT-METADATA-DUAL` 及 JSON 的适用范围。验收项为任务实际执行时冻结目标，卡写失败和原独立回写分别观察。按 CD-03 拒绝污染新 Binding。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json) · [专项契约](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-03)

<a id="card-tasks"></a>

## 卡状态、安全、EF 与 Records

旧 SimStateManager、SimStateHandle、FileController 和 Records 处理卡态、锁止、命令及卡文件回包。Target 复用 Card Session、LoadSession 和 Device 资格，将卡态观察交 Account。验证真实命令顺序、输出哨兵、原会话和相邻槽隔离。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#runtime)和[测试入口](../services/multisim/test/README.md)。

任务 · [P2.1-T01](#p21-t01) · [P2.1-T02](#p21-t02) · [P2.3-T01](#p23-t01) · [P2.3-T02](#p23-t02) · [P2.4-T01](#p24-t01) · [P2.4-T02](#p24-t02) · [P2.5-T01](#p25-t01) · [P2.5-T02](#p25-t02) · [P2.6-T01](#p26-t01) · [P2.6-T02](#p26-t02) · [P2.6-T03](#p26-t03) · [P2.6-T04](#p26-t04) · [P2.7-T01](#p27-t01)

<a id="p21-t01"></a>

### P2.1-T01 卡状态、锁因与卡型查询

- **目标。** 迁移并验证 卡状态、锁因与卡型查询。
- **Legacy。** 无卡时有卡查询可返回 OK 并保留 out，Core 自行初始化 false；卡态和卡型分别按原错误与哨兵返回。 [`SimManager::HasSimCard`（基线 186 行）](../services/sim/src/sim_manager.cpp)
- **Target。** Card · [`card/state`](../services/multisim/card/state)。CardObservationRuntime 以固定槽、应用与原 Session 接纳，SessionRegistry 持内部锁态，Binding 另属 Account。Legacy 公开状态和卡型的接线尚待验证。 [`session_registry.cpp`](../services/multisim/card/state/session_registry.cpp)
- **修改范围。** 生产限 `card/state/`。测试拟新增 `cases/target/migration/p2_1_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P2.3-T01](#p23-t01)、[P2.3-T02](#p23-t02)、[P2.5-T01](#p25-t01)、[P2.5-T02](#p25-t02)、[P4.3-T01](#p43-t01)、[P4.3-T02](#p43-t02)、[P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.2-T01`、`P2.2-T02`、`P6.3-T01`、`P6.4-T01`、`P6.5-T01`。
- **验证与完成。** 已取证入口 target `AF2UnlockPin.PreIdentityApplicationCompletesInlineAndMovesOnlyToNotReady`、legacy `ShutdownExtra.StateQueriesPreserveCallerOutputOnUnavailableSlot`，用例边界和命令见 JSON。验收项为按源码矩阵验证物理卡/eSIM UNKNOWN、无卡/非法槽/未初始化的四项返回及 out、PIN/PUK/个性化锁因、同 raw 类型与换卡。分开断言真实 Registry/Observer、重复观察及邻槽。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p21-t02"></a>

### P2.1-T02 可信拔卡与映射代次

- **目标。** 迁移并验证 可信拔卡与映射代次。
- **Legacy。** 状态回复受请求序号、SenseSwitch 和指定 ICCID 等过滤。设备 ABSENT、软件映射 ABSENT 和 UNKNOWN 有不同的清理/发布条件。 [`SimStateHandle::GetSimCardData`（基线 640 行）](../services/sim/src/sim_state_handle.cpp)
- **Target。** Card · [`card/state`](../services/multisim/card/state)。CardObservationRuntime 持锁接纳并更新 SessionRegistry。Account 在自身提交域消费原 Session 与序号，BindingIndex 按原来源和 revision 撤销。 [`session_registry.cpp`](../services/multisim/card/state/session_registry.cpp)、[`card_observation_runtime.cpp`](../services/multisim/card/runtime/card_observation_runtime.cpp)
- **修改范围。** 生产限 `card/state/`。测试复用已登记 D1～D5 用例，新增测试按 JSON 范围，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P1.2-T01](#p12-t01)、[P1.2-T02](#p12-t02)、[P3.1-T01](#p31-t01)、[P3.1-T02](#p31-t02)、[P5.1-T01](#p51-t01)、[P5.1-T02](#p51-t02)、[P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.2-T01`、`P2.2-T02`、`P6.3-T01`、`P6.4-T01`、`P6.5-T01`。
- **验证与完成。** 现有 `MigrationP21T02.PreservesCharacterizedBehavior`、`SimAdvancedTest.MappingAbsentDoesNotAdvanceDeviceStatusWatermark`，其余按 JSON 定位。D3 仅覆盖受控组件，Monitor 与 Provider 同轨交错仍需验证。验收项为用两槽 g1/g2 验证晚到旧 Session 保留 g2 完整 BindingRef 和邻槽、可信当前失效只撤对应 Binding。分别确认映射人工 ABSENT、过期设备回复、标志部分失败、UNKNOWN、过滤与重复状态的可观察副作用及通知偏序。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p23-t01"></a>

### P2.3-T01 PIN2/PUK2 与改 PIN/锁状态

- **目标。** 迁移并验证 PIN2/PUK2 与改 PIN/锁状态。
- **Legacy。** 缺 Handle 返回 LOCAL_PTR_NULL；等待按原响应给出业务错误和剩余次数，执行无须先有有效 simId。 [`SimStateManager::UnlockPin2`（基线 408 行）](../services/sim/src/sim_state_manager.cpp)
- **Target。** Card · [`card/security`](../services/multisim/card/security)。`card/security/`，复用卡会话、原请求及设备资源。 [`pin_requests.h`](../services/multisim/card/security/pin_requests.h)
- **修改范围。** 生产限 `card/security/`。测试拟新增 `cases/target/migration/p2_3_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T01](#p21-t01)、[P2.2-T01](#p22-t01)。后续为 [P2.7-T01](#p27-t01)、[P4.1-T01](#p41-t01)、[P4.1-T02](#p41-t02)、[P7.3](#p73)。并行候选为 `P1.1-T03`、`P1.2-T01`、`P1.3-T01`、`P1.3-T02`、`P3.4-T01`、`P6.6-T01`。
- **验证与完成。** 可先查看 `AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract`。当前任务无登记 Both，按后端保留断言和缺项。验收项为独立于 PIN1，校验剩余次数、错误顺序、乱序回包及无 simId。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p23-t02"></a>

### P2.3-T02 个性化锁、认证及 SIM IO

- **目标。** 迁移并验证 个性化锁、认证及 SIM IO。
- **Legacy。** 认证、个性化与 SIM IO 保留各自包装返回、状态字、载荷和超时效果。 [`SimStateManager::SimAuthentication`（基线 561 行）](../services/sim/src/sim_state_manager.cpp)
- **Target。** Card · [`card/security`](../services/multisim/card/security)。`card/security/`，复用卡会话、原请求及设备资源。 [`pin_requests.h`](../services/multisim/card/security/pin_requests.h)
- **修改范围。** 生产限 `card/security/`。测试拟新增 `cases/target/migration/p2_3_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T01](#p21-t01)、[P2.2-T01](#p22-t01)。后续为 [P2.7-T01](#p27-t01)、[P7.3](#p73)。并行候选为 `P1.1-T03`、`P1.2-T01`、`P1.3-T01`、`P1.3-T02`、`P3.4-T01`、`P6.6-T01`。
- **验证与完成。** 可先查看 `AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract`。当前任务无登记 Both，按后端保留断言和缺项。验收项为锁类型与 AID，保留 sw1/sw2 和包装返回，禁止诊断持久化认证数据。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p24-t01"></a>

### P2.4-T01 GSM/CPHS/号码纯解码

- **目标。** 迁移并验证 GSM/CPHS/号码纯解码。
- **Legacy。** CPHS 遇首个 FF 截断，保留 ESC 与半字节行为。GSM7/UCS 和号码坏码前缀仍需确定向量。 [`SIMUtils::Cphs7bitConvertToString`（基线 234 行）](../services/sim/src/sim_utils.cpp)、[`SimFileParse::ParseSpn`（基线 30 行）](../services/sim/src/sim_file_parse.cpp)
- **Target。** Card · `card/records/codec/`（计划）。 [`records`](../services/multisim/card/records)
- **修改范围。** 生产限 `card/records/codec/`。测试拟新增 `cases/target/migration/p2_4_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P2.6-T04](#p26-t04)、[P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.2-T01`、`P2.2-T02`、`P6.3-T01`、`P6.4-T01`、`P6.5-T01`。可与 [P2.4-T02](#p24-t02)按独立切片并行取证。
- **验证与完成。** Legacy [`SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte`](../services/multisim/test/cases/internal/primary_initialization_test.cpp) 已注册。Target `MigrationP24T01.PreservesCharacterizedBehavior` 待实现与注册，目前无 Both；为剩余纯解码向量补 Legacy 和 Target 的字节级 Oracle。验收项为首 FF、扩展 ESC、连续 ESC、奇数半字节。保留字节级 Oracle。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json) · [Card/Records 设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#runtime)

<a id="p24-t02"></a>

### P2.4-T02 PLMN/TLV/ASN.1 纯解析

- **目标。** 迁移并验证 PLMN/TLV/ASN.1 纯解析。
- **Legacy。** 解析要保留原截断、边界和部分输出行为；ASN.1 诊断值与业务返回分别取证。 [`EsimFile::ProcessLoadBoundProfilePackage`（基线 2114 行）](../services/sim/src/esim_file.cpp)、[`EsimFile::ProcessAuthenticateServer`（基线 3036 行）](../services/sim/src/esim_file.cpp)
- **Target。** Card · `card/records/codec/`（计划）。
- **修改范围。** 生产限 `card/records/codec/`。测试拟新增 `cases/target/migration/p2_4_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P4.5-T01](#p45-t01)、[P4.5-T02](#p45-t02)、[P4.6-T01](#p46-t01)、[P4.6-T02](#p46-t02)、[P5.3-T01](#p53-t01)、[P5.3-T02](#p53-t02)、[P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.2-T01`、`P2.2-T02`、`P6.3-T01`、`P6.4-T01`、`P6.5-T01`。可与 [P2.4-T01](#p24-t01)按独立切片并行取证。
- **验证与完成。** JSON 未列本任务已注册的精确用例。先为 PLMN/TLV/ASN.1 保留边界输入、原返回和部分结果 Oracle。验收项为截断、填充、长度边界与未知 tag。公共 utils 维持原链接归属。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p25-t01"></a>

### P2.5-T01 卡型/AID 与透明 EF

- **目标。** 迁移并验证 卡型/AID 与透明 EF。
- **Legacy。** 按卡型和 AID 选择既有文件路径；状态字、请求长度和回包顺序可观察。 [`SimFileManager::InitIccFileController`（基线 154 行）](../services/sim/src/sim_file_manager.cpp)
- **Target。** Card · `card/records/files/`（计划）。
- **修改范围。** 生产限 `card/records/files/`。测试拟新增 `cases/target/migration/p2_5_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T01](#p21-t01)、[P2.2-T01](#p22-t01)。后续为 [P2.5-T02](#p25-t02)、[P2.6-T01](#p26-t01)、[P2.6-T02](#p26-t02)、[P2.6-T03](#p26-t03)、[P2.6-T04](#p26-t04)、[P7.3](#p73)。并行候选为 `P1.1-T03`、`P1.2-T01`、`P1.3-T01`、`P1.3-T02`、`P3.4-T01`、`P6.6-T01`。
- **验证与完成。** 可先查看 `RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses`。当前任务无登记 Both，按后端保留断言和缺项。验收项为相同 EF 不同文件路径，保留状态字和长度请求顺序。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p25-t02"></a>

### P2.5-T02 线性 EF 读写

- **目标。** 迁移并验证 线性 EF 读写。
- **Legacy。** 线性 EF 各阶段保留提交、状态字和回包；等待退出后仍按原责任处理迟到结果。 [`SimStateManager::GetSimIO`（基线 607 行）](../services/sim/src/sim_state_manager.cpp)
- **Target。** Card · `card/records/files/`（计划）。
- **修改范围。** 生产限 `card/records/files/`。测试拟新增 `cases/target/migration/p2_5_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T01](#p21-t01)、[P2.2-T01](#p22-t01)、[P2.5-T01](#p25-t01)。后续为 [P2.6-T03](#p26-t03)、[P4.1-T01](#p41-t01)、[P4.1-T02](#p41-t02)、[P4.2-T01](#p42-t01)、[P4.2-T02](#p42-t02)、[P7.3](#p73)。并行候选为 `P1.2-T02`、`P3.1-T01`、`P3.1-T02`、`P3.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses`。当前任务无登记 Both，按后端保留断言和缺项。验收项为首尾记录、超界、分阶段失败、Stop 尚未结束。只给对应操作发送结果。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p26-t01"></a>

### P2.6-T01 READY、锁定加载和 Refresh

- **目标。** 迁移并验证 READY、锁定加载和 Refresh。
- **Legacy。** READY 重载清旧卡数据和运营商缓存，串号先于业务分发筛查；保留无正串号与回绕路径。 [`SimFile::LoadSimFiles`（基线 391 行）](../services/sim/src/sim_file.cpp)
- **Target。** Card · [`card/records`](../services/multisim/card/records)。`card/records/` 根部，复用 LoadSession、记录视图和原观察输出。 [`load_session.cpp`](../services/multisim/card/records/load_session.cpp)
- **修改范围。** 生产限 `card/records/`。测试拟新增 `cases/target/migration/p2_6_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.5-T01](#p25-t01)。后续为 [P2.7-T01](#p27-t01)、[P4.1-T01](#p41-t01)、[P4.1-T02](#p41-t02)、[P4.2-T01](#p42-t01)、[P4.2-T02](#p42-t02)、[P4.4-T01](#p44-t01)、[P4.4-T02](#p44-t02)、[P7.3](#p73)。并行候选为 `P1.2-T02`、`P3.1-T01`、`P3.1-T02`、`P3.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses`。当前任务无登记 Both，按后端保留断言和缺项。验收项为整轮/局部加载、serial等于边界/回绕/无 serial、同卡字段和邻槽隔离。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p26-t02"></a>

### P2.6-T02 RIL IMSI 重取与记录输出

- **目标。** 迁移并验证 RIL IMSI 重取与记录输出。
- **Legacy。** RIL IMSI 空结果延时重取，有效结果更新记录、国家码及通知；EF IMSI 样板只覆盖自身路径。 [`SimFile::ProcessObtainIMSIDone`（基线 1044 行）](../services/sim/src/sim_file.cpp)
- **Target。** Card · [`card/records`](../services/multisim/card/records)。`card/records/` 根部，复用 LoadSession、记录视图和原观察输出。 [`load_session.cpp`](../services/multisim/card/records/load_session.cpp)、[`ef_records_runtime.cpp`](../services/multisim/card/records/ef_records_runtime.cpp)
- **修改范围。** 生产限 `card/records/`。测试拟新增 `cases/target/migration/p2_6_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.5-T01](#p25-t01)。后续为 [P1.4-T01](#p14-t01)、[P1.4-T02](#p14-t02)、[P2.7-T01](#p27-t01)、[P7.3](#p73)。并行候选为 `P1.2-T02`、`P3.1-T01`、`P3.1-T02`、`P3.4-T02`。
- **验证与完成。** 可先查看 `AF2Imsi.ImsiRecordsValueContract`。当前任务无登记 Both，按后端保留断言和缺项。验收项为空 IMSI 延时重取、有值才按旧序通知，区分 EF IMSI 样板及 MSISDN 桥。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p26-t03"></a>

### P2.6-T03 卡侧语音邮箱、计数和呼转

- **目标。** 迁移并验证 卡侧语音邮箱、计数和呼转。
- **Legacy。** SimFile 委托 SimFileVoiceMail，按原 EF、缓存、邮箱回退、MWI 及呼转阶段输出。 [`SimFileVoiceMail::GetVoiceMailNumber`（基线 43 行）](../services/sim/src/sim_file_voicemail.cpp)
- **Target。** Card · [`card/records`](../services/multisim/card/records)。`card/records/` 根部，复用 LoadSession、记录视图和原观察输出。
- **修改范围。** 生产限 `card/records/`。测试拟新增 `cases/target/migration/p2_6_t03_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.5-T01](#p25-t01)、[P2.5-T02](#p25-t02)。后续为 [P2.7-T01](#p27-t01)、[P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为MBDN/CPHS 回退、MWI/CPHS MWI、CFIS/CFF 失败与部分写，分别断言 EF 和读缓存。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p26-t04"></a>

### P2.6-T04 CPHS/SPN/EONS 视图

- **目标。** 迁移并验证 CPHS/SPN/EONS 视图。
- **Legacy。** 长短 CPHS 名称走同一解码；EONS 的 OPL/PNN 顺序与搜网最终展示需独立验证。 [`SimFile::ProcessGetSpnCphsDone`（基线 1591 行）](../services/sim/src/sim_file.cpp)
- **Target。** Card · [`card/records`](../services/multisim/card/records)。`card/records/` 根部，复用 LoadSession、记录视图和原观察输出。
- **修改范围。** 生产限 `card/records/`。测试拟新增 `cases/target/migration/p2_6_t04_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.5-T01](#p25-t01)、[P2.4-T01](#p24-t01)。后续为 [P2.7-T01](#p27-t01)、[P4.5-T01](#p45-t01)、[P4.5-T02](#p45-t02)、[P7.3](#p73)。并行候选为 `P1.2-T02`、`P3.1-T01`、`P3.1-T02`、`P3.4-T02`。
- **验证与完成。** 可先查看 `SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte`。当前任务无登记 Both，按后端保留断言和缺项。验收项为短名、长名和 OPL/PNN 顺序，复用 codec，搜网保留最终显示决策。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p27-t01"></a>

### P2.7-T01 逐消费者移除废弃接缝

- **目标。** 核验并交付 逐消费者移除废弃接缝。
- **Legacy。** 现有卡运行接缝仍承接会话、卡状态、Records 和安全消费者，按真实引用和装配核对退出。 [`SimStateHandle::GetSimCardData`（基线 640 行）](../services/sim/src/sim_state_handle.cpp)
- **Target。** Card · [`card/runtime`](../services/multisim/card/runtime)。将真实责任归入 state/records/security/esim，必要窄接缝保留并重新分配预算。 [`card_observation_runtime.cpp`](../services/multisim/card/runtime/card_observation_runtime.cpp)
- **修改范围。** 生产限 `card/runtime/`。测试拟新增 `cases/target/migration/p2_7_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.4-T01](#p14-t01)、[P1.4-T02](#p14-t02)、[P2.3-T01](#p23-t01)、[P2.3-T02](#p23-t02)、[P2.6-T01](#p26-t01)、[P2.6-T02](#p26-t02)、[P2.6-T03](#p26-t03)、[P2.6-T04](#p26-t04)、[P5.1-T01](#p51-t01)、[P5.1-T02](#p51-t02)、[P5.2-T01](#p52-t01)、[P5.2-T02](#p52-t02)。后续为 [P7.3](#p73)。并行候选为 `P3.3-T01`、`P3.3-T02`、`P3.5-T01`、`P3.5-T02`。
- **验证与完成。** 可先查看 `AF2Discovery.ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding`。当前任务无登记 Both，按后端保留断言和缺项。验收项为按引用、GN、产物和运行验证依赖为零再删。保留仍承担消费的窄端口。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="device-tasks"></a>

## 设备资源与 Radio

旧 RadioProtocolController 等执行两槽协议，也各自等待回包。Target Device 通过 ResourceBarrier 按真实物理域和成员组发令并确认结束。验证原路由、组原子准入、早晚回、隔离及复用；业务层负责其原业务重试。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#af1-barrier)和[测试入口](../services/multisim/test/README.md)。

任务 · [P2.2-T01](#p22-t01) · [P2.2-T02](#p22-t02) · [P3.4-T01](#p34-t01) · [P3.4-T02](#p34-t02)

<a id="p22-t01"></a>

### P2.2-T01 硬件资源键与组申请

- **目标。** 核验并交付 硬件资源键与组申请。
- **Legacy。** 旧协议按原 modemId、phase、session 和成员运行；有待产品证明共享物理域与原生拓扑。 [`RadioProtocolController::SetRadioProtocol`（基线 104 行）](../services/sim/src/radio_protocol_controller.cpp)
- **Target。** Device · [`device/resource`](../services/multisim/device/resource)。`device/resource/`，复用 ResourceBarrier、ResourceRadioRuntime 现有机制。 [`resource_radio_runtime.cpp`](../services/multisim/device/resource/resource_radio_runtime.cpp)、[`resource_barrier.cpp`](../services/multisim/device/resource/resource_barrier.cpp)
- **修改范围。** 生产限 `device/resource/`。测试拟新增 `cases/target/migration/p2_2_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P2.3-T01](#p23-t01)、[P2.3-T02](#p23-t02)、[P2.5-T01](#p25-t01)、[P2.5-T02](#p25-t02)、[P3.4-T01](#p34-t01)、[P3.4-T02](#p34-t02)、[P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.1-T01`、`P2.1-T02`、`P2.4-T01`、`P2.4-T02`、`P6.3-T01`、`P6.4-T01`、`P6.5-T01`。与 [P2.2-T02](#p22-t02)并行取证，最终产品复用判断需要 T01 的物理域证据。
- **验证与完成。** 已取证入口 target `TargetPrimaryB.RadioProtocolsUseNativeMembersInsteadOfEndpointCount`，用例边界和命令见 JSON。验收项为四端点双栈、共物理资源和不同路由。无证据拒绝伪造独占。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p22-t02"></a>

### P2.2-T02 结束、隔离及资源复用

- **目标。** 核验并交付 结束、隔离及资源复用。
- **Legacy。** 旧同步等待可先结束，协议和业务各结原责任；迟到成功可能仍需清理资源。 [`RadioProtocolController::SetRadioProtocol`（基线 104 行）](../services/sim/src/radio_protocol_controller.cpp)
- **Target。** Device · [`device/resource`](../services/multisim/device/resource)。`device/resource/`，复用 ResourceBarrier、ResourceRadioRuntime 现有机制。 [`resource_radio_runtime.cpp`](../services/multisim/device/resource/resource_radio_runtime.cpp)、[`resource_barrier.cpp`](../services/multisim/device/resource/resource_barrier.cpp)
- **修改范围。** 生产限 `device/resource/`。测试拟新增 `cases/target/migration/p2_2_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P3.1-T01](#p31-t01)、[P3.1-T02](#p31-t02)、[P3.3-T01](#p33-t01)、[P3.3-T02](#p33-t02)、[P5.1-T01](#p51-t01)、[P5.1-T02](#p51-t02)、[P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.1-T01`、`P2.1-T02`、`P2.4-T01`、`P2.4-T02`、`P6.3-T01`、`P6.4-T01`、`P6.5-T01`。与 [P2.2-T01](#p22-t01)并行取证，最终产品复用判断需要 T01 的物理域证据。
- **验证与完成。** 已取证入口 target `TargetPrimaryB.ResourceSubmitDuplicatesDeduplicateAndConflictsQuarantine`、legacy `RealSimPrimary.BRealTimeoutKeepsPreviousPrimary`，用例边界和命令见 JSON。验收项为等待超时、设备迟到结束、重复回包、Stop。在实际结束前拒绝复用。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p34-t01"></a>

### P3.4-T01 原生成员和路由冻结

- **目标。** 迁移并验证 原生成员和路由冻结。
- **Legacy。** 旧协议按原成员数与会话处理 Radio 目标；设备成员与角色意图区分。 [`RadioProtocolController::SetRadioProtocol`（基线 104 行）](../services/sim/src/radio_protocol_controller.cpp)
- **Target。** Device · `device/radio/`（计划）。`device/radio/`，复用 `device/resource/`。 [`resource_radio_runtime.cpp`](../services/multisim/device/resource/resource_radio_runtime.cpp)
- **修改范围。** 生产限 `device/radio/`。测试拟新增 `cases/target/migration/p3_4_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.2-T01](#p22-t01)。后续为 [P3.1-T01](#p31-t01)、[P3.1-T02](#p31-t02)、[P3.3-T01](#p33-t01)、[P3.3-T02](#p33-t02)、[P3.4-T02](#p34-t02)、[P7.3](#p73)。并行候选为 `P1.1-T03`、`P1.2-T01`、`P1.3-T01`、`P1.3-T02`、`P2.3-T01`、`P2.3-T02`、`P2.5-T01`、`P4.3-T01`、`P4.3-T02`、`P5.1-T01`、`P6.6-T01`。
- **验证与完成。** 可先查看 `TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound`。当前任务无登记 Both，按后端保留断言和缺项。验收项为逐成员记录请求、路由及会话，匹配协议成员数。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p34-t02"></a>

### P3.4-T02 Radio 交接与真设备结束

- **目标。** 迁移并验证 Radio 交接与真设备结束。
- **Legacy。** 原协议等待、设备回包和后续恢复各有完成点，保留先发部分效果。 [`RadioProtocolController::SetRadioProtocol`（基线 104 行）](../services/sim/src/radio_protocol_controller.cpp)
- **Target。** Device · `device/radio/`（计划）。`device/radio/`，复用 `device/resource/`。 [`resource_radio_runtime.cpp`](../services/multisim/device/resource/resource_radio_runtime.cpp)
- **修改范围。** 生产限 `device/radio/`。测试拟新增 `cases/target/migration/p3_4_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.2-T01](#p22-t01)、[P3.4-T01](#p34-t01)。后续为 [P3.3-T01](#p33-t01)、[P3.3-T02](#p33-t02)、[P7.3](#p73)。并行候选为 `P1.2-T02`、`P2.5-T02`、`P2.6-T01`、`P2.6-T02`、`P2.6-T04`、`P3.1-T01`、`P3.1-T02`、`P5.1-T02`。
- **验证与完成。** 可先查看 `TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound`。当前任务无登记 Both，按后端保留断言和缺项。验收项为锁外接交、早回/晚回、部分提交或终止，拒绝重复执行。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="primary-tasks"></a>

## 账户激活与主卡

旧 MultiSimController 协调激活、角色字段、Primary 和厂商协议。Target Account 接纳激活事实，Role Assignment 管理写集和主卡步骤，Device 按请求执行。验证部分成功、外部通知顺序、恢复与唯一重试。另见[主卡源码路径](#primary-source)。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#primary)和[测试入口](../services/multisim/test/README.md)。

任务 · [P3.1-T01](#p31-t01) · [P3.1-T02](#p31-t02) · [P3.2-T01](#p32-t01) · [P3.2-T02](#p32-t02) · [P3.3-T01](#p33-t01) · [P3.3-T02](#p33-t02)

<a id="p31-t01"></a>

### P3.1-T01 普通激活与 force

- **目标。** 迁移并验证 普通激活与 force。
- **Legacy。** 普通激活与 force 沿原资格、设备和状态步骤，保留参数、缓存与通知时序。 [`MultiSimController::SetActiveSim`（基线 1037 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account/activation`](../services/multisim/account/activation)。`account/activation/`，复用 ActivateSimUseCase、ActivationProgress、Runtime/Hook 契约。 [`activate_sim_use_case.cpp`](../services/multisim/account/activation/activate_sim_use_case.cpp)
- **修改范围。** 生产限 `account/activation/`。测试拟新增 `cases/target/migration/p3_1_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T02](#p21-t02)、[P2.2-T02](#p22-t02)、[P3.4-T01](#p34-t01)。后续为 [P7.3](#p73)。并行候选为 `P2.5-T02`、`P2.6-T01`、`P2.6-T02`、`P2.6-T04`、`P3.4-T02`、`P5.1-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为原返回、设备执行和 active 持久化分开。force 不增加写入。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p31-t02"></a>

### P3.1-T02 卫星/厂商与失败恢复

- **目标。** 迁移并验证 卫星/厂商与失败恢复。
- **Legacy。** 卫星和厂商 Hook 走原能力及失败分支，恢复保留原执行人。 [`MultiSimController::SetActiveSimSatellite`（基线 1056 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Account · [`account/activation`](../services/multisim/account/activation)。`account/activation/`，复用 ActivateSimUseCase、ActivationProgress、Runtime/Hook 契约。 [`activate_sim_use_case.cpp`](../services/multisim/account/activation/activate_sim_use_case.cpp)
- **修改范围。** 生产限 `account/activation/`。测试拟新增 `cases/target/migration/p3_1_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T02](#p21-t02)、[P2.2-T02](#p22-t02)、[P3.4-T01](#p34-t01)。后续为 [P7.3](#p73)。并行候选为 `P2.5-T02`、`P2.6-T01`、`P2.6-T02`、`P2.6-T04`、`P3.4-T02`、`P5.1-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为检查真实 Hook、设备未完、旧恢复入口只执行一次。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p32-t01"></a>

### P3.2-T01 逐键写域与初始化角色字段

- **目标。** 迁移并验证 逐键写域与初始化角色字段。
- **Legacy。** 角色目标按在位、有效、激活解析，再持久化和更新缓存。初始化建行仍向角色 Owner 取字段。 [`MultiSimController::GetTargetDefaultSimId`（基线 1393 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Role Assignment · [`role_assignment`](../services/multisim/role_assignment)。`role_assignment/`，复用 AssignmentService、AssignmentAggregate、StoreAdapter、AccountRoleProtocol。 [`assignment_service.cpp`](../services/multisim/role_assignment/assignment_service.cpp)
- **修改范围。** 生产限 `role_assignment/`。测试拟新增 `cases/target/migration/p3_2_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.1-T02](#p11-t02)、[P1.2-T02](#p12-t02)。后续为 [P3.3-T01](#p33-t01)、[P3.3-T02](#p33-t02)、[P3.5-T01](#p35-t01)、[P3.5-T02](#p35-t02)、[P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P2.6-T03`、`P4.1-T01`、`P4.1-T02`、`P4.2-T01`、`P4.2-T02`、`P4.4-T01`、`P4.4-T02`、`P4.5-T01`、`P4.5-T02`、`P4.6-T01`、`P4.6-T02`、`P5.2-T01`、`P5.2-T02`、`P5.3-T01`、`P5.3-T02`、`P6.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.DefaultVoiceProviderAndNotificationContract`。Both 见 `SIM025-LEGACY-DEFAULT-VOICE-DUAL` 及 JSON 的适用范围。验收项为建行、Reload 及独立 Voice/SMS/Data 并发，冲突拒绝顺序和 Provider 列。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json) · [专项契约](reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)

<a id="p32-t02"></a>

### P3.2-T02 Core/eSIM 同偏好冲突

- **目标。** 迁移并验证 Core/eSIM 同偏好冲突。
- **Legacy。** 同一角色键的 Core/eSIM 写入保持原请求与收据；读投影先于通知。 [`MultiSimController::GetTargetDefaultSimId`（基线 1393 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Role Assignment · [`role_assignment`](../services/multisim/role_assignment)。`role_assignment/`，复用 AssignmentService、AssignmentAggregate、StoreAdapter、AccountRoleProtocol。 [`assignment_service.cpp`](../services/multisim/role_assignment/assignment_service.cpp)
- **修改范围。** 生产限 `role_assignment/`。测试拟新增 `cases/target/migration/p3_2_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.1-T02](#p11-t02)、[P1.2-T02](#p12-t02)。后续为 [P3.3-T01](#p33-t01)、[P3.3-T02](#p33-t02)、[P3.5-T01](#p35-t01)、[P3.5-T02](#p35-t02)、[P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P2.6-T03`、`P4.1-T01`、`P4.1-T02`、`P4.2-T01`、`P4.2-T02`、`P4.4-T01`、`P4.4-T02`、`P4.5-T01`、`P4.5-T02`、`P4.6-T01`、`P4.6-T02`、`P5.2-T01`、`P5.2-T02`、`P5.3-T01`、`P5.3-T02`、`P6.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.DefaultVoiceProviderAndNotificationContract`。Both 见 `SIM025-LEGACY-DEFAULT-VOICE-DUAL` 及 JSON 的适用范围。验收项为原写票、迟到收据、角色投影在通知前可见。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p33-t01"></a>

### P3.3-T01 B/C1 阶段成功与恢复

- **目标。** 迁移并验证 B/C1 阶段成功与恢复。
- **Legacy。** 主卡成功与保存分支保留参数、默认 Data、EXT 及 CHECK/UPDATE/COMPLETE 顺序。 [`MultiSimController::SetPrimarySlotId`（基线 1494 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Role Assignment · [`role_assignment/primary`](../services/multisim/role_assignment/primary)。`role_assignment/primary/`，复用现有计划和执行契约。 [`primary_switch_plan.cpp`](../services/multisim/role_assignment/primary/primary_switch_plan.cpp)
- **修改范围。** 生产限 `role_assignment/primary/`。测试拟新增 `cases/target/migration/p3_3_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.2-T02](#p22-t02)、[P3.2-T01](#p32-t01)、[P3.2-T02](#p32-t02)、[P3.4-T01](#p34-t01)、[P3.4-T02](#p34-t02)。后续为 [P7.3](#p73)。并行候选为 `P2.7-T01`、`P5.4-T01`、`P5.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.C0CoreToRealManagerAndController`。Both 见 `SIM028-LEGACY-C0-DUAL-PRIMARY0` 及 JSON 的适用范围。验收项为原返回和 CHECK/UPDATE/COMPLETE 偏序，旧相应结果不得完成新轮。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p33-t02"></a>

### P3.3-T02 DSDS/M0/M2 与厂商换槽

- **目标。** 迁移并验证 DSDS/M0/M2 与厂商换槽。
- **Legacy。** DSDS 和厂商换槽按原拓扑、模式条件、参数及失败恢复执行。 [`MultiSimController::CheckIfNeedSwitchMainSlotId`（基线 1118 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Role Assignment · [`role_assignment/primary`](../services/multisim/role_assignment/primary)。`role_assignment/primary/`，复用现有计划和执行契约。 [`primary_switch_plan.cpp`](../services/multisim/role_assignment/primary/primary_switch_plan.cpp)
- **修改范围。** 生产限 `role_assignment/primary/`。测试拟新增 `cases/target/migration/p3_3_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.2-T02](#p22-t02)、[P3.2-T01](#p32-t01)、[P3.2-T02](#p32-t02)、[P3.4-T01](#p34-t01)、[P3.4-T02](#p34-t02)。后续为 [P7.3](#p73)。并行候选为 `P2.7-T01`、`P5.4-T01`、`P5.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.C0CoreToRealManagerAndController`。Both 见 `SIM028-LEGACY-C0-DUAL-PRIMARY0` 及 JSON 的适用范围。验收项为区分产品拓扑、旧通知/参数恢复和真实设备稳定。沿旧策略验证是否重试。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="role-tasks"></a>

## 默认语音、短信与数据角色

旧 MultiSimController 解析默认角色并写 Provider 或参数，再刷新缓存和通知。Target 由 Role Assignment 决定分配，按 Account 提供的身份资格写入。验证清除值、恢复、通知及写后失败。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#assignment)和[测试入口](../services/multisim/test/README.md)。

任务 · [P3.5-T01](#p35-t01) · [P3.5-T02](#p35-t02)

<a id="p35-t01"></a>

### P3.5-T01 Voice/SMS 清除及回退

- **目标。** 迁移并验证 Voice/SMS 清除及回退。
- **Legacy。** 语音/短信分别按旧资格、Provider、缓存及清除值处理；同 simId 的广播规则保留。 [`MultiSimController::GetTargetDefaultSimId`（基线 1393 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Role Assignment · [`role_assignment`](../services/multisim/role_assignment)。`role_assignment/default_roles/`（按实际变化原因组织，复用 AssignmentService）。 [`assignment_service.cpp`](../services/multisim/role_assignment/assignment_service.cpp)
- **修改范围。** 生产限 `role_assignment/`。测试拟新增 `cases/target/migration/p3_5_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P3.2-T01](#p32-t01)、[P3.2-T02](#p32-t02)。后续为 [P7.3](#p73)。并行候选为 `P2.7-T01`、`P5.4-T01`、`P5.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.DefaultVoiceProviderAndNotificationContract`。Both 见 `SIM025-LEGACY-DEFAULT-VOICE-DUAL` 及 JSON 的适用范围。验收项为无选卡、条件变更、Provider 失败。断言清除值与查询结果。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p35-t02"></a>

### P3.5-T02 Data 初始化恢复与通知

- **目标。** 迁移并验证 Data 初始化恢复与通知。
- **Legacy。** Data 原参数和有效角色协同恢复，保持刷新次序及 Registry 输出。 [`MultiSimController::GetTargetDefaultSimId`（基线 1393 行）](../services/sim/src/multi_sim_controller.cpp)
- **Target。** Role Assignment · [`role_assignment`](../services/multisim/role_assignment)。`role_assignment/default_roles/`（按实际变化原因组织，复用 AssignmentService）。 [`assignment_service.cpp`](../services/multisim/role_assignment/assignment_service.cpp)
- **修改范围。** 生产限 `role_assignment/`。测试拟新增 `cases/target/migration/p3_5_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P3.2-T01](#p32-t01)、[P3.2-T02](#p32-t02)。后续为 [P7.3](#p73)。并行候选为 `P2.7-T01`、`P5.4-T01`、`P5.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.DefaultVoiceProviderAndNotificationContract`。Both 见 `SIM025-LEGACY-DEFAULT-VOICE-DUAL` 及 JSON 的适用范围。验收项为原系统参数、有效角色、恢复顺序和最终 Registry 广播。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="card-app-tasks"></a>

## 卡内电话簿、短信与 STK

旧电话簿、卡内短信和 STK 管理器各自转交卡文件或设备操作。Target 由 Card 承接，复用已核实的 PIN2、EF、加载轮次及事件边界。测试类型、索引、容量、部分写与换卡。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#runtime)和[测试入口](../services/multisim/test/README.md)。

任务 · [P4.1-T01](#p41-t01) · [P4.1-T02](#p41-t02) · [P4.2-T01](#p42-t01) · [P4.2-T02](#p42-t02) · [P4.3-T01](#p43-t01) · [P4.3-T02](#p43-t02)

<a id="p41-t01"></a>

### P4.1-T01 ADN/FDN 读取与写入

- **目标。** 迁移并验证 ADN/FDN 读取与写入。
- **Legacy。** ADN/FDN 读写按卡类型、记录索引、FDN/PIN2 和原错误、超时处理。 [`IccDiallingNumbersManager::QueryIccDiallingNumbers`（基线 301 行）](../services/sim/src/icc_dialling_numbers_manager.cpp)
- **Target。** Card · `card/phonebook/`（计划）。
- **修改范围。** 生产限 `card/phonebook/`。测试拟新增 `cases/target/migration/p4_1_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.3-T01](#p23-t01)、[P2.5-T02](#p25-t02)、[P2.6-T01](#p26-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为记录号边界、PIN2 错误、容量、原返回编码。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p41-t02"></a>

### P4.1-T02 PBR/ANR/IAP 多 EF 部分写

- **目标。** 迁移并验证 PBR/ANR/IAP 多 EF 部分写。
- **Legacy。** PBR、ANR、IAP 的关联与合并有次序，多步失败可能保留已写 EF。 [`UsimDiallingNumbersService::StartLoadByPbrFiles`（基线 130 行）](../services/sim/src/usim_dialling_numbers_service.cpp)
- **Target。** Card · `card/phonebook/`（计划）。
- **修改范围。** 生产限 `card/phonebook/`。测试拟新增 `cases/target/migration/p4_1_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.3-T01](#p23-t01)、[P2.5-T02](#p25-t02)、[P2.6-T01](#p26-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为逐步错误、已写字段可见性、重复调用。不补造回滚。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p42-t01"></a>

### P4.2-T01 短信读取与容量

- **目标。** 迁移并验证 短信读取与容量。
- **Legacy。** 旧 Manager 无 Controller 时读返回空列表；验证空记录、卡类型及容量语义。 [`SimSmsManager::AddSmsToIcc`（基线 65 行）](../services/sim/src/sim_sms_manager.cpp)
- **Target。** Card · `card/sms_storage/`（计划）。
- **修改范围。** 生产限 `card/sms_storage/`。测试拟新增 `cases/target/migration/p4_2_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.5-T02](#p25-t02)、[P2.6-T01](#p26-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为卡型、空记录、错误索引与实际可用容量。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p42-t02"></a>

### P4.2-T02 短信增删改与满卡

- **目标。** 迁移并验证 短信增删改与满卡。
- **Legacy。** 旧 Manager 无 Controller 时写返回 LOCAL_PTR_NULL；写入、修改、删除各有索引和结果。 [`SimSmsManager::AddSmsToIcc`（基线 65 行）](../services/sim/src/sim_sms_manager.cpp)
- **Target。** Card · `card/sms_storage/`（计划）。
- **修改范围。** 生产限 `card/sms_storage/`。测试拟新增 `cases/target/migration/p4_2_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.5-T02](#p25-t02)、[P2.6-T01](#p26-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为满容量、记录变更、异步失败与读回。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p43-t01"></a>

### P4.3-T01 Envelope、Terminal Response、Call Setup

- **目标。** 迁移并验证 Envelope、Terminal Response、Call Setup。
- **Legacy。** 旧 Manager 缺 Controller 报 LOCAL_PTR_NULL；Terminal Response 用户确认分支可经 EXT 直接返回成功。 [`StkManager::SendEnvelopeCmd`（基线 52 行）](../services/sim/src/stk_manager.cpp)
- **Target。** Card · `card/stk/`（计划）。
- **修改范围。** 生产限 `card/stk/`。测试拟新增 `cases/target/migration/p4_3_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T01](#p21-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.1-T03`、`P1.2-T01`、`P1.3-T01`、`P1.3-T02`、`P3.4-T01`、`P6.6-T01`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为槽位、卡态、失败返回与 RIL 顺序。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p43-t02"></a>

### P4.3-T02 主动事件和 SessionEnd

- **目标。** 迁移并验证 主动事件和 SessionEnd。
- **Legacy。** 旧主动事件和 SessionEnd 随订阅、卡态与会话输出，保留换卡和迟到处理。 [`StkController::ProcessEvent`（基线 276 行）](../services/sim/src/stk_controller.cpp)
- **Target。** Card · `card/stk/`（计划）。
- **修改范围。** 生产限 `card/stk/`。测试拟新增 `cases/target/migration/p4_3_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T01](#p21-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.1-T03`、`P1.2-T01`、`P1.3-T01`、`P1.3-T02`、`P3.4-T01`、`P6.6-T01`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为订阅/注销、换卡和迟到事件，验证 STK/EXT 输出。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="carrier-tasks"></a>

## 运营商配置、IMS 能力与权限

旧配置缓存、OpKey 匹配、卡观察和 ARA-M 分散在配置、Records 和权限入口。Target Card 管卡侧观察和协议，Account 接纳账户资料，外部 Provider 和数据连接保持原责任。验证规则顺序、权限来源、重连与写权。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#migration)和[测试入口](../services/multisim/test/README.md)。

任务 · [P4.4-T01](#p44-t01) · [P4.4-T02](#p44-t02) · [P4.5-T01](#p45-t01) · [P4.5-T02](#p45-t02) · [P4.6-T01](#p46-t01) · [P4.6-T02](#p46-t02)

<a id="p44-t01"></a>

### P4.4-T01 配置加载、APN 重试与重连

- **目标。** 迁移并验证 配置加载、APN 重试与重连。
- **Legacy。** 配置及 APN 通过既有 URI 和 BatchInsert，断连、重连后由原责任路径重试。 [`OperatorConfigCache::notifyInitApnConfigs`（基线 390 行）](../services/sim/src/operator_config_cache.cpp)
- **Target。** Card · `card/carrier/config/`（计划）。
- **修改范围。** 生产限 `card/carrier/config/`。测试拟新增 `cases/target/migration/p4_4_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.6-T01](#p26-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource`。Both 见 `SIM024-LEGACY-IMS-PREFERENCE-BOUND` 及 JSON 的适用范围。验收项为当前用户、缓存缺失、Provider 断连/重连到真实重试责任。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p44-t02"></a>

### P4.4-T02 IMS 芯片能力观察

- **目标。** 迁移并验证 IMS 芯片能力观察。
- **Legacy。** 芯片能力与用户 IMS 偏好各有来源；IMS 偏好查询保存另按 P1.3-T02。 [`SimAccountManager::Init`（基线 42 行）](../services/sim/src/sim_account_manager.cpp)
- **Target。** Card · `card/carrier/config/`（计划）。
- **修改范围。** 生产限 `card/carrier/config/`。测试拟新增 `cases/target/migration/p4_4_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.6-T01](#p26-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 可先查看 `RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource`。Both 见 `SIM024-LEGACY-IMS-PREFERENCE-BOUND` 及 JSON 的适用范围。验收项为区分芯片能力、用户偏好和账户写权，验证重启与重复触发。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p45-t01"></a>

### P4.5-T01 规则解析与 OpKey 匹配

- **目标。** 迁移并验证 规则解析与 OpKey 匹配。
- **Legacy。** 未 READY/LOADED 或无 FileManager 时用默认值，匹配可受 roaming broker 前置影响。 [`OperatorConfigLoader::LoadOpKeyOnMccMnc`（基线 67 行）](../services/sim/src/operator_config_loader.cpp)
- **Target。** Card · `card/carrier/matching/`（计划）。
- **修改范围。** 生产限 `card/carrier/matching/`。测试拟新增 `cases/target/migration/p4_5_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.4-T02](#p24-t02)、[P2.6-T04](#p26-t04)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 可先查看 `SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte`。当前任务无登记 Both，按后端保留断言和缺项。验收项为缺字段、规则优先级、MCC/MNC/IMSI/SPN 组合和不匹配。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p45-t02"></a>

### P4.5-T02 卡参数与账户观察

- **目标。** 迁移并验证 卡参数与账户观察。
- **Legacy。** 卡态影响观察接纳；按原来源、代次与用户把卡参数交账户落库。 [`OperatorConfigLoader::LoadOpKeyOnMccMnc`（基线 67 行）](../services/sim/src/operator_config_loader.cpp)
- **Target。** Card · `card/carrier/matching/`（计划）。
- **修改范围。** 生产限 `card/carrier/matching/`。测试拟新增 `cases/target/migration/p4_5_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.4-T02](#p24-t02)、[P2.6-T04](#p26-t04)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 可先查看 `SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte`。当前任务无登记 Both，按后端保留断言和缺项。验收项为观察带来源/代次。仅 Account 接纳落库，验证用户切换与旧观察。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p46-t01"></a>

### P4.6-T01 ARA-M 规则与证书匹配

- **目标。** 迁移并验证 ARA-M 规则与证书匹配。
- **Legacy。** 沿原规则/证书顺序和调用者权限位置判断，读取复用卡会话通道。 [`IccOperatorPrivilegeController::HasOperatorPrivileges`（基线 198 行）](../services/sim/src/icc_operator_privilege_controller.cpp)
- **Target。** Card · `card/carrier/privilege/`（计划）。
- **修改范围。** 生产限 `card/carrier/privilege/`。测试拟新增 `cases/target/migration/p4_6_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.4-T02](#p24-t02)、[P5.1-T02](#p51-t02)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为空/坏 TLV、规则顺序、身份和权限输出。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p46-t02"></a>

### P4.6-T02 ARA-M 通道与退订

- **目标。** 迁移并验证 ARA-M 通道与退订。
- **Legacy。** 保持会话通道和调用者边界，验证失败关闭、退订和换卡后的旧结果。 [`IccOperatorPrivilegeController::HasOperatorPrivileges`（基线 198 行）](../services/sim/src/icc_operator_privilege_controller.cpp)
- **Target。** Card · `card/carrier/privilege/`（计划）。
- **修改范围。** 生产限 `card/carrier/privilege/`。测试拟新增 `cases/target/migration/p4_6_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.4-T02](#p24-t02)、[P5.1-T02](#p51-t02)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为资源共享、失败关闭、重入与换卡，设备结束后复用。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="esim-tasks"></a>

## eSIM 卡侧与 vSIM/外仓协作

旧 EsimManager 和 EsimFile 承接卡操作，客户端连接既有 eSIM SA。Target Card 负责卡协议、通道、Profile 和库存，Account 接纳 Binding，Role Assignment 管偏好。高层 66250、vSIM、厂商和通信共享按原外仓契约接续。验证资源结束、双返回和外部回包。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#runtime)和[测试入口](../services/multisim/test/README.md)。

任务 · [P5.1-T01](#p51-t01) · [P5.1-T02](#p51-t02) · [P5.2-T01](#p52-t01) · [P5.2-T02](#p52-t02) · [P5.3-T01](#p53-t01) · [P5.3-T02](#p53-t02) · [P5.4-T01](#p54-t01) · [P5.4-T02](#p54-t02)

<a id="p51-t01"></a>

### P5.1-T01 开通道与同 AID 复用

- **目标。** 迁移并验证 开通道与同 AID 复用。
- **Legacy。** 失败回包也能结清等待；通道 ID 可用性另判，迟到开通成功走原清理。 [`EsimFile::ObtainChannelSuccessExclusive`（基线 77 行）](../services/sim/src/esim_file.cpp)
- **Target。** Card · `card/esim/channel/`（计划）。
- **修改范围。** 生产限 `card/esim/channel/`。测试拟新增 `cases/target/migration/p5_1_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T02](#p21-t02)、[P2.2-T02](#p22-t02)。后续为 [P2.7-T01](#p27-t01)、[P5.1-T02](#p51-t02)、[P5.2-T01](#p52-t01)、[P5.2-T02](#p52-t02)、[P5.3-T01](#p53-t01)、[P5.3-T02](#p53-t02)、[P7.3](#p73)。并行候选为 `P1.1-T03`、`P1.2-T01`、`P1.3-T01`、`P1.3-T02`、`P3.4-T01`、`P6.6-T01`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为失败也结清等待。迟到成功走原清理，通道合法性另验。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p51-t02"></a>

### P5.1-T02 APDU 与关闭

- **目标。** 迁移并验证 APDU 与关闭。
- **Legacy。** 普通及低优先级路径共享物理资源，分片和 Close 归原通道/会话。 [`EsimFile::SendApduData`（基线 1608 行）](../services/sim/src/esim_file.cpp)
- **Target。** Card · `card/esim/channel/`（计划）。
- **修改范围。** 生产限 `card/esim/channel/`。测试拟新增 `cases/target/migration/p5_1_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.1-T02](#p21-t02)、[P2.2-T02](#p22-t02)、[P5.1-T01](#p51-t01)。后续为 [P2.7-T01](#p27-t01)、[P4.6-T01](#p46-t01)、[P4.6-T02](#p46-t02)、[P5.2-T01](#p52-t01)、[P5.2-T02](#p52-t02)、[P5.3-T01](#p53-t01)、[P5.3-T02](#p53-t02)、[P7.3](#p73)。并行候选为 `P1.2-T02`、`P3.1-T01`、`P3.1-T02`、`P3.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为真实资源共享、分片、失败 Close、晚 Close、重复 Stop。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p52-t01"></a>

### P5.2-T01 EID、库存、Port 及通知

- **目标。** 迁移并验证 EID、库存、Port 及通知。
- **Legacy。** 普通／低优先级对象查询卡侧库存、EID、能力和 Port；通知保留原序号与错误。 [`EsimManager::OnInit`（基线 35 行）](../services/sim/src/esim_manager.cpp)
- **Target。** Card · `card/esim/profile/`（计划）。
- **修改范围。** 生产限 `card/esim/profile/`。测试拟新增 `cases/target/migration/p5_2_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P5.1-T01](#p51-t01)、[P5.1-T02](#p51-t02)。后续为 [P2.7-T01](#p27-t01)、[P5.4-T01](#p54-t01)、[P5.4-T02](#p54-t02)、[P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为正常与低优先级对象、空库存、换端口和回读一致。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p52-t02"></a>

### P5.2-T02 Profile 变更及恢复键

- **目标。** 迁移并验证 Profile 变更及恢复键。
- **Legacy。** Profile 变更保留外层 int 和 enumResult 双结果、恢复键及既有服务回调。 [`EsimManager::OnInit`（基线 35 行）](../services/sim/src/esim_manager.cpp)
- **Target。** Card · `card/esim/profile/`（计划）。
- **修改范围。** 生产限 `card/esim/profile/`。测试拟新增 `cases/target/migration/p5_2_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P5.1-T01](#p51-t01)、[P5.1-T02](#p51-t02)。后续为 [P2.7-T01](#p27-t01)、[P5.4-T01](#p54-t01)、[P5.4-T02](#p54-t02)、[P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为Switch/Disable/Delete/Nickname、两槽恢复键、取消/地址/Reset。原 66250 事实留外仓。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p53-t01"></a>

### P5.3-T01 认证与 Prepare

- **目标。** 迁移并验证 认证与 Prepare。
- **Legacy。** 保留卡侧认证和 Prepare 的错误、编码和关联；网络和高层任务归既有外仓。 [`EsimFile::ProcessAuthenticateServer`（基线 3036 行）](../services/sim/src/esim_file.cpp)
- **Target。** Card · `card/esim/provisioning/`（计划）。
- **修改范围。** 生产限 `card/esim/provisioning/`。测试拟新增 `cases/target/migration/p5_3_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.4-T02](#p24-t02)、[P5.1-T01](#p51-t01)、[P5.1-T02](#p51-t02)。后续为 [P5.4-T01](#p54-t01)、[P5.4-T02](#p54-t02)、[P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为错误映射、结果关联、请求源。敏感载荷不落诊断。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p53-t02"></a>

### P5.3-T02 BPP 解析及分片安装

- **目标。** 迁移并验证 BPP 解析及分片安装。
- **Legacy。** BPP 解析、分片和安装保留原阶段结果及失败后可观察效果。 [`EsimFile::ProcessLoadBoundProfilePackage`（基线 2114 行）](../services/sim/src/esim_file.cpp)
- **Target。** Card · `card/esim/provisioning/`（计划）。
- **修改范围。** 生产限 `card/esim/provisioning/`。测试拟新增 `cases/target/migration/p5_3_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P2.4-T02](#p24-t02)、[P5.1-T01](#p51-t01)、[P5.1-T02](#p51-t02)。后续为 [P5.4-T01](#p54-t01)、[P5.4-T02](#p54-t02)、[P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P3.2-T01`、`P3.2-T02`、`P6.4-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为中途失败、旧结果、完成回执。外部任务由现有任务 Owner 驱动。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p54-t01"></a>

### P5.4-T01 本地双返回及 Profile 事件

- **目标。** 迁移并验证 本地双返回及 Profile 事件。
- **Legacy。** 本地 Profile 请求同时呈现包装返回和卡侧结果，通知及回调按既有边界交付。 [`EsimManager::OnInit`（基线 35 行）](../services/sim/src/esim_manager.cpp)
- **Target。** Card · [`card/esim`](../services/multisim/card/esim)。`card/esim/` 根部，复用现有 LocalCardRequests/ProfileRequests/LegacyProfileResult，其他 Owner 修改归对应目录预算。 [`local_card_requests.cpp`](../services/multisim/card/esim/local_card_requests.cpp)
- **修改范围。** 生产限 `card/esim/`。测试拟新增 `cases/target/migration/p5_4_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P5.2-T01](#p52-t01)、[P5.2-T02](#p52-t02)、[P5.3-T01](#p53-t01)、[P5.3-T02](#p53-t02)。后续为 [P7.3](#p73)。并行候选为 `P3.3-T01`、`P3.3-T02`、`P3.5-T01`、`P3.5-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为区分上层成功与卡侧效果，关闭回调和迟到通知。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p54-t02"></a>

### P5.4-T02 外仓协作

- **目标。** 迁移并验证 外仓协作。
- **Legacy。** 旧客户端等待既有 eSIM SA，失败或死亡按原入口返回；外仓高层事实由原服务处理。 [`EsimManager::OnInit`（基线 35 行）](../services/sim/src/esim_manager.cpp)
- **Target。** Card · [`card/esim`](../services/multisim/card/esim)。`card/esim/` 根部，复用现有 LocalCardRequests/ProfileRequests/LegacyProfileResult，其他 Owner 修改归对应目录预算。
- **修改范围。** 生产限 `card/esim/`。测试拟新增 `cases/target/migration/p5_4_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P5.2-T01](#p52-t01)、[P5.2-T02](#p52-t02)、[P5.3-T01](#p53-t01)、[P5.3-T02](#p53-t02)。后续为 [P7.3](#p73)。并行候选为 `P3.3-T01`、`P3.3-T02`、`P3.5-T01`、`P3.5-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为66250/vSIM/厂商 Hook 及通信共享触发时验证真实权属和外部回包。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="integration-tasks"></a>

## 生命周期、异步机制与公开兼容

旧 Core 装配共享 RIL 和 SIM，Manager、Stub、Monitor 继续承担权限、旧输出和关闭。Target Infrastructure 提供兼容、装配及请求技术机制，各事实仍由对应 Owner 接纳。Host 先校验正式对象图，产品另验启动、IPC、ABI、重连、Stop/Drain。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#assembly)和[测试入口](../services/multisim/test/README.md)。

任务 · [P6.1-T01](#p61-t01) · [P6.1-T02](#p61-t02) · [P6.2-T01](#p62-t01) · [P6.3-T01](#p63-t01) · [P6.3-T02](#p63-t02) · [P6.4-T01](#p64-t01) · [P6.4-T02](#p64-t02) · [P6.5-T01](#p65-t01) · [P6.6-T01](#p66-t01)

<a id="p61-t01"></a>

### P6.1-T01 启动发布、部分就绪与额外槽

- **目标。** 核验并交付 启动发布、部分就绪与额外槽。
- **Legacy。** Core 先建 Hub 和共享 RIL，按 Feature 建 eSIM，发布 SIM 后再启动相关业务；保留部分初始化失败与额外槽。 [`CoreService::Init`（基线 92 行）](../services/core/src/core_service.cpp)
- **Target。** Infrastructure · [`infrastructure/assembly`](../services/multisim/infrastructure/assembly)。`infrastructure/assembly/`，复用 SimModuleFactory、PrimaryHostLifecycle、HostPorts、SlotCatalog。 [`sim_module_factory.cpp`](../services/multisim/infrastructure/assembly/sim_module_factory.cpp)
- **修改范围。** 生产限 `infrastructure/assembly/`。测试拟新增 `cases/target/migration/p6_1_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P6.1-T02](#p61-t02)、[P6.2-T01](#p62-t01)、[P6.3-T02](#p63-t02)、[P7.3](#p73)。并行无登记候选。
- **验证与完成。** 可先查看 `AF2Module.FactoryPublishesRealTopologyAndRunsC0`。Both 见 `SIM-GET-REAL-COUNT-CALLER-VISIBILITY` 及 JSON 的适用范围。验收项为Core→RIL→SIM→搜网的依赖，初始化中断和调用可见性。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p61-t02"></a>

### P6.1-T02 生产 Stop/Drain/重建

- **目标。** 核验并交付 生产 Stop/Drain/重建。
- **Legacy。** 清理遵循 Core、SIM 和共享 RIL 原责任；已接纳工作与回调需排空后再重建。 [`CoreService::OnStop`（基线 144 行）](../services/core/src/core_service.cpp)
- **Target。** Infrastructure · [`infrastructure/assembly`](../services/multisim/infrastructure/assembly)。`infrastructure/assembly/`，复用 SimModuleFactory、PrimaryHostLifecycle、HostPorts、SlotCatalog。 [`sim_module_factory.cpp`](../services/multisim/infrastructure/assembly/sim_module_factory.cpp)
- **修改范围。** 生产限 `infrastructure/assembly/`。测试拟新增 `cases/target/migration/p6_1_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P6.1-T01](#p61-t01)。后续为 [P6.2-T01](#p62-t01)、[P7.3](#p73)。并行无登记候选。
- **验证与完成。** 可先查看 `AF2Module.FactoryPublishesRealTopologyAndRunsC0`。Both 见 `SIM-GET-REAL-COUNT-CALLER-VISIBILITY` 及 JSON 的适用范围。验收项为关闭新准入、已接纳工作与共享宿主资源，验证同进程重建及无旧回调写入。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p62-t01"></a>

### P6.2-T01 条件源和库导出

- **目标。** 核验并交付 条件源和库导出。
- **Legacy。** 原目标受产品条件源、库导出和宿主装配控制，核对受支持配置及实际链接输入。 [`CoreService::Init`（基线 92 行）](../services/core/src/core_service.cpp)
- **Target。** Infrastructure · [`infrastructure/assembly/exports`](../services/multisim/infrastructure/assembly/exports)。 [`BUILD.gn`](../services/multisim/BUILD.gn)
- **修改范围。** 生产限 `infrastructure/assembly/exports/`。测试拟新增 `cases/target/migration/p6_2_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P6.1-T01](#p61-t01)、[P6.1-T02](#p61-t02)。后续为 [P7.3](#p73)。并行无登记候选。
- **验证与完成。** 可先查看 `AF2Module.FactoryPublishesRealTopologyAndRunsC0`。当前任务无登记 Both，按后端保留断言和缺项。验收项为开闭 eSIM/vSIM、原构造/销毁 ABI、符号、CFI 及实际链接输入。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p63-t01"></a>

### P6.3-T01 调用方可见槽数及权限

- **目标。** 复用样板并验证 调用方可见槽数及权限。
- **Legacy。** 无 Manager 使用默认配置；有 Manager 沿原返回，仅原值为 3 时按当前调用者投影到 2 或 3。 [`CoreServiceStub::OnGetRealSimCount`（基线 2003 行）](../services/core/src/core_service_stub.cpp)
- **Target。** Infrastructure · [`infrastructure/compatibility/api`](../services/multisim/infrastructure/compatibility/api)。`infrastructure/compatibility/api/`，复用 LegacySimFacade、各旧入口。 [`real_sim_count_query.cpp`](../services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp)
- **修改范围。** 生产限 。测试先复用既有 Host 回归，新增项按 JSON 条件，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.1-T01`、`P2.1-T02`、`P2.2-T01`、`P2.2-T02`、`P2.4-T01`、`P2.4-T02`。
- **验证与完成。** 分别验证 `PrimaryEntry.ThirdSlotVisibilityFollowsCaller`、`TargetRealSimCount.ThirdSlotVisibilityFollowsCaller` 和 JSON 指定的 Both 映射，真实调用者另行验证。验收项为0/2/3/厂商原值、无 Manager、三槽授权交替。复用 ReadForCaller。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p63-t02"></a>

### P6.3-T02 真实 SA/IPC/ANI/EXT 兼容桥

- **目标。** 核验并交付 真实 SA/IPC/ANI/EXT 兼容桥。
- **Legacy。** 旧 Core/Stub、IPC、ANI/EXT 持有不同入口校验与输出；FactoryReset 的网络恢复保持原归属。 [`CoreServiceSim::GetSlotId`（基线 347 行）](../services/core/src/core_service_sim.cpp)
- **Target。** Infrastructure · [`infrastructure/compatibility/api`](../services/multisim/infrastructure/compatibility/api)。`infrastructure/compatibility/api/`，复用 LegacySimFacade、各旧入口。 [`legacy_account_entry.cpp`](../services/multisim/infrastructure/compatibility/api/legacy_account_entry.cpp)
- **修改范围。** 生产限 `infrastructure/compatibility/api/`。测试拟新增 `cases/target/migration/p6_3_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P6.1-T01](#p61-t01)。后续为 [P7.3](#p73)。并行无登记候选。
- **验证与完成。** 可先查看 `PrimaryEntry.ThirdSlotVisibilityFollowsCaller`。Both 见 `SIM-GET-REAL-COUNT-CALLER-VISIBILITY` 及 JSON 的适用范围。验收项为检查 Stub/Proxy、App UID、ArkTS isSupported、错误映射与工厂重置仍在搜网。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p64-t01"></a>

### P6.4-T01 通知与回调死亡

- **目标。** 核验并交付 通知与回调死亡。
- **Legacy。** Binder 对象去重；死亡登记失败和锁外通知快照交付有各自行为。 [`MultiSimMonitor::RegisterSimAccountCallback`（基线 725 行）](../services/sim/src/multi_sim_monitor.cpp)
- **Target。** Infrastructure · [`infrastructure/compatibility/events`](../services/multisim/infrastructure/compatibility/events)。 [`legacy_completion.cpp`](../services/multisim/infrastructure/compatibility/events/legacy_completion.cpp)
- **修改范围。** 生产限 `infrastructure/compatibility/events/`。测试拟新增 `cases/target/migration/p6_4_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.1-T01`、`P2.1-T02`、`P2.2-T01`、`P2.2-T02`、`P2.4-T01`、`P2.4-T02`。
- **验证与完成。** 已取证入口 legacy `ShutdownExtra.WatcherLateCallbackAfterOwnerDestruction`，用例边界和命令见 JSON。验收项为原注册/反注册、重复通知、静默死亡、排队事件及原六类输出。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p64-t02"></a>

### P6.4-T02 用户切换、重连和诊断

- **目标。** 核验并交付 用户切换、重连和诊断。
- **Legacy。** 用户 ready/switch 用 -1 判无效，后续更新保留各自条件；SIM/OPKEY 创建 URI 固定 user=100。 [`MultiSimMonitor::InitListener`（基线 483 行）](../services/sim/src/multi_sim_monitor.cpp)
- **Target。** Infrastructure · [`infrastructure/compatibility/events`](../services/multisim/infrastructure/compatibility/events)。
- **修改范围。** 生产限 `infrastructure/compatibility/events/`。测试拟新增 `cases/target/migration/p6_4_t02_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.2-T02](#p12-t02)。后续为 [P7.3](#p73)。并行候选为 `P1.4-T01`、`P1.4-T02`、`P2.6-T03`、`P3.2-T01`、`P3.2-T02`、`P4.1-T01`、`P4.1-T02`、`P4.2-T01`、`P4.2-T02`、`P4.4-T01`、`P4.4-T02`、`P4.5-T01`、`P4.5-T02`、`P4.6-T01`、`P4.6-T02`、`P5.2-T01`、`P5.2-T02`、`P5.3-T01`、`P5.3-T02`。
- **验证与完成。** 本任务在现行台账中暂无精确用例入口。当前任务无登记 Both，按后端保留断言和缺项。验收项为验证 DataShare ready、常用/非主用户、SIM/OPKEY URI、重连恢复及匿名化。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p65-t01"></a>

### P6.5-T01 FFRT/Binder 原等待和效果收据

- **目标。** 核验并交付 FFRT/Binder 原等待和效果收据。
- **Legacy。** 等待、原回包、FFRT 投递和设备完结是不同信号；原生 Binder 等待单位和效果归因仍待取证。 [`SimStateHandle::ProcessEvent`（基线 850 行）](../services/sim/src/sim_state_handle.cpp)
- **Target。** Infrastructure · [`infrastructure/request`](../services/multisim/infrastructure/request)。`infrastructure/request/`，复用 RuntimeOperationStore、RequestContext/Ref。 [`runtime_operation_store.cpp`](../services/multisim/infrastructure/request/runtime_operation_store.cpp)、[`resource_radio_runtime.cpp`](../services/multisim/device/resource/resource_radio_runtime.cpp)
- **修改范围。** 生产限 `infrastructure/request/`。测试拟新增 `cases/target/migration/p6_5_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P7.3](#p73)。并行候选为 `P1.1-T01`、`P1.1-T02`、`P2.1-T01`、`P2.1-T02`、`P2.2-T01`、`P2.2-T02`、`P2.4-T01`、`P2.4-T02`。
- **验证与完成。** 已取证入口 legacy `ShutdownExtra.CoreEntrySealDrainsAcceptedIpcBeforeLegacyStop`、target `TargetPrimaryB.ResourceRetainsOwnerDeliveryWhenDispatchIsStopped`，用例边界和命令见 JSON。验收项为投递拒绝、超时、早回、晚回、重复回包、Stop，区分客户端结束与设备完成。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json) · [专项契约](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#application)

<a id="p66-t01"></a>

### P6.6-T01 纯身份类型及 ABI 消费者

- **目标。** 核验并交付 纯身份类型及 ABI 消费者。
- **Legacy。** 公开槽和 simId 按原校验及投影，内部身份类型留在窄边界内。 [`CoreServiceSim::GetRealSimCount`（基线 1656 行）](../services/core/src/core_service_sim.cpp)
- **Target。** Infrastructure · [`infrastructure`](../services/multisim/infrastructure)。`infrastructure/` 根部，复用 sim_identity.h 等必要纯类型。 [`slot_catalog.cpp`](../services/multisim/infrastructure/assembly/slot_catalog.cpp)、[`sim_identity.h`](../services/multisim/infrastructure/sim_identity.h)
- **修改范围。** 生产限 `infrastructure/`。测试拟新增 `cases/target/migration/p6_6_t01_test.cpp`，文档记录本任务状态和证据。
- **依赖。** 前置为 [P1.1-T01](#p11-t01)。后续为 [P7.3](#p73)。并行候选为 `P1.1-T03`、`P1.2-T01`、`P1.3-T01`、`P1.3-T02`、`P2.3-T01`、`P2.3-T02`、`P2.5-T01`、`P3.4-T01`、`P4.3-T01`、`P4.3-T02`、`P5.1-T01`。
- **验证与完成。** 可先查看 `PrimaryEntry.ThirdSlotVisibilityFollowsCaller`。Both 见 `SIM-GET-REAL-COUNT-CALLER-VISIBILITY` 及 JSON 的适用范围。验收项为稀疏 ID、负槽、内部身份不穿越兼容边界，验证 ABI 和包含方向。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="product-tasks"></a>

## 产品验收与生产切换

Legacy 按 WU 保留现行写入、执行及重试。由各业务 Owner 和 Infra 按既有产品门禁联验。先取得 P7.3 的预切换证据，再按授权由 P7.2 逐 WU 试切、复验并记录回退，最后才进入 P7.4。

主要依据见[源码设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#migration)和[测试入口](../services/multisim/test/README.md)。

任务 · [P7.1](#p71) · [P7.2](#p72) · [P7.3](#p73) · [P7.4](#p74)

<a id="p71"></a>

### P7.1 核对全配置能力和未装配源

- **目标。** 先核对条件源、能力矩阵和 SIM-062，记录全配置启用证据及负责人裁决。
- **Legacy。** 核对各配置下旧入口、条件源和未装配源；SIM-062 的启用状态需产品证据和裁决。 [旧功能与写权入口](reference_archive/migration/SIM_Architecture_Refactor_Design.md#writer-cutover)、[`SimCacheSyncManager::SyncCacheOnUserSwitch`（基线 45 行）](../services/sim/src/sim_cache_sync_manager.cpp)
- **Target。** Infrastructure · [`services/multisim`](../services/multisim)。现有 GN/产品接入与各业务 Owner。
- **修改范围。** 当前准备证据，产品变更按门禁取得授权。测试按现有验收入口取证，文档记录本任务状态和证据。
- **依赖。** 前置为 M9 基础（无新增硬前置）。后续为 [P7.2](#p72)、[P7.3](#p73)。并行无登记候选。
- **验证与完成。** 核查全配置的 GN 和产物、真实运行可达性；按 SIM/WU 追溯当前 Legacy 承接。验收项为逐项双向签定来源。SIM-062 的支持态需负责人裁决。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p72"></a>

### P7.2 分 WU 验收、写权切换与旧入口退出

- **目标。** 接收 P7.3 候选证据。批准后按 WU 试切并记录真实写权、唯一执行、异常、重启与回退，完成后交 P7.4。
- **Legacy。** 按 WU 查明完整旧写入、执行、后台、恢复和重试闭环，逐项切换并保留回退。 [旧功能与写权入口](reference_archive/migration/SIM_Architecture_Refactor_Design.md#writer-cutover)
- **Target。** 跨 Owner · [`services/multisim`](../services/multisim)。现有 GN/产品接入与各业务 Owner。
- **修改范围。** 当前准备证据，产品变更按门禁取得授权。测试按现有验收入口取证，文档记录本任务状态和证据。
- **依赖。** 前置为 [P7.1](#p71)、[P7.3](#p73)。后续为 [P7.4](#p74)。并行无登记候选。
- **验证与完成。** 按产品和 WU 记录试切前后及回退路径，确认实际写者、执行者和重试者。验收项为按批准切换顺序关旧写、执行、后台、恢复与重试。证明启动、常态、失败、重启及回退期间始终单写。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p73"></a>

### P7.3 真实产品组合回归

- **目标。** 切换前先完成原生影子或候选联验并签出逐 WU 证据供 P7.2。试切后的真实路径、写权与回退记录进入 P7.2 退出证据。
- **Legacy。** 用真实产品组合沿原业务入口和 WU 对照预发布候选，记录原生接口、持久化及设备证据。 [旧功能与写权入口](reference_archive/migration/SIM_Architecture_Refactor_Design.md#writer-cutover)
- **Target。** 跨 Owner · [`services/multisim`](../services/multisim)。现有 GN/产品接入与各业务 Owner。
- **修改范围。** 当前准备证据，产品变更按门禁取得授权。测试按现有验收入口取证，文档记录本任务状态和证据。
- **依赖。** 前置为 [P7.1](#p71) 和全部 63 个 P1～P6 叶子任务。后续为 [P7.2](#p72)。并行无登记候选。
- **验证与完成。** 按门禁执行原生组合与真实目标联验，并对比 Legacy/Target 的返回、持久化、通知和设备效果。验收项为通过 OHOS/ABI/CFI、Provider、RIL/HDI、SA/IPC、HIL、外仓联验。提供配置和逐 WU 证据。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="p74"></a>

### P7.4 整个替代闭环后的构建和文档清理

- **目标。** 以 P7.2 完整退出及对应产品回归为输入，核对清理和独立离线差分的固定 Legacy 基线。
- **Legacy。** 核对各配置和全部消费者，依替代完成及回退结果退出旧装配。 [旧功能与写权入口](reference_archive/migration/SIM_Architecture_Refactor_Design.md#writer-cutover)
- **Target。** Infrastructure · [`services/multisim`](../services/multisim)。现有 GN/产品接入与各业务 Owner。
- **修改范围。** 当前准备证据，产品变更按门禁取得授权。测试按现有验收入口取证，文档记录本任务状态和证据。
- **依赖。** 前置为 [P7.2](#p72)。后续为无。并行无登记候选。
- **验证与完成。** 按既有产品组合复验升级、回退、链接和构建，核对各 Legacy 消费者的退出。验收项为重扫各配置与消费者，排除 Legacy 业务仍在生产链接，验证发布及升级回退。 [任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)

<a id="source-navigation"></a>

## 源码阅读路径

<a id="primary-source"></a>

### Primary

| 节点 | 路径、类和关键方法 | 主要职责 |
| --- | --- | --- |
| Legacy 对外入口 | `interfaces/innerkits/include/i_core_service.h`；`frameworks/native/src/core_service_proxy.cpp`；`services/core/src/core_service_stub.cpp`；`services/core/src/core_service.cpp` 的 `CoreService::SetPrimarySlotId`；`services/core/src/core_service_sim.cpp` 的 `CoreServiceSim::SetPrimarySlotId` | 公开/IPC 入口保持旧签名，Stub/Proxy 进入 Core SIM 后转交 Legacy Manager |
| Legacy 业务入口 | `services/sim/src/sim_manager.cpp` 的 `SimManager::SetPrimarySlotId`；`services/sim/src/multi_sim_controller.cpp` 的 `MultiSimController::SetPrimarySlotId` | 保持现生产输入、错误、计划、重试和通知行为 |
| Target 兼容入口 | `LegacySimFacade::SetPrimarySlotId` 在 `services/multisim/infrastructure/compatibility/api/legacy_sim_facade.h` 声明、`legacy_primary_entry.cpp` 实现；`SimModule::SetPrimarySlotId` 在 `infrastructure/assembly/sim_module.h` 声明、`sim_module_factory.cpp` 实现并调用前者 | 兼容层解释旧槽位、调用者、结果和等待；装配层接纳模块调用并转交，不拥有角色事实 |
| Target 角色服务 | `role_assignment/assignment_service.*` 的 `AssignmentService::StartPrimarySwitch`、`AcceptRadioStep`、`AcceptPrimarySwitchTimeout` | 固定原请求，组织 Primary 业务步骤、参数、重试和完成 |
| 计划和状态 | `role_assignment/primary/primary_switch_plan.*` 的 `PlanPrimarySwitch`；`assignment_aggregate.*` 的 `AdmitTransitionWithRoleWriteSet`、`AcceptTransitionPhase` | 选择 C0/B/C1 路径并维护唯一角色转换状态 |
| Store 与 Port | `assignment_store.h`、`assignment_store_adapter.*`、`primary/primary_topology_port.h`、`primary/radio_execution_port.h` | Account/持久化/Radio 通过窄端口进入业务，不直接暴露具体实现 |
| 测试 | `test/cases/primary_test.cpp`；`test/cases/target/primary/c0_topology_integration_test.cpp` | 前者覆盖真实 Legacy 入口，后者覆盖 Target 拓扑、兼容入口和 Primary 生命周期 |

### Account

| 节点 | 路径、类和关键方法 | 主要职责 |
| --- | --- | --- |
| 兼容入口 | `account/legacy_entry.h`；`infrastructure/compatibility/api/legacy_account_entry.cpp` 的 `LegacySimFacade::SetShowName`、`SaveImsSwitch`、`QueryImsSwitch` 等 | 转换旧调用参数、权限、错误和同步完成 |
| 业务编排入口 | `account/topology_service.*` 的 `TopologyService::DiscoverAccount`、`ReadAccount`、`ReloadAccounts` | 接纳账户发现、Binding、资料、激活和 Reload 的业务流程 |
| 账户事实 | `account/account_registry.*` 的 `Read`、`PublishDiscovery`、`AcceptReload`、`ReadProjection` | 保存账户 Current/Historical 投影和字段版本 |
| Binding 事实 | `account/binding_index.*` 的 `Find`、`StillMatches`、`PublishBinding`、`RemoveBinding` | 保存槽位到当前账户绑定及代次，拒绝旧绑定 |
| Store 契约 | `account/account_store.h` 的 `AccountStore::LoadAccounts`、`MatchAccountByIccid`、`WriteDiscoveredAccount` | Account Owner 的持久化、查询和回执窄端口 |
| Store 适配 | `account/account_store_adapter.*` 的 `AccountStoreAdapter` | 将 Store 契约连接到 Legacy Store/受控 Provider，不成为第二业务 Owner |
| 对象图入口 | `SimModule::ReadAccount`、`SimModule::ReloadAccounts` 在 `infrastructure/assembly/sim_module.h` 声明，两个实现均位于 `infrastructure/assembly/sim_module_factory.cpp` | 提供正式 Target Host 对象图上的账户读取和 Reload 入口，实际委托给 `TopologyService` |
| 测试 | `test/cases/target/primary/c0_topology_integration_test.cpp`，含 `TargetTopologyIntegration`、`AF2Discovery`、账户资料/Reload 用例 | 覆盖现有账户发现、Binding、稀疏 ID、资料、号码和 Reload 行为 |

这两条路径只描述当前代码，不表示其中每项能力都已完成产品接入。
从新的业务需求开始时，先确定旧入口和 Owner，再进入对应测试。

### 公共机制

| 机制 | 源码入口 | 使用边界 |
| --- | --- | --- |
| 请求关联与完成 | `infrastructure/request/runtime_operation_store.*` | 保存 request/step/attempt 和完成技术状态；不调度业务 |
| 资源准入 | `device/resource/resource_barrier.h` | 按验证后的物理资源键 Acquire/MarkSent/Complete/Quarantine |
| 设备运行与回执 | `device/resource/resource_radio_runtime.*` | 接纳设备结果和排空责任，不持有角色或账户事实 |
| 卡应用会话 | `card/state/session_registry.*` | 管理有效 Card Session 代次 |
| EF/Records 加载 | `card/records/load_session.*` | 管理一次卡文件加载轮次 |
| Store 访问 | `account/account_store.h`、`role_assignment/assignment_store.h` | 只暴露各 Owner 的持久化端口 |
| 设备访问 | `role_assignment/primary/radio_execution_port.h` | Role Assignment 到 Device 的窄执行契约 |
| Stop/Drain | `infrastructure/assembly/sim_module.h` 的 `StopAcceptingAndDrain`；`infrastructure/assembly/primary_host_lifecycle.*` | 先封口再排空回调、业务效果和设备责任 |

<a id="delivery-checks"></a>

## 交付检查

- 从真实生产入口和正式对象图验收，回查每个修改方法的旧行为或批准依据。核对各 Owner 的写权、执行及重试责任、窄接口和 GN 依赖。
- 按任务验证旧输入、错误、输出参数、持久化、通知、部分效果、资源释放、迟到和 Stop/Drain。涉及共享装配、源表或共同 Scenario 时和指定维护者联验。
- 从[测试入口](../services/multisim/test/README.md)执行精确用例、适用的 Legacy Admission、Target 回归、Both/Oracle、架构/GN/迁移及完整性检查。并发改动执行适用的 ASan/TSan。原生产品构建、SO/ABI/CFI、Provider、RIL/HDI、SA/IPC 和 HIL 按任务的环境门禁记录。
- 检查链接、任务依赖和 `git diff --check`。把阶段进展、证据和缺项登记至[任务 JSON](reference_archive/tasks/SIM_Multisim_Migration_Tasks.json)，本轮增量登记至[变化报告](reference_archive/tasks/SIM_Multisim_Migration_Change_Report.md)。
