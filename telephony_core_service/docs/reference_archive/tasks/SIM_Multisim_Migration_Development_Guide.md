# SIM 多卡迁移与开发总览

更新于 2026-12-02。任务与证据核对基点为 `1974a6b595cccc0a7417647dbc586e36a358cad3`。各项测试以其记录的实际执行 SHA 为准。

## 项目目标

现有 SIM 代码把账户、默认角色、卡状态、设备命令和生命周期集中在少数管理对象中，槽位还同时用于位置、路由和旧缓存索引。增加卡形态或处理并发、换卡与恢复时，这些职责容易相互影响。

目标是由 [`services/multisim/`](../../../services/multisim/) 逐步承接 [`services/sim/`](../../../services/sim/) 的业务，按业务事实划分模块、收窄依赖，并使设备执行、请求关联和关闭过程可验证。迁移要保持原有对外 API、ABI、错误顺序、返回值及输出参数、持久化和通知行为。有批准的兼容差异时，按对应契约验收。见 [AD-01～AD-04](../architecture/SIM_Target_Architecture_Design_v1.2.md#architecture-ready-decisions) 和 [CD-01～CD-04](../architecture/AF2_Compatibility_Decisions_Approved_20261126.md)。

## 整体架构

```mermaid
flowchart LR
    L["Legacy 生产实现<br/>账户、角色、卡操作及设备协同"]
    C["infrastructure<br/>兼容入口、请求关联和生命周期"]
    A["account<br/>账户、绑定、资料和激活"]
    R["role_assignment<br/>主卡及默认 Data、Voice、SMS"]
    S["card<br/>卡应用、Session、卡文件和 eSIM"]
    D["device<br/>Radio 和物理资源"]
    H["外部存储及设备<br/>Provider、RIL／HDI"]
    L -.->|逐项对照迁移| C
    C --> A
    C --> R
    C --> S
    S -->|"卡观察"| A
    A -->|"绑定和资格"| R
    S -->|"卡命令"| D
    R -->|"Radio 请求"| D
    A -->|"账户持久化"| H
    D -->|"设备执行"| H
```

图中的箭头表示迁移关系或业务协作。每项业务事实由一个 Owner 写入，跨模块走窄接口。换卡要区分槽位、账户、绑定和 Session，合法稀疏 `simId` 按持久身份处理。异步结果只结清原请求，设备真实结束后才能承诺资源可复用。Core 持有共享 RIL，SIM 装配和关闭沿用宿主责任。源码与调用关系见[业务源码导航](../../SIM_Development_Guide.md#source-navigation)和[源码详细设计](../architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#architecture)。

当前阶段为 **AF-2 M9 Host Architecture Ready**。Legacy 仍承担生产入口，WU-01～WU-09 都是 `LEGACY_ACTIVE`。产品接入、原生构建与链接、真实 Provider、RIL/HDI、SA/IPC、设备及写权切换各有独立门禁。见[里程碑与生产状态](../../SIM_Refactor_Execution_State.md#current-status)。

## 业务迁移全景

统计来自[任务 JSON](SIM_Multisim_Migration_Tasks.json)的 `tasks` 和 `stage_status`。完成指有整卡完成记录，进行中指有 T1～T4 开始或交付记录，尚未开始指台账未记录开工。后一列包含已经规划、可领取或受门禁限制的任务，实际是否另有在途工作以可追溯证据为准。Host 样板、单项测试通过或历史审计关闭均按各自范围记录。32 个父包、62 个 SIM 行为项和 9 个 WU 用于追踪，未重复计入任务总数。

| 业务领域 | 任务数 | 完成 | 进行中 | 尚未开始 | 当前交付门禁 |
| --- | ---: | ---: | ---: | ---: | --- |
| [账户、绑定、资料与 IMS 偏好](../../SIM_Development_Guide.md#account-tasks) | 9 | 0 | 5 | 4 | 原生入口、写后返回裁决、Provider 与发现原票证据 |
| [卡状态、安全、EF 与 Records](../../SIM_Development_Guide.md#card-tasks) | 13 | 0 | 4 | 9 | 同轨通知与产品卡态，解码边界 Oracle，EF 和会话前置 |
| [设备资源与 Radio](../../SIM_Development_Guide.md#device-tasks) | 4 | 0 | 2 | 2 | 真实物理域、路由与设备完结 |
| [账户激活与主卡](../../SIM_Development_Guide.md#primary-tasks) | 6 | 0 | 0 | 6 | 卡态、资源、角色写集与厂商拓扑 |
| [默认语音、短信与数据角色](../../SIM_Development_Guide.md#role-tasks) | 2 | 0 | 0 | 2 | 角色写集、原参数与恢复顺序验证 |
| [卡内电话簿、短信与 STK](../../SIM_Development_Guide.md#card-app-tasks) | 6 | 0 | 0 | 6 | 按卡态、PIN2、EF 和加载任务的硬前置推进 |
| [运营商配置、IMS 能力与权限](../../SIM_Development_Guide.md#carrier-tasks) | 6 | 0 | 0 | 6 | Records／解析、通道及 Provider/重连证据 |
| [eSIM 卡侧与 vSIM/外仓协作](../../SIM_Development_Guide.md#esim-tasks) | 8 | 0 | 0 | 8 | 通道和设备资源前置，外仓协议及真实产品证据 |
| [生命周期、异步机制与公开兼容](../../SIM_Development_Guide.md#integration-tasks) | 9 | 0 | 3 | 6 | 真实 FFRT/Binder、Caller、Registry、装配及 ABI |
| [产品验收与生产切换](../../SIM_Development_Guide.md#product-tasks) | 4 | 0 | 0 | 4 | 原生产品组合、逐 WU 验收和切换授权 |
| **合计** | **67** | **0** | **14** | **53** | |

## 开始开发

1. 从上表进入业务领域。先看旧实现、Target Owner 和该领域要交付的行为。
2. 选取任务编号。以任务 JSON 的 `status` 判断领取条件，再检查 `stage_status`、硬前置、共享文件归属及证据。单纯能够查阅源码不代表可以进入实现。
3. 阅读[任务卡](../../SIM_Development_Guide.md#business-tasks)和该编号的 JSON 条目，以任务里的符号定位当前源码。同步核对适用的 [AGENTS.md](../../../AGENTS.md) 和卡片指向的设计。
4. 复制下方[统一 AI 提示词](#ai-task-prompt)，只替换任务号。有现成行为证据时继续未闭合的部分。
5. 在各自的工作区使用独立 `--out` 和 `--output`。按[测试入口](../../../services/multisim/test/README.md)的 `list`、`run`、`debug` 验证实际入口。按任务要求检查 Legacy、Target、Both/Oracle 和原生环境。
6. 以实际证据更新任务 JSON 和[本轮变化报告](SIM_Multisim_Migration_Change_Report.md)，提交时附执行 SHA、命令、后端、环境、原始报告和仍待验证的内容。涉及阶段领取或项目里程碑变化时同步对应页面。

<a id="current-work"></a>

## 当前开发重点

| 可以开展的工作 | 领取边界与接续 |
| --- | --- |
| [P2.4-T01](../../SIM_Development_Guide.md#p24-t01)、[P2.4-T02](../../SIM_Development_Guide.md#p24-t02) | 可并行做 T1/T2。T01 的 CPHS 五个 Legacy 向量已有证据，接续 GSM7/UCS 和号码边界。T02 已做源码取证，接续截断和部分接纳 Oracle。进入 T3 前核实证据及共享文件约束。 |
| [P1.1-T01](../../SIM_Development_Guide.md#p11-t01)、[P1.1-T02](../../SIM_Development_Guide.md#p11-t02)、[P1.1-T03](../../SIM_Development_Guide.md#p11-t03) | T01 补精确入口行为，T02 补同一次稀疏身份写后的返回与效果。T03 已有部分 Host 证据，正式推进仍依赖 T02，产品 Provider 和旧原票接续另验。 |
| [P2.1-T01](../../SIM_Development_Guide.md#p21-t01)、[P2.1-T02](../../SIM_Development_Guide.md#p21-t02)、[P6.4-T01](../../SIM_Development_Guide.md#p64-t01) | T01 可独立准备 eSIM、IPC 补证。T02 与 P6.4-T01 组合同轨通知、Registry/Observer 和账户清理证据，继续已定位的产品缺口。 |
| [P2.2-T01](../../SIM_Development_Guide.md#p22-t01)、[P2.2-T02](../../SIM_Development_Guide.md#p22-t02)、[P6.5-T01](../../SIM_Development_Guide.md#p65-t01) | 已有定向 Host 证据。物理域和设备完结可并行取证，最终复用结论需要 T01 的真实物理域证据。FFRT/Binder 与设备退出分别验证。 |

优先并行补解码 Oracle、卡态通知与设备完结证据。账户继续按 T01/T02 的现有缺口推进。按各任务硬前置进入实现和联验，P1.3 与 P6.3-T01 的既有 Host 样板按其覆盖范围复用。存在行为冲突时保留双方证据并提交裁决。见[现有隔离问题与承接](../execution/SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)。

<a id="ai-task-prompt"></a>

## 统一 AI 开发提示词

```text
请在当前仓库执行 SIM 多卡迁移任务 <任务编号>。

1. 首先读取 telephony_core_service/docs/reference_archive/tasks/SIM_Multisim_Migration_Tasks.json，
   用 JSON 解析器定向提取 tasks[任务编号]。按需查 sim_ids、writer_units 对应条目和技术证据；用
   telephony_core_service/docs/SIM_Development_Guide.md 中该任务卡的入口定位相关文件。先查适用的 AGENTS.md、
   Git SHA、工作区、开发与提交授权，仅打开本任务需要的源码、设计、构建图和测试。
2. 核对 status、stage_status、depends_on、successors、parallel_candidates、
   shared_file_ownership 及适用 product_gate。继续最早尚未闭合且可执行的阶段：
   T1 定向只读取证，T2 刻画行为和建回归，T3 在硬前置、契约和证据齐备后实现，
   T4 由独立审查人审查。若被阻塞，推进许可范围内可分离的取证并记录缺口。
3. 从 legacy_source 和 legacy_entry 核对真实旧调用链。确认输入及校验次序、返回和 out、
   数据写入与部分效果、通知顺序、重试、迟到回包和关闭条件。读 Target 对应设计、
   target_existing_files 和实际 GN，明确 Owner、端口、请求与写权。证据矛盾时记录两边
   的来源、SHA、复现条件及待裁决事项。已批准行为按对应契约处理。
4. 检查既有测试、Fixture、Scenario、Oracle 和构建入口，制定 permitted_scope 内的
   最小方案。按当前阶段增加或调整正常、异常、边界以及适用并发/生命周期测试，
   复用正式对象图及外部 Mock。其他 Owner、共享源表和共同 Scenario 由对应维护人处理。
5. 由 commands 和近期证据中的精确命令定位实际后端和目标，执行 list、run，必要时调试生产符号。
   proposal_commands 要在实现并注册后使用。先固定 Legacy 可观察结果，再用 Target 校验；
   有 Both 支持时使用共同 Scenario 和 Oracle，批准差异用对应契约。执行适用的构建、
   回归、架构/GN/静态检查、并发 ASan/TSan 和产品验证，并检查外在行为。
6. 逐项对照 acceptance_assertions。记录实际提交/输入、后端、环境、精确命令、源码/ELF
   身份、结果、报告及未覆盖项。按证据更新任务状态和本轮变化报告。按 AGENTS.md 和本次
   授权完成代码与文档提交，写权切换、产品接入、提交和推送遵守各自授权。
7. 禁止越过架构边界、改变任务范围、改 Legacy 生产代码掩盖 Target 问题、降低 Golden
   或 Oracle 断言、遗漏异常和边界、把 Host 通过当作产品通过，或将未验证的内容标为完成。
```

## 按需查找

- **业务实现。** 领域任务卡、修改边界、源文件和验收路径。 [业务任务指南](../../SIM_Development_Guide.md#business-tasks)
- **架构与行为。** 批准决策、模块边界、业务流程、SIM 映射与 WU 写权。 [架构与行为依据](../README.md#current-references)
- **测试工程。** 测试开发、支持矩阵、精确用例、环境及运行命令。 [测试工程开发指导](../../SIM_Test_Engineering_Developer_Guide.md) · [测试入口](../../../services/multisim/test/README.md) · [用例发现](../../../services/multisim/test/README.md#五条基本命令) · [Both 场景清单](../../../services/multisim/test/config/backend_capabilities.json)
- **评审与证据。** 历史结论和执行环境由各记录的 SHA 固定。 [历史资料索引](../README.md#historical-evidence) · [测试证据](../../../services/multisim/test/docs/evidence/)
