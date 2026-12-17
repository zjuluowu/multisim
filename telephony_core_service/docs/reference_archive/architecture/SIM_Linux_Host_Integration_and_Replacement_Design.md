# MultiSIM Linux 生产宿主集成与 Legacy/Target 替换架构设计

## 1. 决策与基线

采用**方案 A：同一真实消费源、两个独立构建配置**。Legacy 继续复用现有生产源码闭包。Target 由 Core 宿主侧兼容薄层经常驻共享库消费真实 Target 对象图。首个替换闭环从真实 `CoreManagerInner::QueryImsSwitch` 开始。默认角色完成 Manager 语义差分后加入，随后用真实 `CoreServiceSim` 验证 Primary。设计交接建议状态为 `MULTISIM_LINUX_REPLACEMENT_ARCHITECTURE_DESIGN_READY`。`MULTISIM_LINUX_INTEGRATION_REPLACEMENT_READY` 按第 12 节另行验收。

输入为个人仓远端 main `1aa7b981967313c2ed0cd0d5cafdcc491c754322`。本地开始于 `6c100e220ffeebb4ae0090c4d59b5109a3def1eb`，核对远端后使用固定快照。继承 AF-1、AF-2 M1～M9、五组目录、CD-01～CD-04 和 WU-01～09 `LEGACY_ACTIVE`。当前实现以源码/GN 为准，契约以批准设计和裁决为准，任务边界以 JSON 为准，结果按实际 SHA 与环境使用。P6.2-T01-A 验收的 `MULTISIM_HOST_SHARED_LIBRARY_READY` 是 Host 基础能力。P6.2-T01 的正式状态仍是 `PRODUCT_GATED`，依赖 P6.1 的两个任务。产品库当前显式选取且安装禁用，默认 Core 仍装配 Legacy。[目标架构](SIM_Target_Architecture_Design_v1.2.md#architecture-ready-decisions) · [兼容裁决](AF2_Compatibility_Decisions_Approved_20261126.md) · [功能与写权台账](../migration/SIM_Architecture_Refactor_Design.md#writer-cutover) · [任务 JSON](../../SIM_Migration_Tasks.json) · [P6.2-T01-A 验收](../../../services/multisim/test/docs/evidence/p6_2_t01_a_shared_library/README.md)

## 2. 当前 Legacy 生产与 Host

```mermaid
flowchart TD
  SA["OnStart: Publish SA"] --> I["CoreService::Init"]
  P["Proxy / Stub / RawParcel callback"] --> C["CoreService / CoreServiceSim"]
  I --> R["Core creates TelRilManager; publish to CMI"]
  R --> E["Conditional EsimManager; OnInit; publish to CMI"]
  E --> S["SimManager; OnInit; publish to CoreServiceSim"]
  S --> N["IMS client; NetworkSearchManager; OnInit"]
  N --> M["CMI OnInit: publish network/SIM/RIL"]
  C --> S
  C --> E
  M --> S
  N --> S
  S --> R
  E --> R
  N --> R
```

- `OnStart` 先发布 SA，再设置 FFRT worker 上限并调用 `Init`。初始化成功后置 RUNNING 并发送带权限的 CORE_SERVICE_READY。CommonEventHub 先进入 CMI，EXT 按配置初始化。RIL 初始化成功才进 CMI，eSIM 条件创建并先发布，SIM 先给 CoreServiceSim，IMS client 初始化后才创建搜网，搜网成功后 CMI 才以 `OnInit` 发布三者并设全就绪。最后逐 modem slot 初始化飞行模式。SIM/eSIM `OnInit(SIM_SLOT_COUNT_MD + 1)` 的 bool 被 Core 忽略。RIL false 是停止条件，但当前真实 `TelRilManager::OnInit` 即使 HDF 注册失败也仅记日志并返回 true。CMI extra-slot 按 RIL → SIM → 搜网初始化，失败短路，全成功才置 extra 标志，搜网步骤含原飞行模式处理。[CoreService](../../../services/core/src/core_service.cpp) · [CoreManagerInner](../../../frameworks/native/src/core_manager_inner.cpp) · [TelRilManager](../../../services/tel_ril/src/tel_ril_manager.cpp)
- IPC 从 CoreServiceStub 的描述符/事务分发进入 CoreService，再到 CoreServiceSim 或原 Core/CMI 路径。CoreServiceSim 管权限、入参、部分结果及 RawParcel 回调，General/Pin 投递保留 Admission 到执行/回调退出，并捕获弱 Manager。Legacy SIM Handler 从共享 `ITelRilManager` 注册观察者并接卡状态/命令消息，Controller/Monitor 经 CMI、Hub、Registry、CES 发状态、账户与角色事件。eSIM APDU 在配置开启时由 Core 使用 `IEsimManager`。实际 SA OnStop 只重置运行/注册标志，停 IMS、搜网、RIL HDF 监听及 EXT，未协调 SIM Drain、撤 CMI 发布或销毁全部对象。[CoreServiceStub](../../../services/core/src/core_service_stub.cpp) · [CoreServiceSim](../../../services/core/src/core_service_sim.cpp) · [SimManager](../../../services/sim/src/sim_manager.cpp)
- CoreService、CoreServiceSim、CMI、NetworkSearchManager、NetworkSearchHandler、OperatorName 均以接口存取。搜网用卡在位/激活、Primary、RAT、IMSI/Records 通知注册与注销，OperatorName 读 numeric/SPN/EONS/PLMN。接口消费方可保持方法实现，前提是相应回调与行为覆盖完整。Core 构造点及生命周期必须变。Legacy `MultiSimController::SetSimManagerPtr` 的弱具体类型、`SimManager::Stop`、每槽 State/File/Account/SMS/STK 和 eSIM 内部对象属于旧图或当前 Host 支撑。无需让这些具体类型进入 Target。搜网/IMS 的实际资源、注册和下游回调仍须产品联验。[NetworkSearchManager](../../../services/network_search/src/network_search_manager.cpp) · [NetworkSearchHandler](../../../services/network_search/src/network_search_handler.cpp) · [OperatorName](../../../services/network_search/src/operator_name.cpp) · [MultiSimController](../../../services/sim/src/multi_sim_controller.cpp)

### Legacy Host 工件

表中源组按 GN 展开。完整 SIM 源表来自 `sim_legacy_sources.gni`（条件 eSIM 清单单列），通用替身来自 `component_sources.gni`。探针证据按实际对象和 map 核对。 [Host GN](../../../services/multisim/test/framework/internal/host/BUILD.gn) · [Legacy 生产源表](../../../sim_legacy_sources.gni) · [组件源表](../../../services/multisim/test/framework/component_sources.gni) · [用例源表](../../../services/multisim/test/cases/sources.gni)

| Host 目标 | 真实生产入口 | 真实生产源码 / 链接 | 外部替身 | 启动能力 | 关闭能力 | 可复用程度 | 缺口 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| sim_primary_slot_entry_test | CoreServiceSim Primary/查询/回调准入 | primary_slot_entry_production 编现行 CoreServiceSim、Capability、Permission | primary_entry_fixture 的 unscripted 严格 Manager 替身和 security/参数边界 | 注入接口 | 入口 seal、替换代次 | 直接复用消费源和负向测试 | 无真实 SIM 图 |
| sim_primary_slot_real_test | CoreServiceSim、CMI、真实 SimManager | primary_slot_entry_production、primary_real_support（CMI、配置、诊断、observer、工具）、真实 Legacy archive、event transport，另有 Account Store 对照支撑 | PrimaryEnvironment、真实 runtime 的平台替身、RIL/Provider spy、权限、FFRT/EventRunner | 现行 Manager 初始化，C0/B/C1、双卡与账户/角色 | CoreLegacyHostStop、真实 Stop、watcher/runner、重建 | Legacy 基础，抽取消费对象及装配边界 | 图中无 CoreService SA/真实搜网/eSIM/RIL |
| sim_legacy_production_host | 供 real/bootstrap/probe 消费的 SimManager::OnInit/Stop | 全部当前 sim_legacy_core_sources 和 EXT wrapper，Provider 固定头，允许受控 controller override | 在最终 ELF 注入 | archive 提供对象图 | archive 提供真实 Stop | 直接链接，可核对 override 为空 | 自身不是运行程序 |
| sim_production_host | 容量/查询用 SimManager | sim_manager.cpp 与 EXT wrapper | uninitialized_sim_graph 和 scheduler/外部依赖随消费 target | 仅未初始化对象 | 无完整 teardown 证据 | 容量负控 | 不作整图基础 |
| sim_initialization_link_probe | SimManager 初始化链接入口 | probe + Legacy archive、event transport | platform/external/scheduler | 当前直接 Ninja 链接失败 | 无场景级承诺 | 依赖排查 | 缺 CMI/Registry/参数 watcher/平台闭包。统一宿主复用已链接的真实 Primary 目标 |
| sim_bootstrap_characterization | Manager::OnInit、初始化路径 | bootstrap_probe、primary_real_support、Legacy archive、event transport | real_runtime、参数/平台/scheduler、Mock RIL | 单/双活外部输入及初始化时轨 | 可观测 Host 局部清理 | 复用时轨和故障注入 | 无真实 SA/eSIM/搜网全链 |
| sim_upstream_query_test | 当前 CoreServiceSim 厂商 PIN 记忆等查询 | upstream_query_core（现行 CoreServiceSim、Capability），sim_production_host | query_vendor_boundary、权限、未初始化图 | 局部 | 无完整关闭 | 厂商兼容回归 | 独立薄闭包 |
| sim_test_host | StateManager/Handle 等组件入口 | sim_state_production（CMI、ICC 状态、observer、StateManager、Handle）、wrapper、event transport | state_platform_spy、平台和 scheduler | 组件初始化 | 组件级 runner/状态 | 保留 L1 | 无整图装配 |
| sim_g2a_query_test | 冻结的同名 CoreServiceSim | g2a_reference 两 CPP + real_sim_count_query.cpp + sim_production_host | G2a probe、未初始化图、vendor/参数 | 只读历史挂接 | 无整图 | 仅历史/Oracle 追溯 | 禁止用其证明现行 Core 复用 |

具体复用 `primary/core_legacy_host.h` 的封口—等待—Stop 顺序，`real_runtime.cpp` 的外边界，`primary_environment.h` 的观测/Provider 模型，`initialization_trace.h` 的初始化时轨，`primary/lifecycle/` 的 OwnedCardGraph、Runner/诊断及 shutdown contract。保留 `primary_entry_fixture.h` 作为行为与调用顺序负控。GN 的 core/controller override 必须为空，现行 Core 和 G2a 编译对象必须互斥。

## 3. 当前 Target SO 可达性

```mermaid
flowchart TD
  H["L2 fixture: typed host ports and operation inputs"] --> X["CreateSimServiceModule (resident SO)"]
  X --> W["SimServiceModuleBoundary + real Assignment Store adapter"]
  W --> F["CreateCoreSimModule / SimModule / slot catalog"]
  F --> A["Account Registry, Binding and Topology"]
  F --> C["Card Session, EF Records, command transport"]
  F --> R["Role Assignment / original completion"]
  F --> D["Radio runtime / ResourceBarrier"]
  F --> L["Module admission, epoch and Primary lifecycle"]
  C --> H
  D --> H
```

输入源表含 32 个 CPP，产品和 Host 共用 `sim_target_sources.gni`。私有共享库门面转发至既有生产入口，引用原 Factory 句柄。唯一业务导出是 `CreateSimServiceModule@@SIM_SERVICE_PRIVATE`。生产图现有 admission、epoch、原票、ResourceBarrier、Assignment Store、Account、Card/EF、Radio、关闭机制可复用。生产编译同时含未从 SO 面向宿主暴露的号码、PIN、GetRealSimCount 等逻辑。Host 样板中的验证身份、卡应用观察、启动已确认账户与设备结束证据由外部注入，产品可信来源仍待接线。六个逻辑专用 CPP 为 activate_sim_use_case、show_number_plan、local_card_requests、card_runtime、legacy_sim_facade、legacy_output_adapter。后者无可执行定义，`legacy_sim_facade.cpp` 的排除不排除同一类在 `legacy_primary_entry.cpp`、`legacy_account_entry.cpp` 的已准入方法。[生产清单](../../../sim_target_sources.gni) · [准入生成器](../../../services/multisim/test/scripts/target_sources.py) · [私有接口](../../../services/multisim/infrastructure/assembly/exports/sim_service_module.h) · [门面实现](../../../services/multisim/infrastructure/assembly/sim_service_module.cpp)

| 既有 Manager 方法族 | 主要生产调用者 | Target Owner / 已有实现 | 当前 SO 可达及已有适配 | 关键缺口、返回/out、完成语义 |
| --- | --- | --- | --- | --- |
| `SetPrimarySlotId(slot,bool)` | CoreServiceSim、CMI | Role / legacy_primary_entry → Assignment，Device Radio。Account Binding | 私有 `(slot,caller)`。等级 L2。没有 ISimManager | 真实 Core 依次权限、可见槽、HasSimCard、IsSimActive、写用户偏好、传 true。Target 私有入口固定 true 并自行复核有效目标。保留 Core 的偏好写、错误优先级和原整数返回。直转当前私有 Primary 会在 tracked B/C1 等路径再次写同一 persist.telephony.userPreferPrimarySlot，且可能把原 Core 忽略的写失败变为命令失败。false 来源须逐调用点确认并单独接入，不丢弃参数。B 用原 Radio 票唤醒原同步等待，C0/C1 按原平台和策略样本分别验收。Legacy Controller 的自动选择和重试经 CMI 以 false/默认参数再入（见现行 multi_sim_controller.cpp 的 1137、1144、1162、1627 附近）。Target 已接纳的重试由原票和 Owner 调度，不经 CMI 重新受理。 |
| `SetDefaultCellularDataSlotId` | CMI | Role / Assignment 和参数 Store | 私有同名 + caller。L2 | Legacy CMI→Manager 检查 slot/Controller，旧 Controller 保存槽并返回成功，未额外查卡/激活。当前私有路径额外做 caller/card/active 检查和跟踪效果。正常样板可取证，负向不得直接转发。WP1 明确各输入的原返回与效果，未知效果仍用原 operation reconcile，通知按原偏序，不重复。 |
| `SetDefaultVoiceSlotId` / `SetDefaultSmsSlotId` | Voice 有 CoreServiceSim 与 CMI，SMS 用 CMI | Role / Assignment 和 Role Provider | 私有具名两方法。L2 | 首批以 CMI 共同入口核对正常、-1 无默认、无卡/未激活、写库或广播失败及部分效果。当前私有入口额外做系统权限，Voice 还校验 caller 所见槽。这些是公开 Core 层的条件，不可统一施加于 CMI。 |
| `GetPrimarySlotId` / 默认槽与默认 simId | CoreServiceSim、CMI、搜网 | Role / `ReadAssignment` 快照 | 快照可达，无每方法兼容 | 逐方法映射原 out、无默认与持久 simId，不能用槽号代 ID。 |
| `QueryImsSwitch` / `SaveImsSwitch` | CMI | Account / Topology Metadata、Provider | Query 可达，Save 未跨 SO。L2 | 首个同步替换样板。已绑定保留 Provider 直读与 out。原 Controller 忽略 Provider 查询返回码并交付 success + out（可能为 unknown/-1）。CMI 未发布返回 TELEPHONY_ERROR，Manager 非法槽/空 Controller 返回 TELEPHONY_ERR_ARGUMENT_INVALID，关闭返回 TELEPHONY_ERR_LOCAL_PTR_NULL，前三类入口拒绝均保留 out。合法空 Binding 的 CD-02 例外精确断言。真实 IMS 开关/保存另验。 |
| HasSimCard、IsSimActive、GetSimState、GetCardType、GetSimIccStatus、RefreshSimState | CoreServiceSim、CMI、搜网 | Card Session/Observation、Account 活动态。组件与封闭图能力 | `ObserveCardApplication`、EF、`FindBinding` 仅私有输入/观察 | 卡在位不能由已绑定推断。活动态不能由有卡推断。先准入真值来源和最小两项 Primary 前置查询。公开卡态/类型/锁故障 out 及异步 Parcel 回调待 P6.3-T02。 |
| GetRealSimCount、InitTelExtraModule、slot/simId 映射及账户列表 | CoreServiceSim、CMI | SlotCatalog/兼容查询、Account/Binding | 现有 count 源入表但无 SO 入口 | Manager raw count（含 EXT）。最终 Core 对三槽按 caller 过滤，保留 Manager 缺席默认及其它原数值。额外槽需要真实 RIL→SIM→搜网。 |
| ICCID、IMSI、卡文件、号码及账户发现 | CoreServiceSim、CMI、Records/启动 | Card EF/Records/Session → Account Topology | 真正的 ICCID EF、原证据路由和 Binding。无完整公开读接口 | 独立驱动私有 EF 属 L2。L3 要从真实启动/设备观察入口触发，保留原 Session 和请求。号码独立回写遵守 CD-03。 |
| PIN/PUK/锁、电话簿、STK、短信、认证/APDU | CoreServiceSim、CMI | Card 各 Owner 子域。PIN/PUK 部分运行路径 | 未暴露相应 Manager 方法 | 真实卡命令关联、锁结果/out、每类 handler/回包单交付，按任务切片。 |
| 账户资料/激活、运营商配置、通知注册、Radio 协议/Modem | CMI、CoreServiceSim、NetworkSearchManager/Handler、OperatorName | Account / Card / Device，兼容 events 边界 | Radio 原回包和角色效果可达，未覆盖调用族 | 搜网注册/注销、loaded、RAT、运营商字段、卫星/厂商旁路为启动及后台门禁。按现有任务接线。 |
| IEsimManager 生命周期、EID/Profile/APDU/通知 | CoreService、CMI | Card(Profile)、Account(Binding)、Role(偏好)、Device(资源) | 无 IEsimManager 及 Profile 可调用 SO 口 | 开启产品矩阵时必须覆盖全部实际消费者与原回调。首批 Linux 选择 feature off。按 P5 实际任务取证。 |

## 4. 独立配置与兼容层

| 评价维度 | A 双构建 | B 单 ELF 启动选择 | C 双 SO |
| --- | --- | --- | --- |
| 接近产品装配 | 高，镜像选定 | 中，新增 Host 专用选择 | 低，产品无 Legacy SO 要求 |
| 真实代码复用 | 同消费对象，可复用两个图 | 同消费对象，额外 selector | Legacy 跨库耦合需拆 |
| Legacy 非侵入 | 保持当前链接 | 两闭包符号与单例需隔离 | 需新导出和依赖治理 |
| Target 跨 SO | DT_NEEDED、直接进入 | 可实现，根闭包易沾静态代码 | 可实现 |
| 生命周期真实性 | 各自拥有与初始化 | 必须额外证明每进程只建一个 | 旧图跨库销毁新增变量 |
| 测试资产 | 原 runner/Scenario/Oracle | 同上并加选择及负控 | 需额外 Legacy ELF 门禁 |
| 实施成本 | 最低，有现成闭包 | 中，启动注册及互斥证明 | 最高，依赖/ABI/所有权 |
| 产品返工 | 集中在接线 | selector 证据难直接迁移 | 形成仅 Host 的旧库工程 |
| 调试 | 两个明确 ELF、相同断点 | 同名来源更易歧义 | 两份版本脚本、符号映射 |
| 并行开发 | 同一接口与源表 | 增加全局装配冲突 | 额外 Legacy 协调 |

B 的单实例性质需要另外证明静态初始化、后台、观察者与命令执行都只启动一侧，对迁移无额外收益。C 会拆开 Legacy 的 CMI、Event/EXT、Provider、网络及同部件依赖并增加不必要的符号治理。A 的前提是 WP1 能以独立消费对象链接真实 CMI/CoreServiceSim，且 Core 入口连同所有先决 Manager 调用都能完整绑定。最大未验证假设是 Primary 的查询/身份/模式语义、通知回边与同步调用下的原请求完成。两种配置分别用独立进程，配置内允许 Stop 后同实现重建。Linux 装配只建立平台环境、选择链接目标、按原阶段发布、驱动共同 Scenario 与安全关闭并采集证据。账户/角色、真实卡状态、设备资格、请求关联与重试留在所选真实实现。

```mermaid
flowchart TD
  S["Common scenario and oracle"] --> C["Same CoreServiceSim / CMI source or object"]
  C --> I["Existing ISimManager consumer contract"]
  I -->|Legacy executable| L["Real SimManager (existing archive)"]
  I -->|Target executable| A["Host manager compatibility adapter"]
  A -->|DT_NEEDED| T["Resident Target SO"]
  L --> P["Controlled external platform / evidence"]
  T --> P
```

```mermaid
flowchart LR
  C["CoreServiceSim / CMI / network consumers"] --> I["ISimManager / optional IEsimManager"]
  I --> H["Core-side Target adapters"]
  H -->|typed private operations| B["SimServiceModule"]
  B --> L["Existing compatibility/api and events"]
  L --> O["Business Owners"]
  P["Host caller and completion bridges"] --> H
  O -->|original evidence / notification ports| P
```

| 适配位置 | 依赖与所有权 | 决策 |
| --- | --- | --- |
| SIM SO 内 | 需把大量平台 Manager 头、EventHandler、回调/产品条件引入 SO，构建 CFI 面扩大 | 内部仅保留 Owner 行为、legacy 语义和类型化模块操作 |
| Core 宿主侧 | 已持有公共 Manager、真实 caller、EventHandler 与共享 RIL。管理 Adapter 控制块，持工厂原 handle | 选定。按查询、角色、事件等具名转发实现，Core adapter target 与生产消费文件分开，Linux 与产品共用同一适配实现 |
| 公共 API 或兼容层 | 公共虚表稳定。`infrastructure/compatibility/api` 已有翻译/等待及错误映射，events 有原完成机制 | 复用既有语义。薄壳具体放在 `infrastructure/compatibility/api` 的宿主侧目标，不纳入 SO 源表，WP1/WP5 先让准入生成器验证该显式宿主分类。无需新增一级目录。 |

接口共有 123 个 SIM、33 个 eSIM 纯虚方法，接口没有提供虚析构作为删除契约。首批建立单个 Host 专用未迁移方法基座，所有未映射方法**遇调用立即让测试失败并记录具体方法**，绝不返回默认成功、改 out、伪造回包或回退 Legacy。L3 只为实映射方法注册支持，严格记录 Host 目标编译和链接隔离。生产候选只由完整覆盖所选 Feature 下全部可调用接口的具体适配器装配，缺方法或缺通知为构建/发布门禁。禁止生产依赖 Host fail-fast 基座。适配器每次调用保留 factory handle，映射可信调用者和参数，业务校验/决策在既有入口，等待与回包归原 Owner/Completion。CMI Query 首先复用当前具名私有方法并核对外层阶段错误。角色路径保留既有 SO 方法供 L2，增加对应 Manager 语义的具名私有操作，复用原 Owner 和写入/完成机制，在兼容层按实际调用点保留入口校验。WP1 逐输入固定既有角色返回和效果（包括合法未绑定 Data、非法槽、Voice/SMS -1、Provider 与通知失败）。权限检查留原公开入口，禁止把 CMI 当 Binder 或伪造可信 caller。若角色输入与已批准的安全或写入契约冲突，停止该方法的 L3 注册并提交最小兼容裁决，不能因试验顺利而合入放宽条件的生产支路。Primary 首批让 Core 保持原偏好写尝试及忽略其结果。通过具名私有 Manager ingress 把“上游已尝试偏好写”的入口语义传给既有 Owner plan，禁止在该路径再次写该键，也不伪造写成功凭据。内部 CMI 与现有 L1/L2 各自保留原责任和行为。若原效果账本必须取得确认才能推进，登记最小兼容裁决并阻塞 Primary L3，不能用静态 flag 归一所有 caller。先提供真实前置查询，true、false、三槽及厂商路径按实际范围接续。若需扩展同构建私有 vtable，只增具名操作、保持原有导出和无异常边界，同版本重编两侧。公共虚表、IDL、RPC 号、回调签名保持。 [ISimManager](../../../interfaces/innerkits/include/i_sim_manager.h) · [IEsimManager](../../../interfaces/innerkits/include/i_esim_manager.h)

## 5. Factory、启动与资源归属

`CreateCoreSimModule` 负责唯一 Target 业务图。`CreateSimServiceModule` 是 Linux/产品同构建的唯一共享库创建入口，负责 slot catalog、Assignment Store 后端保活、原图句柄封装。沿该入口补产品端口，已确认账户和设备初始化证据来自真实平台适配，生产禁止采用测试预填状态。 `SimHostPorts` 是 Core 层共享 RIL/Ingress/Callbacks/Number 的上游装配契约。由现有 P6.1-T01 的适配把它与经审核的平台端口组合为 `SimCoreModulePorts`，后者是实际图输入。对齐相同能力时复用窄接口，避免两套互不相干的启动模型。Core 侧持有创建参数和发布步骤，SIM 不反调 Core 单例。

`CreateOwnedSimServices`、`AttachSimModuleToExisting` 在源码/调用搜索中仅有声明。前者体现原始 eSIM→SIM 初始化发布意图，`SimOwnedServices` 仅保留类型/控制块契约。实施时把该职责实现为宿主侧装配流程，用 `SimManagerPublicationSequence` 和 `SimServicePublicationPort` 记载原 bool 与控制块，内部调用现存 SO 工厂。WP2 明确原声明的收敛方式，禁止增加第二个业务创建路径或第二个导出。后者保留父设计的 G2a 挂接追溯，双配置采用独占 owned 图，零调用。eSIM-on 的产品接线需逐阶段呈现已就绪 eSIM，后进入 SIM 初始化和发布。如 eSIM 能力需要共享模块状态，按 WP2 增量实现原图内分阶段就绪。与现有“一次创建成功后公开句柄”的 SIM-only 合约差异单列验证，eSIM-off 的 Linux 证据不关闭它。 [工厂契约](../../../services/multisim/infrastructure/assembly/sim_module_factory.h) · [发布序列](../../../services/multisim/infrastructure/assembly/manager_publication.h)

```mermaid
sequenceDiagram
  participant H as Host (Core/product or Linux composition)
  participant R as Shared RIL
  participant M as CMI
  participant F as Selected SIM assembly
  participant C as CoreServiceSim
  participant N as IMS / Network
  H->>R: Create / OnInit
  H->>M: SetTelRilMangerObj after RIL success
  opt eSIM enabled
    H->>F: Initialize eSIM stage with same RIL
    F-->>H: IEsimManager and original bool
    H->>M: SetEsimManagerObj
  end
  H->>F: Init Legacy or create Target SO graph + adapter
  F-->>H: ISimManager and stage evidence
  H->>C: SetSimManager (same control block)
  H->>N: IMS Init, construct and initialize network
  H->>M: OnInit(network, same SIM and RIL) after network success
  H->>N: Initialize airplane mode per modem slot
```

```mermaid
flowchart LR
  Core["Host lifetime owner"] --> R["One shared ITelRilManager"]
  Core --> P["Platform ports and callback code"]
  Core --> H["Target module original shared handle"]
  Core --> A["Concrete Manager control block"]
  C["CoreServiceSim / CMI / Network"] -->|copies interface handle| A
  A -->|retains the factory handle| H
  H --> B["SO concrete boundary -> SimModule shared control block"]
  B -->|retains injected service handles| P
  P -->|borrows| R
  S["Original callback routes while draining"] -. weak instance ID plus ticket .-> B
```

```mermaid
sequenceDiagram
  participant H as Host publication binding
  participant Q as SimManagerPublicationSequence
  participant C as CoreServiceSim
  participant M as CMI
  opt eSIM enabled
    H->>Q: Record initialized eSIM and original bool
    H->>M: Publish the same IEsimManager
    H->>Q: Confirm original eSIM control block
  end
  H->>Q: Record initialized SIM and original bool
  H->>C: Publish the same ISimManager
  H->>Q: Confirm original SIM control block
  Note over H,M: CMI sees RIL/eSIM earlier than SIM
  H->>M: Publish SIM with network and RIL on successful network init
```

现有 Legacy `PrimaryEnvironment` 先做 CMI.OnInit(nullptr,sim,ril)、再注入 Core、随后 Manager.OnInit，且 false 中止 fixture。真实 CoreService 顺序见 §2，WP2 复用 fixture 的外部端口与观测，装配按真实阶段重排。其销毁路径 CMI.OnInit(nullptr,nullptr,nullptr) 只清引用，CMI 的 OnInit 仍把全就绪置 true，不能证明撤发。Host 首个业务探针可用外侧 gate 与串行 CMI 捕获部分可见性，G05/G06 的同进程重建需要实际 CMI 就绪重置证据。WP3 在现有 CMI 定义处设计非虚的宿主关闭/撤发接线。封口并排空相关读者和订阅后，在原发布边界撤回相同代次持有的对象并清理 isInitAllObj_/isInitExtraObj_，下一代按原阶段重新发布。同步对象与所有可进入的读写方须逐点核对，保持既有 IPC 与接口虚表。该接线需要后续明确生产修改权限，当前 fixture 的清理手段不能通过 G05/G06。

Legacy 以 `make_shared<SimManager/EsimManager>` 形成控制块，Target adapter 同样由宿主用具体类型建立控制块，取接口指针的共享副本。发布序列可用 `owner_before` 双向比较加原对象地址检查。释放工厂 handle 保留其 SO 内具体销毁方和常驻映像。依赖与回调的反向路由不得形成强引用环，运行中的 callback frame 可暂时保活原实例，pending 由宿主关闭持有者保证。Core 收回 CMI/搜网的旧引用，发布观察器亦释放快照。SlotCatalog 是宿主快照，卡/账户动态状态归业务图。相同物理资源域仅允许一个活跃图。

| 中断点 | 当前生产可见性 | Host 验收与后续处理 |
| --- | --- | --- |
| SA Publish 拒绝 | 无 Init | 原生验证注册/重启，Linux 不模拟 SA |
| RIL Init false | Hub、可能 EXT 已准备，RIL 未发布，后续停止 | 注入控制流负控，实际 HDF 注册失败返回 true 的现状另记录 |
| 条件 eSIM/SIM OnInit false | 非空对象仍按原顺序发布，bool 不升级为失败 | 复放部分就绪与原入口返回。禁将图工厂失败当作同一 bool |
| Target 工厂 Validate/Bind/Resources/Seed 失败 | SO 既有返回具体 Stage。无交付 SIM handle | 不发布无可用图，释放已创建对象。如有已发效果先结清。部分 eSIM/RIL 已发布时保留其可见性证据并走回收。产品映射及再次启动由 P6.1 裁决 |
| 搜网 Init false | SA 已发布、Core SIM 已设、CMI 可见 RIL/eSIM。首次 Init 不置全就绪 | 验证部分可访问和失败归因。关联实际 CMI 残留持有者，回收按关闭契约 |
| extra-slot 任一步失败 | 前序效果可能已存在 | 原错误、未置完成旗及 retry 顺序。禁止先假定原子回滚 |
| 发布命中不同控制块、回调注销失败 | 当前机制按各入口处理 | Host 验收失败并留原图诊断，禁止同域重建 |

## 6. Stop、Drain、销毁及重建

```mermaid
sequenceDiagram
  participant H as Host lifetime coordinator
  participant C as CoreServiceSim and other ingress
  participant M as Selected real SIM
  participant P as Original callbacks / device
  H->>C: Seal new ingress and wait accepted calls
  P-->>M: Deliver original result while gates close
  M-->>C: Finish original calls and callbacks
  H->>M: Legacy Stop or Target StopAcceptingAndDrain
  alt unresolved callbacks / effects / unsubscribe
    M-->>H: Not drained
    H->>P: Keep routes, scheduler and RIL alive
    P-->>M: Settle original responsibility
    H->>M: Retry drain off callback thread
  else verified quiescence
    M-->>H: Drained
    H->>C: Withdraw publications and release old graph
    H->>P: Release SIM ports; host releases shared RIL last as applicable
    H->>M: Recreate same configuration with fresh instance
  end
```

1. **现有行为。** 当前 SA `OnStop` 顺序见 §2。Host `CoreLegacyHostStop` 协调 Core admission → accepted call drain → 具体 `SimManager::Stop`，保留 Stop 失败引用及重试。真实 Legacy Stop 封提交、等已接纳与 Primary 续程、JoinOwnedWork，关闭 Monitor、Controller 和各槽观察者/runner，成功才释放。Host 探针是假 RIL/受控 watcher 的可见关闭，无法据此推导原生设备结束或 SA 已接线。
2. **目标协调。** 宿主串行决定关闭，封 CoreServiceSim 有 Admission 的入口及所有旁路（CMI 导出路径、搜网触发、外部事件/extra-slot、已识别未带 Admission 的直接查询如 GetRealSimCount）。保证生命周期与发布同步，旁路需 WP3 用已有封口优先补齐，禁止声称一处 Admission 覆盖全部。对已被上层接纳但尚未交给 SIM 的任务保留交付路径。关独立后台和外部新观察，先等宿主已接纳任务再调用封图操作，期间保留已接受的 continuation 和原回包。如果等待本身需要回包，由存活的回调执行路径推进，不能在 owner/callback 自身等待。Legacy 走上述真实 Stop。Target `StopAcceptingAndDrain` 复用 `SimPrimaryHostLifecycle`、Owner scheduler、完成队列、ResourceBarrier 和账户/参数原效果核对。SIM runtime 负责原业务和设备责任确认。平台桥负责实际退订及停用外部入口，在仍需原回包的阶段区分新观察与原完成。Host 关闭成功需业务图 Drained 与平台退订/执行帧已结清两个谓词同时满足。当前私有 bool 只覆盖前者。搜网消费者先停新操作并在 SIM 注册路关闭前注销现有订阅，网络 Handler 的 UnregisterEvents 同时使用 Manager 和 RIL。仅调用 NetworkSearchManager::DeInit 不足以证明可选槽或 EXT 注销。成功后先撤发布和回调路由，再释放句柄、适配器和各自端口，Core 最后关闭其负责的共享 RIL，IMS/搜网自己的退出与依赖先证实。仍有别的合法消费者时 SIM 退出只减引用。产品没有成熟的 CMI 统一撤发/就绪代际，WP3 提交具体适配与并发验证。
3. **失败和重建。** false/timeout 留 sealed 或 draining、保留原对象和端口、可安全重试，绝不补发或重置 resource。Legacy 用新实例与新入口代次，外部晚回只命中旧路由或明确拒绝，Host Runner 不携旧任务进入新图。Target 新 epoch 与从 Checking 建立的资源凭据，原 request/step/attempt/epoch 的晚回不得落到新图，初始化失败路径同样受效果证据约束。撤发避免用当前 `SetSimManager(nullptr)` 充当封口，该方法有重新开放机制。重复/并发 Stop、回调重入及失败后二次建图需负控，所有既有 Legacy 对外结果保留。常驻库与图生命周期分开管理。

## 7. 平台适配

```mermaid
flowchart LR
  C["Target Owners and original Completion"] --> N["Typed production ports"]
  H["Linux host adapters"] -. implement .-> N
  O["Core / OHOS host adapters"] -. implement .-> N
  H --> F["Existing RIL/Provider spies and controlled runner"]
  O --> P["Shared RIL, DataShare, FFRT, Binder, CES, EXT"]
```

| 外部依赖 | Legacy 实际入口 / I/O | Target 生产端口 | Linux 可模拟 | OpenHarmony 适配与未验证风险 |
| --- | --- | --- | --- | --- |
| RIL/HDI | TelRilManager 服务监听和 per-slot radio/SIM command，ObserverHandler / Event 回传，status/serial/结果 | SimRadioPlatformPort、SimEfIoPort、SimPinIoPort、SimMsisdnPlatformPort、恢复凭证、owner dispatch | 原票、已/未发送、早回/晚回、重复回包、设备结束与释放顺序 | 注入 Core 唯一 ITelRilManager，串行/slot/epoch 原路映射。HDI reconnect、未知效果、撤订、通道/硬件静止及域外参与者 HIL |
| DataShare/Provider | TelephonyDataHelper / SimRdbHelper，URI/谓词/列及行，提交、查询和观察 | SimAccountStore、Assignment Role Provider。原操作相关核对 | 固定 Provider 记录值、错误、部分生效、reconcile | 平台助手和数据权限、回读因果、提交与观察顺序、用户切换/数据服务重连，跟随原订阅释放 |
| FFRT | Core worker pool、SIM queue/mutex、PostTask | SimRetrySchedulerPort、SimRadioOwnerDispatchPort、Primary wait/completion | 受控调度、拒绝、延迟、并发、原任务收敛 | 真实 QoS、取消/已投递语义、时间单位、队列边界、线程亲和与回调重入 |
| EventHandler | EventRunner、SIM/RIL/Network handlers、Core async RawParcel callback | 原事件输入/Completion、SimCallbackHostPort、Legacy outputs | 现有 runtime + portable event transport。轨迹及拒绝/排空 | OnStop 时 stop/seal 与 late event 去向、队列/handler 释放，避免取消已接纳的原请求 |
| System Parameter | Get/SetParameter、WatchParameter/RemoveParameterWatcher、容量缓存 | SimAssignmentParameterPort、Host catalog/permissions、watcher bridge 待接 | 参数 spy、失败/未知效果、注销失败注入 | 核键、权限、返回码/回调、读取时点和多编译单元缓存。保留已批准顺序和同键唯一 writer |
| Binder/IPC | SA/Stub parcels、TelephonyPermission、IPCSkeleton、RawParcel callback | SimLegacyIngressPort 等身份/结果翻译，公开入口留 Core | security boundary 固定身份和回调，保留结果与 out | 真实 caller token、事务错误、死亡收敛、异步 caller 传播和跨进程权限 |
| CommonEvent | CES、CoreServiceCommonEventHub、Registry 状态/账户/主卡通知 | SimAssignmentOutputPort、compatibility/events 窄端口 | 验数量、payload、顺序、失败及同槽快照 | 接实际 CES/Registry/Hub、死亡/重连、订阅配对、线程和投递部分失败 |
| Telephony EXT | TELEPHONY_EXT_WRAPPER init/dlopen，SIM、搜网、RIL 共用 | 现有窄宿主端口按厂商能力扩展 | query_vendor_boundary 等已有合成符号/缺失路径 | 启动早于 Manager 就绪、唯一 wrapper/单例、真实闭源载荷与回调寿命，vSIM/三槽/卫星按实际产品 |
| eSIM/vSIM | 条件 EsimManager、RIL APDU、EXT/外仓处理 Profile 或换路 | Profile/Card、Binding、Role/Device 端口按任务准入 | 首批 eSIM off，复用已具备的卡组件测试 | 独立 Feature、协议/授权、外仓契约/资源、失败分段发布、退出与晚回 |
| CoreManagerInner | 真实 in-process 单例，分步持有 RIL/eSIM/Hub，再全量发布。调用和早期部分就绪 | SimServicePublicationPort、Manager Adapter。业务图通过窄端口回出 | 编译真实 CMI、时间线/控制块、重建前释放 | CMI 单实例来自原 API 目标。多 consumer 引用、清理 isInitAllObj_/extra 代次及并发访问需接入确认 |

替身停在外部契约，保留真实生产方向与关联。Target 源及公开接口不引用 Host stub、GoogleTest/Mock、Host thread globals 或 Binder 模拟。Legacy Host 的 `real_runtime.cpp` 不引入整套 SA/Binder 实现，沿用现有准备、受控 runner 与观测。 [平台构建](../../../BUILD.gn) · [Host runtime](../../../services/multisim/test/framework/internal/host/primary/real_runtime.cpp)

## 8. GN 与 ELF

在现有 Host GN 增加仅测试的两项集成配置，建议 `sim_test_replacement_legacy_host`、`sim_test_replacement_target_host`。共同目标编译现行 CoreServiceSim、真实 CMI、Scenario 与其可共用平台闭包，优先由同一 source_set 提供同一 Core 对象。根据实际 provider/header precedence、Feature、异常/RTTI 对齐公共编译参数。最终两 ELF 只换 assembly/provider wiring 和必要外部端口。Legacy 配置复用 Primary 真实 archive，Target 配置依赖 `sim_target_shared_host` 与宿主 Adapter，Host SO 当前仅允许 L2 客户端，WP5 仅将具体 Target L3 label 加入 visibility，不链接 `sim_target_production_host` 或其任何业务对象。 `sim_test_target_host` 继续做源码级回归，`sim_test_target_shared_host` 保持专用 L2。Host 测试替身外置。禁止复制 Target 源清单、重复编入 CMI/EXT/业务。遗留 Core GN/安装和 Legacy 源表沿旧路径。

同次归档 `gn desc` sources/deps --all、`ninja -t commands`、ELF/map、编译对象 hash/命令与源码 hash。核对目标输入中的当前 CoreServiceSim/CMI、空 override、无 G2a、无 backend ifdef，若构建配置必须分别编译则逐项比对源、预处理输出和 feature flags。Target ELF 存在对版本化工厂的 undefined 引用和 `DT_NEEDED`，实际装载 SO 路径与 hash 相符，无第二份 Target 实现。SO SONAME/依赖、导出版本、未定义动态符号及提供者、对象/归档闭包、符号和加载路径与 map 相互核验。保留现有 check_shared_binary.py 对 L2 的紧闭包策略，增加具名 L3 consumer 核查其明确对象白名单及无 Legacy archive/Target 静态入链。host_build_contract.py 同步注册。用断点从相同消费者进 Legacy 或 SO 的 factory/Owner，排除错误同名符号和链接裁剪误判。生产 Core→SIM→公共运行库，反向调用仅虚端口，`-z defs` 与回归门禁覆盖。

原生门禁记录完整产品树、分支/配置、目标 sysroot/toolchain、真实依赖锁与输出。根 `tel_core_service` 当前有 eSIM 条件追加 `sim_legacy_esim_sources`、EXT/vSIM 等条件和既有安装，启用 Cross-DSO CFI、PAC、LTO。独立 `tel_sim_service` 用同一生产清单，隐藏可见性、禁异常/RTTI、CFI/Cross-DSO CFI、PAC、`-z defs`，无显式 LTO flag，实际 LTO 由生成命令核对。核对 C++ stdlib/type layout、虚调用 CFI 元数据及真实匹配生成/销毁。分产品核对 eSIM 开关、vSIM、三槽、EXT、卫星、厂商依赖和容量首次取值，运行 `hb` / GN / Ninja 原生真实目标，验证依赖与安装路径/组件声明及默认镜像差分。SIM 产物安装路径在当前禁装配置下未定义为实测路径。原生绑相同进程、启动与回包、失败及恢复均需 P6.1/P6.2/P7.3 联验。工具链 CFI 辅助符号依版本脚本白名单另核对。 [产品 GN](../../../services/multisim/infrastructure/assembly/exports/BUILD.gn) · [Feature](../../../telephony_core_service.gni) · [版本脚本](../../../services/multisim/infrastructure/assembly/exports/libtel_sim_service.versionscript)

## 9. 测试范围与 Scenario

```mermaid
flowchart TD
  O["Shared input / assertions / approved Oracle"] --> L1["L1: source components, Legacy and Target slices"]
  O --> L2["L2: Target private factory through real SO"]
  O --> L3["L3: same real CoreServiceSim / CMI entry in two builds"]
  O --> L4["L4: OHOS native product and real platforms"]
  L1 --> L3
  L2 --> L3
  L3 --> L4
```

保持 `test.py`、`cases/shared/`、`cases/target/shared/`、`backend_capabilities.json`、CLI/VS Code/LLDB 和现有 Fixture。共同输入、用例 ID/Oracle 与 Golden 原样使用。为 L3 增加真实消费的绑定和可区分的目标/层次结果，旧 Both 支持不自动升级为 L3。挂接相同 Scenario 到 CMI/Core 生产目标与既有观测 seam，保留原 L1/L2 用例内部断言。双卡通过外部事件和真实业务建立，不以测试方直接改写账户/角色代替业务。即便 ELF 使用真实 SO，直接调用私有 EF/Role 仍属于 L2。

| 场景 | Legacy / Target 入口 | L1/L2 证据 | L3 缺口 / 验证能力 | 首批 |
| --- | --- | --- | --- | --- |
| IMS 查询 | CMI→Manager / SO `QueryImsSwitch` | RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource。AF2ImsPreference.LegacyProviderContract。共享双卡 | 真实 CMI 接 Adapter，验证 return/out、Provider 直读与 CD-02 | 首个 |
| 默认 Data | CMI→Manager / 私有 SO 默认 Data | RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract。AF2Data.LiveDualSimSetDefaultDataThroughLegacyEntry。共享 Reconcile 用例 | 默认数据角色、Write、参数与输出一次，原票核对部分效果 | 是 |
| 默认 Voice/SMS | CMI→Manager / 私有 SO 具名角色 | RealSimPrimary.DefaultVoiceProviderAndNotificationContract、DefaultSmsProviderAndNotificationContract。共享双卡 | CMI 跨 SO Provider 写、-1、通知和失败偏序 | 是 |
| Primary | CoreServiceSim→Manager / 私有 SO 角色入口与 Radio 回执 | C0CoreToRealManagerAndController。BDirectRilSuccessCommitsAfterReply。共享双卡 | WP1补两个真实查询及 caller、定向 B 验证 cross-owner 等待与原票。保留 C0 scorecard 与适用 C1 证据 | 是，第二步 |
| ICCID EF 与发现 | Legacy File/Records/Account / SO Observe/Load/Accept | 真实 Legacy 双卡 fixture、AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding、共享双卡 | 首批为启动/用例前置，直接驱动私有边界只计 L2。独立 L3 要真实观察接线 | 前置 |
| 卡态 / GetRealSimCount | CoreServiceSim 或 CMI / 组件投影、兼容查询 | MigrationP21T01.PhysicalCardStateProjection、TargetRealSimCount.ThirdSlotVisibilityFollowsCaller、对应 Both | 暴露真正的 Manager 公开查询和原回调，当前 SO 缺接口 | 后续 |
| Stop/Drain/Rebuild | Legacy Host coordinator / SO Stop 和回包 | ShutdownExtra.CoreEntrySealDrainsAcceptedIpcBeforeLegacyStop、ShutdownContract.HDestroyAndCreateNewGraph、共享晚回和帧保活 | 已接纳的共同入口、失败保留、注销、设备结束、同配置重建 | 是 |

比较每步 return/out（含初值）、账户/卡/角色、Provider 与参数写集合、命令和回包次数/载荷/原票、通知偏序、失败和部分效果。不同实现的内部状态按各自关闭契约验收，原外在结果按共同条件比较。批准差异按原 CD 编号和适用谓词留下负控。意外差异阻塞对应 Scenario，Golden 由指定维护人审查，禁止合并时改断言掩盖。 [后端支持](../../../services/multisim/test/config/backend_capabilities.json) · [双后端指导](../../../services/multisim/test/docs/Backend_Architecture.md) · [测试工程指导](../../SIM_Test_Engineering_Developer_Guide.md)

## 10. 切换影响与开发冻结

| 区域 | 等级与预计变化 | 业务/测试影响及控制 |
| --- | --- | --- |
| account | R0，保留 Account/Binding、Topology/可信数据和字段写者 | 平台 Store 接线在外层。稀疏 ID、Current/Historical Oracle 保留 |
| role_assignment | R0，保留 Assignment 计划、归属与输出语义 | 宿主 caller/错误映射收敛到兼容层，沿用 Provider/Parameter 观测 |
| card | R0，保留 Session/Records/卡事实。新公开查询可能局部 R2 | 复用可信 Card 投影，不以 Binding 或 Host seed 作为卡在位 |
| device | R0，保留 ResourceBarrier/原票。真实设备结束契约错配可触发 R2 | Runtime 与 HDI bridge 的数据模型需在 WP4 验证，HIL 保留 |
| infrastructure/assembly | R1，统一工厂入口、Host ports、发布与关闭 | 共享图集成人定向接线，已有 graph 单测及 L2 保留 |
| infrastructure/compatibility | R1，实现 Manager/事件薄适配与 out 翻译 | 逐方法覆盖。保持 CD 与接口 ABI |
| infrastructure/request | R0，复用原票及 completion。仅窄的产品时间/回调 transport | 不改业务票或把同步返回当结束 |
| CoreService | R1，创建点、发布、失败与 OnStop | 以原生产入口差分，SIM 业务留 Manager |
| 其他生产消费者 | R1，CMI 的撤发、就绪代际。搜网/EXT 按真实能力接线 | NetworkSearch 等接口调用原则复用，接口完整性为产品 gate |
| GN/GNI | R1，依赖、准入、产品安装与 Feature | 单一生产清单，按产品只链接选定实现 |
| SA/IPC | R0/R1，保持 ID/Stub/权限，宿主生命周期接线 | 新增产品联验，原 Native IPC 用例保留 |
| Legacy SIM | R1，逐 WU 退出组装、写、发令、恢复/重试 | G2b/P7.3 前不动。P7.2 建立产品切换及回退证据 |
| 测试 | R1，为原 Scenario 注册 L3，新增装配观察、ELF 与生命周期负控 | 保留原 L1/L2、历史 G2a 和 Oracle |

| 可能造成 R2/R3 的触发条件 | 影响任务/模块 | 最小收口及何时 |
| --- | --- | --- |
| R3：用万能 Manager 或 Host 专用 DTO 替代各 Owner 端口、建第二业务图 | P6.1/P6.2、全业务及 L1/L2 | 规模开发前确认唯一工厂、compat 层归属、同源图准入与 startup ports，WP1/2/5。不能推迟到产品 |
| R3：平台晚回与同步等待混为完成，重建时旧图/新图共享状态 | P6.1-T02、P6.5-T01、Device/Card/Role/Account | WP3/4 冻结发令、准入、回包、设备结束的分离，先用受控证据负向验证。仅 HDI 实物留产品 |
| R3：Primary Core 与 Target 同写偏好键或写失败改变设备分支 | P3.2/Primary、Role、Core、替换 Oracle | WP1 在跨 SO 首用前给 Core 专属具名 ingress，复用同一 Owner plan，分别验证一次写以及写失败原返回与设备效果。若冲突需兼容裁决，不能推迟到原生产品 |
| R3：替换靠假成功、各业务自接宿主或重复消费路径 | P6.3/P6.4、全部回归 | 先做真正 CMI/Primary L3 和依赖门禁。暂缺方法只能在测试明确失败，产品不得启用不完整能力 |
| R2：卡在位/活动态语义、caller 权限或 isUserSet 丢失 | Card/Account/Primary，P2.1、P3.2、P6.3 | WP1/4 在新增跨 SO 前置查询前固定返回/out 与真实证据来源。原生 caller 及厂商分支留产品 |
| R2：多形态产品资源与额外槽、eSIM 分阶段差异 | P5、P6.1/P6.2/P7.1 | WP2 冻结宿主阶段点，逐 Feature 取证。产品特异证据可推迟，不能用 Host 预设假定合格 |
| R2：ABI/CFI 与同一闭包类型工具链不兼容 | P6.2 产品、P6.6 | 先冻结依赖方向、窄操作签名、控制块与常驻。真实 ABI/Cross-DSO CFI 才裁决可装载 |

冻结项为 Owner/写权/依赖方向、Account/Binding 标识、Card Session、Assignment 写集、ResourceBarrier/epoch、原 Request/Completion、Factory/发布/销毁方以及共享 RIL 归 Core。可兼容扩展为具名业务方法、请求类型、窄端口、私有 SO 同版本操作与兼容映射，分别由共享维护人批准。开发人员自主实现任务卡内 PIN2、电话簿、STK、Records、卡文件和运营商资料等 Owner 增量。按 [开发任务卡](../../SIM_Development_Guide.md#business-tasks) 领取并查 JSON 的 permitted_scope、硬前置、现有测试和 writer_units。先定义 Owner/读写/失败/原票，复用既有业务机制和 L1。将需要的装配变更以窄端口提交 P6.1 集成人，向 P6.2 构建维护者提交准入资格，经真实消费矩阵需要时添加具名兼容映射和 L2/L3。Scenario/Oracle 注册由 P7.3 测试维护人负责。修改原外部契约、Writer、共享物理资源资格、依赖反向或新平台带来的不可兼容结果须架构与业务裁决。

WP8 让 PIN2 与 Records（或按当期硬前置就绪的两个独立切片）分别演练，记录各自需要变更的源、测试、准入与共享文件提交时点。不新增业务实现作为本轮交付。硬前置不足时使用只读取证/接口与测试计划演练，正式交接 G13 须有实际增量和验证记录。

## 11. 工作包、正式依赖与实施顺序

下表估算为工程人日，覆盖 Linux 架构增量与验证。包的关系是 Linux 增量的交接条件，涉及正式任务改动须由其许可与硬前置控制。 P6.1 两项关联 WU-01/09，P6.2 关联 WU-09，P6.3-T01 只读无 writer，P6.3-T02 关联 WU-01/06/09，P6.4-T01 关联 WU-06/08/09，P6.4-T02 关联 WU-01/09，P6.5 关联 WU-06/07，P6.6 关联 WU-01。关联仅用于追溯，不授予写权。

| 源任务 | 当前证据状态 / 证据接口 | 硬前置 → 后继。权限及产品 gate |
| --- | --- | --- |
| P6.1-T01 | PRODUCT_GATED，AF2Module + Primary/Count 样板，发布 sequence | 无 → P6.1-T02、P6.2-T01、P6.3-T02、P7.3。assembly 和指定测试，Core/SA/RIL |
| P6.1-T02 | PRODUCT_GATED，既有 Stop 与 AF2Module 样板 | T01 → P6.2-T01、P7.3。assembly 和指定测试，真实销毁 |
| P6.2-T01 | PRODUCT_GATED。A 子阶段 Host SO 已验收，声明与已准入源表 | 两个 P6.1 → P7.3。exports 和指定测试，准入维护按现有 GN 所有权，原生 G2b |
| P6.3-T01 | REUSE_HOST_SAMPLE_PRODUCT_OPEN，T1 源审计/T2 Host 证据，SIM-GET-REAL-COUNT-CALLER-VISIBILITY | 无 → P7.3。仅指定测试，IPC/Feature |
| P6.3-T02 | PRODUCT_GATED，前述 Count、稀疏账户及 Card 差异样板 | P6.1-T01 → P7.3。compatibility/api 和指定测试，IPC/Provider/Feature |
| P6.4-T01 | T1_T2_READY，Watcher、注销及 IPC/Registry 取证 | 无 → P7.3。compatibility/events 和指定测试，Registry/CES/Hub/SA |
| P6.4-T02 | PLANNED，用户/数据重连 | P1.2-T02 → P7.3。compatibility/events 和指定测试，真平台 |
| P6.5-T01 | PLANNED，T1/T2 证据已记（早到原票） | 无 → P7.3。request 和指定测试，真实 FFRT/Binder 回调 |
| P6.6-T01 | PLANNED，稀疏账户/调用者可见样板 | P1.1-T01 → P7.3。infrastructure 和指定测试，原消费者/ABI |
| P7.1 / P7.3 / P7.2 / P7.4 | PRODUCT_GATED，当前仅取证。所有 WU 仍 Legacy | P7.1 与全部 63 个 P1～P6 叶子 → P7.3。P7.1 + P7.3 → P7.2 → P7.4。逐产品确认含 SIM-062、原生联验、授权单写试切、退出与回退 |

```mermaid
flowchart LR
  A["WP1 Manager and real consumer"] --> B["WP2 Factory publication"]
  P["WP4 typed platform bridges"] --> B
  B --> C["WP3 Stop, Drain and rebuild"]
  A --> G["WP5 dual GN and ELF"]
  B --> G
  C --> G
  G --> T["WP6 scenarios and Oracle"]
  T --> R["WP7 cutover review"]
  R --> E["WP8 parallel handoff"]
```

| 工作包 / 估算 | 对应任务、当前基础 | 新增及修改（建议文件/职责） | 硬前置、并行与共享 Owner | 测试、验收及剩余风险 |
| --- | --- | --- | --- | --- |
| WP1 消费与适配，4～6 | P6.3-T02/P6.1-T01，真实 CMI/Core、私有 IMS/Role | compatibility/api 下 Target Manager 的 query/roles 实现与宿主归属，测试 Host-only 未迁移基座。仅真实查询证明后扩私有前置方法 | CMI/Core 编链、现行接口和 L2。可与 WP4 取证并行。WP2 前限只读取证、Host-only 薄层原型和接口提案，正式 P6.3-T02 接线等 P6.1-T01。compat 架构/业务，Factory P6.1，exports P6.2 | IMS bound/unknown/空 Binding return/out，默认角色原始结果，Primary 真卡态、偏好键一次写及写失败未变。用真 Manager/真 SO，阻止未映射调用。产品 caller/CFI 留门禁 |
| WP2 图创建/发布，3～5 | P6.1-T01，现有 factory、HostPorts/sequence | assembly 宿主装配入口及 Publication binding。Host GN 中两个配置接线。收敛未实现的 owned 声明 | WP1 的只读取证和入口/归属提案、WP4 启动及 RIL 模型。P6.1 维护。WP3 可并行设计关闭表 | RIL、SIM、CMI trace、失败矩阵和控制块。eSIM off 测试，产品 eSIM on/SA 待验 |
| WP3 关闭/重建，4～6 | P6.1-T02、P6.5，现有 CoreLegacyHostStop、Module Drain | Host `primary/lifecycle/` 扩展协调入口，复用真实 Stop/Drain。P6.1 按许可补 CMI 发布生命周期方案及代次的独立实现任务 | WP2 可见性/所有权，WP4 停订和回包。P6.1与 Device 维护，WP5 可先准备 | CoreEntrySeal、Drain 失败重试、晚回、双配置重建、共享 RIL 旁路消费者。真设备/SA 生命周期未验 |
| WP4 平台桥，4～7 | P6.1/P6.4/P6.5/P2.2，port 与 existing Stub/Spy | 现有 test framework 中薄 platform bindings，Owner 目录端口按真实消息补齐，产品侧仅形成接口与验证清单 | 可提前做契约与假实现审计，生产变更仍按各任务。P2.2 资源、P6.1 装配、P6.4 events | 原票、拒绝、未知效果和注销失败。B 的 tracked Primary 必须注入有原效果证明的 Store、真实 Host/等待桥，且受控异步回包，单 C0/ObserveOnly 不能关闭 B。真平台偏差单独核验 |
| WP5 双构建，2～4 | P6.2-T01，Host GN、共用 GNI、ELF verifier | 现有 Host BUILD.gn、cases/sources.gni、test.py 注册和产物审计。调整准入对宿主适配的显式处置 | 发布受两个 P6.1 正式前置约束，Linux 准备可在 WP1 之后，完整候选等 WP2/3。P6.2 指定构建维护人 | 同消费对象、Target NEEDED、单导出、无静态重编，加载/断点。原生镜像和 ABI 另验 |
| WP6 替换与差分，3～5 | P6.3/P6.4/P7.3，cases/shared、原 Oracle | 在现有 cases/internal 下加独立 L3 绑定及源表，复用 fixture/输入。backend capabilities 记录层次，按需加批准的 L3 观测 | WP5 ELF、WP1 映射、WP3 安全退出。各 Scenario 可并行，P7.3 测试维护人统一注册 | §9 首批、负控、无未批准差分、针对性 sanitizer。设备/权限另验 |
| WP7 切换影响，2～3 | P6.6/P7.1/P7.3，SIM/WU 台账 | 更新设计证据与 Feature/消费者/写权入口清单，落 R2/R3 验证 | WP6 真实轨迹，前期可分别查产品 Feature 和旁路。架构与对应 Owner | 核 ABI 变化边界、无系统性未解决阻塞、产品准入另开 |
| WP8 开发交接，2～3 | P1～P5 代表任务、G13 | 各自开发证据、现行文档增量与共享接口评审 | WP7 稳定契约。遵各任务硬前置，两个业务可并行 | 两独立增量分别跑 L1、适用 L2/L3，互不要求重写 Owner/Oracle。对应产品业务还需联验 |

所有 WP 禁止改变 AD/CD、生产 WU、公开虚表和默认 Legacy 行为。现阶段没有正式 Core 生产改动授权。后续如涉及 Core/CMI 或跨 task 共享文件，按现有 permitted_scope 由集成人与架构维护人审批增量。WP5 的 Linux 准备不改任务 DAG 和默认产品 GN，WP6 的结果不关闭 P7.3。总计 24～39 人日，未计原生验证和剩余业务全量迁移。

## 12. Linux 集成交接准入

| Gate | 验收对象、执行及应取得证据 | 通过 / 失败条件 | 独立产品缺口 |
| --- | --- | --- | --- |
| G01 真实同入口 | 两 ELF 同 Core/CMI 源与对象，断点及 map | 逐配置击中各真实实现。历史副本/条件分叉/假业务失败 | SA/IPC |
| G02 跨 SO | ELF、实际 loader、工厂与 Owner 断点 | 工厂由真实目标 SO 提供，唯一实现且有业务效果。静态重复失败 | 原生 SO/CFI |
| G03 同图 | GN/源码依赖、初始化 trace | Linux/产品入口共同选择原图 Factory/端口，目标依赖经静态验证，第二业务图失败 | 原生产品适配执行 |
| G04 真实适配 | IMS/角色/Primary 的真实 Manager return/out | 仅实际映射成功，未接路径负控。空实现、回退、重复权限或效果造成差异失败 | 完整接口/Feature |
| G05 启动 | §5 起动/发布与故障注入时轨 | 顺序、同控制块、部分就绪、原 bool，现有 fixture 的提前 CMI 发布不得复用。掩盖失败或提前发布失败 | 实际 SA/eSIM |
| G06 关闭 | §6 渐进封口/Drain、弱引用、并发晚回、同进程重建 | 原请求按各自契约退出，未排空不得释放或重建。老回包污染失败 | 原生 Stop/HIL |
| G07 共享资源 | 双消费者 RIL 生命周期、注销计数、原票前后 | SIM 无权终止宿主 RIL，设备未结束保留路线。双发/提前释放失败 | HDI 设备 |
| G08 依赖隔离 | 源码、GN 依赖闭包和 ELF 符号 | Target 生产不含 Host/GTest/Stub，Core 无反向依赖 | 原生全 Feature 图 |
| G09 差分 | 每个共同 Scenario 返回/out、效果/顺序与 Oracle | 无未经批准差异，Primary 同键只试写一次且参数写失败的原返回及设备效果一致。缺观测或改 Golden 掩盖失败 | 产品组合差分 |
| G10 资产复用 | 原 CLI/测试列表和 Oracle，L3 仅绑定增量 | 原资产独立可跑、标签准确。旧用例缩水或另建框架失败 | 产品测试独立 |
| G11 切换范围 | Region/WU/Feature 与真实消费者反查 | 每个落点及门禁有责任。未计后台/重试/外仓阻塞失败 | 正式切换 |
| G12 返工风险 | 实施后复核 R2/R3 与两个 owner 增量 | 已知系统性阻塞有实证关闭，仍须重写多域才切换失败 | 已隔离的平台验证 |
| G13 并行 | WP8 两独立任务的 commit/源表/测试记录 | 各入口可用、共用文件由指定人合入，依赖仲裁清楚 | 原生业务各自门禁 |
| G14 证据链 | Verify/适用 ASan、TSan，架构/准入/ELF、引用与证据 SHA | 同候选可复放，缺证据或混用构建失败 | 官方打包、设备与外仓 |

产品环境仍独立验收 OpenHarmony SO、ABI/CFI、真实 Binder caller、SA、RIL/HDI、Feature 全矩阵、外仓联验、生产写权及 Legacy 退出。Linux 结论不更新正式 JSON 状态枚举。

## 13. 设计取证和待裁决项

[本轮命令、构建产物及反审](../execution/SIM_Linux_Host_Replacement_Probe_Evidence.md)。Probe 5 当前 **BLOCKED**，具体缺口是可发布的真实 Target Manager 与对应 CMI 方法接线，Primary 还缺 SO 真实在位/活跃查询及内部分支 caller/mode 的映射。WP1→WP5→WP6 按 §9 以相同真实消费入口验证。无需先实现所有公开接口或产品 eSIM。

架构交接决策限于双配置、兼容适配位置、单一 Target Factory 与启动/关闭/证据责任。须由产品架构在对应任务决策的事项有三项。其一是 eSIM on 和各厂商 Feature 的真实就绪顺序及部分初始化失败映射。其二是真实设备结束凭据、旁路 RIL 和无证据状态的恢复归属。其三是原生产用户/系统调用上下文、产品 ABI/CFI 和产品安装链。SIM-062 支持态保持 P7.1 裁决。


### CMI IMS 读取实施进展

两个 Linux 配置现共用 `replacement_cmi` 编译对象。Target 由 Core 侧薄映射进入原 SO
Factory 创建的图，库内组合真实 Account Store adapter 与外部 metadata Provider。
L3 场景复用同一 CMI 调用和读输入，单独记录精确 CD-02 空槽差异。
原 Probe 5 记录保留为设计时的历史证据。完整宿主发布与并发关闭、产品装配及其他
Manager 方法仍按各工作包验收。
[操作入口](../../SIM_Test_Engineering_Developer_Guide.md#linux-ims-replacement) ·
[实施证据](../../../services/multisim/test/docs/evidence/linux_first_real_replacement/README.md)

<a id="cmi-default-role-contract"></a>

### CMI 默认角色契约

审计基线 `57d1ec7b6cb9302c59c1d199af66a7c1f17d3f99`。以下九个签名由
`CoreManagerInner` 原样委托给 `ISimManager` 和 `SimManager`。此处不经过公开
`CoreServiceSim` 的权限、可见槽等校验。CMI 不读初始化就绪位，Manager 缺失是唯一入口检查。

| CMI 方法（均返回 `int32_t`） | Legacy 校验、输出和效果 | Target 对应责任 |
| --- | --- | --- |
| `SetDefaultCellularDataSlotId(int32_t)` | Manager lease → `0 <= slot < slotCount_` → Controller → 写 `persist.telephony.MainCellularDataSlotId` → 更新内存槽 → 缓存槽行存在时广播其原始 simId → HiSysEvent → 账户回调及状态注册表。完成的参数失败被忽略，重复调用重新写及通知。无 Radio/NetworkSearch 请求。 | 私有 Manager 入口保持可信 CMI 校验，Assignment 持有参数请求、写集、映射及发布顺序。参数未知效果按原票核对。 |
| `GetDefaultCellularDataSlotId()` | Read lease → 单槽产品返回 0 → Controller 内存槽。启动参数用字符串 `0` 作默认值，业务 getter 不读 Store。 | Assignment 内存槽，启动经参数 Store 读取。 |
| `GetDefaultCellularDataSimId(int32_t &)` | Read lease → Controller 内存槽（绕过单槽快捷分支）→ 负槽返回 NO_SIM_CARD → 厂商 GetSimId 或当前槽卡、缓存、非空 ICCID → simId 非正返回 FAIL。失败保留 out。 | Account/Binding 提供当前有效身份，保留 out。厂商扩展另需产品输入。 |
| `SetDefaultVoiceSlotId(int32_t)` | Manager lease → `-1 <= slot < slotCount_` → Controller → -1 需非空缓存，写 simId 0。实际槽先查卡存在，再查缓存激活 → helper → Provider `set_card` 写 `sim_id`、`card_type=1`。-1 返回 DATABASE_WRITE_FAIL，其余值进入缓存更新。每次写，只有与 Controller 上次广播身份不同才广播。广播失败返回 PUBLISH_BROADCAST_FAIL，保留 Store、缓存和上次广播身份。成功通知账户。 | 入口在 SO，复用 Assignment 原票 Provider 写及发布。 |
| `SetDefaultSmsSlotId(int32_t)` | 与 Voice 共用校验及失败顺序，Provider `card_type=2`，独立缓存及广播身份。 | 复用 SMS 原票和 SMS 独立写集。 |
| `GetDefaultVoiceSlotId()` | Read lease → 单槽快捷返回 0 → Controller 取首个激活 Voice 槽，无则 -1。 | Assignment 由账户激活及 Voice 偏好投影。 |
| `GetDefaultSmsSlotId()` | Read lease → 单槽快捷返回 0 → Controller 取首个激活 SMS 槽，缺省退回首个激活槽，无则 -1。 | Assignment SMS 有效选择，保留独立回退。 |
| `GetDefaultVoiceSimId(int32_t &)` | Read lease → Controller Voice 槽 → 与 Data 相同的 simId 身份读取。未设置、身份无效时成功且 out 为 -1。 | Voice 有效槽与 Account/Binding 身份查询。 |
| `GetDefaultSmsSimId(int32_t &)` | Read lease → Controller SMS 槽（包括回退）→ 与 Data 相同的 simId 身份读取。缺失时成功且 out 为 -1。 | SMS 有效槽与 Account/Binding 身份查询。 |

Manager 缺失时，三个 slot getter 返回 `TELEPHONY_ERROR`。setter 和三个 simId
getter 返回 `TELEPHONY_ERR_LOCAL_PTR_NULL` 并保留 out。Host 停止准入时沿用已发布
Manager 的拒绝结果，已接纳请求可返回，然后 Drain、撤发和释放。eSIM-off CMI
使用 -1 清除 Voice/SMS 持久偏好，未发现独立用户询问模式。Voice/SMS 读取缓存，
没有逐次 Provider 读取失败分支。连续读取可并发。Legacy Data 的普通字段读取与写入
之间没有同步，同一角色的并发写也没有可据以复制的顺序契约。

**空槽与占位账户架构裁决。** Legacy 占位行的 `simId`、`isVoiceCard` 和 `isMessageCard`
存在未初始化读取。CD-ROLE-01 保持合法空槽 Data 设置和完成的参数错误后的逻辑槽更新。
CD-ROLE-02 规定 Target 只为已确定的账户身份发送 Data 订阅广播，空槽仍执行参数尝试、
行为事件和账户通知。CD-ROLE-03 规定 Voice 与 SMS 采用独立可选偏好，由有资格的
Current Provider Reload 更新真实账户角色。Voice 无默认槽，SMS 回退至首个激活槽。
各自清除语义继续由 Assignment 处理。

双方 Oracle 分别核对 Legacy 的两个无有效身份的事件外层和 Target 的确定性不发布行为。
绑定账户广播、顺序、负载以及其他输出继续严格比较。详细源码、裁决依据及产品消费者限制见
[默认角色兼容裁决](../../../services/multisim/test/docs/Default_Role_Compatibility_Decision.md)。

源码与现有测试入口：

- [原 CMI](../../../frameworks/native/src/core_manager_inner.cpp) ·
  [Manager 接口](../../../interfaces/innerkits/include/i_sim_manager.h) ·
  [Legacy Manager](../../../services/sim/src/sim_manager.cpp) ·
  [Controller](../../../services/sim/src/multi_sim_controller.cpp) ·
  [Provider 写入](../../../services/sim/src/sim_rdb_helper.cpp) ·
  [Monitor](../../../services/sim/src/multi_sim_monitor.cpp)
- [Legacy 独立数据及 Voice/SMS 契约](../../../services/multisim/test/cases/internal/primary_initialization_test.cpp) ·
  [Target 组件既有角色契约](../../../services/multisim/test/cases/target/infrastructure/sim_module_integration_test.cpp) ·
  [Target Assignment Owner](../../../services/multisim/role_assignment/assignment_service.cpp) ·
  [既有权限入口](../../../services/multisim/infrastructure/compatibility/api/legacy_primary_entry.cpp)

### Host 生命周期实施交接

Linux eSIM-off Host 在上层 IMS 样板上形成可复用事务：

```text
backend Factory → initialized Manager/Module
  → CoreServiceSim publication
  → CMI generation publication
  → admission close
  → accepted CMI call drain
  → real Manager/Module StopAcceptingAndDrain
  → conditional CMI/Core revocation
  → graph weak-reference release
  → next same-process generation
```

`SimReplacementHostLifecycle` 只协调真实消费者和控制块，不创建业务事实。
Legacy 仍建立原 `SimManager`，Target 只通过 `CreateSimServiceModule` /
`CreateCoreSimModule` 建立一张图。Host-only
`CoreManagerInnerHostLifecycle` 使用对象+控制块+代次三重条件；撤发前要求入口
已关闭且 IMS 直连调用帧为零，持锁时不执行 Manager 或 Provider 回调。已接纳
调用从 Host 边界进入原 `CoreManagerInner::QueryImsSwitch`，生产 CMI 源码、类布局、
析构和 `OnInit` 均保持 IMS 生命周期修改前的实现。Host 在确认自身 Drain 后才以
原 `OnInit(nullptr, nullptr, nullptr)` 移除 CMI 引用；空 Manager 后仍保留既有全就绪
标志语义。

当前同步保护范围明确限于已迁移 `CoreManagerInner::QueryImsSwitch`。其他未迁移
CMI 直连 Manager 方法、CoreServiceSim 未接入的业务、SA/Binder/NetworkSearch/IMS
Client 和 eSIM-on 不因本状态获得封口验收。Stop 失败时旧图、端口和回包路线保活；
Target 的 EF 证据测试证明相同 SO 原请求先完成，再次 Stop 才能撤发，新 epoch
拒绝旧 ticket。共享 RIL 由 Host 创建并跨 Legacy 图重建，Radio 端口由 Target Host
跨 Module 重建，SIM 不停止这些外部资源。

本轮交接状态为 `MULTISIM_LINUX_HOST_LIFECYCLE_READY`，只覆盖既有 Linux
eSIM-off CMI IMS 消费边界。后续 Data、Voice、SMS、Primary、Card、EF 的 Owner
实现应增加对应私有 SO 操作和 Manager 薄映射，复用同一 Factory 与生命周期，
不重新建立 Host 对象图或 Stop/Drain 状态机。

Host CMI 生产隔离由 `replacement_cmi` 编译原对象并在测试源中调用原
`QueryImsSwitch`；测试专用准入状态不进入 Core CMI 头文件、虚表、类成员或默认
产品链接闭包。架构门禁拒绝 `ForHost`/Registry 生命周期 token 进入
`core_manager_inner.cpp/h`。后续业务方法只需在同一 Host adapter 上增加同类具名
入口，不允许为每个方法新增一套 Registry、代次或 Stop/Drain。
