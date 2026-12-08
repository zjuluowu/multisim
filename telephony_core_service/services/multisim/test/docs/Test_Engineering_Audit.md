# SIM 多卡测试工程审计

基线为 `6111dc18929284c33377fe7f4f3461cb572e03b5`。在 Linux 工作区用
`git -c http.version=HTTP/1.1 pull --ff-only origin main` 确认快进状态和远端 SHA。
[开发指导](../../../../docs/SIM_Test_Engineering_Developer_Guide.md)、
[Host 使用说明](Host_Usage.md)和[架构清单](Test_Architecture_Inventory.json)
分别提供使用、接线和测试分层信息。最新已发布证据为
[P2.1-T01 T4 复审](evidence/p2_1_t01_physical_card_state/T4-review.md#t4-rereview)，
其 14 例 sanitizer 结果属于此前候选。此处的基线清单来自本地已有 ELF 的 GoogleTest
枚举，枚举证明可发现性。最终验收使用本轮重新构建的程序。

## 清单与可用能力

[基线唯一 ID 清单](evidence/test_engineering/baseline-inventory.json)按后端和 ELF
列出完整 GoogleTest ID。跨类别定位使用后端、ELF 和 ID 三元组。Both 以
`config/backend_capabilities.json` 的 Scenario ID 为键，配对的两次执行也在各
ELF 清单中。Python 自测以 unittest 完整 ID 为键。四个原生架构规则程序按
`run_architecture.py` 的运行单元登记，程序内部的 assert 无独立 GoogleTest ID。
`open_closed_contract_rules.cpp` 属编译期规则，由脚本校验声明并运行五个编译负控。

| 范围 | 已枚举 |
| --- | ---: |
| Legacy Host，共七个 ELF | 164 |
| Target Host，`sim_test_target_host` | 287 |
| Both/Oracle，SUPPORTED | 14 对 |
| 架构 Python unittest | 28 |
| 原生架构规则程序 | 4 |
| 测试基础设施 Python unittest | 136 |
| Host 测试基础设施 GoogleTest，已计入 Legacy ELF | 30 |

`test.py` 复用 GN/Ninja 构建、后端路由、GoogleTest 发现和单例 XML。Legacy Host
闭包含原 SIM/controller 实现，Target Host 闭包按 `sim_target_sources.gni`
链接重构后的生产代码。模块 `BUILD.gn` 的逻辑依赖和 Host GN 闭包各有门禁。
公开 Host fixture 隔离了设备和平台，Oracle 用共享场景及冻结预期对两份独立
报告判定。现有调试脚本只验证首个断点，Target 默认断点固定为
`SimModule::SetPrimarySlotId`。开发构建已有独立 O0、无 LTO 的 GN 配置，
VS Code 已能启动 Target Debug ELF，现有配置仅将输入传给 GoogleTest filter。

## 场景与边界

| 审计对象 | 输入、实际生产路径及断言 | 覆盖边界 |
| --- | --- | --- |
| `TargetTopologyIntegration.T1ConfirmedNotAppliedDoesNotCreateBinding` | 为首次观察提供 ConfirmedNotApplied Store 回执。直接执行 `SimTopologyService::DiscoverAccount`，先匹配及保留角色，发起一次写，再由 `ContinueDiscovery` 消费回执。断言写次数为 1、接纳失败且无 Binding。 | Service Integration。用例未直接读取 Account 或替身持久行；整体会话装配、真实 Provider 均在该例之外。 |
| `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding` | 通过 Factory 装配后，从 `SimModule::ObserveVerifiedCard` 交入可信 ICCID。观察运行时接纳会话后通知 Topology，Topology 执行匹配及写入，消费证据后发布账户和绑定。断言替身写入、生产当前/历史账户、Binding、角色回执及 Drain。 | Object Graph Integration。输入已是可信 ICCID，跳过真实卡观察及 EF 读取；Store 受控。 |
| `AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry` | 两张已发现卡，目标是槽 1。Target `SimModule::SetPrimarySlotId` 经 Target `SimLegacyFacade` 检查调用者、槽及 Binding 后进入 Assignment。断言成功、Primary/Data 最终槽、四个参数写入、通知顺序、无外部 completion、无 Radio 命令及 Drain。 | Target 装配图内的兼容入口和 C0 同步路径。Radio 非零执行另见 `AF2Primary.DedicatedSwitchAwaitsOriginalCompletionThroughFormalModule`，设备回执仍由替身提供。 |
| `AF2Iccid.RefreshRejectsOldReadAndLeavesNeighbourRunning` | 通过 `SimModule::ObserveCardApplication` 建两个会话，由 `LoadIccid` 及原命令证据推进、刷新目标会话。断言迟到回执无 Records/Binding、邻槽仍可发布、重新加载后有 Binding。 | 外部 EF 回复和 Store 是替身。可信观察来源、真实设备卡时序及产品通知另行验证。 |
| `MigrationP21T01.PhysicalCardStateProjection` | 生产 `SimSessionRegistry` 接受物理状态，覆盖状态值及凭据；同 raw 换代由本文件另一例和 PIN 装配例补强。 | 组件覆盖。P2.1-T02/P6.3-T02/P6.4-T01 分别跟踪可信观察、公开查询和通知入口。 |

Service、组件和完整 Host 图针对不同错误隔离边界。两层账户发现可分别检查
存储回执与会话到绑定的协作，保留两组。Primary 拒绝类用例应沿用其实际权限、
槽位或绑定边界；进入 Facade 的拒绝用例有可能在 Assignment 前返回，索引必须
反映短路条件。Target 文件 `c0_topology_integration_test.cpp` 有 162 例，横跨资料、
号码、PIN、ICCID、Primary、Data、Voice/SMS、重载与装配生命周期，当前文件名已偏离
主体职责。局部业务断言仍主要依赖阅读测试体，目录和测试名不足以单独说明真实入口。

## 实施分解

| 阶段 | 范围和交付 | 门禁 |
| --- | --- | --- |
| 1 | 审计、实例级基线清单和整改计划 | Git 基线、ELF 枚举、架构检查 |
| 2 | 按真实职责重命名 Target fixture、测试端口与替身，保留 GoogleTest ID | 命名门禁、Target 编译和清单对照 |
| 3 | 注解实际生产入口、业务效果、替身及边界，生成索引 | 规则校验、二进制发现对照、生成稳定性 |
| 4 | 复用现有 Debug 构建与 LLDB 增加用例映射，接入 VS Code | 符号解析、单例断点/栈/XML、Target 调试 |
| 5 | 优先移动已独立的业务文件，按依赖决定合并文件的拆分 | Host 源表、引用检查、测试 ID 对照 |
| 6 | 业务演练、全量回归、sanitizer、指导书与独立验收 | 分项保存本轮证据并记录状态 |

命名和索引可局部解决。跨业务合并文件共享装配、受控时序和替身状态，拆分时应先量化
真实复用边界。生产接线缺口由迁移台账管理。本专项的 Host 环境可以验证 C++ 实现和
受控边界；产品 SA/IPC、真实 Provider/RIL/卡、设备权限及 HIL 需要产品环境。

## 结论分类

| 类别 | 结论 |
| --- | --- |
| 已具备 | GN/Ninja 双后端、单例进程与 XML、Oracle、独立 Debug ELF 和 Host 受控端口 |
| 局部改造 | 角色命名、逐例入口与边界、断点自动解析和证据入档 |
| 测试架构调整 | 独立 Topology 服务场景与完整 SimModule 装配场景分别定位；保留依赖共同生命周期和设备命名空间的装配用例 |
| 生产接线缺口 | 物理卡组件见证已具备，可信观察、公开查询和通知接线仍由迁移台账中的任务跟踪 |
| 尚无验证条件 | 产品 SA/IPC、真实 Provider/RIL/卡和 HIL；Host 的可控回执仅用于验证消费端 |
