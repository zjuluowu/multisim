# 首批用例完整设计

原始《SIM System Test Case Design Template》未提供。在本仓 docs/test 的md/txt及文件名搜索没有发现；未声称读取附件或采用未见模板。采用用户给定15项临时完整结构，每条均包含所有项。Owner是责任角色，尚未指定个人；Requirement/Contract/Invariant ID为本工程追踪ID，不冒称已有正式需求编号。

| Case | 场景 | 层级 | 状态 |
|---|---|---|---|
| [SIM-B-001](SIM-B-001.md) | 公开服务转发入口可调用与就绪分离 | B拟议；C待采集 | BLOCKED / 未执行 |
| [SIM-B-002](SIM-B-002.md) | 经RIL边界建立无卡状态并查询账户 | B拟议；C待采集 | BLOCKED / 未执行 |
| [SIM-B-003](SIM-B-003.md) | 单pSIM Ready身份与账户可见性 | B拟议；C待采集 | BLOCKED / 未执行 |
| [SIM-B-004](SIM-B-004.md) | 双pSIM账户映射与SIM2局部操作隔离 | B拟议；C待采集 | BLOCKED / 未执行 |
| [SIM-B-005](SIM-B-005.md) | 受控PIN Locked状态与合成响应 | B拟议；C待采集 | BLOCKED / 未执行 |

批准组件入口后新增：[SIM-COMP-001](SIM-COMP-001.md)容量查询，Level B，AUTOMATED / PASS；不替代上表五条业务例：001保留服务入口，002–005采用已批准的ISimManager组件边界。现行架构见[设计对齐](../../../../../../docs/reference_archive/test_engineering/host/design_alignment.md)，不改变各例Oracle和BLOCKED状态。
