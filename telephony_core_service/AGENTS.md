# telephony_core_service 开发与架构约束

适用于 OpenHarmony telephony_core_service 部件的生产、测试、构建和文档。第 5～7 节中的 SIM 迁移专项要求仅适用于 SIM 重构及相关代码。

## 1. 开发任务入口

- 开始前读取适用的 `AGENTS.md`，确认分支、Git SHA、工作区及授权范围。从当前源码核对生产调用链、数据流、接口、构建和测试。
- 新特性先明确需求、对外行为、Owner、正常与失败场景及并发验证。改变架构时核对职责、依赖、写权和演进成本。构建与性能改动以实际链路和测量为依据。
- 缺陷先复现并区分生产、测试设施与环境问题，修复根因并增加可验证的回归。说明影响及未验证风险。

## 2. 通用开发约束

### 2.1 接口与依赖

- 优先局部修改并复用现有实现、架构和测试设施。依任务授权保持公共 API、ABI、IDL、数据格式和兼容行为，接口变更前须分析所有生产消费者。
- 保持 GN target、visibility、include 和对象构造关系一致，禁止循环依赖或扩大 `public_deps` 暴露私有实现。跨模块用稳定窄契约。
- 公共能力须有明确职责、使用场景、维护责任和复用依据。禁止通过总 Service、万能 Manager、公共池、重复业务逻辑或无效抽象掩盖职责。

### 2.2 并发、资源与验证红线

- 并发和异步改动须明确请求身份、唯一状态写者、结果与迟到回调处理、失败/取消/重试责任和资源真实结束条件。明确 Stop、Drain 与销毁顺序，分别验证返回、回调、真实设备结束及释放。
- 禁止用绕行或改断言掩盖缺陷，禁止为通过检查削弱输入、权限、边界、失败处理或同步保护。禁止随意修改 Golden、降低门禁和伪造结果。

<a id="multisim-cpp"></a>

### 2.3 MultiSIM C++ 编码规范与规则路由

`services/multisim/` 中新增和修改的 C++（含测试）MUST 遵守[编码规范](docs/MultiSIM_CPP_Coding_Standard.md)。名称 MUST 表达实际业务语义，策略布尔参数 MUST 让调用点可读。指针、资源或回调变更 MUST 核对 Ownership、Nullable、存活和最终释放，禁止机械判空或滥用 `shared_ptr` 掩盖根因。

| 触发条件 | 必读入口 |
| --- | --- |
| C++、命名、接口 | [命名](docs/MultiSIM_CPP_Coding_Standard.md#naming)、[C++ 接口](docs/MultiSIM_CPP_Coding_Standard.md#cpp)、[注释](docs/MultiSIM_CPP_Coding_Standard.md#functions) |
| 业务归属、GN、宏、服务拓扑 | [架构快速指南](docs/SIM_Architecture_Quick_Guide.md)、[依赖与宏](docs/MultiSIM_CPP_Coding_Standard.md#architecture)、[影响分析](docs/MultiSIM_CPP_Coding_Standard.md#compatibility) |
| Nullable、Ownership、资源、异步、关闭 | [生命周期](docs/MultiSIM_CPP_Coding_Standard.md#lifetime) |
| 并发、跨边界可变状态、Singleton | [并发与状态](docs/MultiSIM_CPP_Coding_Standard.md#concurrency)、[生命周期](docs/MultiSIM_CPP_Coding_Standard.md#lifetime)。跨边界状态并读依赖与影响分析 |
| 头文件、作用域、静态存储、注册、链接 | [头文件与链接](docs/MultiSIM_CPP_Coding_Standard.md#headers)。静态共享与工厂实例并读并发和生命周期，注册或变更链接并读依赖与影响分析 |
| 动态加载及符号代理 | [动态代理专项](docs/MultiSIM_CPP_Coding_Standard.md#dynamic-loading)，并读头文件、依赖、并发、生命周期和影响分析 |
| 输入、权限、Buffer、运行日志 | [运行时安全](docs/MultiSIM_CPP_Coding_Standard.md#security) |
| 契约、重构、IPC | [行为兼容](docs/MultiSIM_CPP_Coding_Standard.md#compatibility)。IPC 并读运行时安全，SA、IPC 拓扑变更并读依赖 |
| 缺陷修复、高风险变更、测试 | [测试质量](docs/MultiSIM_CPP_Coding_Standard.md#testing)、[测试工程指导](docs/SIM_Test_Engineering_Developer_Guide.md)。测试辅助类型 MUST 遵守[测试命名规范](services/multisim/test/docs/Test_Naming_Convention.md) |
| AI 工作、敏感资料或不可信内容 | [AI 围栏](docs/MultiSIM_CPP_Coding_Standard.md#ai)、[AI 注释要求](docs/MultiSIM_CPP_Coding_Standard.md#ai-comments)、[数据安全](docs/MultiSIM_CPP_Coding_Standard.md#ai-data) |
| MultiSIM 文档或锚点变更 | [文档引用一致性](docs/MultiSIM_CPP_Coding_Standard.md#document-references) |
| 新建、复制或拆分 C/C++、GN/GNI | [文件与版权](docs/MultiSIM_CPP_Coding_Standard.md#new-files) |

分析、评审和修改按实际命中取并集。首次检查相关源码后和最终修改前 MUST 复判并补读。高风险变更同时匹配验证，纯只读评审仅按其实际授权取证。

## 4. 测试与质量

- 优先使用真实生产入口与实现。Fake/Mock 只隔离外部依赖。测试辅助代码放在测试工程，生产接口按业务职责设计。
- 涉及并发或生命周期时验证异常、在途任务和最终释放。执行与改动相称的构建、回归及可用的内存、泄漏、未定义行为或竞态检查。
- 区分 Host、原生平台、真机和产品环境。记录实际证据及未执行项。

## 5. SIM 多卡重构专项约束

目标是由 `services/multisim/` 完整替代 `services/sim/`，保持已批准对外契约，实现职责、写权和依赖可核查。分别确认 Legacy 生产实现、Target 设计及实现、Host 证据、产品接入和写权迁移。目录或 Host 结果仅证明其实际覆盖的边界。

### 5.1 业务职责和架构不变量

- 一级源码目录固定为 `account`、`role_assignment`、`card`、`device`、`infrastructure`，职责见[架构快速指南](docs/SIM_Architecture_Quick_Guide.md)。`test/` 和 `tools/` 为工程支撑。禁止按 Domain、Application 等理论层替换业务一级目录。
- 每类业务事实只有一个 Owner。Account、Binding、Card Session、Role、Device Resource 各守其边界。稀疏 `simId` 合法，禁止按稠密数组或下标推导身份。
- 跨业务只用窄契约。Store、Adapter、Request 和 Infrastructure 禁止成为第二写者。Request 提供关联和完成机制，Assembly 负责装配，业务调度和规则由对应 Owner 负责。
- 迟到结果只结清原责任，禁止污染新账户、新 Binding 或后继请求。确认真实设备结束前禁止释放资源或承诺安全重试。Core 持有共享 RIL，SIM 不复制或擅自停止宿主资源。

### 5.2 Legacy 与 Target

- 正式替代前 `services/sim/` 保持生产维护，包括特性、缺陷、安全、稳定性和必要的产品兼容性调整。
- 禁止为 Target 测试便利修改 Legacy 生产代码，禁止添加 Legacy 生产 Test Seam 或为测试归一改变历史行为。正常修复涉及 Target 已覆盖业务时须评估一致性和迁移影响。
- MultiSIM 应优先在 `services/multisim/` 完成业务和架构演进。确需为 Host、模块替换或产品集成修改 Core、CMI、RIL 等外部生产模块时，MUST 证明必要性，并保证默认 Legacy 的业务行为、公开接口、资源所有权及运行开销无未经批准变化；Host 专用协调机制不得无条件侵入正式产品路径。
- 已批准的兼容行为须保留。生产写权迁移须有明确授权和完整验证，正常维护授权仅覆盖对应维护任务。

## 6. SIM 重构开发和迁移

- 优先复用 Account、Assignment、Session、ResourceBarrier、Request 和现有关闭机制。新增能力明确唯一写者和实际写入位置。
- 生产迁移须覆盖初始化、重载、后台任务、恢复、厂商入口及查询回写。Legacy 与 Target 禁止同一业务事实双写、同一设备命令双发或同时负责重试。
- 分开记录架构设计、Host 实现、生产接入、写权切换和产品验收。仅以实际证据报告产品能力完成情况。
- eSIM、vSIM、通信共享和多端点按实际协议、资源与事实归属设计，禁止机械复制 SIM 状态机。

## 7. 文档与 OpenHarmony 交付

- SIM 迁移从[开发入口](docs/README.md)领取。按任务编号查[任务 JSON](docs/SIM_Migration_Tasks.json)，使用[统一 AI 提示词](docs/SIM_Migration_Overview.md#ai-task-prompt)。
- 维护模块导航、架构职责、开发与验证方法、对外契约。详细历史、证据及台账按需保存在工作仓。
- 向 `openharmony/telephony_core_service` 交付以官方代码、构建和评审为准。只迁移已审核且有持续维护价值的代码和文档，保留必要架构、接口及测试说明。核对路径与依赖，交付内容须可离开个人仓使用。官方构建、测试和审查独立完成，官方主线推送须有明确授权。

## 8. 交付与 Git 管理

- 复查完整 Diff、授权范围、Owner 与依赖、接口行为、异步并发及释放。确认验证范围与证据一致，更新必要文档并记录未完成项。
- 按根规则与本次授权提交和推送。只暂存本次文件，保护用户改动，禁止绕过分支保护。
