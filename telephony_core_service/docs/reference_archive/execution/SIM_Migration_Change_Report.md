# SIM 多卡迁移本轮变化报告

P2.1-T01 已修复状态测试完整性失败，物理 Card 投影及输出意图通过同输入 Legacy/Target Oracle。公开接线和产品门禁仍开放，T4 待独立审查。 [专项实现与证据](../../../services/multisim/test/docs/evidence/p2_1_t01_physical_card_state/README.md)

最新取证与任务重排见 [批次 2E～2G 状态审计](SIM_Migration_Batch_2E_2G_Status_Audit.md)。下文保留开发入口调整和外部维护路径迁移记录。

2026-12-02，基线 `8df301b0d47055ebc4e2672e4c58b419ca642088`。上一轮的任务完整性检查、P2.4-T01 领取走查、已知证据边界可从[固定报告](https://github.com/zjuluowu/multisim/blob/8df301b0d47055ebc4e2672e4c58b419ca642088/telephony_core_service/docs/reference_archive/tasks/SIM_Multisim_Migration_Change_Report.md)追溯。

- [统一入口](../../README.md)按架构师、开发负责人和开发人员导航。总览增加阶段路线、并行分工、直接后续任务较多的前置，以及 Host 与产品环境的验收边界。
- [业务任务卡](../../SIM_Development_Guide.md)按十个领域展示业务功能、已有证据、可领取阶段、目标模块及交付结果。67 个原编号、状态和验收条件继续由[任务 JSON](../../SIM_Migration_Tasks.json)维护。
- 本轮只更新文档路径和阅读方式。P2.1-T02、稀疏账户号及历史临时产物的证据边界见上轮固定报告。既有审计按原 SHA 查[历史索引](SIM_Refactor_Execution_History_20261130.md#migration-audits-20261202)。

## 外部定时维护的路径迁移

以下路径相对于 `telephony_core_service/docs/`。外部任务的读取、写回、变更检测和暂存清单都需要使用新路径。仓内路径已更新，外部配置是否切换需在调度端核对。

| 成果 | 原路径 | 新路径 |
| --- | --- | --- |
| 迁移总览与提示词 | `reference_archive/tasks/SIM_Multisim_Migration_Development_Guide.md` | `SIM_Migration_Overview.md` |
| 任务 JSON | `reference_archive/tasks/SIM_Multisim_Migration_Tasks.json` | `SIM_Migration_Tasks.json` |
| 变化报告 | `reference_archive/tasks/SIM_Multisim_Migration_Change_Report.md` | `reference_archive/execution/SIM_Migration_Change_Report.md` |
