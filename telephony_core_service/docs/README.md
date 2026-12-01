# SIM 多卡重构开发入口

当前 SIM 生产业务位于 `services/sim/`；`services/multisim/` 保存 Target
实现和 Legacy/Target Host 测试工程。当前已达到 **AF-2 M9 Host
Architecture Ready**，但未完成产品接入、生产写权切换、SO/SA/IPC、真实设备
或 RIL/HDI 验收。

## 必须阅读

| 文档 | 何时阅读 | 回答的问题 |
| --- | --- | --- |
| [架构快速指南](SIM_Architecture_Quick_Guide.md) | 开始任何 MultiSIM 修改前 | 五组目录、Owner、核心对象、依赖和禁止跨越的边界是什么 |
| [开发指导](SIM_Development_Guide.md) | 定位功能、编写代码或增加回归时 | 业务放在哪里，复用什么机制，如何追踪源码、测试和验证 |
| [测试工程开发指导](SIM_Test_Engineering_Developer_Guide.md) | 编写测试、运行双后端或调试时 | Fixture、Scenario、Mock、Legacy/Target、Oracle 和调试如何使用 |
| [测试工程入口](../services/multisim/test/README.md) | 实际构建或执行测试时 | 可直接执行的帮助、查找、单例、全量和断点命令 |
| [当前执行状态](SIM_Refactor_Execution_State.md#current-status) | 领取任务和报告结果前 | 当前基线、证据 SHA、已关闭内容、阻塞项和下一批任务 |

源码导航从
[`services/multisim/README.md`](../services/multisim/README.md) 进入；
Primary 和 Account 的文件级阅读路径见
[开发指导](SIM_Development_Guide.md#source-navigation)。
部件范围内的长期约束见
[`telephony_core_service/AGENTS.md`](../AGENTS.md)。

## 按需查阅

- [Host 使用说明](../services/multisim/test/docs/Host_Usage.md)：WSL、
  VS Code Testing、LLDB、CLI 调试和生产断点。
- [双后端测试架构](../services/multisim/test/docs/Backend_Architecture.md)：
  Legacy、Target、Both、Host/Device 边界和 Oracle。
- [Target 源码详细设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md)：
  文件、接口、GN target 和装配关系。
- [SetPrimarySlotId 系统测试设计](reference_archive/test_engineering/SetPrimarySlotId_系统测试用例设计说明书_v6.0.md)：
  TC-01～TC-16、共同 Scenario 和产品门禁。
- [开发指导 v2.3](reference_archive/migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md)：
  M9 之后的业务样板、32 个任务子包及产品边界。
- 具体业务、迁移或专项调试材料按
  [参考资料索引](reference_archive/README.md) 查找，不需要提前通读。

## 历史备查

独立评审、验收和执行历史见[参考资料索引](reference_archive/README.md)。原始测试证据见
[测试证据目录](../services/multisim/test/docs/evidence/)。

## 状态和证据原则

- 已批准契约约束兼容行为；当前源码与 GN 证明现有装配。
- 每项测试证据只证明其记录的 SHA、后端、输入、命令和环境。
- 旧 SHA 的 PASS 不等同当前 HEAD 已重新验证。
- Host PASS 不等同产品 Provider、RIL/HDI、SA/IPC、真实设备或 WU 写权迁移完成。
- 原始测试证据原位保存。历史输入可按固定 Git 提交追溯。
