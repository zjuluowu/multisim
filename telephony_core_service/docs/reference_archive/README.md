# SIM 重构备查资料

本目录只保存需要完整推导、逐文件映射、阶段证据或历史追溯时才查阅的资料。
日常入口仍是上一级的四篇主体文档；归档文件不得因位置或历史链接自动成为
当前权威。

## 当前结论源

主体文档需要详细依据时，优先查：

- [目标架构完整设计](architecture/SIM_Target_Architecture_Design_v1.2.md)
- [五组源码目录设计](architecture/SIM重构代码目录结构设计方案.md)
- [源码结构与功能详细设计](architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md)
- [AF-2 兼容行为正式裁决](architecture/AF2_Compatibility_Decisions_Approved_20261126.md)
- [SIM-001～062 与 WU-01～09 功能台账](migration/SIM_Architecture_Refactor_Design.md)
- [v2.3 业务子包与产品边界](migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md)
- [完整执行历史](execution/SIM_Refactor_Execution_History_20261130.md)

## 目录用途

| 目录 | 内容 |
| --- | --- |
| `architecture/` | 当前完整设计、目录、源码和已批准兼容决策的详细依据 |
| `business/` | 旧接口、业务流程和专项实现对照 |
| `migration/` | 目录迁移、SIM/WU、v2.1/v2.3 任务计划 |
| `milestones/` | AF-1 签收、AF-2 交付与分支/验收记录 |
| `execution/` | 治理前的逐阶段执行历史 |
| `knowledge/` | 跨仓、权限、条件编译、构建和问题定位专项资料 |
| `test_engineering/` | Host、双后端、调试、测试架构和阶段报告 |
| `history/` | 统一前长稿、旧稿、独立评审、汇报和被替代设计 |

`history/patches/` 保存历史架构评审使用的原始候选补丁、固定审查输入及相关
差异材料。它们仅用于历史追溯，不作为当前架构设计或开发实现依据；归档位置
变化不改变既有审查结论。当前架构以已经批准的主体设计文档为准。

## 使用边界

- Historical、Superseded、Review 和 Proposed 不是现行批准状态。
- 文件中的“当前”只适用于该文件标注的日期和 Git 基线。
- 历史 Host PASS、目录存在或提交成功不证明当前候选或产品验收。
- 原始证据、Golden、Oracle、JSON 和日志保留在
  `../../services/multisim/test/docs/evidence/` 及其 archive 目录，不移动到这里。
- 涉及已批准行为时，以固定批准记录为准；涉及当前装配时，以源码和 GN
  为准；涉及实际验证时，以带输入基线的原始证据为准。
