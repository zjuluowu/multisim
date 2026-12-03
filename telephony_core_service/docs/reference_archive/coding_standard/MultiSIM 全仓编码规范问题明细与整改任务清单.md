# MultiSIM 全仓编码规范问题明细与整改任务清单

源码基线 `968eaf09decc9b2cc07e3a3e9bdff105729b3251`。源文件行号对应此基线。 [审计报告](MultiSIM%20%E5%85%A8%E4%BB%93%20C%2B%2B%20%E7%BC%96%E7%A0%81%E8%A7%84%E8%8C%83%E7%AC%A6%E5%90%88%E6%80%A7%E5%AE%A1%E8%AE%A1%E6%8A%A5%E5%91%8A.md) · [资产与覆盖索引](MultiSIM_CPP_Audit_Inventory.md) · [规范正文](../../MultiSIM_CPP_Coding_Standard.md)

本轮普通质量范围共登记 20 项，其中 19 项为历史技术债，1 项待架构负责人裁决。相同根因合并登记。P2 表示接口可读性、构建边界或明确的可维护性影响。P3 表示风格、注释或低风险规范偏差。整改建议及验证要求面向后续任务。

<a id="r1"></a>

## R1 · Infrastructure 语义化命名

执行基线 `6c100e220ffeebb4ae0090c4d59b5109a3def1eb`。准入与成员改名见 `7c37113958311dc19521990e316a4c74c901bf0b`，会话代次见 `63cff5cec54c962e5828e48a5e1c23b4fd108927`。本节记录实际变更。下方审计证据按原基线解读。

| 编号 | 原符号 | 新符号 | 源码语义与改名理由 | 影响及行为兼容 | 验证 |
| --- | --- | --- | --- | --- | --- |
| MSA-01 | `AdmitModuleCall(bool originalOnly)` | `AdmitModuleCall(ModuleCallAdmission)` | 显式区分新调用和已有操作收尾，原票仍由入口与下游核对。 | SimModule 私有声明、实现及普通调用点。原准入顺序、帧登记保留。 | [A](#r1-verification) |
| MSA-01 | `AdmitPrimaryCall(bool originalOnly)` | `AdmitPrimaryCall(PrimaryCallAdmission)` | 明确区分新 Primary 请求和未结 C0 参数回执核对。 | SimModule 私有声明、实现及三个 Primary 调用点。独占帧与回执条件保留。 | [A](#r1-verification) |
| MSA-02 | `SessionRef::bindingGeneration` | `SessionRef::sessionGeneration` | Card 按卡应用键维护 Session 代次，与 Account 的 `bindingRevision` 分别演进。 | 内部头、Account/Card/Role 消费者及五个活动测试源。聚合类型、顺序、默认值、比较和代次规则保留。公开 IPC、产品源表和 Golden 无对应字段。 | [B](#r1-verification) |
| MSA-16 | `ReconcilePrimaryParameter` 的 disengaged 注释 | `bool` 接纳语义注释 | 准入失败或 Assignment 未接纳证据均返回 false。true 表示该证据已接纳，仍可能存在其他未结效果。 | 声明注释。签名、返回值及调用者保留。 | [A](#r1-verification) |
| R1-01 | `drained_` | `drainCompleted_` | 两次关闭观察状态通过且活动一致后置位，表示本实例已完成 Drain。 | SimModule 准入、关闭与回执投影，状态和赋值时点保留。 | [A](#r1-verification) |
| R1-02 | `accepting_` | `acceptingNewCalls_` | 模块在 Stop 前接纳新调用，已有操作收尾有独立条件。 | SimModule 准入、封口和自持有检查。 | [A](#r1-verification) |
| R1-03 | `joining_` | `drainVerificationInProgress_` | 标识两次关闭观察覆盖的 Drain 核验阶段。 | SimModule 准入记录、并行核验门禁与异常清理，置位和复位保留。 | [A](#r1-verification) |
| R1-04 | `admissionChangedDuringJoin_` | `callAdmittedDuringDrainVerification_` | 核验期间成功接纳普通或 Primary 调用即置位，包含已经归还的帧。 | SimModule 两条准入路径和关闭状态判定。 | [A](#r1-verification) |
| R1-05 | `closeHold_`、`UpdateCloseHold` | `moduleKeepAlive_`、`UpdateModuleKeepAlive` | 模块可为未结效果自持有，Stop 也会建立该引用直至 Drain。 | SimModule 自持有赋值及释放路径保留。 | [A](#r1-verification) |
| R1-06 | `nextFrame_`、`moduleCalls_`、`primaryCall_` | `nextCallFrameId_`、`activeOrdinaryCallFrameIds_`、`activePrimaryCallFrameId_` | 一个序列为普通调用帧和独占 Primary 帧分配标识。分别记在集合和可选字段。 | SimModule 私有帧状态及回执投影，原容器、编号和回执字段保留。 | [A](#r1-verification) |
| R1-07 | `frame`、`primary`、`owner`、`ReturnCall` | `callFrameId`、`isPrimaryCall`、`moduleOwner`、`ReturnCallFrame` | 作用域凭据归还已登记调用帧，标识和 Primary 属性决定移除位置。 | ModuleCall 和 SimModule 私有归还路径，析构和持有方式保留。 | [A](#r1-verification) |
| R1-08 | `ReadCloseStatus(... primary)` | `ReadCloseStatus(... primaryDrainResult)` | 参数来自宿主 Primary 关闭观察，参与模块汇总。 | 私有声明和实现，判断顺序保留。 | [A](#r1-verification) |

| 代表性调用点 | 修改前 | 修改后 |
| --- | --- | --- |
| `AcceptMsisdnEvidence` | `const auto call = AdmitModuleCall(true);` | `const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);` |
| `ReconcilePrimaryParameter` | `const auto call = AdmitPrimaryCall(true);` | `const auto call = AdmitPrimaryCall(PrimaryCallAdmission::C0_PARAMETER_RECONCILIATION);` |
| `SetPrimarySlotId` | `const auto call = AdmitPrimaryCall();` | `const auto call = AdmitPrimaryCall(PrimaryCallAdmission::NEW_REQUEST);` |

两条准入各保留一份实现。相比为四个用途新增包装入口，两个私有枚举让调用处具名表达策略，同时保留各自的锁范围、判定先后与帧登记位置。新调用显式传 `NEW_REQUEST`。

<a id="r1-verification"></a>

### 验证记录

- A · 反向归一化仅还原策略拼法和局部名称后，SimModule 的 C++ token 序列与基线一致。Target 对象图回归继续覆盖新请求、Stop 后原票、Primary 回执、Drain 后拒绝及既有返回契约。
- B · 对生产和测试消费者作逆向改名，除受影响比较表达式的折行外可还原基线。Target 与架构回归继续覆盖 Session 替换、Binding 替换、Discovery、Records 和稀疏 `simId`。
- 架构迁移检查登记 R1 活动源码摘要，以前一提交的原始 blob 回放历史校验。当前 GN 配置、架构目标、测试注册 ID、Golden、断言语义及 Oracle 保留。原生平台、产品构建、真机均为 `NOT_RUN`。

## 问题索引

| 编号 | 优先级 | 分类 | 业务模块 | 状态 | 置信度 |
| --- | --- | --- | --- | --- | --- |
| [MSA-01](#msa-01) | P2 | 命名/策略参数 | 基础设施 | R1_FIXED | HIGH |
| [MSA-02](#msa-02) | P2 | 业务身份 | 基础设施 | R1_FIXED | HIGH |
| [MSA-03](#msa-03) | P2 | 接口/请求身份 | Account | FIXED | HIGH |
| [MSA-04](#msa-04) | P2 | 接口/策略参数 | Account | FIXED | HIGH |
| [MSA-05](#msa-05) | P2 | 命名/函数副作用 | Account | FIXED | HIGH |
| [MSA-06](#msa-06) | P2 | 接口/结果命名 | Card | FIXED | HIGH |
| [MSA-07](#msa-07) | P3 | 命名/计量单位 | Card | FIXED | HIGH |
| [MSA-08](#msa-08) | P2 | 命名/关闭阶段 | Device | FIXED | HIGH |
| [MSA-09](#msa-09) | P2 | 接口/策略参数 | Role Assignment | FIXED | HIGH |
| [MSA-10](#msa-10) | P2 | 命名/通知参数 | Role Assignment | FIXED | HIGH |
| [MSA-11](#msa-11) | P2 | 复杂度/可维护性 | Role Assignment | FIXED | HIGH |
| [MSA-12](#msa-12) | P2 | GN 配置传播 | 构建 | NEEDS_ARCHITECT_DECISION | MEDIUM |
| [MSA-13](#msa-13) | P2 | 场景命名/计数语义 | 测试 | FIXED | HIGH |
| [MSA-14](#msa-14) | P3 | 头文件/namespace | 测试 | FIXED | HIGH |
| [MSA-15](#msa-15) | P3 | 头文件/include guard | 测试 | FIXED | HIGH |
| [MSA-16](#msa-16) | P3 | 注释/返回契约 | 基础设施 | R1_FIXED | HIGH |
| [MSA-17](#msa-17) | P3 | 接口/特殊成员 | Account | FIXED | HIGH |
| [MSA-18](#msa-18) | P3 | 格式/单行分支 | 跨 Target | FIXED | HIGH |
| [MSA-19](#msa-19) | P3 | 格式/控制块 | 测试 | FIXED | HIGH |
| [MSA-20](#msa-20) | P3 | 复杂度/用例辅助函数 | 测试 | FIXED | HIGH |

## 问题明细

<a id="msa-01"></a>

### MSA-01 · SimModule::AdmitPrimaryCall / AdmitModuleCall

- **定位** [`telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp:470`](https://github.com/zjuluowu/multisim/blob/968eaf09decc9b2cc07e3a3e9bdff105729b3251/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp#L470)
- **规范** [§1.3 布尔参数](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 普通私有准入由 683–692 行区分新请求与原操作收尾，true 允许封口后、Drain 前创建帧；Primary 由 470–478 行额外检查独占帧和待核对 C0 回执。615 行只有 Primary 核对走 true，213、330、396、450、535、547、563、571、579、587、594、601、608、760、767 行则走普通收尾。
- **关联证据** [`infrastructure/assembly/sim_module_factory.cpp:615`](https://github.com/zjuluowu/multisim/blob/968eaf09decc9b2cc07e3a3e9bdff105729b3251/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp#L615) · [`infrastructure/assembly/sim_module_factory.cpp:683`](https://github.com/zjuluowu/multisim/blob/968eaf09decc9b2cc07e3a3e9bdff105729b3251/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp#L683)
- **业务影响** 同名同值遮蔽不同前置条件。调用点读者无法据此区分普通收尾与 Primary 原回执核对。
- **根因** 两个私有门禁用同一个布尔拼名表达不同策略，实际原票匹配由下游执行。
- **修复方向** 分别设计可读的私有入口或策略类型，保留每条原准入条件和下游核对责任。
- **预计修改范围** sim_module.h / sim_module_factory.cpp 的两处私有声明及其全部调用者。
- **后续验证** 核对 Target 正常准入、封口后原票、Primary 待核对回执和错误顺序。已批准 Legacy Admission 路径保持原行为。

<a id="msa-02"></a>

### MSA-02 · SessionRef::bindingGeneration

- **定位** [`telephony_core_service/services/multisim/infrastructure/sim_identity.h:64`](https://github.com/zjuluowu/multisim/blob/968eaf09decc9b2cc07e3a3e9bdff105729b3251/telephony_core_service/services/multisim/infrastructure/sim_identity.h#L64)
- **规范** [§1.4 身份与代次](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 字段在 67 行，SessionRegistry::MayPublishVerifiedSession 与 generations_（card/state/session_registry.cpp 54–63、186 行）按卡应用键管理；BindingRef::bindingRevision 在本头 74–77 行独立定义，从 BindingIndex::ReadPositionRevision / StillMatches（account/binding_index.cpp 36–52 行）读取。
- **关联证据** [`card/state/session_registry.cpp:54`](https://github.com/zjuluowu/multisim/blob/968eaf09decc9b2cc07e3a3e9bdff105729b3251/telephony_core_service/services/multisim/card/state/session_registry.cpp#L54) · [`account/binding_index.cpp:36`](https://github.com/zjuluowu/multisim/blob/968eaf09decc9b2cc07e3a3e9bdff105729b3251/telephony_core_service/services/multisim/account/binding_index.cpp#L36)
- **业务影响** 同一术语暗示 Card 代次由 Account Binding 决定，容易把卡应用替换和绑定更新应用到同一条件。
- **根因** 跨业务值对象沿用早期字段名，实际数据源已分为 Card 与 Account。
- **修复方向** 先在内部端口解释两个版本的写者、作用域及不可交换性，确需改名时盘点源码消费者并保持聚合布局和兼容契约。
- **预计修改范围** sim_identity.h、SessionRegistry、BindingIndex、发现与 Records 的对照点。
- **后续验证** 覆盖换卡、原 Session、Binding 重绑与稀疏 simId；核对构造、比较和序列化使用。

<a id="msa-03"></a>

### MSA-03 · TopologyService::PrepareAccountReload

- **定位** [`telephony_core_service/services/multisim/account/topology_service.cpp:501`](../../../services/multisim/account/topology_service.cpp#L501)
- **规范** [§1.4 身份与代次](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 定义的第二参数未命名，声明 topology_service.h:78 称 loadAttempt。508–514 行用 AccountRegistry::BeginReload 生成票；519 行传 0，Target 测试 topology_service_test.cpp:886–887 传 91、92，调用者数值均不参与真正代次。
- **关联证据** [`account/topology_service.h:78`](../../../services/multisim/account/topology_service.h#L78) · [`test/cases/target/account/discovery/topology_service_test.cpp:886`](../../../services/multisim/test/cases/target/account/discovery/topology_service_test.cpp#L886)
- **业务影响** 调用签名让读者以为外部可指定票号，测试输入也容易被误读成在验证指定代次。
- **根因** 出票责任移入 Registry 后，原形参及调用形状被保留。
- **修复方向** 先核实内部 Target 使用方，调整为自分配票号的接口或写明兼容占位含义。
- **预计修改范围** TopologyService 声明、实现与相关 Target 测试入口，不涉及对外 API。
- **后续验证** 校验 Current/Historical 独立签发、原票接受、过期与拒绝分支，所有外部可见结果保持。
- **本轮状态** `FIXED`。移除调用方传入且无效的 `loadAttempt`，`AccountRegistry::BeginReload` 成为唯一出票者；更新内部 Target 调用与测试。验证为 40 项受影响 Target 用例、完整性检查及架构/GN 门禁 PASS。提交 `249e754ce1f2351e76d19b6c5abae3e2eab05b12`。

<a id="msa-04"></a>

### MSA-04 · AccountRegistry::AcceptReload

- **定位** [`telephony_core_service/services/multisim/account/topology_service.cpp:596`](../../../services/multisim/account/topology_service.cpp#L596)
- **规范** [§1.3 布尔参数](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 调用末尾为 !pendingDiscoveries_.empty(), true。account_registry.h:87–90 同时暴露 replaceable、membershipPending、requireCertifiedRemoval。实现 account_registry.cpp:422–425 先处理票号与可替换性，579–595 则以不同布尔约束控制旧投影移除。
- **关联证据** [`account/account_registry.h:87`](../../../services/multisim/account/account_registry.h#L87) · [`account/account_registry.cpp:579`](../../../services/multisim/account/account_registry.cpp#L579)
- **业务影响** 调用点无法直接读出 true 会要求权威移除证据。若将两种状态误当成可换的开关，会改变刷新成员语义。
- **根因** 并列布尔参数混入输入事实与快照接纳策略。
- **修复方向** 在 Account 内部为成员接纳策略提供显式字段或类型，保持待处理发现条件与证据门槛各自独立。
- **预计修改范围** AccountRegistry 声明/实现、TopologyService 及 account/role reload 差分用例。
- **后续验证** 验证缺失成员、同版与新版证据、待处理发现和稀疏账号路径。
- **本轮状态** `FIXED`。将 `isCompleteSnapshot`、`hasPendingDiscoveries` 保持为独立事实，移除认证要求改用 `AccountRemovalEvidencePolicy` 强类型策略；生产调用显式使用 `REQUIRE_CERTIFIED`。验证为 40 项受影响 Target 用例、完整性检查及架构/GN 门禁 PASS。提交 `249e754ce1f2351e76d19b6c5abae3e2eab05b12`。

<a id="msa-05"></a>

### MSA-05 · ShowNumberQuery::ReadAtLegacyExecutionPoint

- **定位** [`telephony_core_service/services/multisim/account/number/show_number_query.h:31`](../../../services/multisim/account/number/show_number_query.h#L31)
- **规范** [§1.5 函数名与副作用](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 实现 show_number_query.cpp:28–47 依次读原会话、卡缓存、账户和 IMS，48–50 行在成功且号码与投影不同则提交给 postBackwrite。装配 sim_module_factory.cpp:195–201 另行投递回写并交付读取结果。
- **关联证据** [`account/number/show_number_query.cpp:28`](../../../services/multisim/account/number/show_number_query.cpp#L28) · [`infrastructure/assembly/sim_module_factory.cpp:195`](../../../services/multisim/infrastructure/assembly/sim_module_factory.cpp#L195)
- **业务影响** Read 前缀掩盖条件性账户回写请求，调用者容易按纯只读函数理解。
- **根因** 内部入口名称强调 Legacy 读取时点，未点明回写调度。
- **修复方向** 为内部调用显式命名查询加回写请求，或保留入口并将条件性副作用写进声明契约。
- **预计修改范围** ShowNumberQuery、SimModule 查询装配及调用链说明。对外 GetShowNumber 保留。
- **后续验证** 验证号码来源优先顺序、原账户回写、回调时序和 CD-03。
- **本轮状态** `FIXED`。入口更名为 `QueryWithConditionalBackwrite`，声明补充条件性异步回写契约；对外 `GetShowNumber`、读取优先级、返回时序与独立回写均不变。验证为 10 项 ShowNumber 用例及完整 Account 定向集合、完整性检查和架构/GN 门禁 PASS。提交 `249e754ce1f2351e76d19b6c5abae3e2eab05b12`。

<a id="msa-06"></a>

### MSA-06 · CardCommandHandlers::deliver

- **定位** [`telephony_core_service/services/multisim/card/runtime/card_command_transport.h:51`](../../../services/multisim/card/runtime/card_command_transport.h#L51)
- **规范** [§1.3、§1.5 布尔参数与操作语义](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 声明使用 first、transportEnded。card_command_transport.cpp:170–177、194–212 传的是首次对业务提交结果，以及满足证据条件并完成资源结清的 settled，而 61–63 行未发命令也直接交付两个 true。EfRecordsRuntime::Submit（card/records/ef_records_runtime.cpp:152–178）将 first 用于首次业务处理，将 ended 传给 CloseLocalRequest。
- **关联证据** [`card/runtime/card_command_transport.cpp:194`](../../../services/multisim/card/runtime/card_command_transport.cpp#L194) · [`card/records/ef_records_runtime.cpp:152`](../../../services/multisim/card/records/ef_records_runtime.cpp#L152)
- **业务影响** 调用者可能把‘没有设备动作且已结清’或‘已确认可复用’混读为单纯传输结束，影响对结果分类的理解。
- **根因** 同一位置布尔元组承载首次交付与责任结清两个阶段事实。
- **修复方向** 在私有端口文档区分首次业务交付、未发送结清及证据结清，必要时引入具名结果字段，保持路径语义。
- **预计修改范围** CardCommandTransport 及 EF、PIN、号码三个直接消费方。
- **后续验证** 使用既有正常、未发送和需后续核对场景，验证第一次交付与重复结果的对应关系。
- **本轮状态** `FIXED`。新增 `CardCommandDelivery`，将效果、`isInitialResultDelivery`、`isTransportSettled` 分成具名字段；EF、PIN、号码消费者按字段接纳，保留未发送、首次结果和后续证据路径。46 项 Card 定向测试、完整性检查及架构/GN 门禁 PASS。提交 `a34f309621676b11b1172f5a25ec237530965a71`。

<a id="msa-07"></a>

### MSA-07 · EfIoCommand::size / EfRecordsRuntime::Submit

- **定位** [`telephony_core_service/services/multisim/card/records/ef_records_runtime.h:27`](../../../services/multisim/card/records/ef_records_runtime.h#L27)
- **规范** [§1.2 明示单位](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 头文件第 32、68 行裸 size。实现 139 行以 GET_RESPONSE_BYTES 注入，165 行以文件字节长度为 ReadBinary 参数，172 行以 size 的两倍比较十六进制字符数。已有 IMSI 测试 imsi_records_test.cpp:36–52 比较命令字段值。
- **关联证据** [`card/records/ef_records_runtime.cpp:165`](../../../services/multisim/card/records/ef_records_runtime.cpp#L165) · [`test/cases/target/card/records/imsi_records_test.cpp:36`](../../../services/multisim/test/cases/target/card/records/imsi_records_test.cpp#L36)
- **业务影响** 命令字段的单位在使用侧同时出现字节与字符，名字未表达边界单位。
- **根因** DTO 与私有参数沿用泛化的 size。
- **修复方向** 明确字段代表请求字节数并在端口说明，与响应十六进制字符数分开表达。
- **预计修改范围** EfRecordsRuntime、EfIoPort 的测试实现和断言。
- **后续验证** 既有 GET RESPONSE / READ BINARY 字段、数值和序列保持。仅审查单位命名。
- **本轮状态** `FIXED`。`EfIoCommand::size` 与 `EfRecordsRuntime::Submit` 参数统一改为 `requestedBytes`；响应长度校验继续显式比较十六进制字符数。GET RESPONSE、READ BINARY 数值与序列保持，46 项 Card 定向测试及架构/GN 门禁 PASS。提交 `a34f309621676b11b1172f5a25ec237530965a71`。

<a id="msa-08"></a>

### MSA-08 · ResourceRadioRuntime::StopAccepting

- **定位** [`telephony_core_service/services/multisim/device/resource/resource_radio_runtime.cpp:770`](../../../services/multisim/device/resource/resource_radio_runtime.cpp#L770)
- **规范** [§1.5 Stop 与 Drain](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 773 行已经设置 stopping_。返回 false 还可能表示 group、transmission 或收据未结，790 行返回 OwnerCallbacksDrained。PrimaryHostLifecycle::ObserveClose（infrastructure/assembly/primary_host_lifecycle.cpp:55–63）仅使用封口副作用，radio_receipt_test.cpp:130–132 则将返回值作为排空结果。
- **关联证据** [`infrastructure/assembly/primary_host_lifecycle.cpp:55`](../../../services/multisim/infrastructure/assembly/primary_host_lifecycle.cpp#L55) · [`test/cases/target/device/radio_receipt_test.cpp:130`](../../../services/multisim/test/cases/target/device/radio_receipt_test.cpp#L130)
- **业务影响** 同一方法同时表达封口动作和排空判定，bool 容易被解读为封口失败。
- **根因** 停止控制和关闭观测合并在同一公开给内部 target 的方法。
- **修复方向** 文档明确返回的是排空观测，未来是否拆开封口与状态查询由架构负责人决定。
- **预计修改范围** ResourceRadioRuntime 及 PrimaryHostLifecycle、Radio receipt 测试调用方。
- **后续验证** 保持封口后现有原操作许可和排空布尔含义，测试只核对接口契约与名称。
- **本轮状态** `FIXED`。内部入口更名为 `StopAcceptingAndObserveDrained`，公共注释明确副作用与返回值分别表示封口和当前排空观测；关闭顺序、设备责任与回调时序不变。102 项 Device/Primary 定向测试、完整性检查及架构/GN 门禁 PASS。提交 `ca7480721a50520e7e8b17a8048443e813d49d05`。

<a id="msa-09"></a>

### MSA-09 · AssignmentService::ExpirePrimarySwitch

- **定位** [`telephony_core_service/services/multisim/role_assignment/assignment_service.cpp:1820`](../../../services/multisim/role_assignment/assignment_service.cpp#L1820)
- **规范** [§1.3 Bool 调用点可读](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** OnScheduledRetry（199–210 行）传 true 指协议时限，AcceptPrimarySwitchTimeout（1813–1817 行）传 false 指 Legacy 等待预算。1828–1831 行 true 对 C1 后继尝试可允许先前 Delivered，false 不会。
- **关联证据** [`role_assignment/assignment_service.cpp:199`](../../../services/multisim/role_assignment/assignment_service.cpp#L199) · [`role_assignment/assignment_service.cpp:1813`](../../../services/multisim/role_assignment/assignment_service.cpp#L1813)
- **业务影响** 两个字面量代表不同事件来源和状态门槛，容易将上层等待与协议轮次截止互换。
- **根因** 私有入口使用来源布尔值驱动分支。
- **修复方向** 用有语义的来源枚举或两条内部入口，保持原超时预算和已交付判定。
- **预计修改范围** AssignmentService 私有声明、两个直接调用者及 C1/Legacy 等待测试。
- **后续验证** 核对原轮、重试轮与已经 Delivered 的事件路径，回调和错误码保持。
- **本轮状态** `FIXED`。新增 `PrimarySwitchExpirationSource::{LEGACY_WAIT_BUDGET, PROTOCOL_DEADLINE}`，两类超时来源和已 Delivered 的原判定分别可读；超时预算、轮次、回调与错误码不变。287/287 Target Host、Primary 执行审计、完整性、架构/GN 与 technical 门禁 PASS。提交 `2acda31ef5bd4e0f79e193943e2b09357b3d5553`。

<a id="msa-10"></a>

### MSA-10 · AssignmentOutputPort::PublishPrimaryPhase

- **定位** [`telephony_core_service/services/multisim/role_assignment/primary/radio_execution_port.h:166`](../../../services/multisim/role_assignment/primary/radio_execution_port.h#L166)
- **规范** [§1.2–1.5 状态与调用点](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 端口 169 行用 setDone 与 isUserSet；assignment_service.cpp:551、886、1647 有 (false,false) 或 (true,false)，assignment_output_adapter.h:32–35写明结束相位失败也可发送。部分 C1 调用点固定 false，不能从实参读出它是旧事件字段。
- **关联证据** [`role_assignment/assignment_service.cpp:551`](../../../services/multisim/role_assignment/assignment_service.cpp#L551) · [`role_assignment/assignment_service.cpp:1647`](../../../services/multisim/role_assignment/assignment_service.cpp#L1647) · [`role_assignment/assignment_output_adapter.h:32`](../../../services/multisim/role_assignment/assignment_output_adapter.h#L32)
- **业务影响** 业务阶段结束容易被误读为设备成功，通知参数在调用点无领域含义。
- **根因** Legacy 事件布尔字段直接穿入内部输出端口。
- **修复方向** 内部用具名相位和明确的 Legacy 字段。在适配边界还原原通知负载。
- **预计修改范围** AssignmentOutputPort、adapter、AssignmentService 通知路径与测试记录器。
- **后续验证** 对照开始/结束、失败也通知、C1 字段与事件顺序，保留批准的兼容负载。
- **本轮状态** `FIXED`。输出端口改用 `PrimaryPhaseNotification::{STARTED, FINISHED}`，适配层契约明确将 `FINISHED` 还原为 Legacy `setDone=true`；失败通知、C1 固定字段和事件顺序保持。287/287 Target Host、Primary 执行审计、完整性、架构/GN 与 technical 门禁 PASS。提交 `2acda31ef5bd4e0f79e193943e2b09357b3d5553`。

<a id="msa-11"></a>

### MSA-11 · AssignmentService::StartPrimarySwitch / AcceptRadioStep

- **定位** [`telephony_core_service/services/multisim/role_assignment/assignment_service.cpp:305`](../../../services/multisim/role_assignment/assignment_service.cpp#L305)
- **规范** [§2.2 函数职责与长度](../../MultiSIM_CPP_Coding_Standard.md#functions)
- **源码证据** 305 与 1209 行为两个大方法。结构索引近似计 279/252 行。正文分别包含输入与路由核查、参数快照与分支、转交设备，或多个协议相位的匹配、回执、写回与通知。跨职责的判断集中在长方法交叉分支。
- **关联证据** [`role_assignment/assignment_service.cpp:1209`](../../../services/multisim/role_assignment/assignment_service.cpp#L1209)
- **业务影响** 后续只改一阶段也需复核多条不相干路径，变更影响难定位。
- **根因** 多个 Primary 模式及协议步骤在同一入口叠加，缺少可读的表述边界。
- **修复方向** 先拆提可独立验证的纯判定或参数构造。对必须保持连贯的段落说明理由，锁序和相位契约留待独立复审。
- **预计修改范围** AssignmentService 私有逻辑，Target Primary 用例及证据。
- **后续验证** 对照 Host Primary 各模式、通知序列和已批准兼容结果。
- **本轮状态** `FIXED`。`StartPrimarySwitch` 缩减为请求准入与计划执行，`AcceptRadioStep` 缩减为匹配、C1 消费与完成分派；21 个私有帮助函数按 Target 读取、参数写入、设备提交、C1 重试/恢复和完成结果划分，均不超过 50 行。锁顺序、副作用顺序及回调时序经独立 Diff 复核，287/287 Target Host、执行审计、架构/GN、完整性与 technical 门禁 PASS。提交 `5a551e1fa38f29cf92d51bc4ebd95e1f1898fe81`。

<a id="msa-12"></a>

### MSA-12 · runtime_cases / skeleton_includes

- **定位** [`telephony_core_service/services/multisim/BUILD.gn:299`](../../../services/multisim/BUILD.gn#L299)
- **规范** [§3 仅公开接口所需配置](../../MultiSIM_CPP_Coding_Standard.md#architecture)
- **源码证据** 299–309 行 runtime_cases 只有 local_card_requests.cpp 且 public=[]，第 306 行仍用 public_configs 传播 include 根。604–624 行 skeleton 聚合依赖该目标。实际架构图和 GN 检查通过，仓内没有由此产生产品依赖的证据。
- **关联证据** [`BUILD.gn:604`](../../../services/multisim/BUILD.gn#L604)
- **业务影响** 配置传播的直接必要性未体现，读者难辨消费者所需 include 根来自哪条目标边。
- **根因** 该目标复用其他 source_set 的统一配置模板。治理文档要求保护已记录的 GN 边界，需要负责人裁决是否精简。
- **修复方向** 先列实际消费编译命令，确认是否依赖该传播，再决定改为私有配置或记录现行理由。
- **预计修改范围** Target 架构 GN 中该单一 target 及其直接消费者。
- **后续验证** 专门变更时执行 gn desc/blame、gn check 及架构路径，核对 Host 集合和已批准 target 职责。
- **本轮结论** `NEEDS_ARCHITECT_DECISION`。当前 GN 生成结果表明 `runtime_cases` 是 `testonly` `source_set`，只有 `card/esim/local_card_requests.cpp`，`public=[]`；`public_configs` 为 `:skeleton_includes`，而唯一反向消费者是 `:skeleton` 聚合。实际编译命令需要项目根 include，但当前实现已没有证据区分是该公开传播本身必需，还是统一骨架模板的便利配置。`gn check`、64 项架构 GN 编译和结构门禁 PASS，但未修改 GN；是否收窄为私有 `configs` 或保留并记录理由需架构负责人裁决。

<a id="msa-13"></a>

### MSA-13 · TargetRadioReceipt.OwnerAuditLetsAnotherThreadReadTheOriginalResource

- **定位** [`telephony_core_service/services/multisim/test/cases/target/device/radio_receipt_test.cpp:106`](../../../services/multisim/test/cases/target/device/radio_receipt_test.cpp#L106)
- **规范** [§1.2 场景与变量语义](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 106 行用 {0,1,2} 和 SCOPED_TRACE(operation)，130–132 行分派观察、刷新和封口，统一用 drained 承接三个契约不同的接口。
- **关联证据** [`test/cases/target/device/radio_receipt_test.cpp:130`](../../../services/multisim/test/cases/target/device/radio_receipt_test.cpp#L130)
- **业务影响** 失败输出只有整数，阅读者要查分支才能知道执行的是查询、刷新还是封口。
- **根因** 测试复用同一循环时用数字作为模式，断言变量沿用其中一种动作语义。
- **修复方向** 改为具名动作与对应跟踪文本，保留测试注册 ID 和三条路径。
- **预计修改范围** radio_receipt_test.cpp 的一个测试，测试追溯入口如受影响同期核对。
- **后续验证** 单例对照三种路径均执行，既有断言与注册 ID 保持。
- **本轮状态** `FIXED`。数字模式替换为 `OwnerDrainObservationPath` 和具名追踪文本，观察、刷新、封口三条路径与注册 ID/断言保持；287/287 Target Host、命名和追溯门禁 PASS。提交 `1d7b5d647deb3a228435f5e431f681ab7cec95eb`。

<a id="msa-14"></a>

### MSA-14 · Shared Scenario 与 Primary helper 中的 using namespace

- **定位** [`telephony_core_service/services/multisim/test/cases/shared/account_metadata_scenario.h:16`](../../../services/multisim/test/cases/shared/account_metadata_scenario.h#L16)
- **规范** [§6 头文件命名空间](../../MultiSIM_CPP_Coding_Standard.md#scope)
- **源码证据** 活动测试头实际命中 11 处：本文件 16，default_call_message_scenario.h:23，ims_preference_scenario.h:30，test/framework/internal/host/primary/primary_environment.h:32–34、131、541，primary/unscripted_sim_manager.h:7，test/framework/internal/host/primary_entry_fixture.h:11–12。该清单不含归档副本。
- **关联证据** [`test/cases/shared/default_call_message_scenario.h:23`](../../../services/multisim/test/cases/shared/default_call_message_scenario.h#L23) · [`test/cases/shared/ims_preference_scenario.h:30`](../../../services/multisim/test/cases/shared/ims_preference_scenario.h#L30) · [`test/framework/internal/host/primary/primary_environment.h:32`](../../../services/multisim/test/framework/internal/host/primary/primary_environment.h#L32) · [`test/framework/internal/host/primary/unscripted_sim_manager.h:7`](../../../services/multisim/test/framework/internal/host/primary/unscripted_sim_manager.h#L7) · [`test/framework/internal/host/primary_entry_fixture.h:11`](../../../services/multisim/test/framework/internal/host/primary_entry_fixture.h#L11)
- **业务影响** 依赖头可引入隐式候选名称，维护者难以从当前源查类型出处。现有编译证据没有名称冲突。
- **根因** 共享场景与框架模板在头里使用整命名空间导入。
- **修复方向** 限于自有活动头，采用限定名或本模块命名空间内的必要单名导入。
- **预计修改范围** 列出的六个头及直接 include 的 Legacy、Target 用例。归档证据保持。
- **后续验证** 执行对应活动用例编译、头独立包含和测试注册核对。
- **本轮状态** `FIXED`。六个活动头的 11 处整命名空间导入改为模块内单名导入、命名空间别名或显式作用域；补齐直接消费者所需窄导入。Target 287 项、Legacy 定向消费者编译与 2 项角色回归、命名和追溯门禁 PASS。提交 `1d7b5d647deb3a228435f5e431f681ab7cec95eb`。

<a id="msa-15"></a>

### MSA-15 · sim_test.h / sim_protocol_test.h

- **定位** [`telephony_core_service/services/multisim/test/framework/sim_test.h:2`](../../../services/multisim/test/framework/sim_test.h#L2)
- **规范** [§6 宏保护](../../MultiSIM_CPP_Coding_Standard.md#headers)
- **源码证据** 两个对外测试入口第 2 行使用 pragma once。sim_protocol_test.h:3 又直接包含 sim_test.h，二者是测试指南指定的稳定入口。
- **关联证据** [`test/framework/sim_protocol_test.h:2`](../../../services/multisim/test/framework/sim_protocol_test.h#L2)
- **业务影响** 与仓内宏防重约定有差异。当前工具链支持 pragma once，影响是规范一致性。
- **根因** 旧测试框架以 pragma once 建立，先于规范。
- **修复方向** 后续只更新自有入口的防重保护形式，保持文件和公开测试类型名称。
- **预计修改范围** 两个测试头和以它们为入口的 Host、原生路径。
- **后续验证** 重复包含和单头编译检查，核对测试注册和入口一致。
- **本轮状态** `FIXED`。`sim_test.h`、`sim_protocol_test.h` 改用唯一宏保护，公开类型与 include 路径不变；Target/Legacy Host 编译及 287 项 Target 回归 PASS。提交 `1d7b5d647deb3a228435f5e431f681ab7cec95eb`。

<a id="msa-16"></a>

### MSA-16 · SimModule::ReconcilePrimaryParameter

- **定位** [`telephony_core_service/services/multisim/infrastructure/assembly/sim_module.h:111`](https://github.com/zjuluowu/multisim/blob/968eaf09decc9b2cc07e3a3e9bdff105729b3251/telephony_core_service/services/multisim/infrastructure/assembly/sim_module.h#L111)
- **规范** [§2.2 公有函数说明正确](../../MultiSIM_CPP_Coding_Standard.md#functions)
- **源码证据** 111 行注释称结果可 disengaged，112 行签名为 bool。实现 sim_module_factory.cpp:613–617 在没有取得 Primary 帧时返回 false，取得帧则返回 ReconcileC0Parameter 的 bool，二者不能用 optional 脱离态区分。
- **关联证据** [`infrastructure/assembly/sim_module_factory.cpp:613`](https://github.com/zjuluowu/multisim/blob/968eaf09decc9b2cc07e3a3e9bdff105729b3251/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp#L613)
- **业务影响** 调用者按注释可能误以为能分辨入口拒绝和原操作核对失败。
- **根因** 注释仍描述另一种返回模型。
- **修复方向** 同步声明注释并明确 false 的可见含义，保持签名。
- **预计修改范围** sim_module.h 与声明对应的内部开发说明。
- **后续验证** 对照实际调用者和实现分支即可，后续文档变更验证链接。

<a id="msa-17"></a>

### MSA-17 · AccountStore

- **定位** [`telephony_core_service/services/multisim/account/account_store.h:107`](../../../services/multisim/account/account_store.h#L107)
- **规范** [§2.1 多态基类的拷贝与移动](../../MultiSIM_CPP_Coding_Standard.md#classes)
- **源码证据** 107–137 行抽象端口提供 public 虚析构和虚成员，未约束隐式拷贝特殊成员。实际 Topology 使用 AccountStore 引用，AccountStoreAdapter 派生并覆写，不需要复制基类状态的公开入口。
- **关联证据** [`account/account_store_adapter.h:50`](../../../services/multisim/account/account_store_adapter.h#L50) · [`account/topology_service.h:59`](../../../services/multisim/account/topology_service.h#L59)
- **业务影响** 接口暴露了无明确业务用途的基类赋值能力。当前可见调用路径没有按值使用的证据。
- **根因** 早期纯端口骨架依赖语言默认特殊成员。
- **修复方向** 明确禁止或收紧不需要的基类赋值，先核对框架适配和替身兼容；保留多态销毁。
- **预计修改范围** AccountStore 及生产/测试派生端口的编译消费者。
- **后续验证** 检查派生类构造、夹具注入和 GN 编译，无变更外部行为。
- **本轮状态** `FIXED`。`AccountStore` 保留受保护默认构造和多态虚析构，显式删除拷贝与移动；测试装配改为直接构造，避免聚合复制。验证包含全部 Host Target 编译、派生替身、GN 骨架编译和 40 项受影响测试 PASS。提交 `249e754ce1f2351e76d19b6c5abae3e2eab05b12`。

<a id="msa-18"></a>

### MSA-18 · Target 五组的单行有括号守卫

- **定位** [`telephony_core_service/services/multisim/account/topology_service.cpp:54`](../../../services/multisim/account/topology_service.cpp#L54)
- **规范** [§1.1 控制体使用花括号并分行](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 同一紧凑布局在本文件 54 行、card/runtime/card_command_transport.cpp:17、device/resource/resource_radio_runtime.cpp:94、infrastructure/assembly/sim_module_factory.cpp:173 和 role_assignment/assignment_service.cpp:200 可见。结构筛查给出 525 个 Target 单行有括号 if 候选，候选数不等同于缺陷数。
- **关联证据** [`card/runtime/card_command_transport.cpp:17`](../../../services/multisim/card/runtime/card_command_transport.cpp#L17) · [`device/resource/resource_radio_runtime.cpp:94`](../../../services/multisim/device/resource/resource_radio_runtime.cpp#L94) · [`infrastructure/assembly/sim_module_factory.cpp:173`](../../../services/multisim/infrastructure/assembly/sim_module_factory.cpp#L173) · [`role_assignment/assignment_service.cpp:200`](../../../services/multisim/role_assignment/assignment_service.cpp#L200)
- **业务影响** 换行布局与规范不符，主要影响改动检视的可读性。检查本身是已有行为。
- **根因** Target 骨架在建立正式规则前使用密集守卫写法。
- **修复方向** 按业务实质变更的文件分批处理触及的守卫，让无关分支保持原 Diff。
- **预计修改范围** 五组各自所有变更分支，计为一类根因。
- **后续验证** 普通差异审查和相应模块编译，保持条件、返回和顺序。
- **本轮状态** `FIXED`。各实质整改批次只调整所触及守卫与控制块，不执行无关全文件格式化；B6 新增帮助函数中的单行有括号守卫已按分行规范收口。各模块定向编译及最终 Target 287/287、架构/GN 门禁通过。提交覆盖 B1–B6，长函数收尾提交 `5a551e1fa38f29cf92d51bc4ebd95e1f1898fe81`。

<a id="msa-19"></a>

### MSA-19 · Resource / Normalize / SimTest::TearDown

- **定位** [`telephony_core_service/services/multisim/test/framework/internal/device/sim_test.cpp:34`](../../../services/multisim/test/framework/internal/device/sim_test.cpp#L34)
- **规范** [§1.1 if 花括号规则](../../MultiSIM_CPP_Coding_Standard.md#naming)
- **源码证据** 35–36 行的 if 初始化、41–42 行错误分支，以及 307–308 行的早退没有花括号。类似活动文件依结构候选由对应维护者单独核对。
- **关联证据** [`test/framework/internal/device/sim_test.cpp:307`](../../../services/multisim/test/framework/internal/device/sim_test.cpp#L307)
- **业务影响** 与活动测试代码的控制体规范不一致，修改分支时容易误读受保护语句。
- **根因** 原生工具沿用自己的紧凑书写。
- **修复方向** 仅在改到的自有函数中明确块边界，避免改写条件或测试流程。
- **预计修改范围** 原生测试框架对应函数，不涉及 Legacy 生产实现。
- **后续验证** 原生编译入口检查适用时执行，按 Diff 核对现有行为。
- **本轮状态** `FIXED`。只为 `Resource` 初始化、文件读取早退与 `SimTest::TearDown` 增加花括号，条件、返回和资源流程不变；相关 Host 编译与 Diff 行为复核 PASS，原生产品构建未执行。提交 `1d7b5d647deb3a228435f5e431f681ab7cec95eb`。

<a id="msa-20"></a>

### MSA-20 · VerifyDefaultRoleContract

- **定位** [`telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp:377`](../../../services/multisim/test/cases/internal/primary_initialization_test.cpp#L377)
- **规范** [§2.2 单一职责](../../MultiSIM_CPP_Coding_Standard.md#functions)
- **源码证据** 377–445 行约 68 行有效代码。方法同时装配 Voice/SMS 入口、配置 Provider 行写入期望、执行选中/清除、验证通知并序列化观察。447–455 行两项注册用例复用。
- **关联证据** [`test/cases/internal/primary_initialization_test.cpp:447`](../../../services/multisim/test/cases/internal/primary_initialization_test.cpp#L447)
- **业务影响** 场景的设置、操作和观察混在一起，新增局部断言容易误触另一类职能。
- **根因** 同一个 Legacy 侧测试辅助函数逐步累积多个步骤。
- **修复方向** 利用既有测试资源及观察接口整理装配和结果记录，保留场景输入与断言。
- **预计修改范围** 此测试文件的本地帮助函数。
- **后续验证** 两项现有 GoogleTest 选择名保持，核对测试期望、观察和 Both 映射。
- **本轮状态** `FIXED`。Provider、通知与观察记录分别提取为窄帮助函数，`VerifyDefaultRoleContract` 仅编排既有场景；保留两个 GoogleTest ID 与全部断言。Voice/SMS 两项 Legacy 回归、目标 Target 编译和追溯门禁 PASS。提交 `1d7b5d647deb3a228435f5e431f681ab7cec95eb`。

<a id="accepted-exceptions"></a>

## 保留的兼容规则与已接受例外

以下五项不计入问题数。其适用范围由现有规范、测试约定和架构基线确定。

| 编号 | 状态 | 审计裁决 | 依据 |
| --- | --- | --- | --- |
| E01 | ACCEPTED_EXCEPTION | 已有 `DefaultRole::Voice/Sms/Data` 可继续使用本类型既有风格。 | [`role_assignment/assignment_types.h:24`](../../../services/multisim/role_assignment/assignment_types.h#L24) · [§1.1](../../MultiSIM_CPP_Coding_Standard.md#naming) |
| E02 | ACCEPTED_EXCEPTION | 装配内部已有的窄模板 `ManagerPublicationSequence::SameControlBlock` 保留。 | [`infrastructure/assembly/manager_publication.h:72`](../../../services/multisim/infrastructure/assembly/manager_publication.h#L72) · [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) |
| E03 | ACCEPTED_EXCEPTION | 已有 `ModuleCall` 只允许移动构造的作用域凭据语义继续适用。 | [`infrastructure/assembly/sim_module.h:163`](../../../services/multisim/infrastructure/assembly/sim_module.h#L163) · [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) |
| E04 | ACCEPTED_EXCEPTION | `AF2Imsi` 保留已注册 suite ID，实际夹具可使用 `ImsiRecordsTestFixture`。 | [`test/cases/target/card/records/imsi_records_test.cpp:66`](../../../services/multisim/test/cases/target/card/records/imsi_records_test.cpp#L66) · [测试命名约定](../../../services/multisim/test/docs/Test_Naming_Convention.md) |
| E05 | ACCEPTED_EXCEPTION | 已定 Legacy/Target 对外拼法和兼容负载保留，CD-01、CD-02、CD-03 及原 Legacy Admission 均按既有裁决执行。 | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) · [架构兼容约束](../../SIM_Architecture_Quick_Guide.md) · [部件规则](../../../AGENTS.md#5-sim-多卡重构专项约束) |

<a id="remediation"></a>

## 整改批次

各批次由架构负责人确认后另行启动。按调用方理解成本、影响范围与可独立验证性安排。表中的验证条件适用于未来变更，R1 的实际变更见[本轮记录](#r1)。

| 建议顺序与范围 | 问题数及编号 | 预计资产与依赖 | 并行条件 | 验收与回归 |
| --- | --- | --- | --- | --- |
| 1 · Account 票号、成员接纳与号码查询 | 4 · [MSA-03](#msa-03)、[MSA-04](#msa-04)、[MSA-05](#msa-05)、[MSA-17](#msa-17) | TopologyService、AccountRegistry、ShowNumberQuery、AccountStore 及相关测试；号码查询须保持装配契约。 | 可与 Role 批并行；若同时更新 Session 身份，则先定传递边界。 | 调用点可识别票号来源、移除策略和号码回写；跑 Account reload、号码读取与 CD-03 回归。 |
| 1 · Infrastructure 准入与身份 | 3 · [MSA-01](#msa-01)、[MSA-02](#msa-02)、[MSA-16](#msa-16) | SimModule 私有声明/调用者、SessionRef 和两个 Owner 的消费方。身份项先与 Account、Card 协商。 | 准入读法和注释可先独立；身份项和消费方联动。 | 两种原操作含义可从调用点辨别；回归 Target 普通与 Primary 准入、Session 与 Binding 替换，沿用既有 Legacy Admission。 |
| 1 · Card 结果交付和单位 | 2 · [MSA-06](#msa-06)、[MSA-07](#msa-07) | CardCommandTransport、EfRecordsRuntime、PIN 与 Records 内部入口和相应替身。 | 可与 Role、Device 并行；与 SessionRef 改名错开同文件。 | 首次交付和结清含义可从接口读出，命令单位明确；回归已有 Card 命令和 EF 字段测试。 |
| 1 · Role Assignment 相位和入口可读性 | 3 · [MSA-09](#msa-09)、[MSA-10](#msa-10)、[MSA-11](#msa-11) | AssignmentService、输出端口、Legacy 通知适配与测试记录器。 | 本批先消除相位和来源歧义，再处理长函数；与 Account 分别审查。 | 保持已批准负载、时序和错误码；回归 Target C0/C1、默认角色与上层等待。 |
| 2 · Device 封口术语 | 1 · [MSA-08](#msa-08) | ResourceRadioRuntime、PrimaryHostLifecycle 和 Radio receipt 测试。 | 与 Card 并行；与测试批的同文件项协调。 | 可辨认封口与排空结果；回归既有 Radio receipt 观察路径。 |
| 2 · 构建传播裁决 | 1 · [MSA-12](#msa-12) | Target GN 单一 target、实际消费方及编译命令。以架构负责人裁决为前置。 | 可与源码命名审阅并行；若欠缺消费方证据先保留现状。 | 记录传播理由或以 gn desc、gn check 和骨架编译证明收窄有效。 |
| 3 · 活动测试可读性 | 5 · [MSA-13](#msa-13)、[MSA-14](#msa-14)、[MSA-15](#msa-15)、[MSA-19](#msa-19)、[MSA-20](#msa-20) | Card/Role/Account 共用测试头、Host 框架、Device 用例和原生测试辅助代码。 | 头文件和单用例可拆开；Device 场景与封口项协调。 | 保留用例注册 ID、映射和断言；运行受影响层级的编译与用例，注明原生验证环境。 |
| 3 · Target 控制体布局 | 1 · [MSA-18](#msa-18) | 五组业务目录中随既有修改触及的控制体。 | 按各模块正常变更处理。 | 检查改动分支与格式；行为 Diff 无额外变化，不设全仓批量格式化批次。 |
