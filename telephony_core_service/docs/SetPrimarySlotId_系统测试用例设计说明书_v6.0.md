# SetPrimarySlotId 系统测试用例设计说明书

> **版本：** v6.0
> **更新日期：** 2026-11-30
> **文档状态：** `DOCUMENTATION_ALIGNED / HOST_BASELINE_RETAINED / PRODUCT_GATE_OPEN`
> **审查输入基线：** `zjuluowu/multisim` `main`，`bab197e9573ef9ce9c7c81faf33746b0b4ecf273`
> **M9 固定 Host 验证候选：** `c2480eb29b18ec8a214096f9ad120f80e2715a4d`
> **适用范围：** `SetPrimarySlotId`（IPC44/Native 兼容入口）及其 Primary、Data、Radio、账户身份和生命周期关联行为。

---

## 0. 本版本结论与使用说明

### 0.1 设计结论

本说明书以当前 `main` 的 Legacy 实现、Target 正式 Host 模块、双后端 Scenario/Oracle 以及 AF-2 M9 Architecture Ready 证据为依据。v6.0 继承已经建立的架构防护网和 TC-01～TC-16 编号，按整理后的文档职责、源码及测试配置重新组织专项依据。独立审查发现 `6172c7adb`/`d6b895cb1` 新增的 helper 测试没有进入真实 Proxy/Stub；本次已恢复 Legacy 生产字节，并将真实入口断言转入现有原生测试设施。

当前已经具备：

- Legacy 与 Target 独立 Host 测试入口；
- 6 个 `SIM028` Primary 共同场景的 Legacy/Target Host 映射；
- C0、B、C1 三条主要 Primary 路径的组件和正式 `SimModule` Host 验证；
- Primary/Data 写权冲突、Binding 变化、Radio 资源、异步回执、重试及 Stop/Drain 的 Target 专项护栏；
- 冻结 Oracle、双后端差分和 CI Admission。

当前尚不具备产品级完成结论：生产入口仍主要由 `services/sim/` 承担；`services/multisim/` 是目标 Host 架构及已接入切片；WU-01～WU-09 的生产写权仍为 `LEGACY_ACTIVE`；Provider、RIL/HDI、Core/SA/IPC、真实设备、SO/ABI/CFI 和 WU 写权切换仍是独立产品门禁。

### 0.2 当前可引用的验证快照

| 验证范围 | 最近归档结果 | 证据边界 |
|---|---:|---|
| Legacy Host + CI Admission | 152/152 PASS（恢复 Legacy 原实现后重新执行） | 当前 Legacy Host 测试及证据准入，不等于产品 RIL；不包含 Binder 原生单测 |
| Target Host | 281/281 PASS | 目标模块 Host，不等于产品 Provider/SA/IPC/HDI |
| Both | 24/24 PASS | 12 个共同场景分别运行两个后端 |
| 冻结 Oracle | 12 个场景，差异 0 | 只覆盖登记的共同契约字段 |
| Target ASan | 16/16 PASS（M9 固定证据，未受本轮 Legacy 入口变更影响） | 已选择的 Target 输入范围；本专项未重跑 |
| Target TSan | 16/16 PASS（M9 固定证据，未受本轮 Legacy 入口变更影响） | 已选择的 Target 输入范围；本专项未重跑 |
| Legacy ASan | BLOCKED | 既有 Host FFRT double-join 及符号闭包限制，不得标记 PASS |
| 产品 Provider/RIL/HDI/真实设备 | 未完成 | 必须由匹配产品环境和设备证据单独验收 |

以上为 M9 固定候选及其有效保留证据，不表示在文档基线 `3cf42a2b` 上重新执行了全部测试。详见 [M9 Architecture Ready 证据](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/README.md)。

### 0.3 当前文档体系与本说明书的定位

最新文档治理提交为 `3cf42a2b3e9b4e53b8e073ef12cd0429a9150877`（`docs(multisim): consolidate architecture knowledge base`）；与 `00f381dcdf8ef347a1d62f115c804c80a0116e2a` 比较，记录 122 个 rename、19 个 modified、12 个 removed、4 个 added，未涉及生产或测试可执行源码变更。文档整理不是新的业务实现或产品验收。

| 依据 | 用途 | 本说明书如何使用 |
|---|---|---|
| [docs/README.md](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/README.md) | 主体文档入口及权威关系 | 按任务选择资料，不全量扫描历史 |
| [SIM_Architecture_Quick_Guide.md](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/SIM_Architecture_Quick_Guide.md) | 五组目录、对象、Owner 和架构硬约束 | 将约束转换为可验证的 Primary 断言 |
| [SIM_Development_Guide.md](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/SIM_Development_Guide.md) | 开发和测试工程方法 | 复用真实模块、共享 Scenario、精确测试与门禁 |
| [SIM_Refactor_Execution_State.md](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/SIM_Refactor_Execution_State.md) | 唯一执行状态、剩余任务和产品边界 | 只引用，不建立平行项目状态 |
| [reference_archive/README.md](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/README.md) | 详细设计、正式裁决、功能/WU 台账与历史 | 按需查询具体契约，历史结论不自动升级为现状 |
| 源码、GN、测试配置与固定证据 | 当前实现、编译闭包、实际验证 | 具体断言以对应实现和已批准契约为准 |

本说明书是 SIM-028 主卡业务的专项测试设计，不是新的主架构文档、执行状态或迁移计划。仍独立呈现业务路径、输入、预期、覆盖及验收，不要求开发人员先阅读历史长稿。执行状态发生变化时，只更新现行状态文档；本说明书仅在业务契约、测试映射或专项范围变化时刷新。

### 0.3.1 已发现的文档/配置不一致（只读核查）

| 位置 | 实际发现 | 本说明书采用的口径 |
|---|---|---|
| 根 `AGENTS.md` | 文档治理时“唯一执行状态”指向历史执行页 | 本专项已修正为 `docs/SIM_Refactor_Execution_State.md#current-status` |
| `test/docs/Backend_Architecture.md` | 仍保留早期阶段二 C0-only、后续 B/C1 未实现等文字 | 按段落所属历史阶段解释；以最新执行状态、正式 SimModule 源码、M9 最终证据判定现状；不作为当前事实入口单独使用 |
| `primary_switch_plan.cpp` 头部说明 | 引用整理前 `docs/SIM_Target_Architecture_Design_v1.2.md` | 详细设计现位于 `docs/reference_archive/architecture/`；代码逻辑未因链接迁移改变 |
| `primary_inputs.json` | 六个可运行共同场景仍有旧 `driver_binding.target=BLOCKED` | 当前后端能力以 `backend_capabilities.json` 与实际运行记录为准；冻结输入/Golden 不自行修改 |

其中根链接、恢复状态、当前 architecture/navigation 技术检查已在本专项修复；`primary_inputs.json` 冻结历史字段和 Backend Architecture 旧阶段记录保留原字节，避免重写不可变历史资产。

### 0.4 文档中的状态词

| 状态 | 含义 |
|---|---|
| `PASS` | 对应明确范围、固定输入和执行证据全部通过 |
| `FAIL` | 实际断言失败或差分不一致 |
| `BLOCKED` | 需要的环境、外部契约或后端执行条件不具备 |
| `NOT_RUN` | 尚未执行，不能推导结论 |
| `PRODUCT_GATE` | Host 已有证据，但产品接入/设备证据仍需单独验收 |
| `PENDING_DECISION` | 行为存在差异或证据不足，等待业务/架构裁决 |

**不得将 `BLOCKED`、`NOT_RUN` 或 `PRODUCT_GATE` 转换成 PASS；不得为使差分通过而直接修改冻结 Golden。**

---

## 1. 测试目标、范围与非目标

### 1.1 测试目标

围绕 `SetPrimarySlotId` 建立三类互相衔接的防护：

1. **业务兼容性：** 验证旧 API 的入口顺序、错误码、主卡/默认数据角色、参数、通知、设备命令及异步完成语义。
2. **目标架构正确性：** 验证目标实现按 Account/Binding、Role Assignment、Card/Device、Request/Assembly 的职责边界工作，不因换卡、换位、并发或晚到结果污染其他业务对象。
3. **产品行为验证：** 在真实产品环境中验证 Provider、RIL/HDI、Core/SA/IPC、系统通知消费者、重启和硬件资源结束/复用行为。

### 1.2 本文覆盖

- Native `SetPrimarySlotId`、IPC44 及服务端兼容入口；
- Legacy `CoreServiceSim → SimManager → MultiSimController` 调用链；
- Target `SimModule → LegacySimFacade → AssignmentService` 调用链；
- C0（目标已处于 modem0）、B（专用 SetPrimarySlot RIL）、C1（三阶段 Radio Protocol）及 A/vendor 映射扩展路径；
- Primary 与默认 Data 的联动及其与 Voice/SMS 的写权关系；
- Binding 变化、稀疏 simId、并发、异步结果、重试和 Stop/Drain。

### 1.3 本文不覆盖

- 不重新设计 SIM 多卡目标架构；架构原则以 [SIM 架构快速指南](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/SIM_Architecture_Quick_Guide.md) 为准。
- 不将 Host 受控 Provider、Radio 或参数端口称为真实产品 Provider/RIL/HDI。
- 不把所有产品形态（vSIM、eSIM MEP、天际通、第三/第四卡位）假定为当前 Target 已支持。
- 不把本说明书中的产品待确认场景提前写入共同 Oracle。
- 不重新开启已经完成的 M9 Architecture Ready、Legacy Primary Admission 修复或 GUI/CLI 调试证据专项；发现新的具体缺陷时只建立最小修复任务。

---

## 2. 当前代码实现与架构边界

### 2.1 Legacy 调用链

```mermaid
flowchart TD
    A[Native Client] --> B[CoreServiceProxy::SetPrimarySlotId]
    B --> C[IPC44 / CoreServiceStub::OnSetPrimarySlotId]
    C --> D[CoreServiceSim::SetPrimarySlotId]
    D --> E[SimManager::SetPrimarySlotId]
    E --> F[MultiSimController::SetPrimarySlotId]
    F --> G{业务路径}
    G -->|SIM_SLOT_3 特殊换位| H[A / NeedSwitchSimCard]
    G -->|用户设置且支持专用 RIL| I[B / SetPrimarySlot]
    G -->|当前目标映射 modem0| J[C0 / 直接角色更新]
    G -->|其他协议切换| K[C1 / CHECK-UPDATE-NOTIFY-COMPLETE]
```

关键源码：

- [CoreServiceProxy::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/frameworks/native/src/core_service_proxy.cpp#L1256-L1281)：Native Proxy 先调用 `IsValidSlotId`，失败时不会发起 IPC。
- [CoreServiceStub::OnSetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/core/src/core_service_stub.cpp#L1016-L1023)：读取 slotId 并转发服务端。
- [CoreServiceSim::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/core/src/core_service_sim.cpp#L516-L548)：服务准入、系统身份、权限、Manager、卡能力、卡状态、激活及用户偏好写入。
- [SimManager::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/sim/src/sim_manager.cpp#L469-L484)：校验 Manager 内部 slot、调用 Controller；成功后通知 SIM 账户变化。
- [MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494-L1545)：选择 A/B/C0/C1 路径。

#### 2.1.1 Legacy 入口校验顺序

在 `CoreServiceSim::SetPrimarySlotId` 中，当前源码顺序为：

1. `Admission`：服务生命周期不再接纳请求时返回 `TELEPHONY_ERR_LOCAL_PTR_NULL`。
2. `CheckCallerIsSystemApp`：非系统身份返回 `TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API`。
3. `CheckPermission(SET_TELEPHONY_STATE)`：权限不足返回 `TELEPHONY_ERR_PERMISSION_ERR`。
4. `simManager_ == nullptr`：返回 `TELEPHONY_ERR_LOCAL_PTR_NULL`。
5. `MultiSimsCapabilityMgr::IsMultiSimsCapabilitySupported(slotId)`：不支持的特殊卡位返回 `TELEPHONY_ERR_SLOTID_INVALID`。
6. `HasSimCard(slotId, hasSim)`：若输出 `hasSim=false`，返回 `TELEPHONY_ERR_NO_SIM_CARD`。
7. `IsSimActive(slotId)`：未激活返回 `TELEPHONY_ERR_SLOTID_INVALID`。
8. 写 `persist.telephony.userPreferPrimarySlot=true`，然后委托 `SimManager`。

注意两个容易被测试误判的细节：

- `CoreServiceSim` 没有检查 `HasSimCard` 的返回码，只检查输出布尔值。`SimManager::HasSimCard` 对无效 slot/状态对象为空会返回错误且不设置 `hasSim=true`，因此直接服务端路径可能把它表现为 `NO_SIM_CARD`。
- `MultiSimsCapabilityMgr::IsMultiSimsCapabilitySupported` 当前只对 `SLOT_3_INDEX` 执行调用者能力判断；其他数值返回 true。不能把它误写成通用范围检查。

因此错误码必须按入口区分：

| 输入/条件 | Native Proxy 路径 | 直接进入 CoreServiceSim 的服务端路径 |
|---|---|---|
| `slotId` 超出 Proxy 的 `GetCurMaxSimCount()` 范围 | `SLOTID_INVALID`，不发 IPC | 不一定在能力判断处拒绝；`HasSimCard` 输出 false 后可能返回 `NO_SIM_CARD` |
| `SLOT_3_INDEX`，调用者不具备扩展能力 | 取决于 Proxy 的范围检查是否先拒绝 | `SLOTID_INVALID` |
| 合法支持槽位，无卡 | 服务端 `NO_SIM_CARD` | `NO_SIM_CARD` |
| 合法槽位，有卡但未激活 | `SLOTID_INVALID` | `SLOTID_INVALID` |
| 服务停止/Manager 不可用 | 连接/服务状态相关错误 | `LOCAL_PTR_NULL` |

以上是当前源码行为刻画，不代表所有入口都应被设计成相同错误码。Native Proxy 的范围规则见 [IsValidSlotId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/frameworks/native/src/core_service_proxy.cpp#L1490-L1499)；特殊卡位权限规则见 [MultiSimsCapabilityMgr](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/common/capability_mgr/src/multi_sims_capability_manager.cpp#L28-L42)。

#### 2.1.2 Legacy 路径选择顺序

`MultiSimController::SetPrimarySlotId` 当前顺序为：

1. `slotId == SIM_SLOT_3` 时优先进入 `NeedSwitchSimCard(SIM_SLOT_3)`，即 A/vendor 换位路径。
2. `isUserSet && isRilSetPrimarySlotSupport_` 时进入 B：`SetPrimarySlotIdWithoutModemReboot`。
3. 检查 vSIM 处理状态；不允许切换时返回 `TELEPHONY_ERR_FAIL`。
4. `IsValidData(slotId)` 失败时返回 `TELEPHONY_ERR_NO_SIM_CARD`。
5. 若 `GetRadioProtocolModemId(slotId) == MODEM_ID_0`，进入 C0。
6. 其他情况进入 C1 协议切换。

这里的顺序是 Legacy 行为事实。不能把 vSIM 判断简单前移，也不能将 `slotId == 当前 Primary slot` 当作 C0 判据。

#### 2.1.3 C0 的真实判据与副作用

C0 的关键判据是目标槽位当前映射到 modem0，而不是目标槽位是否等于当前业务主卡。

当前 `RadioProtocolController::GetRadioProtocolModemId` 对 `SIM_SLOT_2` 有特殊处理：返回 modem0；其他有效索引使用协议表映射。该特殊规则不能被推广成“所有未知映射默认 modem0”。参见 [GetRadioProtocolModemId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L68-L85)。

C0 的主要可观察效果：

- 保存主卡及 ICCID 摘要；
- 发布主卡变化通知（同一 slot 且同一 simId 时存在去重）；
- 更新默认数据卡并发布 Data 通知；
- 成功返回后由 `SimManager` 通知 SIM 账户变化；
- 不发起 `SetPrimarySlot` 或 C1 Radio Protocol 命令；
- 不调用 C1 的 `SetPrimarySlotIdDone(false)`，因此不能把 C1 的卡状态重取/缓存刷新作为 C0 的必然副作用。

#### 2.1.4 B 路径

当用户主动设置且专用 RIL 能力可用时，Legacy 进入 `SetPrimarySlotIdWithoutModemReboot`：

- 检查 vSIM 和目标卡状态；
- 发布 `SetPrimary` 开始状态；
- 发出 `SetPrimarySlot`；
- 等待回包或 45 秒超时；
- 成功后保存 Primary/ICCID/Data，发布主卡及 Data 通知，再发布完成状态；
- 失败/超时保留原 Primary/Data，不发布成功的主卡/Data 通知，但用户偏好已在更外层入口写入。

B 的 `SetPrimarySlotIdDone(true)` 是流程完成通知，不代表业务成功。

#### 2.1.5 C1 路径

Legacy C1 在协议切换前先保存旧 Primary/ICCID，再预写目标 Primary/ICCID，发布开始状态，执行协议切换：

- 成功：主卡通知、默认数据卡更新及通知，发布结束状态；
- 失败：恢复旧 Primary/ICCID，发布结束状态，安排后台重试；
- C1 的 `SetPrimarySlotIdDone(false)` 会触发卡状态获取和缓存刷新；这与 `SimManager` 成功后的账户变化通知是不同观测项。

C1 的 `isUserSet` 状态事件按当前 Legacy 路径传入 `false`，即使最初入口参数是用户主动设置。

### 2.2 Target 正式 Host 调用链

```mermaid
flowchart TD
    H[Assembly: SimModule::SetPrimarySlotId] --> C[AdmitPrimaryCall / LegacySimFacade]
    C --> R[Card: HasVerifiedCard]
    C --> T[Account: TopologyService / BindingIndex]
    C --> A[Role Assignment: StartPrimarySwitch]
    A --> T
    A --> O[Request: RuntimeOperationStore]
    A --> P[PlanPrimarySwitch / AssignmentAggregate / WriteSet]
    A --> D[Device: ReadPrimaryRadioObservation]
    P -->|C0| S[AssignmentStoreAdapter / Output]
    P -->|B/C1| Q[ResourceRadioRuntime / ResourceBarrier]
    Q --> HW[受控 Radio 平台]
    HW --> Q
    Q -->|原成员 / 回执 / 效果证据| A
    A --> S
    A --> E[Compatibility: LegacyCompletion]
    E --> C
    H -.封口与排空.-> L[PrimaryHostLifecycle]
    L -.核对责任.-> A
    L -.核对资源.-> Q
```

图为职责与因果关系，不是无条件的线性调用栈：C0 只读取 Radio 事实，不获取 Radio lease；B/C1 通过 Device 发令。RequestStore 不负责发令或角色投影；Stop/Drain 是独立生命周期操作，不是每次 Completion 的必经后续步骤。

关键职责：

| 组件/目录 | Primary 测试中的职责 | 不应承担的职责 |
|---|---|---|
| `infrastructure/compatibility` | 保留旧入口参数、调用顺序、错误和回调形态 | 直接写 Primary/Data 业务事实或操作设备 |
| `account` | `TopologyService`、`AccountRegistry`、`BindingIndex` 提供当前 Account/Binding/active/ICCID 事实 | 选择 Primary 角色或拥有 Radio 资源 |
| `role_assignment` | `AssignmentService`、`AssignmentAggregate` 负责 Primary/Data 角色写集、准入、提交、业务重试 | 维护物理 Radio 资源或复制账户身份 |
| `card` | `CardRuntime::HasVerifiedCard` 提供已核实卡存在性；Card Session/Records 由 Card 管理 | 拥有账户 Binding、Primary/Data 角色或设备资源写权 |
| `device` | `ResourceRadioRuntime`、`ResourceBarrier` 负责 Radio 成员、发令资格、设备结果、资源结束/复用证据 | 决定业务主卡或直接写 Account/Role |
| `infrastructure/request` | Request/Step/Attempt、结果归属、完成一次领取、晚到证据关联 | 成为中央业务控制器或业务重试 Owner |
| `infrastructure/assembly` | 正式 `SimModule` 对象图、入口接纳和 Stop/Drain | 形成第二套业务状态 |

Target 正式入口位于 [SimModule::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp#L470-L498)，兼容入口位于 [LegacySimFacade::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/infrastructure/compatibility/api/legacy_primary_entry.cpp#L9-L40)。

### 2.2.1 具体数据与调用边界（可用于断点）

| 步骤 | 源码落点 | 应观察的数据/责任 |
|---|---|---|
| 兼容入口 | `SimModule::AdmitPrimaryCall` → `LegacySimFacade::SetPrimarySlotId` | 原调用 frame、caller、SlotCatalog、已验证卡、当前 Binding；封口拒绝不能进入 A |
| 账户资格 | `TopologyService::ReadPrimaryTarget`、`AccountRegistry::Read`、`BindingIndex::Find` | SubscriptionId、Binding revision、active、raw ICCID；Historical 仅查询，不授权操作 |
| 策略与写权 | `AssignmentService::StartPrimarySwitch`、`PlanPrimarySwitch`、`AssignmentAggregate` | 原 Request/Step、实时 Radio observation、role write set；重新验证读取期间的 Binding |
| C0 | `RunTrackedPrimaryParameters`、`AssignmentStoreAdapter::WriteC0Parameter` | 原键、逐键结果与原效果；角色投影和通知偏序；无发令 |
| B/C1 | `SubmitRadioOutsideCommit`、`ResourceRadioRuntime::SwitchPrimaryRadio`、`AcceptDeviceResult` | native member、route、protocolSession、transport token/serial、lease/fence、交接状态、结束/复用证据 |
| 接纳与完成 | `AssignmentService::AcceptRadioStep`、`RuntimeOperationStore::AcceptResult` / `ClaimCompletion`、`LegacyCompletion` | 原关联、终态、回调或同步等待一次领取；Store/设备未知效果仍分别保留 |
| 关闭 | `SimModule::StopAcceptingAndDrain`、`PrimaryHostLifecycle::ObserveClose` | scheduler、Owner、设备与 Store/业务责任；旧实例隔离 |

纯规则 `PlanPrimarySwitch` 可以产生 `VendorRouteMapping` 计划，但当前 `AssignmentService::StartPrimarySwitch` 正式 Host 入口只接纳 AlreadyPrimary、WithoutModemRestart、ThreePhaseProtocol 三种执行模式；A 路径不是已完成的 Target 业务。`card` 是独立业务域；`compatibility`、`request`、`assembly` 是 infrastructure 的子职责，不是额外一级业务目录。历史材料中的 T/A/R/O/H 等缩写应按具体类理解，尤其不要把旧 R 统称误当成当前 card/device 合并域。

### 2.3 必须验证的架构不变量

1. **位置不是身份：** slot/port 是当前接入位置；Account/Subscription 是业务账户；Binding 是当前有效关联。
2. **稀疏 simId 合法：** 不得用 `simId - 1` 或 Provider 行顺序推导数组下标。CD-04 已批准保留合法稀疏持久标识及两视图独立加载；其行为修正授权限于 Historical 丢行，不授权任意 Primary 错误码变化。
3. **Primary 写集明确：** Primary 操作涉及用户偏好、Primary 参数/通知和默认 Data 参数/通知；Primary 与独立 Data setter 使用冲突准入。Voice/SMS 不属于 Primary 写集，可在独立资格下推进。
4. **Radio 成员不是 SIM 端点数量：** C1 成员来自受验证的原生协议成员/路由观察；四个端点可能只对应两个协议成员。
5. **C0 不占 Radio lease：** 只有 B/C1 的设备步骤需要 ResourceBarrier；不能为 C0 人为发令或获取设备租约。
6. **原请求负责晚到结果：** Binding、Owner、Session、epoch/request/step/attempt、route 和传输关联必须回到原请求；晚结果不得写入新卡、新 Binding 或新请求。
7. **业务重试与设备资源分离：** Primary 的业务重试由 AssignmentService 管理；设备资源归 ResourceRadioRuntime；RequestStore 只负责请求关联和完成技术状态。
8. **Stop/Drain 分层：** 关闭新准入、Owner 回调排空、设备资源静止、业务/Store 效果结清是不同条件。不能用调用者已返回或队列为空代替设备已静止。

---

## 3. 路径模型与关键时间语义

### 3.1 四类路径

| 路径 | 触发条件（概念） | Legacy 行为 | Target Host 目标行为 | 主要验证 |
|---|---|---|---|---|
| A / Vendor Mapping | 特殊卡位/厂商换位能力 | 换位并等待卡就绪，接口可能先返回受理结果 | 仅在产品能力、端点映射和异步就绪契约明确后实现 | 换位目标、等待、后续回调；当前不纳入共同 Oracle |
| B / Dedicated RIL | 用户设置且专用 `SetPrimarySlot` 能力可用 | 单条专用 RIL 请求，等待回包/超时 | 正式 SimModule B Host 路径、ResourceBarrier、原请求结果 | 成功、失败、45 秒超时、迟到回包、资源恢复 |
| C0 / Already on modem0 | 目标当前 modem 映射明确为 0 | 不切换 Radio，更新 Primary/Data | `PlanPrimarySwitch(AlreadyPrimary)`，真实 T/A/Store/Output Host 逻辑 | 角色、参数、通知顺序、零设备命令 |
| C1 / Three-phase | 目标不是 modem0，且协议能力/成员完整 | CHECK → UPDATE → NOTIFY → COMPLETE，失败恢复及重试 | AssignmentService + ResourceRadioRuntime 正式 Host 路径 | 成员、Session、阶段、回执、恢复、期限、后台重试 |

Target 不允许将未知 modem 观察默认解释为 modem0；`AssignmentService` 要求有效的 `PrimaryRadioObservation`，再由 `PlanPrimarySwitch` 决定路径。

### 3.2 C1 阶段编号必须统一

| 阶段 | 方向 | 阶段编号 | 说明 |
|---|---|---:|---|
| CHECK | 发出请求 | 1 | 每个协议成员各有一条请求及匹配响应 |
| UPDATE | 发出请求 | 2 | 发出更新请求；不能把普通 UPDATE ACK 当作协议已生效 |
| UPDATE NOTIFY | 设备主动通知 | 3 | 匹配成员的 NOTIFY 是推进到 COMPLETE 的关键证据 |
| COMPLETE | 发出请求 | 4 | 按原会话/成员完成成功或失败收尾 |

因此，C1 成功的请求阶段是 `[1, 2, 4]`，可观测响应/通知阶段包含 `[1, 1, 3, 3, 4, 4]`（双成员示例）。测试必须分别记录 UPDATE 请求、UPDATE ACK（若平台存在）、NOTIFY 和 COMPLETE，禁止将其合并为“三问三答”。

### 3.3 B/C1 两类期限

| 期限 | 适用路径 | 当前设计口径 |
|---|---|---|
| 45,000 ms | B 专用 RIL 等待 | Legacy 真实等待；Target 使用受控时钟推进正式 45 秒期限 |
| 45,000 ms | Target C1 协议期限 | AssignmentService 的原协议 Step/Session 期限，不等同兼容入口等待期限 |
| 60,000 ms | Target C1 兼容入口等待 | 保留 Legacy 入口等待预算；与 45 秒协议期限独立验证 |
| 后台重试间隔/调度 | C1 | 由原请求的 attempt、generation 和 Owner 事件驱动；不得用 sleep 猜测顺序 |

C1 的 45 秒协议期限与 60 秒兼容入口等待是两个独立门槛。测试必须覆盖“协议期限先到”“兼容等待先到”“原设备结果先到”“Stop 与期限/回调竞争”等排程，不得把它们写成一个 45 秒总超时。

---

## 4. 测试层次、Scenario 与 Oracle

### 4.1 三层测试模型

| 层次 | 目标 | 当前状态 | 主要测试入口 |
|---|---|---|---|
| L1 业务系统/产品测试 | 真实 Native/IPC、Provider、RIL/HDI、通知消费者、重启和设备行为 | 部分产品环境待接入 | 产品系统测试、HIL、RIL trace |
| L2 Legacy/Target 共同契约 | 同一 Scenario ID，分别运行真实 Legacy/Target Host GTest，并比较 Oracle | 6 个 Primary Scenario 已支持；纳入 12 个冻结 Oracle | `test.py --backend both` |
| L3 Target 架构专项 | 正式 SimModule、Account/Binding、Assignment、Resource、Request、Stop/Drain | M9 Architecture Ready，Host 回归已建立 | Target GTest、ASan/TSan、架构/执行审计 |

L2 不覆盖所有 L3 架构边界；L3 不自动证明产品 IPC/RIL/HDI；L1 产品系统测试也不能替代确定性 Host 竞态测试。

### 4.2 当前 Primary 共同 Scenario 映射

当前 [backend_capabilities.json](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/config/backend_capabilities.json) 中，以下 6 个 Primary Scenario 均标记为 Legacy/Target Host `SUPPORTED`、Device `BLOCKED`、Differential `SUPPORTED`。

| 稳定 Scenario ID | Legacy GTest | Target GTest | 共同验证重点 |
|---|---|---|---|
| `SIM028-LEGACY-C0-DUAL-PRIMARY0` | `RealSimPrimary.C0CoreToRealManagerAndController` | `TargetPrimary.C0AssignmentServiceAlreadyPrimary` | C0 角色、参数、通知、零设备切换 |
| `SIM028-LEGACY-B-SUCCESS-DUAL-PRIMARY0` | `RealSimPrimary.BDirectRilSuccessCommitsAfterReply` | `TargetPrimaryB.BSuccessCommitsOnlyAfterMatchingReply` | 只在匹配设备成功后提交角色 |
| `SIM028-LEGACY-B-ERROR-DUAL-PRIMARY0` | `RealSimPrimary.BDirectRilFailureKeepsPreviousPrimary` | `TargetPrimaryB.BErrorKeepsPreviousRolesAndCompletesOriginalFailure` | 失败保留旧角色，完成不等于成功 |
| `SIM028-LEGACY-B-TIMEOUT-DUAL-PRIMARY0` | `RealSimPrimary.BRealTimeoutKeepsPreviousPrimary` | `TargetPrimaryB.BTimeoutAt45000KeepsRolesAndRejectsLateReply` | 45 秒超时、旧角色、迟到回包隔离 |
| `SIM028-LEGACY-C1-SUCCESS-STALE-DUAL-PRIMARY0` | `RealSimPrimary.C1ThreePhasesWithStaleCheckResponseRejected` | `TargetPrimaryB.C1ThreePhaseSuccessRejectsStaleSession` | C1 阶段、双成员、过期 CHECK 回包 |
| `SIM028-LEGACY-C1-CHECK-ERROR-RETRY-DUAL-PRIMARY0` | `RealSimPrimary.C1CheckFailureRestoresParametersAndExhaustsFiveRetries` | `TargetPrimaryB.C1CheckFailureRestoresAndExhaustsFiveRetries` | 失败 COMPLETE、预写恢复、五次后台重试 |

**重要区分：** 这些 Both 映射使用组件/业务测试入口完成同一 Scenario 差分；Target 另有正式 `SimModule` 对象图入口测试，例如 `AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry`、`AF2Primary.FormalThreePhaseUsesTwoNativeMembersAndOriginalWait` 和正式 B/C1 测试。正式模块测试证明调用链/装配范围，不应误认为它们就是 Both 中的 Target GTest。

### 4.3 Primary 输入、Golden、能力矩阵的职责

| 文件 | 职责 | 使用规则 |
|---|---|---|
| `cases/data/primary_inputs.json` | Legacy 条件性输入、前置条件和预期语义 | 不作为所有 Target 场景的后端可用性权威 |
| `cases/data/primary_golden.json` | 已测 Legacy 边界行为及调用顺序的冻结记录 | 不自动重生成、不因 Target 差异直接改写 |
| `cases/internal/primary_expectations.py` | 对实际观测执行 Legacy Oracle 断言、归一化和差异比较 | 输入必须来自实际观测；不允许从 Golden 生成伪观测 |
| `cases/internal/validate_primary.py` | 验证 Legacy 的 `primary_observation` | 不单独授予 Target 业务执行 PASS |
| `scripts/compare_backends.py` | 归一化 Legacy/Target 结果并执行共同 Oracle/差分 | 必须两端都真实执行且 Scenario 一致 |
| `config/backend_capabilities.json` | 每个 Scenario 的 Legacy/Target GTest、Host/Device 能力映射 | 当前后端可用性及 Both 选择以此为准 |

当前数据集还有两个非共同边界：

- `SIM028-LEGACY-INIT-NO-RIL`：Legacy 初始化/无 RIL 边界，不属于 6 个 Both Primary Scenario。
- `SIM028-LEGACY-A-VENDOR-MAP`：Golden 中保留的厂商映射特征，缺少完整输入/厂商实现/就绪事件，最终状态是 UNKNOWN；不能纳入共同 Oracle。

此外，当前 `primary_inputs.json` 中的 `driver_binding.target` 文本与 `backend_capabilities.json` 的 Target Host `SUPPORTED` 映射存在表达不一致。该字段是历史描述，建议单独评估冻结资产完整性约束，优先在现行能力矩阵或文档解释，不直接编辑冻结输入/Golden；确需变更须有批准、迁移映射和完整性验证。测试运行器的实际后端映射以 `backend_capabilities.json` 和 `test.py` 的执行结果为准。

### 4.4 Both 差分的字段边界

当前 Primary 差分归一化字段主要包括：

- API 结果；
- Primary 角色；
- Default Data 角色；
- 用户偏好、Primary/ICCID/Data 参数；
- 主卡与 Data 通知的业务顺序；
- 设备切换命令数量；
- C1 业务重试数量。

以下内部字段不应作为 Legacy/Target 逐值相等的业务合同：

- 内部对象地址、类名和容器布局；
- RequestId、StepRef、epoch、protocolSession、transport token 的数值；
- 线程 ID、Owner worker 数量、调度时刻；
- Target 内部状态机枚举和锁实现。

这些内部机制必须由 L3 Target 专项测试验证其不变量，而不是要求 Legacy 复制相同内部实现。

---

## 5. 观测模型与断言规则

### 5.1 必须采集的观测面

| 观测面 | 采集内容 | 典型来源 |
|---|---|---|
| API | 输入 slot、调用者类别、返回值、耗时、是否同步等待 | Native/IPC/LegacySimFacade/Completion |
| 公开角色 | Primary、Default Data、切换中状态 | Legacy 查询接口、Target AssignmentView |
| 持久化参数 | user preference、Primary slot、ICCID 摘要、Data slot；写入顺序及结果 | 参数端口/实际系统参数 |
| 通知 | 主卡、Data、状态事件、账户变化通知；动作、订阅身份、顺序、次数 | CommonEvent/Output/Host 观察端口 |
| 设备 | `SetPrimarySlot`、CHECK/UPDATE/COMPLETE 请求、NOTIFY、成员、Session、回包 | Strict RIL mock / Controlled Radio port / 产品 trace |
| 请求责任 | Request/Step/Attempt、原 Binding、原 Owner、完成次数、晚到结果 | Target RuntimeOperationStore / AssignmentService |
| 资源 | Acquire/lease/fence、Submit disposition、commandEnded、resourceReusable、Recovery | Target ResourceRadioRuntime / 产品 HDI |
| 生命周期 | 新准入、OwnerCallbacksDrained、DeviceResourcesDrained、业务效果结清 | PrimaryHostLifecycle |

### 5.2 通知和账户变化必须拆开

- **M：主卡变化通知。** Legacy `SendMainCardBroadCast` 在当前 `slotId + simId` 与缓存相同的情况下去重。
- **N：默认 Data 变化通知。** Legacy `SendDefaultCellularDataBroadCast` 没有同样的主卡去重条件；同值设置仍可能再次发布。
- **S：主卡切换状态事件。** B/C1 路径有开始/结束事件；C0 不走该流程。
- **Q：SIM 账户变化通知。** `SimManager::SetPrimarySlotId` 在 Controller 返回成功后调用 `NotifySimAccountChanged`。它不等同于 C1 的 `ObtainDualSimCardStatus`/`RefreshSimManagerCache`。
- **CacheRefresh：卡状态与缓存刷新。** Legacy C1 的 `SetPrimarySlotIdDone(false)` 会触发；B 的 `SetPrimarySlotIdDone(true)` 不触发同一刷新路径；C0 不调用 `SetPrimarySlotIdDone`。

测试报告不得只写“发了广播”或“刷新一次”，必须说明 M/N/S/Q/CacheRefresh 中具体是哪一种。

### 5.3 参数写入不等于最终参数值

同一参数值可能重复写入；写入失败也可能被 Legacy 忽略或按原接口返回语义继续执行。必须区分：

- 参数最终值；
- 实际写入次数和顺序；
- 每次调用返回码；
- 调用是否完成；
- 外部效果是否确认；
- Target 是否保留原请求待核对责任。

禁止用“最终值没有变化”推导“本次没有写入”。

### 5.4 ICCID 参数

Legacy 以当前目标卡 raw ICCID 计算 SHA-256，并使用大写 Hex 写入 `persist.telephony.MainCard.Iccid`。Target 的业务层传递 raw ICCID，由兼容 Store Adapter 负责 Legacy 编码。

- 不得将某个测试夹具的固定 hash 写成跨设备常量。
- 共同 Oracle 应按输入 raw ICCID 计算预期编码。
- 不能因为 Host SHA-256 向量通过就宣称真实 Provider/参数服务已接入。

---

## 6. 系统业务测试用例

> 本节描述测试人员应理解的业务场景和断言。当前已有自动化用例优先复用；只有明确标记为 `GAP` 或 `PRODUCT_GATE` 的部分才需要新增建设。TC 编号沿用 v5.0 的文档编号，不等同于 GTest 名称或 Scenario ID。

### TC-01：调用入口、权限和卡状态校验

**目标：** 验证不同调用入口的校验顺序和错误码，不将 Proxy、IPC 服务端和 Target 兼容入口混为一谈。

| 子场景 | 前置条件 | 预期结果/断言 | 当前覆盖 |
|---|---|---|---|
| 01-A 服务已 Stop | 旧 Core/SimModule 句柄 | 先拒绝新请求；不得继续写偏好或发设备命令 | Legacy `PrimaryEntry.Stop...`；Target lifecycle/entry tests |
| 01-B 非系统调用者 | 有效 slot | `ILLEGAL_USE_OF_SYSTEM_API`；权限/设备不应继续执行 | Legacy `PrimaryEntry.NonSystemCaller...`；Target `EntryPreservesPermissionSlotAndMissingBindingOrder` |
| 01-C 权限不足 | 系统身份但无 SET_TELEPHONY_STATE | `PERMISSION_ERR`；不应写偏好或发命令 | Legacy `PermissionDenialPrecedesNullManager`；Target entry test |
| 01-D Manager/Module 不可用 | 权限通过，Manager/Module 不存在 | 对应入口的 unavailable/local pointer 错误；无后续业务写入 | Legacy `NullManagerPrecedesCapabilityRecheck`；Target module entry |
| 01-E 不支持的特殊卡位 | 对 `SLOT_3_INDEX` 无扩展能力 | `SLOTID_INVALID`；不应访问卡状态和设备 | `PrimaryEntry.ChangedExternalSystemAppDecisionRejectsExtendedSlot` |
| 01-F 有效槽位无卡 | 卡存在性为 false | `NO_SIM_CARD`；不写用户偏好、不发设备命令 | `PrimaryEntry.MissingCardStopsBeforeActiveAndPreference` |
| 01-G 有卡未激活 | 有卡但 active=false | `SLOTID_INVALID`；不写用户偏好、不发设备命令 | `PrimaryEntry.InactiveCardStopsBeforePreferenceAndSwitch` |
| 01-H HasSimCard 查询异常 | 分别模拟 false/true 输出 | false 输出按无卡处理；true 输出仍按后续校验继续。该行为是 Legacy 当前边界刻画 | `PresenceQueryFailureWithFalseOutputReturnsNoCard` / `...TrueOutputStillDelegates` |
| 01-I 用户偏好写失败 | 前置检查通过，SetParameter 返回失败 | Legacy 当前仍委托 Manager；记录参数调用结果和最终 API 返回，不擅自改为失败 | `FailedPreferenceWriteStillDelegatesCurrentBehavior` |
| 01-J Proxy 范围检查 | slot 小于 0 或超出 Proxy 当前最大数量 | 返回 `SLOTID_INVALID`；会先查询真实 SIM 数量，但不得发送 `SET_PRIMARY_SLOTID`；有效槽位只发送一次 setter | `tel_core_service_native_branch_gtest` 的 `CoreServiceProxyRejectsPrimaryBeforeSetterIpc`、`CoreServiceProxySendsValidatedPrimaryThroughRealParcel`；调用真实 Proxy、Parcel 和 Fake IRemoteObject。当前产品原生目标需独立 OHOS 环境执行 |
| 01-K 直接 IPC44（绕过 Proxy） | 通过真实 Stub `OnRemoteRequest` 构造 `slotId=-1/100`，另由 CoreServiceSim 用例覆盖能力/卡态/权限 | Handler 原槽位委托服务并写 reply；CoreServiceSim 仍按既有权限/能力/卡态顺序返回 | `CoreServiceStubDispatchesRealPrimaryParcelAndReply`；进入真实 `OnRemoteRequest`、handler map、`OnSetPrimarySlotId`、MessageParcel reply。真实 Binder transport 仍属产品门禁 |

**执行注意：** 01-J 与 01-K 必须分开执行。真实 Proxy 的 `IsValidSlotId`
会先查询 SIM 数量，所以“无效槽位完全零 IPC”不是 Legacy 行为；正确断言是
不发送 `SET_PRIMARY_SLOTID`。01-K 通过真实 `OnRemoteRequest` 绕过 Proxy，
但进程内 Fake/原生 GTest 不等于 Binder IPC 端到端。若当前环境不能构建和
运行 OHOS 原生目标，必须标记 `NOT_RUN/PRODUCT_GATE`，不能由 Host helper 伪装为 PASS。

### TC-02：C0 正常设置——目标已经映射到 modem0

**目标：** 验证业务主卡可以切换到另一张卡，而不需要切换底层 Radio 协议栈。

**推荐输入：** 双激活、Primary=Data=slot0、目标 slot1 已有有效 Account/Binding，Radio 观察明确目标 modem0。关闭专用 B 能力且无 vendor 换位条件，普通切换允许；否则即使目标在 modem0 也可能优先走 B/A。

**步骤：**

1. 初始化 Primary、Data、ICCID、用户偏好和通知观察器。
2. 确认目标卡当前有效、已激活、Binding 版本稳定。
3. 调用 `SetPrimarySlotId(1)`。
4. 观察参数、公开角色、通知、设备命令和完成状态。

**预期：**

- API 返回成功；Primary=1，Default Data=1。
- Legacy 用户偏好为 true；Primary slot、目标 ICCID SHA-256 大写 Hex、Data slot 按当前实现写入。
- 主卡通知在 Data 通知之前；若当前主卡通知已发布相同 slot+simId，则主卡通知可去重；Data 通知仍需独立观察。
- 成功后发生一次 SIM 账户变化通知 Q。
- 不发 `SetPrimarySlot`，不发 CHECK/UPDATE/COMPLETE；设备切换命令数为 0。
- C0 不取得 Radio ResourceBarrier lease。
- 不应把 C1 的 CacheRefresh 当作 C0 的必然副作用。

**额外必须覆盖：** Primary 当前为 slot0，目标为 slot1，但 slot1 已映射 modem0；这能防止开发人员误用 `targetSlot == currentPrimarySlot` 判定 C0。

**当前覆盖：**

- Legacy：`RealSimPrimary.C0CoreToRealManagerAndController`。
- Target 组件：`TargetPrimary.C0AssignmentServiceAlreadyPrimary`。
- Target 正式入口：`AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry`。
- Target 正式拓扑：`AF2Module.FactoryPublishesRealTopologyAndRunsC0`、`AF2Module.AlreadyPrimaryUsesLiveModemMappingAfterEndpointRemap`。
- C0 不获取资源：`TargetPrimaryB.ResourceBarrierIsNotAcquiredForC0`。

### TC-03：B 路径成功——专用 SetPrimarySlot RIL 回包

**目标：** 验证主卡角色只能在匹配的设备成功结果被接纳后提交。

**步骤：**

1. 配置用户主动设置且专用 RIL 能力可用。
2. 调用设置主卡，捕获原请求和 RIL 命令。
3. 在设备回包前读取 Primary/Data 和持久化参数。
4. 投递与原请求匹配的成功响应。
5. 检查 API 返回、角色、参数、通知和资源状态。

**预期：**

- 回包前不能提交 Primary/Data 业务角色和成功参数。
- Legacy 在外层入口先写用户偏好（true）；开始状态事件先于设备请求。
- 只有匹配的原请求成功响应才触发 Primary/ICCID/Data 提交。
- 成功后主卡通知先于 Data 通知；成功 API 返回；发生 Q。
- B 不执行 C1 CHECK/UPDATE/COMPLETE。
- Target 正式模块应通过 `SimModule::SetPrimarySlotId`、AssignmentService、ResourceRadioRuntime 和原 Completion 完成，不得由 Test Driver 直接写 AssignmentView。

**当前覆盖：**

- Both：`SIM028-LEGACY-B-SUCCESS-DUAL-PRIMARY0`。
- Target 正式模块：`AF2Primary.DedicatedSwitchAwaitsOriginalCompletionThroughFormalModule`、`FormalDedicatedSwitchHandlesReplyBeforeSubmitReturns`、`FormalDedicatedSwitchRetainsStoreReceiptDiscoveredAfterStartReturns`。

### TC-04：B 路径设备明确失败

**目标：** 验证设备明确失败与业务成功分离。

**预期：**

- Legacy API 返回当前已刻画的 `TELEPHONY_ERR_LOCAL_PTR_NULL` 映射。
- Primary/Data 保持原值；不发布成功的主卡/Data 通知。
- Legacy 用户偏好已在更外层入口写为 true；不得因主卡失败就假设该偏好自动回滚。
- B 开始/结束状态事件各一次，`SetPrimarySlotIdDone(true)` 表示调用流程完成，不代表成功。
- 不发生成功后的 Q。
- Target 只有确认原设备效果为 `ConfirmedNotApplied` 才能安全结清该设备步骤；Unknown 不能当成明确失败。

**当前覆盖：** `SIM028-LEGACY-B-ERROR-DUAL-PRIMARY0`、`TargetPrimaryB.BErrorKeepsPreviousRolesAndCompletesOriginalFailure`。

### TC-05：B 路径超时与迟到回包

**目标：** 验证 API 超时不等于设备已取消、资源已静止或原请求已无责任。

**步骤：**

1. 发出 B 命令但不返回设备响应。
2. 推进到 45,000 ms 期限。
3. 验证调用者返回失败及旧角色保持。
4. 在超时后投递原请求迟到成功/失败证据。
5. 验证迟到证据只结清原请求，不提交到新请求或新 Binding。
6. 在未取得设备结束/复用证据前，尝试竞争请求，确认资源不会被错误复用。

**预期：**

- Legacy 超时返回当前错误映射；Primary/Data 保持原值，无成功主卡/Data 通知；用户偏好仍保留外层入口已写入的 true。
- Target 由受控时钟推进生产 45 秒期限，不使用 sleep。
- 迟到响应不能复活已终结的业务调用、重复 Completion 或污染新 Binding。
- Unknown/HandoffAccepted 不能被伪装为 ConfirmedNotSent；没有真实 Recovery 证据时资源继续隔离。
- Host 可证明受控资源状态机，不证明真实 Modem/HDI 已停止。

**当前覆盖：** `SIM028-LEGACY-B-TIMEOUT-DUAL-PRIMARY0`、`TargetPrimaryB.BTimeoutAt45000KeepsRolesAndRejectsLateReply`、`FormalDedicatedTimeoutClosesOnlyAfterOriginalDeviceRecovery`、ResourceBarrier B timeout/recovery 相关测试。

### TC-06：C1 成功——双成员三阶段协议及过期回包

**目标：** 验证 CHECK、UPDATE、NOTIFY、COMPLETE 的真实阶段关系和原 Session 隔离。

**步骤：**

1. 配置目标不在 modem0，协议观察提供有效原生成员及路由。
2. 发起主卡切换，观察预写、开始状态和原 Session。
3. 对每个成员依次投递 CHECK 结果。
4. 投递 UPDATE 请求对应的设备 NOTIFY；不得用普通 UPDATE ACK 替代。
5. 发送 COMPLETE 并接收原成员响应。
6. 在关键阶段插入旧 Session 的 CHECK 回包，验证不推进当前阶段。
7. 验证 Primary/Data、通知、状态事件、账户变化及资源结清。

**预期：**

- 只有冻结的两个原生协议成员参与；不得按 SIM 端点数量推导成员数量。
- 请求阶段顺序为 CHECK(1) → UPDATE(2) → COMPLETE(4)；UPDATE NOTIFY(3) 是独立设备事件。
- 过期 Session、错误成员、重复成员、错误 route 不得推进当前阶段。
- Legacy C1 在协议前预写 Primary/ICCID；成功后发布主卡/Data 通知。
- C1 状态事件的 `isUserSet=false`，即使原入口是用户设置。
- 成功后 `SetPrimarySlotIdDone(false)` 会触发卡状态获取/缓存刷新；Manager 成功路径还会产生 Q，二者分别计数。
- Target ResourceBarrier 的整轮 lease/fence 只有在匹配成员的结束/复用证据完整后才能释放。

**当前覆盖：** `SIM028-LEGACY-C1-SUCCESS-STALE-DUAL-PRIMARY0`、`TargetPrimaryB.C1ThreePhaseSuccessRejectsStaleSession`、`AF2Primary.FormalThreePhaseUsesTwoNativeMembersAndOriginalWait`。

### TC-07：C1 CHECK 失败及五次后台重试

**目标：** 验证首次 API 失败、后台重试和原请求责任之间的关系。

**当前冻结输入下的预期：**

- 首次尝试失败后 API 返回 `TELEPHONY_ERR_LOCAL_PTR_NULL`，不等待所有后台重试完成。
- 初次尝试加五次重试，共 6 个独立 attempt/session。
- 每轮发送两个成员的 CHECK 和失败收尾 COMPLETE；不发送 UPDATE。
- 总请求数 24（每轮 2 个成员 × CHECK/COMPLETE 两个阶段 × 6 轮）。
- 每轮状态事件为开始/结束各一次；总计 12 个状态事件，C1 `isUserSet=false`。
- 每轮的 Primary/ICCID 预写均按原快照恢复；Default Data 不提交到新目标；不发布成功主卡/Data 通知。用户偏好 true 是 Legacy 外层入口已经写入的独立效果，不随 Primary/ICCID 回滚自动恢复为 false。
- 后台重试只能属于原请求；不能因 API 已返回失败就丢弃原请求，也不能由两个 Owner 同时重试。
- 只有原轮设备效果已确认结束，且原 Store/参数效果已恢复或核对，才允许释放对应业务/设备责任。

**当前覆盖：** `SIM028-LEGACY-C1-CHECK-ERROR-RETRY-DUAL-PRIMARY0`、`TargetPrimaryB.C1CheckFailureRestoresAndExhaustsFiveRetries`、`AF2Primary.FormalC1...` 系列。

### TC-08：C1 中间阶段失败、期限竞争与恢复

**目标：** 防止将 C1 任意阶段失败都简化成“协议切换失败”。

| 故障注入点 | 必须观察的事实 | Target 重点断言 |
|---|---|---|
| CHECK 部分成员失败 | 已发成员、未发成员、失败 COMPLETE 和原 Session | 不推进 UPDATE；恢复原预写；成员责任完整 |
| CHECK 回包超时 | 原协议 deadline 与兼容入口 wait 的先后 | 45 秒 deadline 与 60 秒 wait 分开；不重复发令 |
| UPDATE 请求提交失败 | Handoff 是 ConfirmedNotSent、Accepted 还是 Unknown | 只有 ConfirmedNotSent 才能按未发处理 |
| UPDATE ACK 错误 | ACK 与 NOTIFY 独立 | ACK 不能代替 NOTIFY，也不能错误消费 NOTIFY 责任 |
| UPDATE NOTIFY 缺失/部分到达 | 每个原成员的 NOTIFY | 不进入 COMPLETE；不释放整轮资源 |
| COMPLETE 部分失败 | 已结束成员与未结束成员 | 原整轮设备描述保留，不能只按单命令结果清账 |
| COMPLETE 已结束、Owner 尚未接纳 | 设备结束证据与业务回执分离 | 晚到的原轮证明可以结清原责任，不得再次操作已归还 lease |
| 后台重试调度拒绝 | 原轮已完成、下一轮未接纳 | 不遗留虚假 pending，不重复 Completion |
| Stop 与重试到期竞争 | Stop seal、scheduler、Owner 回调 | Stop 后不再发送新 attempt；已运行原任务排空或保持未决 |
| 原 API 已失败，后台轮成功 | 原调用和后台成功是两个时间点 | 只发布一次合法业务成功通知，不重开旧等待，不重复完成原 API |

**当前状态：** Target Host 已有正式测试覆盖上述主要机制；产品 RIL/HDI 是否能提供 `commandEnded/currentStateVerified/resourceReusable` 仍未证明。不得把 Target Host PASS 扩大成设备 PASS。

### TC-09：重复设置同一主卡与通知去重

**目标：** 验证同值设置的业务幂等与副作用并存。

**步骤：**

1. 初始化双卡并完成一次主卡设置。
2. 再次设置相同 slot、相同 simId。
3. 分别比较第二次调用的增量，而不是只比较两次调用的累计结果。

**预期：**

- 两次成功调用均有独立 API 结果和 Q。
- Legacy 主卡通知 M 在相同 slot+simId 已发布时可去重。
- Data 通知 N 仍可能再次发布。
- 参数写入可重复发生；不能以最终参数值不变断言“零写入”。
- 当前 Target 专项测试累计观察到两次调用的通知序列为 `primary, data, data`，账户变化通知 2 次，参数写入 8 次；该数据是当前测试输入的具体观测，不是所有产品形态的固定计数。

**当前覆盖：** `AF2Primary.IndependentRepeatedSelectionPreservesLegacyMainAnnouncementDeduplication`。

**重启边界：** 重启后通知消费者状态、缓存初始值和系统参数恢复顺序可能不同。重启后重复设置不得直接复用热运行去重预期，需独立产品测试。

### TC-10：Primary、Data、Voice、SMS 角色隔离

**目标：** 验证 Primary 联动 Data，但不错误覆盖 Voice/SMS。

**建议初始状态：** 双卡即可构造 Primary=Data=slot0、Voice=slot1、SMS=slot0，目标为 slot1；如确需 Data=slot2，必须先证明三端点、第三槽及其业务资格，不把三卡能力当成当前通用 Host 前提。

**预期：**

- Primary 操作的角色写集包含用户偏好、Primary、Data；Primary 成功时按契约更新 Data。
- Voice/SMS 不属于 Primary 写集，不因单独设置 Primary 而被改写。
- 独立 Data setter 与 Primary 使用重叠的 Data 写权，应在两个竞争顺序下互斥。
- Voice/SMS 的独立写集不应被不必要的全局锁阻塞；但不能因此绕过其自身写权和 Binding 校验。
- 角色值以 Subscription/Account 身份验证，不能只比较 slot 数字。

**当前覆盖：** `TargetTopologyIntegration`、`TargetPrimary.SharedWriteSetRejectsDifferentDomainButDisjointRoleAdvances`、`AF2Data.PrimaryAndDataRejectCompetingSharedWriteInBothOrders`、`AF2VoiceSms` 相关正式入口测试。Voice/SMS 是角色隔离辅助场景，不应全部重复塞入 Primary Golden。

### TC-11：换卡、换位、Binding 变化及稀疏 simId

**目标：** 确保异步 Primary 请求固定原 Account/Binding，不把旧结果写到新卡。

| 子场景 | 操作 | 必须断言 |
|---|---|---|
| 11-A 同槽换卡 | 请求发出后，原 slot 插入另一张卡 | 原响应不得提交给新卡；新卡不继承旧 ICCID/账户属性 |
| 11-B 卡换槽 | 同一账户从 slot0 移至 slot1 | Account 身份保持；Binding/slot 关系更新；旧 BindingRef 失效 |
| 11-C Binding ABA | Binding 先失效再建立新 Binding | 仅比较 slot 或账户 ID 不足以通过；必须验证 Binding revision |
| 11-D 稀疏 simId | 使用非连续 ID（如 41、49） | 按 ID 精确关联，不以数组位置或行序重建身份 |
| 11-E Historical 与 Current | 同一账户历史资料仍在但无当前 Binding | Historical 不能授权当前 Primary 设备操作 |
| 11-F 旧 epoch/旧 Step | 模块重建后投递旧结果 | 旧结果不能进入新 epoch、新 Request 或新 Module |

**当前覆盖：** `TargetTopologyIntegration.C0RejectsUnboundInactiveChangedAndStaleIdentity`、`BindingAbaAndAccountViewLifetimeProtectC0`、`T1SameSlotNewCardDoesNotInheritOldCompletedWrite`、`T2SameIccidDifferentSlotIsRejectedBeforeProviderWrite`、`T1OldEpochCannotEnterNewTopology`、`AF2Primary.ReplacementDuringPrimarySlotWriteRevokesRemainingKeys`。CD-04 稀疏 simId 已批准，必须按合法输入测试，不得标记为非法数据。

### TC-12：并发请求、角色写集与 Radio 资源竞争

**目标：** 区分业务角色冲突与设备资源冲突，验证拒绝发生在正确的准入边界。

| 竞争组合 | 预期检查 | 当前覆盖/边界 |
|---|---|---|
| Primary vs Primary | 同一 Primary 写集不得并行提交；失败请求不得覆盖原请求 | Target AssignmentService/Role write-set tests |
| Primary vs Default Data | 两者共享 Data 写集，两个竞争顺序都必须互斥 | `AF2Data.PrimaryAndDataRejectCompetingSharedWriteInBothOrders` |
| Primary vs Voice/SMS | 允许不冲突写集独立推进，但仍各自校验 Binding/Owner | `AF2VoiceSms` 并发与写集测试 |
| B vs B/C1 | 同一 Radio resource/domain 不允许两个 Owner 同时使用 | ResourceBarrier B/C1 tests |
| C1 多成员 | 同一轮多个原生成员共用正确的 lease/fence | `RadioProtocolsUseNativeMembersInsteadOfEndpointCount` |
| C0 vs Radio | C0 不应获取 Radio lease | `ResourceBarrierIsNotAcquiredForC0` |
| Unknown 后新请求 | 原设备效果未知时，新请求不得抢占同一资源 | `ResourceBarrierBTimeoutQuarantinesUntilRealRecovery` 等 |

**Legacy 与 Target 的返回码差异：** Legacy 外层入口会在进入 Controller 前写 `userPreferPrimarySlot=true`；Target 在 AssignmentService 完成角色写集准入后才执行相应偏好/参数操作。并发冲突时，Legacy 可能留下偏好写入，而 Target 可能在准入失败时不写。当前六个共同 Scenario 没有冻结所有并发拒绝的公共返回码和偏好副作用。此类差异应作为 `LEGACY_CHARACTERIZATION` / `PENDING_DECISION` 单独登记，不得强行并入 Both Oracle。

**禁止事项：** 不得将 Target Host 内部 `-1` 或某个组件测试错误码直接宣称为公共 IPC 错误码；公开错误码需单独裁决。

### TC-13：Stop、Drain、迟到结果与模块重建

**目标：** 将已接纳业务、Owner 回调、设备资源和 Store 效果的生命周期分别验证。

**必须覆盖：**

1. Stop 开始后不再接纳新 Primary 请求。
2. 已接纳的原请求仍由原 Owner/Request 负责，不能因 API 已返回而丢弃。
3. Scheduler 的未到期重试取消；已运行 Owner callback 必须完成或保留为未决。
4. `OwnerCallbacksDrained` 与 `DeviceResourcesDrained` 分开观察。
5. C1 已结束设备但 Owner 尚未接纳的原轮描述必须保留，直到正常接纳或原轮核对完成。
6. `Drained` 只有在 Owner 回调、scheduler、设备资源和业务/Store 效果均满足条件时才能返回。
7. 不能因旧模块 Stop 失败而让新模块继承旧 Request、Binding、lease 或 callback。

**当前状态：** M9 已完成 Host 架构基础验收，现有测试覆盖 Scheduler seal、Owner dispatch、ResourceBarrier、late evidence、business receipt 和正式模块 Stop/Drain。此处是后续 Primary 变更必须复用的回归门禁，不是重新开启 M9 的新任务。

**当前覆盖：** `TargetPrimaryB.HostLifecycle*`、`AF2Module.Stop*`、`AF2Primary.FormalC1*Stop*`、`AF2CardComposition.MixedGraphDrainsOriginalOwnersBeforeConflictingRebuild`。

### TC-14：特殊卡位、第三卡位和 Vendor Mapping（A 路径）

**目标：** 记录产品扩展路径，不将它误认为普通 C0/C1。

Legacy `NeedSwitchSimCard` 当前先检查 `IsValidData`，再执行 `SwapTwoModemSimCards`，随后调用 `SetTargetPrimarySlotId`。该路径可能先返回受理结果，再由卡就绪事件/定时器推进后续状态。

**测试要求：**

- 明确实际产品的 slot/port 能力、交换关系和目标卡身份；
- 分别验证“请求被受理”和“换位/主卡最终兑现”；
- 覆盖无卡、扩展不支持、换位失败、就绪超时、目标被替换、异步事件迟到；
- 不把立即返回 SUCCESS 当作设备切换已完成；
- 仅当厂商映射和卡就绪输入可复现时才形成产品 Golden。

当前 `SIM028-LEGACY-A-VENDOR-MAP` 是 Golden 中的条件性特征，最终状态 UNKNOWN；尚不属于 6 个共同 Primary Scenario。

### TC-15：vSIM、eSIM、外部编号映射

**目标：** 防止把产品扩展的状态机和编号映射误认为通用 Primary 契约。

| 项目 | 当前代码/证据 | 测试要求 |
|---|---|---|
| vSIM | Legacy `IsSetPrimarySlotIdAllowed` 根据 `isHandleVSim`、Disable 过程和 modem 数量判断；B 路径另有 `isHandleVSim` 检查 | 分别构造 B 与 C1、Disable/非 Disable、双/三 modem 组合；不能只用“vSIM 已开启”一个布尔值 |
| eSIM Profile | 当前 SIM 架构将 Profile/卡侧协议归 Card，Binding 归 Account，角色归 Role Assignment | 验证 Profile 切换导致旧 Binding/Session 失效；没有当前 Target 产品接线证据时标记 PRODUCT_GATE |
| 外部编号 10→内部 slot1 | 当前已检查的 CoreServiceSim/LegacySimFacade/Target 调用链未发现完整通用映射闭环 | 先定位 IPC139/厂商入口、映射 Owner、生命周期和反向查询；证据不足标记 PENDING_DECISION |

不得为这些场景添加假映射、伪造设备成功或把外部产品行为写进通用 `primary_golden.json`。

### TC-16：重启、持久化和真实产品端到端

**目标：** 验证 Host 无法证明的系统级事实。

产品测试至少需要：

- 重启前后 Primary/Data/UserPreference/ICCID 参数和 Provider 账户数据一致；
- 启动初始化、Provider Reload、卡发现、Binding 恢复和角色投影的先后关系正确；
- 真实 IPC44/Native 调用链返回值与权限规则正确；
- 真实系统通知消费者收到主卡/Data/状态事件，区分发布与消费；
- RIL/HDI 提供可关联的原请求/成员/Session 证据；
- 超时、服务退出、卡拔出和重建后，旧设备效果不会污染新请求；
- 真实 `commandEnded`、`currentStateVerified`、`resourceReusable` 有可信来源；
- 产品 OHOS 构建、SO/ABI/CFI、Core/SA/IPC 生命周期及 WU-01～WU-09 生产写权闭包通过。

当前全部属于 PRODUCT_GATE，不能由 Legacy/Target Host 152/281/24 的结果替代。

---

## 7. 现有测试工程映射与覆盖判断

### 7.1 Legacy 侧

| 测试文件 | 代表用例/职责 | 对应 TC |
|---|---|---|
| `cases/primary_test.cpp` | `RealSimPrimary.C0CoreToRealManagerAndController` | TC-02 |
| `cases/primary_protocol_test.cpp` | B 成功、B 失败、C1 成功 stale、B timeout、C1 CHECK 失败重试 | TC-03～TC-07 |
| `cases/internal/primary_entry_test.cpp` | Admission、调用者、权限、Manager、扩展 slot、无卡/未激活、偏好写入顺序；真实 `CoreServiceSim` Host 入口 | TC-01 |
| 原生 `test/unittest/core_service_gtest/core_service_native_branch_test.cpp` | 真实 Proxy/MessageParcel/Fake remote；真实 `CoreServiceStub::OnRemoteRequest`、handler map、reply | TC-01-J/K |
| `cases/internal/primary_initialization_test.cpp` | 真实 Legacy 组件初始化、Provider Reload、IMSI 等边界；不是全部 Primary setter 业务用例 | TC-01 初始化边界/测试证据准入辅助 |

### 7.2 Target 组件与正式模块侧

| 测试文件 | 代表用例 | 对应 TC |
|---|---|---|
| `target/primary/c0_assignment_service_test.cpp` | C0 AssignmentService、Role projection、失败写入、准入和重复完成 | TC-02、TC-12 |
| `target/primary/c0_store_adapter_integration_test.cpp` | 真实 AssignmentStoreAdapter、参数写入及恢复 | TC-02、TC-08 |
| `target/primary/c0_topology_integration_test.cpp` | 正式拓扑、Binding、C0、正式 SimModule、C1、Stop/Drain | TC-02、TC-06、TC-08、TC-11～TC-13 |
| `target/primary/b_async_primary_test.cpp` | B/C1、Radio 资源、回执、重试、超时、Owner 生命周期 | TC-03～TC-08、TC-12、TC-13 |
| `target/primary/radio_receipt_test.cpp` | Owner 审计、回执归属、重复投递、早到结果 | TC-05、TC-08、TC-13 |
| `target/architecture/primary_plan_test.cpp` | Primary 路径纯规则 | TC-02、TC-03、TC-06 |
| `cases/shared/primary_b_c1_iccid_scenario.h` | B 回复门控、C1 阶段顺序等可复用语义辅助函数 | TC-03、TC-06 |

`primary_b_c1_iccid_scenario.h` 是共享语义辅助，不代表所有 Legacy/Target GTest 已变成同一个共享测试体。只有确实可移植的业务输入和断言才放入 `cases/shared/`；后端端口驱动和机制验证保留在各自后端目录。

### 7.3 当前 Primary 共同场景与正式入口不可混淆

| 验证类型 | 用例 | 证明范围 |
|---|---|---|
| Both C0 组件差分 | Legacy `RealSimPrimary.C0CoreToRealManagerAndController` + Target `TargetPrimary.C0AssignmentServiceAlreadyPrimary` | 同一 Scenario 的业务字段与 Oracle |
| Target 正式 C0 模块 | `AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry` | `CreateCoreSimModule`/`SimModule`/兼容入口/实时双卡/参数/通知/同步返回 |
| Both B/C1 组件差分 | `backend_capabilities.json` 中的 TargetPrimaryB 对应测试 | 同一 Scenario 的业务归一化字段 |
| Target 正式 B/C1 模块 | `AF2Primary.DedicatedSwitchAwaitsOriginalCompletionThroughFormalModule`、`AF2Primary.FormalThreePhaseUsesTwoNativeMembersAndOriginalWait` 及其正式扩展 | 正式对象图、兼容等待、成员许可、设备回执、Store 和 Stop/Drain |

Both 结果不能代替正式模块路径；正式模块路径也不能代替共同 Oracle 差分。

### 7.4 Legacy Primary Admission 修复的正确解释

2026-11-30 的 `LEGACY_ADMISSION_REPAIR_COMPLETE` 是测试证据准入修复，不是 SIM 生产行为修复：

- 没有修改 SIM 生产源、公共接口或冻结 Golden；
- 修复的是 CI Gate 将所有 `RealSimPrimary.*` 错误归类为完整 SimManager 初始化测试的问题；
- 允许经过精确审核的组件测试使用明确 evidence profile；
- 未分类测试仍要求完整 Primary 初始化、业务断言、Strict RIL、对象生命周期和 scheduler idle 证据；
- 精确测试身份、外部边界、初始化范围、实际调用次数和析构证据缺失时 Admission 必须失败。

当前 `test_legacy_primary_contract.py` 13/13、`test_ci_gate.py` 22/22。未来新增 Primary/Legacy 组件测试必须维护精确身份和证据 Profile，不能使用 suite 名称前缀白名单。

证据见 [Legacy Primary Admission 修复记录](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/docs/evidence/legacy_primary_admission_repair_20261130/README.md)。

### 7.5 TC-01～TC-16 全覆盖结论

| TC | Host 生产实现 | 自动化及最终结果 | 分类/剩余门禁 |
|---|---|---|---|
| TC-01 | Legacy Core/Native Proxy/Stub handler；Target LegacySimFacade/SimModule | `PrimaryEntry.*` 恢复为真实 CoreServiceSim Host 用例；原生 Proxy/Stub 测试源码已加入，执行依赖 OHOS 原生目标 | Host Core 入口 CLOSED；Proxy/Stub 原生目标为当前环境 `NOT_RUN`，Binder/SA IPC 为 `PRODUCT_GATE` |
| TC-02 | Legacy C0；Target `AssignmentService`/正式 SimModule | Shared C0、正式 topology、零 Radio lease 均 PASS | `REUSE_EXISTING` |
| TC-03 | Legacy/Target B | Shared B success、正式 B reply-before-return/receipt 保持 PASS | `REUSE_EXISTING` |
| TC-04 | Legacy/Target 明确失败 | Shared B error PASS | `REUSE_EXISTING` |
| TC-05 | 45s B timeout、late evidence、资源隔离 | Shared timeout、正式 recovery PASS | Host CLOSED；真实 HDI 结束/复用为 `PRODUCT_GATE` |
| TC-06 | Legacy/Target C1 三阶段 | Shared success/stale、正式双成员 PASS | `REUSE_EXISTING` |
| TC-07 | 六轮 attempt、24 request、12 event | Shared CHECK failure/retry PASS | `REUSE_EXISTING` |
| TC-08 | 阶段失败、双期限、Stop/retry/recovery | Target formal `FormalC1*` 集合 PASS | Host CLOSED；产品 RIL/HDI 证据为 `PRODUCT_GATE` |
| TC-09 | Legacy 通知去重和独立请求 | `IndependentRepeatedSelection...` PASS | 重启后的去重状态为 `PRODUCT_GATE` |
| TC-10 | Primary/Data 写集及 Voice/SMS 隔离 | AF2Data/VoiceSms/写集专项 PASS | Host CLOSED |
| TC-11 | Binding/epoch/ABA/稀疏 ID/换卡 | Target topology 与 replacement 集合 PASS | Host CLOSED |
| TC-12 | 业务写集与 Device 资源并发 | AssignmentService/ResourceBarrier 组合 PASS | Legacy 冲突副作用仍为 `PENDING_DECISION`，不入共同 Oracle |
| TC-13 | Stop/Drain/late evidence/rebuild | Formal lifecycle 与 composition 集合 PASS | Host CLOSED；共享 RIL/产品卸载为 `PRODUCT_GATE` |
| TC-14 | Legacy A/vendor 计划；Target 仅选路计划 | 纯计划断言保留，正式 A 执行仍拒绝 | `PRODUCT_CONTRACT_PENDING`：厂商映射、换位、就绪事件 |
| TC-15 | vSIM/eSIM/外部编号边界 | Legacy 源码刻画和 Target Owner/Session 护栏 | `PRODUCT_CONTRACT_PENDING`：外仓映射与 Profile 产品实现 |
| TC-16 | Host 模块重建；无真实系统重启证据 | 既有 reload/old epoch/late result/rebuild PASS | `PRODUCT_GATE`：Provider、IPC、RIL/HDI、hb、重启、设备、WU 切换 |

---

## 8. 测试执行、调试与证据保存

### 8.1 常用命令

从仓库根目录执行：

```sh
TEST=telephony_core_service/services/multisim/test

# 构建并发现用例
python3 -B "$TEST/scripts/test.py" build
python3 -B "$TEST/scripts/test.py" list --filter RealSimPrimary.C0CoreToRealManagerAndController

# Legacy C0
python3 -B "$TEST/scripts/test.py" run --backend legacy \
  --filter RealSimPrimary.C0CoreToRealManagerAndController

# Legacy 冻结双激活初态（与常规 single-active 不同）
python3 -B "$TEST/scripts/test.py" run --backend legacy \
  --init-model dual-active-primary0 --filter RealSimPrimary.C0CoreToRealManagerAndController

# Target 正式 SimModule C0
python3 -B "$TEST/scripts/test.py" run --backend target \
  --filter AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry

# C0 Legacy/Target/Oracle 差分
python3 -B "$TEST/scripts/test.py" run --backend both \
  --filter SIM028-LEGACY-C0-DUAL-PRIMARY0

# B/C1 共同场景（示例）
python3 -B "$TEST/scripts/test.py" run --backend both \
  --filter SIM028-LEGACY-C1-SUCCESS-STALE-DUAL-PRIMARY0

# Target 正式 C1 模块入口
python3 -B "$TEST/scripts/test.py" run --backend target \
  --filter AF2Primary.FormalThreePhaseUsesTwoNativeMembersAndOriginalWait

# 完整后端门禁
python3 -B "$TEST/scripts/test.py" all --backend legacy --ci
python3 -B "$TEST/scripts/test.py" all --backend target

# 架构/GN/迁移/完整性检查
python3 -B "$TEST/scripts/run_architecture.py" \
  --with-gn --migration --output /tmp/multisim-architecture-check
python3 -B "$TEST/scripts/test.py" integrity
```

单个 Legacy GTest 日常默认可使用 single-active；验证冻结双激活业务 Oracle 时必须使用 `dual-active-primary0`（Both 按场景映射运行；必要时显式指定）。精确测试失败先查 `result.json`、XML、实际 GTest/ELF；全量、差分和正式证据使用显式 backend，精确用例需要内容哈希时使用 `--full-evidence`。

`--ci` 仅支持完整 Legacy admission；Target、Both、过滤后的执行或非
`all` action 会被脚本拒绝。命令规范以
[SIM Development Guide](SIM_Development_Guide.md) 为准。

### 8.2 单步调试建议

| 场景 | 推荐断点/观察点 |
|---|---|
| Legacy 入口 | `CoreServiceSim::SetPrimarySlotId`、`SimManager::SetPrimarySlotId`、`MultiSimController::SetPrimarySlotId` |
| Legacy C0 | `GetRadioProtocolModemId`、`SavePrimarySlotIdInfo`、`SendMainCardBroadCast`、`SendDefaultCellularDataBroadCast` |
| Legacy B | `SetPrimarySlotIdWithoutModemReboot`、`SetPrimarySlotToRil`、`SendSetPrimarySlotEvent`、`OnRilSetPrimarySlotDone` |
| Legacy C1 | `SetRadioProtocol`、CHECK/UPDATE/NOTIFY/COMPLETE 处理、`ResumePrimaryCardInfo`、`RetrySetPrimarySlotId` |
| Target 正式入口 | `SimModule::SetPrimarySlotId`、`LegacySimFacade::SetPrimarySlotId` |
| Target 业务准入 | `AssignmentService::StartPrimarySwitch`、`AdmitTransitionWithRoleWriteSet`、`PlanPrimarySwitch` |
| Target B/C1 | `SubmitRadioOutsideCommit`、`AcceptRadioStep`、`AcceptPrimarySwitchTimeout`、`ScheduleC1Retry` |
| Target 设备资源 | `ResourceRadioRuntime::SwitchPrimaryRadio`、`AcceptDeviceResult`、`Recover`、`StopAccepting` |
| Target 关闭 | `PrimaryHostLifecycle::StopAcceptingAndDrain`、`ObserveClose` |

### 8.2.1 VS Code / WSL 实际操作

首次使用 Prepare Testing Panel，按当前测试 CPP 使用 `@doc` 筛选，在对应 ELF 下先 Run 再 Debug Test。Legacy 冻结 C0 使用 **SIM Legacy C0 (dual active)**；普通 Testing 默认 single-active。Target 需要逐步观察时选择 **SIM Target (step-through)** 或 CLI：

```sh
python3 -B "$TEST/scripts/test.py" debug --backend target --debug-build \
  --filter AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry
```

建议使用 WSL Linux 文件系统中的独立构建输出，避免 Windows `/mnt/` 的文件系统开销。断点必须落在真实 production CompileUnit，不能落入 `g2a_reference` 或旧源码副本。新增/改名用例后增量构建所属后端再刷新 Testing。

原始 GUI 自动化采集记录当时的 `GUI_NOT_RUN` 保持不变。后续工程关闭阶段，
`RealSimPrimary.C0CoreToRealManagerAndController` 的 Windows VS Code
Testing 面板 Debug Test 为 `GUI_MANUAL_VALIDATION = PASS`，由架构负责人
人工确认：
`GUI_VALIDATION_SOURCE = ARCHITECTURE_OWNER_MANUAL_CONFIRMATION`。该结果只覆盖
指定 Legacy C0 断点场景，不是 Copilot 自动化执行，也不证明其他 GUI 测试、
产品设备或 HIL 通过。参考
[Host 使用说明](../services/multisim/test/docs/Host_Usage.md) 和
[M3 主卡调试（历史专项）](reference_archive/test_engineering/af2/M3_Primary_Debug.md)；
后者使用其注明基线，不作当前全量验收依据。

### 8.3 每次执行至少保存

- 输入 Git SHA、工作区是否干净、后端和 GN 输出目录；
- 完整 GTest ID、Scenario ID、初始化模型；
- 原始 XML、`result.json`、控制台日志、退出码；
- 关键 API、参数、通知、设备请求/响应及顺序；
- Target 正式路径的 Request/Step/Attempt/Binding/Session 关联摘要；
- 设备资源结束/复用证据（若没有则明确写 `NOT_VERIFIED`）；
- sanitizer 的精确二进制、源码输入和过滤用例范围；
- CI Admission 的实际证据 Profile 与原因列表。

### 8.4 测试替身边界

- Mock/Recording 只能模拟外部 Provider、系统参数、通知发布、Radio/RIL/HDI 等边界。
- 不得由 Mock 直接写 AssignmentAggregate、AccountRegistry、BindingIndex 或决定 Primary 计划。
- Target 业务验证优先从正式 `SimModule`/Owner 入口进入；组件测试可以单独验证 AssignmentService，但不能把组件测试说成正式产品调用链。
- 不得用 sleep 验证并发；使用确定性屏障、受控调度器、受控时钟和明确回调次序。
- 不得在没有设备静止证据时伪造 `resourceReusable=true`。

---

## 9. Golden、兼容差异和决策治理

### 9.1 行为分类

| 分类 | 含义 | 处理规则 |
|---|---|---|
| `REQUIRED_COMPATIBILITY` | 已确认必须保持的旧业务契约 | 纳入共同 Oracle 或正式 Legacy/Target 断言 |
| `LEGACY_CHARACTERIZATION` | 真实旧实现观察到的行为，尚未裁决是否继承 | 保留源码/运行证据，不直接要求 Target 复制 |
| `APPROVED_TARGET_BEHAVIOR` | 已批准的目标行为差异 | Target 按裁决实现，Legacy 原证据保留 |
| `ARCHITECTURE_INVARIANT` | 目标架构必须满足的身份、写权、资源、生命周期约束 | 用 Target 专项护栏验证，不要求 Legacy 内部实现相同 |
| `PRODUCT_CONTRACT_PENDING` | 需要产品协议、外仓或真实设备证据 | 不进入通用 Golden |
| `NOT_RUN/BLOCKED` | 尚未执行或环境不具备 | 不能作为通过证据 |

### 9.2 当前 Primary 明确兼容基线

当前 6 个 Primary 共同 Scenario 是已经登记的 Host 共同契约；其余细节按下列原则处理：

- Legacy 参数写入顺序、失败时用户偏好是否保留、通知去重等，先以源码与实际 Legacy 观测刻画。
- Target 内部写入顺序、请求票据、Owner/Resource 状态按架构不变量验证。
- 只有两端可比且已经批准的业务字段才进入共同 Oracle。
- 不因某个 Legacy 副作用看起来不合理就静默改 Golden；不因 Target 架构更合理就自动改变共同契约。
- 对并发拒绝、未知设备效果、A/vendor 映射、vSIM、外部编号映射和重启顺序，先登记差异及证据，再由架构/业务负责人裁决。

### 9.3 新增场景的准入步骤

1. 说明新场景属于业务兼容、架构不变量还是产品协议。
2. 给出 Legacy 真实调用链和源码证据；如果没有 Legacy 等价场景，明确标记 Target-only。
3. 给出可复现输入、初始化模型、外部响应排程和观察字段。
4. 判断是否应加入 `cases/shared/`；只有真实可移植的输入/断言才能共用。
5. 仅共同契约需要更新 `backend_capabilities.json`，分别登记 Legacy/Target GTest、Host/Device 能力和阻塞原因；Target-only 专项留在 Target GTest 与对应证据，不制造不存在的 Legacy 配对。
6. 新增 Oracle 时由实测证据和正式裁决生成，不得从 Target 当前输出自动生成 Golden。
7. 增加负控，证明删除关键断言、错配 Scenario、跳过后端或篡改输入会导致门禁失败。
8. 保存固定 SHA 和完整运行证据，再更新本说明书的覆盖映射。

---

## 10. 当前缺口与下一步建设建议

### 10.1 不应重新开启的已完成事项

以下事项已纳入 M9 Architecture Ready 或独立专项证据，不应作为本轮新增任务重复建设：

- Primary C0/B/C1 的基础 Target Host 组件闭环；
- 正式 SimModule C0/B/C1 入口样板；
- Primary/Data 写集竞争和 Radio ResourceBarrier；
- 原请求、迟到结果、C1 重试、Owner 回执及 Stop/Drain 的 Host 机制；
- Legacy 152/152 CI Admission 修复；
- M9 架构、GN、迁移、完整性和执行审计。

发现新的具体缺陷时，建立独立最小反例和修复，不得重开整个 M9。

### 10.2 仍需建设/确认的事项

| 优先级 | 事项 | 类型 | 建议动作 |
|---|---|---|---|
| 文档治理（非 M9 blocker） | `primary_inputs.json` 历史 Target driver_binding 与现行能力矩阵不一致 | 测试元数据一致性 | 保留冻结资产，先明确解释和唯一选择依据；若需更改按完整性门禁独立审批 |
| P0 修正 | Proxy/直接 Stub handler/Target 入口错误码差异 | 兼容行为刻画 | 真实 Proxy/Stub 原生测试已进入既有测试目标；当前 Host 只证明 CoreServiceSim/Target，原生目标和 Binder/IPC44 仍为产品门禁 |
| 已有回归 | C1 45 秒协议期限与 60 秒兼容等待 | 时序合同 | 复用正式 C1 已有双期限测试和证据，不新建重复测试 |
| P1 | Primary/Data 写权冲突时 Legacy 偏好写入与 Target 准入顺序差异 | `LEGACY_CHARACTERIZATION` / 决策 | 单独评估是否属于必须兼容的可观察副作用 |
| P1 | C1 各阶段产品 RIL/HDI 结束与资源复用证据 | PRODUCT_GATE | 获取匹配设备和 HDI/RIL trace |
| P1 | A/vendor mapping 的完整产品路径 | PRODUCT_CONTRACT_PENDING | 明确厂商映射、换位和卡就绪契约 |
| P1 | vSIM 状态矩阵与外部编号映射 | PRODUCT_CONTRACT_PENDING | 取证实际扩展入口，不在通用 Target 中伪造 |
| P1 | 重启后的参数、Provider、Binding 和角色恢复顺序 | PRODUCT_GATE | 真实 Core/SA/IPC/Provider/HIL 测试 |
| P2 | 新增 Primary 共同场景的共享测试体 | 测试工程优化 | 只对确实可共用语义实施，不强求所有 GTest 共用同一函数 |

### 10.3 关联现行迁移子包与 WU（不新建平行任务）

依据 [SIM/WU 功能台账](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md) 和 [v2.3 业务迁移计划](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md)。`SIM-028` 是主卡意图、策略、保存/回滚和重试；关联 SIM-027（默认 Data）、SIM-029/030（Radio/路由）、SIM-058（操作进度）。Primary 主要涉及 WU-04（参数/角色写权）和 WU-07（操作进度、重试与协议会话）。其他 WU 按实际依赖逐项验收，不因本专项通过而一并关闭。

| 已有子包 | 本专项应贡献的验证 | 关联用例 |
|---|---|---|
| P1.1/P1.2、P2.1、P3.1 | 账户查询/Reload、有效 Binding、卡态与激活事实 | TC-01、TC-11、TC-16 |
| P3.2 | 写集、建行与重载的并发；既有 M9 写集样板作为回归 | TC-10、TC-12 |
| P3.3 | B/C1 产品策略、DSDS、厂商路径和待裁决行为；不重做正式 Host B/C1 | TC-02～TC-09、TC-14、TC-15 |
| P2.2 / P3.4 | 真实资源键、成员、路由、设备结束/复用及交接证据 | TC-03～TC-08、TC-12、TC-13 |
| P3.5 | Voice/SMS/Data 恢复与通知 | TC-09、TC-10、TC-16 |
| P5 对应子包 | Profile/Port 与外部 Hook 的角色/Binding 影响，按真实产品输入 | TC-15 |
| P6.1、P6.3～P6.5 | 真实启动/关闭、API/SA/IPC/EXT、通知/回调及等待/收据 | TC-01、TC-05、TC-08、TC-13～TC-16 |
| P7 / WU-04、WU-07 | 产品切换时退出旧 writer/执行者/重试者，验证完整闭包 | TC-16 + 所有相关回归 |

当前唯一执行状态推荐从 P1.1 开始，Primary 专项不是新的全局 P0 或架构里程碑。上表是本说明书对既有任务的测试责任映射建议，不修改原计划预算、任务依赖或完成状态。

### 10.4 产品切换门禁

即使本说明书所有 Host 用例通过，仍需确认：

- Provider 事务、权限、查询因果和真实数据恢复；
- RIL/HDI 的成员、请求关联、命令结束和资源复用证据；
- Core/SA/IPC 初始化顺序、停止与共享 RIL 生命周期；
- 原生 `hb` 产品构建、条件编译、SO/ABI/CFI 和卸载；
- 真实设备/HIL、eSIM/vSIM/通信共享等产品扩展；
- WU-01～WU-09 所有旧写入口、后台执行者、恢复和旧重试退出。

在这些门禁未完成前，结论只能是 `HOST_ARCHITECTURE_READY`，不能写成 `PRODUCT_READY` 或 `PRODUCTION_CUTOVER_READY`。

---

## 11. 防护网验收标准

### 11.1 Host 业务兼容性验收

- 六个 Primary 共同 Scenario 的 Legacy/Target GTest 均真实执行；
- 每个 Scenario 均有唯一稳定 ID，Both 不接受缺失后端、重复 Scenario 或架构-only 测试冒充共同场景；
- 共同 Oracle 字段差异为 0；
- Legacy 原始 Golden 未被自动重生成；
- C0/B/C1 的设备命令数量、通知顺序、API 返回和最终角色均来自真实观测。

### 11.2 Target 架构回归验收

- 正式 `SimModule` 入口覆盖 C0/B/C1；
- Account/Binding、Role write set、ResourceBarrier、Request/Completion、Owner、Stop/Drain 均有确定性专项测试；
- C0 不取得 Radio lease；B/C1 只在资源准入后发令；
- 未知/部分设备效果不被伪装成明确失败或成功；
- 原请求晚到结果不能写新 Binding 或新 Request；
- Primary/Data 竞争互斥，Voice/SMS 不被无关全局锁阻塞；
- ASan/TSan 结论明确记录适用后端和用例范围。

### 11.3 产品系统验收

- Native/IPC44 真实入口与权限检查；
- Provider/系统参数持久化及重启恢复；
- 真实 RIL/HDI 的请求、回包、通知、结束和资源复用；
- 产品通知消费者及账户订阅关系；
- 真实三卡/vSIM/eSIM/vendor mapping 仅按已确认能力执行；
- 产品构建、ABI、生命周期和 WU 写权切换全部单独 PASS。

---

## 12. 历史用例编号映射（v4.0 → v5.0，v6.0 沿用）

| v4.0 内容 | v5.0 归并位置 | 主要调整 |
|---|---|---|
| TC-01/TC-03/TC-15 重复设置 | TC-09 | 按单次调用增量区分主卡去重、Data 通知、参数写入和 Q |
| TC-02/TC-11 C1 | TC-06/TC-07/TC-08 | 细化阶段、失败、重试、45s/60s 两个期限 |
| TC-04 B 成功/失败 | TC-03/TC-04 | 将成功和明确失败分开 |
| TC-05 天际通/快路径 | TC-02/TC-14 | 区分 C0 特殊映射和 A/vendor 异步换位 |
| TC-06 三卡换位 | TC-14 | 产品能力/就绪事件待证，不作为通用 C0/C1 |
| TC-07～TC-10 入口错误 | TC-01 | 区分 Native Proxy、直接 IPC、CoreServiceSim 和 Target 兼容入口 |
| TC-12/TC-13 失败与超时 | TC-04/TC-05/TC-08 | 设备明确失败、超时、Unknown 分开 |
| TC-14 并发 | TC-12 | 区分业务写集竞争与设备资源竞争，偏好副作用待裁决 |
| TC-16 外部编号 | TC-15 | 当前仓未发现通用闭环，保留产品待确认 |
| TC-17 vSIM | TC-15 | 按 Legacy 实际条件矩阵测试 |
| TC-18 驻网场景（已撤销） | 不恢复 | 保留编号历史，不将驻网作为 Primary 测试变量 |
| v4 ARCH-01～ARCH-20 | 第2.3、TC-10～TC-13、L3 映射 | 不再重复建立 20 条平行架构用例；映射到现有 M9 Target 护栏 |

---

## 13. 关键源码、测试与证据索引

### 13.1 当前架构与状态

日常入口（固定本次核实 SHA）：

- [开发文档入口](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/README.md)
- [部件 AGENTS](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/AGENTS.md)
- [源码导航](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/README.md)
- [测试导航](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/README.md)

- [SIM 架构快速指南](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/SIM_Architecture_Quick_Guide.md)
- [SIM 开发与测试指南](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/SIM_Development_Guide.md)
- [SIM 重构执行状态](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/SIM_Refactor_Execution_State.md)
- [AF-2 M9 Architecture Ready 验收记录](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/milestones/AF2_M9_Developer_Handoff_Acceptance_Report.md)

详细依据（备查，非平行状态）：

- [备查资料入口](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/README.md)
- [目标架构完整设计](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/architecture/SIM_Target_Architecture_Design_v1.2.md)
- [源码详细设计](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md)
- [CD-01～CD-04 正式裁决](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md)
- [SIM/WU 功能台账](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md)
- [v2.3 业务子包计划](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/docs/reference_archive/migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md)

### 13.2 Legacy 生产调用链

- [CoreServiceProxy](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/frameworks/native/src/core_service_proxy.cpp)
- [CoreServiceStub](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/core/src/core_service_stub.cpp)
- [CoreServiceSim](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/core/src/core_service_sim.cpp)
- [SimManager](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/sim/src/sim_manager.cpp)
- [MultiSimController](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/sim/src/multi_sim_controller.cpp)
- [RadioProtocolController](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/sim/src/radio_protocol_controller.cpp)
- [MultiSimsCapabilityMgr](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/common/capability_mgr/src/multi_sims_capability_manager.cpp)

### 13.3 Target 正式实现

- [SimModuleFactory / SimModule entry](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp)
- [LegacySimFacade Primary entry](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/infrastructure/compatibility/api/legacy_primary_entry.cpp)
- [AssignmentService](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)
- [ResourceRadioRuntime](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/device/resource/resource_radio_runtime.cpp)
- [PrimaryHostLifecycle](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/infrastructure/assembly/primary_host_lifecycle.cpp)

### 13.4 测试场景与证据

- [Host 使用说明](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/docs/Host_Usage.md)
- [双后端测试架构（包含历史阶段记录）](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/docs/Backend_Architecture.md)
- [双后端比较器](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/scripts/compare_backends.py)
- [M9 Primary B/C1 正执行审计](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/execution/target-sim_test_target_host-primary-b-execution.json)
- [M9 最终 Oracle 差分](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/differential.json)

- [Primary backend capability map](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/config/backend_capabilities.json)
- [Primary inputs](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/data/primary_inputs.json)
- [Primary Golden](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/data/primary_golden.json)
- [Primary Oracle](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/internal/primary_expectations.py)
- [Legacy Primary entry tests](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/internal/primary_entry_test.cpp)
- [Legacy Primary protocol tests](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/primary_protocol_test.cpp)
- [Target C0 AssignmentService tests](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/target/primary/c0_assignment_service_test.cpp)
- [Target B/C1 tests](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/target/primary/b_async_primary_test.cpp)
- [Target topology/formal module tests](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp)
- [Target Radio receipt tests](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/cases/target/primary/radio_receipt_test.cpp)
- [M9 final Host evidence](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/README.md)
- [Legacy Primary Admission evidence](https://github.com/zjuluowu/multisim/blob/3cf42a2b3e9b4e53b8e073ef12cd0429a9150877/telephony_core_service/services/multisim/test/docs/evidence/legacy_primary_admission_repair_20261130/README.md)

---

## 14. 最终设计原则

SetPrimarySlotId 的测试防护网不是把 Legacy 的每个内部步骤逐一复制到 Target，而是分层证明：

1. 对外业务结果和已批准兼容契约没有非预期变化；
2. Target 的 Account/Binding、Role Assignment、Device/Resource、Request/Completion 和 Assembly/Lifecycle 各自履行唯一职责；
3. C0、B、C1 依据真实设备观察选择路径，不能按 slot 是否相同或端点数量推导；
4. API 返回、业务完成、设备命令结束、资源可复用和模块 Drained 是不同事实；
5. Host PASS 只证明被执行的 Host 输入，真实产品能力必须由 Provider、RIL/HDI、Core/SA/IPC 和设备证据独立证明。

## 15. 本次刷新边界

- 完整读取 v6.0 原文、当前源码、正式 SimModule、Legacy/Target 测试、后端能力、冻结输入/Golden、M9 证据、架构及 WU/迁移约束。
- 独立审查输入为 `bab197e9573ef9ce9c7c81faf33746b0b4ecf273`。审查后恢复
  `CoreServiceProxy::SetPrimarySlotId`、`CoreServiceStub::OnSetPrimarySlotId`
  的提交前字节并删除仅供测试的 helper。
- Helper 用例仅调用 lambda，没有进入真实 Proxy/Stub、MessageParcel、
  `OnRemoteRequest` 或 `SendRequest`，已删除。真实入口断言改入既有原生
  `core_service_native_branch_test`。
- Host 重新验证 Legacy、Target、Both/Oracle 和架构门禁；原生
  `tel_core_service_native_branch_gtest` 仅在具备完整 OHOS 环境时执行，当前
  不得用 Host PASS 推定其结果。
- 未修改 `primary_inputs.json`、`primary_golden.json`、已批准 Oracle 或公开 API/ABI。
  未执行真实 Binder/SA/IPC、Provider、RIL/HDI、产品/设备重启、
  vendor/vSIM/eSIM 或 WU 写权切换；相关状态保持 `PRODUCT_GATE`/`PENDING_DECISION`。

**本说明书的目标是让普通开发人员能够快速定位业务路径、找到已有测试、理解每个断言的架构原因，并让 AI 在后续开发时明确哪些行为是已批准契约、哪些是 Target 架构不变量、哪些仍需产品证据或人工裁决。**
