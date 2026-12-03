# MultiSIM 全仓 C++ 编码规范符合性审计报告

## 审计基线与结论

按调整后的授权，普通代码质量审计完成。发现 **19 项确认偏差、1 项待裁决**。优先处理身份代次、调用点策略和隐藏副作用。原全范围验收状态为 `CODE_COMPLIANCE_AUDIT_BLOCKED`。内存所有权、异步生命周期、并发和 Buffer 正确性按阶段安排留待独立防御性审查，本报告的分级和结论限于普通质量范围。

审计源码与规范固定在 `968eaf09decc9b2cc07e3a3e9bdff105729b3251`。恢复时本地 `main`、`origin/main` 和刚获取的远端 `main` 一致，正式规范状态为 `CODING_STANDARD_BASELINE_ACCEPTED`。规范初次提交 `57eb9cc337153755cf4d8fa33846b76e9760be05` 至此基线间，`services/multisim/` 无差异。确认项归为 `EXISTING_TECH_DEBT`，适用规范针对新增和修改代码。恢复时未发现本轮已提交记录，逐文件资产数据、语法候选、GN 图及运行日志已存在并予以复用。既有未跟踪空文件保持原样。

[资产与逐文件覆盖索引](MultiSIM_CPP_Audit_Inventory.md) · [问题明细与整改任务](MultiSIM%20全仓编码规范问题明细与整改任务清单.md) · [项目编码规范](../../MultiSIM_CPP_Coding_Standard.md) · [官方来源映射](MultiSIM_CPP_Coding_Standard_Source_Mapping.md) · [架构快速指南](../../SIM_Architecture_Quick_Guide.md)

## 资产规模与审查方法

| 源码分组 | CPP | H | 物理行 | 近似代码行 | 类、结构体、联合体 | 近似函数体 |
| --- | --- | --- | --- | --- | --- | --- |
| Target 生产形态 | 37 | 72 | 14,195 | 11,266 | 284 | 649 |
| 活动测试、替身和框架 | 65 | 119 | 34,652 | 25,931 | 291 | 1,603 |
| 归档与证据程序 | 8 | 9 | 2,940 | 2,755 | 44 | 283 |
| 测试小计 | 73 | 128 | 37,592 | 28,686 | 335 | 1,886 |
| 范围合计 | 110 | 200 | 51,787 | 39,952 | 619 | 2,535 |

共覆盖 310 个 C++ 文件与 25 个 GN 输入，合计 335 项资产。生产五组与测试的活动、归档层级均列在逐文件索引。归档清点涵盖其中的 C++ 和构建输入，以证据和历史对照使用。测试工具目录中的 Python 入口用于定位和验证，计量分母限于 C++ 与 GN。Legacy 只用于理解兼容边界。现行部件产品仍走 Legacy 实现，Target 在独立的架构、Host 及原生组件路径使用。

审计先核对全部受 Git 跟踪文件及 blob，再用未预处理的语法树和 GN 依赖图建立检索索引。结合实际声明、实现、调用者、返回值、副作用和测试验证候选，从中确认具体问题。源码覆盖指文件进入结构筛查与模块审查，语义结论以可追溯的调用链为边界。由宏生成的行为、运行时路径、外部消费者、产品编译配置和 ABI 需按其实际环境验证。

Target 的 72 个头文件均进入至少一个受限内部 GN 目标的 `public`，并受 `visibility`、`testonly` 与当前图边界限制。索引中的头声明按声明访问性计数，产品 ABI 另按兼容契约定义。现有 25 个 `source_set`、1 个 Target 聚合 `group` 和单独的架构测试入口均纳入图审查。[模块工作入口](../../../services/multisim/README.md) · [测试工程指导](../../SIM_Test_Engineering_Developer_Guide.md)

<a id="semantic-naming"></a>

## 语义化命名专项

| 专题 | 核实内容与结论 |
| --- | --- |
| 位置、路由与订阅身份 | `SlotId` 用于 Binding 的位置查找，`SubscriptionId` 用于独立的账户键。稀疏 `simId` 继续由 Legacy 边界解释。代码中对位置或角色的数组索引不能作为身份混用的证据。本轮确认的身份问题是 `SessionRef::bindingGeneration`、Binding revision 与外部看似可指定的加载票号。 |
| Account、Profile、Port 和 Binding | 通过账户事实、物理位置、卡应用打标与映射的路径抽查值类型。应继续区分待发现成员、物理位置和可核对的成员删除证据。Account reload 调用把事实与策略放在相邻布尔位，详见 MSA-04。 |
| Session、Request 和回执 | Card 注册表按卡应用键持有会话代次，Account Binding 按位置有独立 revision。Card 传输交付布尔元组包含首次业务提交和责任结清两个事实，命名较难表明该差异。 |
| 操作目的和副作用 | 号码读取入口可安排独立回写，`StopAccepting` 返回的是排空观察，角色发布通知的结束相位可随失败发送。审查结论针对接口表达，保留原动作、事件和已裁决的兼容路径。 |
| 策略布尔参数 | 普通 `AdmitModuleCall(true)` 表示原操作的收尾资格，Primary 版本另有关联回执条件。Role 超时接口也用字面布尔区分协议时限与上层等待预算。对可由局部谓词、字段名或既有协议直接理解的布尔值，未统一开单。 |
| 时间和数量单位 | 重点查看 Card EF 请求字节与十六进制响应字符的不同计量域、Role 超时触发来源和测试里的场景数字。只验证计量表达与接口阅读，具体范围和数据正确性另审。 |
| 测试接口和命名 | 活动测试按真实夹具、替身、场景和后端职责判定。登记数字模式跟踪难读、共享头隐式导入和原生辅助代码的格式偏差。保留 `AF2Imsi` 等既有 GoogleTest 注册名，并与归档程序分开统计。 |

命名与接口语义相关问题 11 项，包括身份、单位、契约与测试场景，详见 MSA-01 至 MSA-10，以及 MSA-13。现有兼容名称与经规范明确允许的测试或语言形式单列 5 项例外，不计入偏差。[身份类型](../../../services/multisim/infrastructure/sim_identity.h) · [Binding 索引](../../../services/multisim/account/binding_index.h) · [Account 注册表](../../../services/multisim/account/account_registry.h) · [测试命名约定](../../../services/multisim/test/docs/Test_Naming_Convention.md) · [保留项](MultiSIM%20全仓编码规范问题明细与整改任务清单.md#accepted-exceptions)

## 规范符合性

| 项目规范 | 本轮审查与边界 |
| --- | --- |
| [§1 命名与语义](../../MultiSIM_CPP_Coding_Standard.md#naming) | 覆盖业务身份、策略布尔、单位、动作副作用、文件和控制体命名与布局。发现跨五组的紧凑控制体写法，按共享根因登记一项。 |
| [§2 C++ 接口与语言](../../MultiSIM_CPP_Coding_Standard.md#cpp) | 核对 C++17 路径、类接口、特殊成员、公开注释、函数长度、嵌套及参数可读性。确认 Account 抽象基类隐式赋值、Role 两个长方法及 SimModule 注释与返回模型不一致。语言层扫描与代表性源码复核仍受测试宏和产品配置限制。 |
| [§3 模块边界与 GN](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 对照源码归属、include、`visibility`、`public` 与配置传播。结构及现有架构 GN 骨架通过，`runtime_cases` 的公开配置传播需以编译消费证据裁决。未生成产品或完整原生依赖图。 |
| [§4 内存与生命周期](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 对停止和收尾术语的审查放在 §1。所有权、借用、资源释放与异步存活待独立审查。 |
| [§5 并发与状态](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 同步、可见性、锁、线程、单实例和跨 DSO 唯一性待独立审查。 |
| [§6 头文件与作用域](../../MultiSIM_CPP_Coding_Standard.md#headers) | 审查包含职责、结构依赖、匿名 namespace、头中的 using 指令和防重契约。六个活动测试头的 namespace 导入及两个稳定入口的宏保护有可定位偏差。SIOF、静态析构和跨 TU/DSO 运行时行为待后续审查。 |
| [§7 运行时安全与 Buffer](../../MultiSIM_CPP_Coding_Standard.md#security) | 与单位相关的命名记在 §1。Buffer、对象表示和数据处理正确性待独立审查。 |
| [§8 测试](../../MultiSIM_CPP_Coding_Standard.md#testing) | 核对活动用例、框架、自有头、替身和后端目录职责，确认当前 Target 命名门禁通过。历史证据作为独立组。验证范围限于已有结构和命名检查。 |
| [§9 行为兼容](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 明确未来涉及的调用者、兼容约束和验证层级。已批准 CD-01/CD-02/CD-03、Legacy Admission 和生产/Target 写权边界继续作为依据。 |
| [§10 AI 辅助编程](../../MultiSIM_CPP_Coding_Standard.md#ai) | 依据当前规则定位源码和窄任务范围，留存来源、证据和验证限制。提交范围为本次审计文档。 |

## 模块分布与优先事项

| 模块 | P2 | P3 | 结论 |
| --- | --- | --- | --- |
| Account | 3 | 1 | 账户出票和接受当前成员的策略需具名，号码查询需说明回写副作用，抽象端口复制契约可收紧。 |
| Role Assignment | 3 | 0 | 两种超时入口和相位通知实参的含义应在调用点可读，长函数宜按实际职责拆分。 |
| Card | 1 | 1 | 首次交付与资源结清应具名区分，明确 EF 请求字段单位。 |
| Device | 1 | 0 | 明确封口动作与排空布尔值的不同含义。 |
| Infrastructure | 2 | 1 | 准入的两种原操作策略、会话代次和一处返回值注释存在歧义。 |
| GN | 1 | 0 | 一项配置传播待裁决。 |
| 活动测试 | 1 | 4 | 场景数字、头文件作用域、防重保护、原生测试书写和 Helper 复杂度。 |
| 跨 Target | 0 | 1 | 单行控制体按共同布局根因合并。 |
| 合计 | 12 | 8 | P0 与 P1 在本轮普通范围内各 0 项。 |

先排内部接口和身份含义，再安排可独立回归的函数复杂度、测试头与格式偏差。优先项为内部会话代次与 Binding revision、Account reload、普通与 Primary 原操作语义以及查询回写。GN 需先裁决后行动。整改按业务模块拆批，待架构负责人确认审计结果后另行启动。[整改批次与验收](MultiSIM%20全仓编码规范问题明细与整改任务清单.md#remediation)

## 验证和检查点

- 资产索引覆盖全部 310 个 C++ 与 25 个构建输入。语法候选索引记录了 Target 的 62 个直接布尔字面量调用、77 个含布尔参数的声明或定义、525 个有花括号的单行 `if`，以及全范围 43 个超过 50 行的非测试宏函数体候选和 7 个深度候选。23 个头文件 `using namespace` 命中中，活动测试有 11 处，历史证据有 12 处。候选值用于审阅，无问题数或通过率含义。
- 恢复时保留的同一基线证据中，架构结构检查通过，覆盖 109 个 Target 文件、193 条 include 与 25 个 source_set。109 个独立语法单元与一个组合头翻译单元通过，架构 GN 骨架对象编译通过。以上证据限于结构和骨架构建。Target 测试命名门禁通过，仓内导航回归 6 项通过。
- 三份审计文档的相对链接、锚点、证据行、问题索引与逐文件范围单独核对。生产源码、测试 C++、已有测试证据和 GN 配置均保持基线内容。无全量产品测试结果。
- 原运行日志、逐文件资产和语法候选保留于工作环境的 `/tmp/multisim-code-audit.ICHBhb/`，关键可追溯数据已写入仓库审计文档。研究结果限于普通工程质量，后续防御性专题另立检查点。
