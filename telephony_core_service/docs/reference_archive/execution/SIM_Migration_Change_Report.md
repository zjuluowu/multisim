# SIM 多卡迁移本轮变化报告

2026-12-04，补齐开发人员首次入场、任务领取、阶段准入、AI 会话恢复和交付证据入口。总览保留统一模板，业务卡按编号链接任务定义，测试工程指导补齐导航和调试链接。任务 JSON 的 11 条 Legacy 调试命令按当前 CLI 参数修正。P1.1-T01 用于领取走查，任务定义、进度和历史证据沿用台账记录。 [开发人员指导书](../../SIM_Developer_Task_Onboarding_Guide.md) · [统一 AI 提示词](../../SIM_Migration_Overview.md#ai-task-prompt)

文档核验覆盖 67 张任务卡、182 条硬前置和 328 个仓内链接及锚点。以`da77b54c0631c99df8ae284c5851342532c0e5d4`为本轮 Host 输入，Legacy 的 `RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind` 和 Target 的 `AF2Reload.SparseAccountsRebindToTheObservedApplications` 均可按精确 ID 发现并分别通过。本轮执行范围为两个 Host 样例，Both/Oracle、ASan/TSan、产品构建和真机验证均为 NOT_RUN。

2026-12-03，P2.1-T01 Card 组件 T4 独立复审 **PASS**。审查候选 `70fa0031e`，执行基线 `d7a98c00c`。原探针在旧基线重现三项失败，候选全部通过。一个共享 Scenario 的两端 2/2、18 步 MATCH，首步邻槽 pending 与零输出通过，三种扰动均检出。适用工程门禁通过。整卡维持 `T1_T2_READY`，公开 API 与产品验证均为 NOT_RUN。P2.1-T02 和 P6.4-T01 可按既有条件并行开展双槽取证。 [独立复审与阶段准入](../../../services/multisim/test/docs/evidence/p2_1_t01_physical_card_state/T4-review.md#t4-rereview)

2026-12-03，P2.1-T01 已修复同 raw 换卡的跨代状态继承。三个原失败断言全部转绿，g2 成功凭据归本代。Both 保留 18 步并恢复首步邻槽 pending 与零输出断言。候选等待独立 T4 复审。公开查询和产品验证均为 NOT_RUN。 [修复候选及原始证据](../../../services/multisim/test/docs/evidence/p2_1_t01_physical_card_state/T4-fix.md)

2026-12-03，P2.1-T01 T4 审查 BLOCKED。现有单个 Both Scenario 复跑两端 2/2、18 步匹配。独立探针复现同 raw 换卡后 g2 继承 g1 的 NOT_READY，当前共享 Oracle 还少了冻结时轨首步后的邻槽断言。任务台账已登记复审条件，后续任务沿原 DAG 准备 T1/T2。Target 公开 API 与产品验证均为 NOT_RUN。下一轮优先修复 P2.1-T01 会话隔离并补专项证据。 [独立审查与原始证据](../../../services/multisim/test/docs/evidence/p2_1_t01_physical_card_state/T4-review.md)

此前的取证与任务重排见 [批次 2E～2G 状态审计](SIM_Migration_Batch_2E_2G_Status_Audit.md)。下文保留开发入口调整和外部维护路径迁移记录。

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
