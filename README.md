# OpenHarmony MultiSIM 工程

本仓用于 `telephony_core_service` 中 SIM 卡管理能力的多卡架构重构。
当前保持两类实现分离：

| 目录 | 当前含义 |
| --- | --- |
| [`telephony_core_service/services/sim/`](telephony_core_service/services/sim/) | 现有生产 SIM 业务代码，当前生产写权和运行入口仍主要在此 |
| [`telephony_core_service/services/multisim/`](telephony_core_service/services/multisim/) | Target 五组业务目录、Host 可执行框架及测试工程；尚未完成产品写权切换 |

`services/multisim/` 的 Host 验证通过，不代表 `services/sim/` 已被生产替换，
也不代表真实 Provider、RIL/HDI、SA/IPC、设备或产品生命周期已经验收。

## 开始开发

1. 从[迁移与开发总览](telephony_core_service/docs/reference_archive/tasks/SIM_Multisim_Migration_Development_Guide.md)理解目标、状态和可领取的工作。
2. 到[业务任务指南](telephony_core_service/docs/SIM_Development_Guide.md#business-tasks)找任务编号、代码和验收要求，再用[统一 AI 提示词](telephony_core_service/docs/reference_archive/tasks/SIM_Multisim_Migration_Development_Guide.md#ai-task-prompt)启动任务。
3. 按[部件协作规则](telephony_core_service/AGENTS.md)和[测试工程入口](telephony_core_service/services/multisim/test/README.md)执行与交付。

完整入口见[开发文档索引](telephony_core_service/docs/README.md)。
