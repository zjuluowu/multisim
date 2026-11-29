# M9 工程检查点原始证据

输入 main 为 `1dabd6f1eb2346021cf489ff27b57f03ca411938`。正式 Target 使用同一 Host 模块装配和受控设备端口。独立审查 Agent 提供了 Owner 封口及 Store 重放的最小探针，本轮在恢复后的原工作树实跑、修复和复验。

| 触发 | 修复与观察 | 原始证据 |
| --- | --- | --- |
| Owner 入队前抛错；排队成功后取消动作抛错 | 原封口工作保留并可重试；成功的实际取消仅一次。另验证先入队再抛错且同一逻辑封口被复投 | [入队异常基线](owner-post-baseline.log) · [取消异常基线](owner-cancel-baseline.log) · [修复后](target-focused.json.gz) |
| Radio 原效果结束，Owner 未确认接纳 | 保留原投递及剩余批次。已有投递在 Owner 确认静止前保持责任，已执行的任务不重放 | [丢收据变异](radio-forget-post-mutated.log) · [恢复](radio-forget-post-restored.log) · [变异位置](radio-forget-post-mutation.txt) |
| Store 全部列和原身份已证明，角色第一次暂缓 | 不再解引用空可选证据，使用原 Store 证明继续接纳；原写入恰好一次 | [断言基线](discovery-assertions-baseline.log) · [同断言修复后](discovery-assertions-fixed.log) |
| Store 证明全部列，但仍未证明分配身份 | Stop 继续报告原业务责任。后到的同票分配身份可续作，不重发写入 | [提前认为已完成的变异](discovery-no-assignment-mutated.log) · [恢复](discovery-no-assignment-restored.log) · [变异位置](discovery-no-assignment-mutation.txt) |

原 Store 可选值探针对 `topology_service.cpp` 单独添加 `_GLIBCXX_ASSERTIONS` 后重新归档和链接。基线触发 libstdc++ 的 `_M_is_engaged()` 断言，同配置修复后通过。运行时变异也使用独立归档和 ELF，正式候选源码及缓存保留正例。正式 Target 定点和相邻场景 24/24，逻辑 GN/Ninja、独立语法、结构和源映射通过。冻结资产完整性覆盖 317 份原件、299 个处置项和 8 项冻结资产。[Target](target-focused.json.gz) · [架构](architecture.log) · [完整性](integrity.log)

PIN 执行审计来自未合入 D05 的 D00 基线，选定的正式入口、原传输、原会话、回调和 ResourceBarrier 生产符号均有实际计数。最终候选仍需重复相应审计。[PIN 执行审计](pin-execution-baseline.json.gz)

| 独立工作树 | 实际范围 | 证据 |
| --- | --- | --- |
| UnlockPuk `c1914548c654588498628edef19a4c2667430ab3` | Legacy 4/4、Target 3/3。行为探针分别记录缺卡、未观察及无回包/未交接原错误码，差异按计划处理 | [Legacy](puk-legacy.json.gz) · [Target](puk-target.json.gz) |
| IMSI `8a4af0e7be8de20544da3a2afafe47b4b702d8d7` | Target 4/4，Legacy 安装真实 Host fixture 后 1/1。保留原 fixture 失败 | [Legacy 基线](imsi-legacy-fixture-baseline.json.gz) · [Legacy](imsi-legacy.json.gz) · [Target](imsi-target.json.gz) |

独立实现尚待合入组合。当前候选未运行最终全量、ASan、TSan、生产产品或 GUI 验证。已有历史结果按原提交及范围保留。
