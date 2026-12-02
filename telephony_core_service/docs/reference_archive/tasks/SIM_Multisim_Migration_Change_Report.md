# SIM 多卡迁移本轮变化报告

**2026-12-02 · 开发文档重构**

对照输入为 `1974a6b595cccc0a7417647dbc586e36a358cad3`。上一轮的累计分析和执行索引可从[迁移审计时间线](../execution/SIM_Refactor_Execution_History_20261130.md#migration-audits-20261202)查到固定版本。

## 本轮增量

| 项目 | 相对上一轮的变化 |
| --- | --- |
| 开发入口 | 现有迁移指导收敛为[总览和统一 AI 提示词](SIM_Multisim_Migration_Development_Guide.md)，按十个业务领域进入[任务卡](../../SIM_Development_Guide.md)。原源码导航仍可按需访问。 |
| 任务与状态 | 67 个任务及 32 个父包维持原编号。增补 [JSON](SIM_Multisim_Migration_Tasks.json) 的开工索引、状态词义和领域映射，既有任务状态、阶段、硬前置、后继、并行候选及 WU 状态均无变化。 |
| 历史归并 | 原指导中的审计表、旧提示词用法及累计报告固定在对照提交，由现有执行历史索引。JSON 的批次报告引用改到索引锚点，并修复行为台账中只含片段的设计链接。原结论、执行 SHA、命令与证据位置继续保留。 |
| 关闭事项与证据 | 本轮关闭文档入口重复、精确任务难以定位和报告范围累积等文档问题。沿用此前 D1～D5 的受控 Host 闭合记录。业务及产品结论无变化，本轮证据为文档结构校验和领取走查。 |

## 仍影响交付的事项

- **账户兼容。** P1.1-T02 的稀疏 ID 下写后错误完整组合仍待取证和裁决。P1.1-T03 已有部分 Host 证据，依赖 P1.1-T02 的正式推进条件仍适用。 [2B 写入](../execution/SIM_Refactor_Execution_History_20261130.md#batch-2b-p1-1-t02) · [2C 原票](../execution/SIM_Refactor_Execution_History_20261130.md#batch-2c-p1-1-t03)
- **卡态、设备与通知。** 真实 RIL/HDI、Provider、Binder、权限、物理域、设备完结和全量时序仍按原任务验收。D2D-01～07 的问题及负责人保持原归属。 [2D 收口与并行取证](../execution/SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)
- **卡文件解码。** P2.4-T01/T02 仍缺剩余向量或部分输出 Oracle。产品配置、外仓联验与写权切换仍按原门禁推进，SIM-062 的支持状态需负责人确认。 [任务 JSON](SIM_Multisim_Migration_Tasks.json) · [产品门禁](../../SIM_Development_Guide.md#product-tasks)

## 人工确认和证据边界

- P2.1-T02 的早期 `audit_gaps` 将软件 ABSENT 后 k 晚回标为 `NOT_RUN`。后续 D3 证实受控组件可恢复 READY，Monitor/Provider 同一交错仍未覆盖。两个记录的基线和范围不同，按原记录保留。真实外在行为的裁决仍归原任务。 [早期 2D](../execution/SIM_Refactor_Execution_History_20261130.md#batch-2d-p2-1-t02) · [D1～D5](../execution/SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)
- P6.4-T01 的 `existing_tests` 未登记精确名称。收口证据已有 watcher 和 ICCID Observer Host 用例，任务卡从证据引用精确入口。真实 Binder、Registry 和六类输出继续按原门禁验收。 [并行取证](../execution/SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)
- P2.4-T01/T02 的公共 ASN.1 关联来自 SIM-014。T01 的许可范围是 GSM/CPHS/号码纯解码，部分解码或丢弃策略仍按既有 D2D-04 的 Oracle 和裁决处理。 [任务卡](../../SIM_Development_Guide.md#p24-t01) · [D2D-04](../execution/SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)
- 固定历史报告保留了各次本机 `/tmp/` 产物位置。仓内可追溯报告正文、关键结果、SHA、命令和哈希。本机报告路径依赖原执行环境，Git 快照未包含那些外部原始文件。 [历史证据入口](../README.md#historical-evidence)

## 本轮验证

- 逐字段对照新旧任务 JSON，保留 67 个任务、32 个父包、62 项 SIM 行为、9 个 WU 及原状态。任务 ID 唯一，182 条硬前置边无环，后继和并行引用有效。任务卡与十个领域的进展统计逐项核对。
- Markdown 和 JSON 的相对路径、锚点及固定历史引用通过检查，`git diff --check` 通过。
- 从[总览](SIM_Multisim_Migration_Development_Guide.md#current-work)走查 [P2.4-T01](../../SIM_Development_Guide.md#p24-t01)。在任务卡找到实际 Legacy 符号、Target 拟放位置、精确用例和 AI 提示词。用 `test.py list/run --backend legacy --target sim_primary_slot_real_test` 精确发现并复跑 `SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte`，1/1 PASS。复用构建于 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9` 的 Legacy ELF，SHA-256 为 `3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3`。结果用于验证上手路径，Target 提案及产品状态按原任务台账记录。
