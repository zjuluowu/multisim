# SIM 测试工程专项质量报告

基线 `6111dc18929284c33377fe7f4f3461cb572e03b5`。本轮重新构建和运行的 C++ 与测试配置基于
`263b929190294bba47aa0fd0c1866e8a389efa83` 的测试源码。最后一批更新开发文档、
VS Code 的输出证据和元数据校验自测。Target 与 Legacy 生产代码、Golden、Oracle 和既有
用例判定语义均保持原样，目录迁移前后 287 个 Target 测试体逐例内容相同。

[审计](../../Test_Engineering_Audit.md) · [命名规范](../../Test_Naming_Convention.md) ·
[流程索引](../../Test_Flow_Traceability.md) · [调试指南](../../Host_Usage.md#target-按-googletest-id-调试) ·
[开发指导书](../../../../../../docs/SIM_Test_Engineering_Developer_Guide.md)

## 验收结果

| 检查 | 状态 | 实际结果 |
| --- | --- | --- |
| Target、Legacy Verify 构建 | PASS | GN/Ninja 完成 8 个 Host 测试 ELF 的构建 |
| Target 全量 | PASS | 287/287，业务执行证据检查均通过 |
| Legacy 全量及 CI admission | PASS | 164/164，零已知失败豁免，准入退出码 0 |
| Both/Oracle 全量 | PASS | 14 个 Scenario、28 次测试执行，后端差异和 Oracle 差异均为 0 |
| ASan | PASS | 全部 287/287；启用 leak detection 和 halt-on-error |
| TSan | PASS | 全部 287/287；启用 halt-on-error |
| 架构规则和 GN/Ninja | PASS | 28 个架构 Python 用例、4 个原生规则程序及声明/负控；Host 头依赖检查、198 个 Ninja 节点的生成依赖检查 |
| 测试基础设施 | PASS | 139 个 Python 自测，含新增 3 个元数据自测；30 个 Host 基础设施 GoogleTest 已计入 Legacy |
| 命名与追溯 | PASS | 67 处 Target 类型声明重命名，注册 ID 全部保留；Verify 与 Debug ELF 的 287/287 个 ID 与追溯索引匹配 |
| 断点符号与 CLI | PASS | 44 个唯一生产断点均解析，6 个代表性用例实际命中生产断点并退出 0；交互与负控已验证 |
| Target VS Code GUI | PASS | Remote-WSL + CodeLLDB 在生产函数停下，完成单步及单例测试 |
| 独立开发人员易用性验收 | BLOCKED | 已征集未参与本次改造的验收人，尚无指定人员或操作反馈 |
| Target 产品 SA/IPC 与真实设备 | BLOCKED | 当前交付是 Host 切片，Target 产品入口和设备闭包尚未接入 |
| Legacy 原生设备、产品 Provider/RIL 与 HIL | NOT_RUN | 本轮实跑环境为 Linux/WSL Host |
| Target 用例的 Legacy Characterization 层级 | NOT_APPLICABLE | Legacy characterization 归独立 Legacy ELF |

Target 追溯按入口分层为 Production Function Unit **1**、Component Integration **43**、
Service Integration **116**、Object Graph Integration **127**。Factory 因缺失端口等原因在
发布前失败的测试归组件级。完整枚举见[基线 ID](baseline-inventory.json)与[当前索引](../../test_flow_catalog.json)。

Legacy 早期执行会话被终止，完整重跑关闭了该项。GUI 中观察到 clangd 和 Microsoft
C++ 扩展同时启用的诊断提示，CodeLLDB 在连续快速单步时曾短暂显示帧引用错误。
在稳定停点重新查看了生产栈和局部变量，并继续执行至 GoogleTest 退出 0。

## 典型业务流程

六条演练使用 `/home/luowu/.cache/multisim/host/debug/build/sim_test_target_host`。
ELF SHA256 为 `5e25c2e880d14325fe78768964b79531584ca0c8e4317d813da2ad72a290f608`。
路径以 `services/multisim/` 为根，源行取自实际 LLDB 停点。

| GoogleTest ID | 已命中的生产路径和验证结果 |
| --- | --- |
| `TargetTopologyIntegration.T1ConfirmedNotAppliedDoesNotCreateBinding` | `TopologyService::DiscoverAccount`（`account/topology_service.cpp:102`）和 `ContinueDiscovery`（同文件 235 行）。写请求一次，回执 ConfirmedNotApplied 后无 Binding。测试体直接调用服务。PASS |
| `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding` | `SimModule::ObserveVerifiedCard`（`infrastructure/assembly/sim_module_factory.cpp:752`）到 Topology 两个停点。真实当前/历史 Account 与 Binding 都指向订阅 41。Fake Store 提供持久写回执。PASS |
| `AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry` | `SimModule::SetPrimarySlotId`（`sim_module_factory.cpp:482`）、Target `LegacySimFacade::SetPrimarySlotId`（`infrastructure/compatibility/api/legacy_primary_entry.cpp:14`）、`TopologyService::ReadPrimaryTarget`（`topology_service.cpp:51`）、`AssignmentService::StartPrimarySwitch` 和 `RunTrackedPrimaryParameters`（`role_assignment/assignment_service.cpp:306/765`）。返回成功、Primary/Data 槽 1、通知顺序和零 Radio 命令。PASS |
| `AF2Primary.DedicatedSwitchAwaitsOriginalCompletionThroughFormalModule` | 同一模块入口进入 Assignment，命中 `ResourceRadioRuntime::SwitchPrimaryRadio` 与 `AcceptDeviceResult`（`device/resource/resource_radio_runtime.cpp:201/401`），再命中 `AssignmentService::AcceptRadioStep`（`assignment_service.cpp:1210`）。真正执行 Host 中的生产 Radio 提交流程，平台回执来自 Fake。PASS |
| `AF2Iccid.RefreshRejectsOldReadAndLeavesNeighbourRunning` | `SimModule::ObserveCardApplication`（`sim_module_factory.cpp:744`）进入会话，命中 `EfRecordsRuntime::Load/AcceptRead`（`card/records/ef_records_runtime.cpp:113/183`）与 `LoadSession::AddMember/TryConsumeRead`（`card/records/load_session.cpp:27/36`）。目标旧回执无法发布 Records 或 Binding，邻卡正常完成，目标重载后建立 Binding。PASS |
| `AF2Imsi.ImsiRecordsValueContract` | 同样命中卡会话、EF 加载与 LoadSession。检查 IMSI/MCC/MNC 分解、字段隔离和无账户发现。EF 回执由 Fake 提供。PASS |

负控使用同一 Discovery 测试，命中 `FakeDiscoveryAccountStore::WriteDiscoveredAccount`
辅助断点。额外的 `SimModule::UnlockPin` 已解析但未执行，虚构符号返回未解析。
两种状态分别保存在机器报告。默认输出路径 `.host-out/debug/build/sim_test_target_host`
也独立构建并完成 T1 的命中验收，其绝对路径与单独 SHA256 在原始报告中。

GUI 的 Primary 演练选用 **SIM Target (step-through)**。从生产模块进入 Facade，
取得真实 Topology Binding，再停在 Assignment。界面录下了
[生产断点和调用栈](gui/01-assignment-breakpoint.png)、
[单步及生产路径](gui/02-assignment-step.png)和[GoogleTest PASS 与退出码 0](gui/03-gtest-pass.png)。
GUI 的采集由本次实施侧完成。独立开发人员仍需按指导书自行定位测试、判断替身、运行并单步，
再记录实际卡点。

## 复现与交付

以下命令从仓库根执行。各轮完整参数和输出被保存在[机器摘要](validation.json)与
[原始证据包](host-evidence.tar.gz)。原包包含测试和调试 JSON、GoogleTest XML、
生产栈、LLDB 日志和构建检查日志。覆盖率原始 profile 由本地运行目录保留。

```sh
TEST=telephony_core_service/services/multisim/test
python3 -B "$TEST/scripts/test.py" build --backend both
python3 -B "$TEST/scripts/test.py" all --backend legacy --ci
python3 -B "$TEST/scripts/test.py" all --backend target
python3 -B "$TEST/scripts/test.py" run --backend both --no-build-if-missing
python3 -B "$TEST/scripts/test_flow_catalog.py" --check --binary .host-out/build/sim_test_target_host
python3 -B "$TEST/scripts/test.py" debug --backend target \
  --filter TargetTopologyIntegration.T1ConfirmedNotAppliedDoesNotCreateBinding
```

阶段提交按实施顺序可审查。完整变更路径见[文件清单](changed_files.txt)。

| 阶段 | 提交 |
| --- | --- |
| 基线审计 | `285a56474fdf8d748e3c41faeef5c73d236d3a28` |
| Target 命名隔离 | `0b5b87e14850504702a30bcad8c043c9b0b9d7e6` |
| 源码追溯与生成检查 | `9882946e27d3b9df528064a6e2ee7b5aaf1a39ba` |
| LLDB/VS Code 按 ID 调试 | `f86c36517d25af240ec7ce770813fa5535bc9163` |
| 目录与 GN 源表 | `263b929190294bba47aa0fd0c1866e8a389efa83` |
| 指导书、门禁与证据归档 | 引入本报告的提交 |
