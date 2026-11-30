# SIM 多卡重构开发入口

本项目将逐步由 `services/multisim/` 完整替代成熟的 `services/sim/`
实现。当前已达到 **AF-2 M9 Host Architecture Ready**；这不代表产品接入、
生产写权切换、SO/SA/IPC、真实设备或 RIL/HDI 验收已经完成。

## 快速入口

| 文档 | 唯一职责 |
| --- | --- |
| [架构快速理解](SIM_Architecture_Quick_Guide.md) | 重构目标、五组目录、核心业务对象、模块关系、关键机制和硬约束 |
| [开发与测试指导](SIM_Development_Guide.md) | 代码导航、新功能开发方法、常用测试命令和完成标准 |
| [唯一执行状态](SIM_Refactor_Execution_State.md) | 当前阶段、已完成、剩余任务、依赖、下一步和产品边界 |
| [备查资料](reference_archive/README.md) | 详细设计、功能/WU 清单、专项分析、里程碑和历史评审 |
| [SetPrimarySlotId 系统测试设计](SetPrimarySlotId_系统测试用例设计说明书_v6.0.md) | SIM-028 的 TC-01～TC-16、共同 Scenario、Host 结果和产品门禁 |
| [Legacy 入口修改必要性审查](SetPrimarySlotId_Legacy入口代码修改必要性审查报告.md) | Proxy/Stub 生产抽取、测试真实性、行为等价和最小修复结论 |

## 阅读顺序

1. 开发人员：先读架构快速理解，再按开发指导定位目录和测试。
2. AI Agent：先读根 `AGENTS.md` 和部件 `AGENTS.md`，再读本页、唯一执行状态和架构快速理解。
3. 处理具体业务时：从开发指导进入源码和测试；只有需要完整契约、逐文件映射或历史依据时才进入备查资料。
4. 每次开始前核对 Git SHA、工作区、当前任务状态、依赖和验收标准，不从历史 PASS 推定当前实现或产品验收。

## 当前源码

生产业务仍主要在
[`services/sim/`](../services/sim/)；目标实现位于
[`services/multisim/`](../services/multisim/)。
目标一级目录固定为 `account`、`role_assignment`、`card`、`device` 和
`infrastructure`。源码和测试导航见
[`services/multisim/README.md`](../services/multisim/README.md)和
[`services/multisim/test/README.md`](../services/multisim/test/README.md)。

## 权威关系

- 本目录的四篇文档回答日常开发、架构和当前状态问题。
- 备查资料保留完整推导和固定历史输入，不与主体文档争夺当前权威性。
- 已批准契约约束行为；源码与 GN 证明当前装配；带基线的证据证明对应验证。
- 只有完成任务相关状态变化时才更新唯一执行状态，不为每次开发新增长期报告。
- 原始测试证据继续保留在
  [`services/multisim/test/docs/evidence/`](../services/multisim/test/docs/evidence/)
  和对应 archive 目录，不随本次文档治理移动。
