# telephony_core_service 开发与架构约束

> **适用范围：** OpenHarmony telephony_core_service 部件全部生产代码、测试代码、构建工程及技术文档。
>
> **目标：** 指导 AI Agent 和开发人员开展日常特性开发、缺陷修复、软件架构优化及 SIM 多卡重构。
>
> 本文件定义长期有效的开发和架构约束，不承担项目进度、历史决策和专项证据的存储职责。

## 1. 开发任务入口

### 1.1 基本要求

开始任何开发任务前：

1. 阅读仓库根目录及当前目录适用的 AGENTS.md。
2. 确认任务涉及的业务模块、生产调用链和现有实现。
3. 阅读相关 README、BUILD.gn、接口定义和已有测试。
4. 确认当前分支、Git SHA、工作区修改及任务授权范围。
5. 优先复用现有架构、公共能力和测试设施。

不得仅根据历史聊天、设计文档或 AI 记忆推断当前代码实现。

### 1.2 区分开发任务类型

根据实际任务选择工作方式：

| 任务类型 | 基本要求 |
|---|---|
| 新特性开发 | 明确业务 Owner、接口契约、调用链和测试范围 |
| 缺陷修复 | 定位真实根因，最小化修改，补充可复现测试 |
| 架构优化 | 分析依赖、职责、写权和演进成本，避免无效抽象 |
| SIM 多卡重构 | 遵循本文件第 5～7 节的专项约束 |
| 测试工程优化 | 优先复用现有测试设施，不污染生产代码 |
| 构建和性能优化 | 基于真实构建链路及测量数据验证效果 |

SIM 重构约束不应被扩大解释为整个 telephony_core_service 的开发限制。

## 2. 通用软件开发约束

### 2.1 生产代码修改

- 修改前理解真实调用链、数据流和状态变化。
- 优先局部修改，不进行无关重构。
- 保持已有对外 API、ABI、IDL、数据格式及兼容行为。
- 接口变更必须分析全部生产消费者。
- 不以增加抽象层、接口数量或目录数量作为架构优化目标。
- 不复制已有业务逻辑或建立重复的管理对象。
- 不以测试通过代替生产行为正确性。
- 新增公共能力必须有明确的职责和实际使用场景。

### 2.2 模块依赖

- 依赖方向必须清晰，避免循环依赖。
- 跨模块访问优先使用稳定、精简的接口契约。
- 不通过扩大 public_deps 或暴露内部头文件解决依赖问题。
- 不以总 Service、万能 Manager 或公共代码池掩盖职责问题。
- GN target、visibility、include 和实际构造关系应保持一致。
- 公共代码必须有明确的维护责任人和复用依据。

### 2.3 异步与资源管理

涉及并发、异步任务和设备资源时，必须明确：

- 请求身份及生命周期。
- 状态的唯一写入者。
- 回调和迟到结果的处理。
- 失败、取消和重试责任。
- 资源申请、释放及真实结束条件。
- Stop、Drain 和对象销毁顺序。

不得把接口返回、回调结束、资源释放和真实设备操作结束视为同一事件。

<a id="multisim-cpp"></a>

### 2.4 MultiSIM C++ 编码规范与规则路由

- `services/multisim/` 下新增或修改的生产和测试 C++ 代码 MUST 遵守[编码规范](docs/MultiSIM_CPP_Coding_Standard.md)。命名 MUST 表达真实业务语义，策略性布尔参数 MUST 在调用点表达实际含义。
- 修改指针、资源或回调前 MUST 分析 Ownership、Nullable 契约、生命周期及释放责任。禁止用机械判空或滥用 `shared_ptr` 掩盖根因。
- MUST 守住最小依赖、既有接口和行为契约。涉及所有权转移 MUST 核对唯一释放者。修改 Stop、Drain 和 Destroy MUST 核对在途工作、原票效果和销毁顺序。SIM 多卡重构另按第 5～7 节执行。

下表适用于 MultiSIM 编码、分析与评审。多项命中 MUST 取并集。首次检查实际源码后及最终修改前 MUST 重新匹配并补读。

| 触发条件 | 必读入口 |
| --- | --- |
| 新增或修改 C++、接口命名 | [命名与语义](docs/MultiSIM_CPP_Coding_Standard.md#naming)、[C++ 接口](docs/MultiSIM_CPP_Coding_Standard.md#cpp) |
| 业务归属、跨模块或 GN 依赖、服务拓扑 | [架构快速指南](docs/SIM_Architecture_Quick_Guide.md)、[依赖](docs/MultiSIM_CPP_Coding_Standard.md#architecture)、[影响分析](docs/MultiSIM_CPP_Coding_Standard.md#compatibility) |
| Nullable、所有权、资源、回调、关闭 | [生命周期](docs/MultiSIM_CPP_Coding_Standard.md#lifetime) |
| 并发、跨边界可变状态、Singleton | [并发与状态](docs/MultiSIM_CPP_Coding_Standard.md#concurrency)、[生命周期](docs/MultiSIM_CPP_Coding_Standard.md#lifetime)。跨边界状态另读[依赖](docs/MultiSIM_CPP_Coding_Standard.md#architecture)和[影响分析](docs/MultiSIM_CPP_Coding_Standard.md#compatibility) |
| 头文件、静态存储、注册、链接、动态符号 | [头文件与链接](docs/MultiSIM_CPP_Coding_Standard.md#headers)。动态符号代理另读[专项](docs/MultiSIM_CPP_Coding_Standard.md#dynamic-loading)，并读依赖、影响分析、并发和生命周期。注册与链接变更并读依赖和影响分析 |
| 外部输入、权限、Buffer、IPC、公共契约或重构 | [运行时安全](docs/MultiSIM_CPP_Coding_Standard.md#security)、[行为兼容](docs/MultiSIM_CPP_Coding_Standard.md#compatibility)按实际命中读取。IPC 同时读取两节 |
| 缺陷修复、高风险变更、测试 | [测试质量](docs/MultiSIM_CPP_Coding_Standard.md#testing)、[测试工程指导](docs/SIM_Test_Engineering_Developer_Guide.md)。测试辅助类型 MUST 遵循[测试命名规范](services/multisim/test/docs/Test_Naming_Convention.md) |
| AI 辅助工作、敏感资料或不可信内容 | [AI 行为](docs/MultiSIM_CPP_Coding_Standard.md#ai)、[AI 数据安全](docs/MultiSIM_CPP_Coding_Standard.md#ai-data) |
| 新建、复制或拆分 C/C++、GN/GNI | [文件与版权](docs/MultiSIM_CPP_Coding_Standard.md#new-files) |

## 3. 特性开发与缺陷修复

### 3.1 新特性

开发前明确：

1. 业务需求及对外行为。
2. 所属模块及职责边界。
3. 现有接口和可复用实现。
4. 数据及状态归属。
5. 正常、异常和并发场景。
6. 测试和兼容性要求。

新特性优先在正确的业务 Owner 内实现，不为了复用而引入不必要的跨模块依赖。

### 3.2 缺陷修复

必须遵循：

- 先复现，再定位根因。
- 区分生产代码缺陷、测试框架缺陷和环境问题。
- 修复根因，而不是仅修改断言或增加绕过逻辑。
- 评估对其他调用者及历史行为的影响。
- 增加能够防止问题再次发生的回归测试。
- 说明修复范围及尚未验证的风险。

不得为了消除测试失败而随意修改 Golden、降低测试门禁或伪造成功结果。

## 4. 测试与质量约束

- 优先复用已有单元测试、系统测试及集成测试设施。
- 测试应尽可能调用真实生产代码。
- Fake/Mock 用于模拟外部依赖，不得替代被测业务决策。
- 测试专属辅助代码原则上放在测试工程。
- 不因增加测试覆盖率而随意修改生产接口。
- 对并发和生命周期修改，增加相应并发、异常及资源释放测试。
- 根据修改范围执行构建、回归及适用的 ASan/TSan。
- 区分 Host、原生平台、真实设备和产品环境验证。
- 未执行的测试必须明确标记，不得推断为 PASS。

测试工程应服务于生产架构，不应反向决定生产架构。

## 5. SIM 多卡重构专项约束

本节仅在涉及 SIM 多卡重构及其相关生产代码时适用，不限制其他通信业务的正常开发。

### 5.1 重构目标

SIM 重构的最终目标是：

由 `services/multisim/` 完整替代现有 `services/sim/`，保持已批准的对外兼容契约，形成业务职责清晰、事实写权唯一、依赖可检查的实现。

迁移完成前，必须明确区分：

- Legacy 现有生产实现。
- Target 目标架构及其实际实现。
- Host 测试实现。
- 产品生产接入和写权迁移。

目录存在或 Host 测试通过，不代表已经完成生产替代。

### 5.2 Target 五组业务目录

一级目录固定为：

| 目录 | 唯一业务职责 |
|---|---|
| account | 账户身份、账户资料、Binding 和账户激活 |
| role_assignment | Primary、Data、Voice、SMS 等业务角色及其分配 |
| card | 卡应用、Session、PIN/PUK、EF、Records、eSIM 卡侧操作 |
| device | Radio、设备协议、硬件资源及真实执行资格 |
| infrastructure | 兼容接口、公共请求机制、对象装配及生命周期 |

`test/` 和 `tools/` 为工程支撑目录。

不以 Domain、Application 等理论分层替代业务一级目录。

### 5.3 架构不变量

- 每类业务事实只能有一个 Owner。
- Account、Binding、Card Session、Role 和 Device Resource 不得混为一体。
- 稀疏 simId 是合法输入，不得假设 ID 连续或使用数组下标推导身份。
- 跨业务访问使用窄契约，不直接依赖其他模块内部实现。
- Store、Adapter、Request 和 Infrastructure 不得成为第二业务写者。
- Request 提供请求关联和完成机制，不负责全局业务调度。
- Assembly 负责对象装配，不承载业务规则。
- 迟到结果不得污染新账户、新 Binding 或后继请求。
- 不得在未确认真实设备结束时释放资源或承诺安全重试。
- Core 继续拥有共享 RIL，SIM 不复制或擅自停止宿主资源。

### 5.4 Legacy 与 Target 的关系

`services/sim/` 在正式替代之前仍是需要持续维护的生产代码。

允许并要求根据正常产品需求开展：

- Legacy 特性开发。
- Legacy 缺陷修复。
- 安全和稳定性修复。
- 必要的产品兼容性调整。

但必须遵守：

1. 不得为了 Target 测试便利而修改 Legacy 生产代码。
2. 不得为了增加测试注入能力而向 Legacy 添加生产 Test Seam。
3. 不得为了测试归一而改变 Legacy 原有行为。
4. 正常生产修复如果涉及 Target 已覆盖的业务，必须评估 Target 的行为一致性和迁移影响。
5. 已批准的兼容行为不得擅自改变。
6. 生产写权迁移必须有明确授权和完整验证。

不得将 Legacy 保护解释为禁止正常生产维护，也不得将正常维护授权扩大解释为可以提前进行生产替代。

## 6. SIM 重构开发和迁移要求

涉及 `services/multisim/` 时：

- 优先复用已有 Account、Assignment、Session、ResourceBarrier、Request 和生命周期机制。
- 新增业务能力必须明确归属和实际写入位置。
- 生产迁移必须覆盖初始化、重载、后台任务、恢复、厂商入口及查询回写。
- 不允许 Legacy 和 Target 对同一业务事实双写。
- 不允许新旧实现同时承担同一设备命令或重试责任。
- 区分架构设计、Host 实现、生产接入、业务写权切换和产品验收。
- 不将未验证的产品能力描述为已完成。

eSIM、vSIM、通信共享和多端点能力必须按实际协议、资源和业务事实归属设计，不得简单复制现有 SIM 状态机。

## 7. 文档与最终交付约束

### 7.1 开发文档治理

文档应服务于开发和维护，保持简洁、准确、可独立理解。
本工作仓的 SIM 迁移从[开发入口](docs/README.md)领取。按任务编号读取[任务 JSON](docs/SIM_Migration_Tasks.json)，使用[统一 AI 提示词](docs/SIM_Migration_Overview.md#ai-task-prompt)。

优先维护：

- README：模块入口和代码导航。
- 架构说明：核心职责、模块关系和关键约束。
- 开发指导：构建、测试和调试方法。
- 接口文档：对外契约和必要的兼容说明。

详细设计、历史评审、临时方案、专项证据和任务台账按需保存在开发工作仓，不应全部堆入生产代码仓。

### 7.2 最终 OpenHarmony 仓库交付

个人重构工作仓与 OpenHarmony 官方仓库是不同的工作空间。

最终向 `openharmony/telephony_core_service` 合入时：

1. 以官方仓库实际代码和构建环境为准。
2. 只迁移完成审核且有明确维护价值的代码和文档。
3. 不机械复制个人工作仓的全部 docs、reference_archive、历史报告、测试证据和临时文件。
4. 保留官方开发人员理解和维护代码所必需的架构、接口及测试说明。
5. 检查文档链接、目录引用及外部依赖，不能留下指向个人仓库的必需链接。
6. 官方构建、测试和代码审查独立完成。
7. 未经授权不得直接修改或推送官方主线。

开发仓的完整历史证据可以继续保留，不要求全部进入官方仓库。

## 8. 任务完成与 Git 管理

每批任务结束前：

- 检查完整 Diff 和修改文件。
- 确认没有混入无关修改。
- 执行适用的构建和测试。
- 记录验证结果及未完成项。
- 必要时更新对应开发文档。
- 按仓库根 AGENTS.md 的授权执行提交和推送。

不得无差别暂存、强制覆盖用户修改或绕过分支保护。

## 9. 最终检查

每次交付前确认：

- [ ] 修改符合当前业务职责和架构边界。
- [ ] 没有引入重复业务状态或循环依赖。
- [ ] 没有破坏现有接口和兼容行为。
- [ ] 没有未经授权修改生产范围。
- [ ] 测试覆盖与实际验证范围一致。
- [ ] 异步、并发及资源生命周期正确。
- [ ] 文档准确且没有不必要的历史信息。
- [ ] Git Diff、提交范围及验证结果可追溯。

**核心原则：正常业务持续演进，架构边界保持稳定；重构逐步推进，生产质量不能倒退。**