# P2.1-T01 T4 独立审查

2026-12-03。入场时本地 `main`、`origin/main` 与远端实际分支均为 `c800f864ee98d88dd09659b843fd014624575a1e`，工作区干净。审查生产实现 `7c8c840c2068157b6e20538096af38e9daa6d798` 及随附测试和证据，T4 实测使用入场基线。Linux x86_64 WSL2 6.18.58.1，Clang 18.1.3，GN 1000，Ninja 1.11.1，Python 3.12.3。任务状态以 [任务 JSON](../../../../../../docs/SIM_Migration_Tasks.json) 为准。

| 审查对象 | 结论 | 依据 |
| --- | --- | --- |
| Card 组件架构与实现 | **BLOCKED** | Card Owner、依赖与写权边界通过。发现 1 复现后继会话被旧解锁状态污染。 |
| 组件级 Host 行为 | **BLOCKED** | 单个共享 Scenario 两端 2/2、18 步匹配。发现 1 的同 raw 换卡反例有 3 项失败。 |
| Both/Oracle 真实性 | **BLOCKED** | Legacy 冻结来源及保留字段可核实。当前差分少了首步之后的邻槽观测，见 发现 2。 |
| 公开 API 兼容 | **NOT_RUN** | 复跑了 Legacy Manager/Core 对照，Target 四项查询的真实公开入口尚待接入和差分。 |
| 产品验证 | **NOT_RUN** | 原生预检 BLOCKED，当前没有可运行的 OHOS 原生 ELF 和 HDC/设备。 |
| 后续任务阶段准入 | **按能力** | 单会话投影和输出意图可作 T1/T2 样板。换卡同 raw 的当前态须复审，实施遵循既有硬前置。见下表。 |

[原交付说明](README.md) · [原始证据包](host-evidence.tar.gz) · [T4 命令、原始报告与反例](t4-evidence.tar.gz)

## R1 · 架构职责与状态所有权

- `SessionRegistry` 在 Card Owner 内保存每个 `SlotId` 的物理投影和每个 `(slot, applicationKey)` 的会话。物理快照绑定来源 Session 和槽内序号。已有应用锁字段供命令完成使用，物理锁因供投影使用。未增加第二套管理对象、Account 依赖、公开入口或写权。发现 1 发生在同一 Owner 内部的投影和应用锁同步。 [状态与布局](../../../../card/state/session_registry.h#L28) · [Target Host 源表](../../../../../../sim_target_sources.gni#L20)
- 已接纳的物理 UNKNOWN 可以在位，ABSENT 才是可信缺卡。没有观察时返回空快照。raw、公开态、类型、锁因分别返回，PIN/PUK 成功可令公开态进入 NOT_READY 并保留 raw/锁因。物理在位判定不读 Account Binding。 [接纳及查询](../../../../card/state/session_registry.cpp#L85) · [解锁状态](../../../../card/state/session_registry.cpp#L150)

## R2 · 生命周期与会话隔离

| 反例或负控 | 实测及判断 |
| --- | --- |
| 初始无 Session 的可信 ABSENT，随后有 Session 时再送无来源 ABSENT | 接纳初始观察。当前应用存续期间拒绝无来源缺卡。当前物理来源可提交 ABSENT，撤销该来源后仍保留已验证的缺卡事实。 |
| g1 撤销、g2 发布，g1 回包迟到，g2 重用序号 | 旧在位快照隐藏，旧 Session 即使携带更高序号也被拒，已用序号拒绝。水位按槽保留。 |
| g1 解锁后换 g2，g2 首次观察仍为相同 raw | **失败。** 新类型与锁因来源正确，公开态和应用锁继承了 g1 的 NOT_READY。见 发现 1。 |
| 同一槽两个当前应用 | 应用会话可以共存。物理槽只有一份投影。当前物理来源仍存续时拒绝另一应用覆盖，其来源失效后可接受另一应用的新观察。P2.1-T02 核实实际绑定、选源及交接条件。 |
| 双槽隔离 | 独立探针验证首槽 ABSENT 后邻槽仍 pending，也验证 g2 换卡期间邻槽的 PUK 和卡型保持。 |
| Stop、Drain 与重建 | 现有 Host 正式图的 EF 旧票、资源责任和重建用例通过。组件探针用新 epoch 重建，两个槽均为空且拒绝旧 epoch 有源观察。已排空对象持有的 Registry 随对象销毁，无物理态接线供本轮动态穿过 Drain。P2.1-T02 接线须经既有串行域和宿主准入，尤其无 Session 的 ABSENT 由入口验证 epoch 及来源。 |

[Card runtime 撤销顺序](../../../../card/runtime/card_observation_runtime.cpp#L13) · [实例与 epoch](../../../../infrastructure/assembly/sim_module_factory.cpp#L26) · [Stop/Drain](../../../../infrastructure/assembly/sim_module_factory.cpp#L620) · [原对象图重建用例](../../../cases/target/primary/c0_topology_integration_test.cpp#L3817)

### 发现 1 · 换卡后首次同 raw PIN 继承旧解锁状态

- **位置。** `InvalidateForVerifiedReplacement` 只移除 `sessions_` 条目，`ReadPhysicalCard` 隐藏来源失效的在位快照。下一条有效观测仍用旧快照的 raw 决定是否保留公开态，并用该公开态写入新 Session 的应用锁。 [失效](../../../../card/state/session_registry.cpp#L190) · [查询](../../../../card/state/session_registry.cpp#L134) · [状态接纳](../../../../card/state/session_registry.cpp#L120)
- **最小反例。** g1 观察 PIN/USIM → g1 成功解锁、进入 NOT_READY → 撤销 g1 并发布已验证的 g2 → g2 首报 PIN/SIM。旧快照在撤销时已隐藏，g2 的观察序号递增且被接纳。实测 g2 是 raw PIN、锁因 PIN、卡型 SIM，公开态与应用锁却为 NOT_READY。接着 `AcceptPinUnlock(g2)` 返回有值的 `false`。独立探针编译链接真实 `session_registry.cpp`，退出 1，三项失败。 [原始反例源码与日志](t4-evidence.tar.gz)
- **影响。** g2 在自己的解锁结果到来前已经显示为 NOT_READY。按现有命令完成逻辑，已确认的解锁仍可返回成功，状态变更和成功凭据发布分支却会被跳过。该问题来自组件现有接口，复现无需公开接线。 [PIN 结果处理](../../../../card/security/pin_unlock_runtime.cpp#L65)
- **修复标准及责任。** 由 **P2.1-T01 Card Owner** 修复并补同 raw PIN/PUK 换代回归。新 Session 的首条可信锁定观测须建立本代 LOCKED，只有本代的成功结果能切换为 NOT_READY，同代重复 raw 仍须保留合法中间态。继续拒绝旧来源和重用序号，邻槽保持隔离。保留槽内水位，独立核对跨代同 raw 的输出去重。Legacy 在 ICCID 变化时推进 epoch，公开状态变换仍按槽 raw 去重。修复应用状态隔离时，公开输出语义应由实测 Legacy 和既有兼容决策确定。当前 18 步及其既有 Oracle 必须继续通过。 [Legacy 状态和换卡条件](../../../../../sim/src/sim_state_handle.cpp#L404) · [Legacy 解锁流程](../../../../../sim/src/sim_state_manager.cpp#L199)

## R3 · Legacy 契约分层复核

| 层 | 已观察的行为 | 验收边界 |
| --- | --- | --- |
| Card 内部状态 | 物理 UNKNOWN 和 ABSENT 不同，READY 与 LOCKED 可区分。PIN→PUK raw 2→3、公开仍 LOCKED、锁因不同。同会话成功解锁先到 NOT_READY，重复相同 raw 保留中间态，后续设备 READY 才完成转换。同 raw 改类型独立更新，旧源晚回与邻槽保持在已跑时轨中成立。 | 跨代同 raw 受 发现 1 阻塞。eSIM UNKNOWN、个性化 raw 和其他卡形态需各自取证。 |
| 输出意图与载荷 | Both 比较状态次数、最后一次状态/类型/锁因载荷，以及独立卡型变化次数。PIN→PUK 即使公开态相同仍有 raw 触发的状态意图。同 raw 卡型变化仅置类型变化标志。Legacy 同时独立断言 State Observer 次数与 Registry 相等。 | Target 捕获生产返回值，类型变化标志可与读到的卡型一起使用。类型事件的真实载荷、发布顺序、READY/LOCKED 专用 Observer、ICCID_LOADED、Registry 重发、CES 等由接线和产品验证覆盖。 |
| Manager/Core API | Legacy 实测物理 UNKNOWN 的真实四项 getter、无可用槽的返回及 out 哨兵、Core 封口对在途入口的处理。 | Target 公开差分 NOT_RUN。尤其无卡的 bool 保留、State/ICC 默认、卡型错误及 out 保留、Core 入队码和回调码须分别验证。 |
| 产品 IPC 和真实通知 | 原生预检缺少可运行材料。 | 原生 Binder/Parcel、权限、第三槽、eSIM/ATR、真实 RIL/HDI、Registry/Observer/CES、vSIM/MEP/TSTS、原生配置/ABI/CFI 均保持开放。 |

[Legacy StateManager/Handle 与返回矩阵](README.md#四个查询的分层契约) · [Legacy Manager 哨兵和物理 UNKNOWN 用例](../../../cases/internal/shutdown_test.cpp#L507) · [Legacy 特定状态通知](../../../../../sim/src/sim_state_handle.cpp#L923)

## R4 · Both 与 Oracle

- 冻结报告与 Oracle 登记的 SHA-256 `40d6f0a93b76e7fd70d59bbc45d2392143d3e52f1c9a71e50aa13fe658261e33` 完全一致。原始 GTest XML 与两份 JSON 的 18 步完全一致，运行结束于 2026-12-02 15:51:55 UTC，早于 Target 实现提交。1,307 项源摘要中 1,304 项与 `e1ba02f75` 基线匹配，包括当时未扩展的 Target Registry 和全部 Legacy 生产输入。另 3 项均为状态测试的工作区文件。归档有这些文件的摘要和原始测量，无完整临时补丁供逐字节回放。 [原始归档](host-evidence.tar.gz) · [独立校验脚本与输出](t4-evidence.tar.gz)
- 共享驱动规定相同槽位、状态/类型变化、PIN/PUK 完成、挂起 READY、换入新卡并释放旧回包。Legacy 端走真实 StateManager/Handle 与受控 RIL，换卡由 ICCID/请求关联体现。Target 端发布新 Session 并调用真实 Registry，旧结果继续带 g1。两端适配器调用边界不同，保持该场景的业务动作一致。Target 在本层直接提供已确认的 PIN/PUK 完成，无设备命令判定或公开通知。输出适配直接读生产字段，没有重算 raw、状态、卡型或锁因以消除差异。 [共享驱动](../../../cases/shared/physical_card_state_scenario.h#L31) · [Legacy 用例](../../../cases/response_test.cpp#L355) · [Target 用例](../../../cases/target/migration/p2_1_t01_test.cpp#L24)
- 当前对比器使用整个 `trace` 做相等比较。全部 18 步都有动作和结果，后续两槽的九列完整，首步邻槽为空。修改第 18 步的单端结果会使端间和 Oracle 均失败，同时修改双端结果时 Oracle 仍失败。发现 1 不在共享序列中，现有换卡步是 READY→PIN。 [对比器](../../../scripts/compare_backends.py#L198) · [冻结投影](../../../cases/data/physical_card_state_contract.json)

### 发现 2 · 冻结时轨的首步邻槽没有进入当前差分

- **位置及证据。** 冻结报告每步两槽各十列。Oracle 生成时逐行去除状态 Observer 列，并将第 1 步的槽 1 记录替换为 `[]`，其余字段逐项一致。已观察槽的 Observer 次数仍由 Legacy GTest 断言等于 Registry 次数，冻结的两列在全部行也相等。首步之后未观察的槽不会调用 `read(slot)`，两端的启动断言发生在首步之前。 [共享驱动](../../../cases/shared/physical_card_state_scenario.h#L53) · [Oracle 首行](../../../cases/data/physical_card_state_contract.json#L8) · [Legacy Observer 断言](../../../cases/response_test.cpp#L410)
- **最小反例及影响。** 槽 0 接纳 ABSENT 后，冻结记录仍检查槽 1 状态 UNKNOWN、raw -1、类型 Unknown，Registry 和两类 Observer 次数均为 0。当前共享比较对该时点得到固定空行，即使其邻槽快照偏离也看不到。独立探针确认当前实现的邻槽依然 pending。该遗漏影响已有冻结时轨的双槽隔离覆盖，暂不签收 R4 完整性。 [冻结差异及独立探针](t4-evidence.tar.gz)
- **修复标准及责任。** **P2.1-T01 专项测试维护人** 恢复首步后的实际邻槽取样。可断言 Legacy 的原始 pending 默认值与零副作用，同时检查 Target 仍返回无观察且无输出意图，再按两端实测规范化 pending。保留已观察槽的独立 Observer 断言和现有 18 步预期。原始 Oracle 与命令产物继续存档，任何调整须说明字段来源并验证负控。

## R5 · 测试工程与门禁

- `response_test.cpp` 去掉的两个内部头由公开测试协议中的 raw 固定编号和实际成功码 0 代替。原四个专项的检查及其目标保持。完整性检查规则未改，原失败日志和修复后的 9 例保留。GN 将 Legacy 用例编入 `sim_test_host` 的状态协议源表，Target 用例编入 `sim_test_target_host`，两端链接各自的真实生产代码。原归档 LLDB 命中 `SimStateHandle::ProcessIccCardState` 和 `SessionRegistry::ObservePhysicalCard`，本轮构建及运行再次验证真实入口。 [用例源表](../../../cases/sources.gni#L3) · [Host 目标](../../../framework/internal/host/BUILD.gn#L36) · [Legacy 生产源表](../../../framework/component_sources.gni#L7)
- 校验原归档 776 个条目 SHA-256、结果明细、单例 XML、退出码和日志。62/62、285/285、Both 2/2、ASan/TSan 各 3/3 均成立，证据属于原交付 SHA。两份 sanitizer ELF 当前可用且逐字节匹配原归档哈希，本轮各复跑原 3 例通过。覆盖范围为已注册 Scenario 和原会话命令两例。 [原始归档](host-evidence.tar.gz) · [独立核验输出](t4-evidence.tar.gz)

| 本轮执行 | 结果 |
| --- | --- |
| Both，固定 Scenario | **PASS**，2/2，18 步，端间与现有 Oracle 都是零差异 |
| Legacy 状态专项 `SimAdvancedTest.*` | **PASS**，10/10，含原 9 例及新增 1 例 |
| Legacy Manager/Core 对照 | **PASS**，3/3，覆盖真实查询及封口 |
| Target PIN、Drain、重建定向 | **PASS**，4/4 |
| ASan、TSan 定向 | **PASS**，各 3/3 |
| 独立 `SessionRegistry` 探针 | **FAIL**，发现 1 三项失败，其他断言通过 |
| integrity、technical、架构/迁移、GN 头/依赖和构建 | **PASS** |
| 原生产品预检 | **BLOCKED**，产品业务 **NOT_RUN** |
| JSON、任务 DAG 与文档一致性、`git diff --check` | **PASS** |

适用工程门禁均已执行。部件 AGENTS.md 要求按影响执行构建和测试，本轮审查提交与此前 Legacy 用例变更的完整性复验均有定向证据。历史 Legacy Admission 与两项全目标回归保留原 SHA 和范围。 [部件约束](../../../../../../AGENTS.md) · [交付检查](../../../../../../docs/SIM_Development_Guide.md#delivery-checks) · [本轮原始记录](t4-evidence.tar.gz)

## R6 · 基于具体能力的阶段准入

可复用单会话物理在位、raw/公开态独立读取、SIM/USIM 投影、PIN/PUK 锁因和成功后中间态、重复序号与旧 Session 拒绝、稳定相邻槽快照、组件输出意图。这些能力可用作 T1/T2 证据和 Host 夹具。依赖换卡后实时卡态或发布的消费方须等 发现 1 修复及复审。以下建议保留任务 JSON 的 `status`、`depends_on`、整卡断言及产品门禁。表中可开展的子范围限于既有授权和不依赖待闭合能力的工作。正式 T3 仍按原任务条件领取。

| 任务 | 可开展的 T1/T2 及安全子范围 | 须等待的既有条件和产品证据 |
| --- | --- | --- |
| P2.1-T02 | 复用序号、原 Session 和双槽样板。同 P6.4-T01 组合 D3+D4，刻画软件 ABSENT、设备晚回、原位清理、来源/应用交接。可构造受控可信输入及撤销负控，独立验证映射关联。 | T3 保留双槽时轨及映射证据前置。接入物理态前复核 发现 1，真实 RIL/HDI 发起关联、映射重查、异常和跨 epoch 隔离须产品取证。 |
| P2.3-T01 | 可做 Legacy 的 PIN2/PUK2、改码、PIN/FDN、剩余次数、错误顺序和无账户 T1/T2。用原 Session 与 PIN1 样板设计乱序和公开态零变化负控。 | 实施等 P2.1-T01、P2.2-T01。真实安全命令、后继应用锁、通知和设备结果结合产品验证。 |
| P2.3-T02 | 可刻画个性化 raw 可达性/锁因及日志分支、认证 AID、SIM IO 包装独立返回和 sw1/sw2。可写 Legacy 断言和纯载荷测试。 | 实施等 P2.1-T01、P2.2-T01。真实 RIL 回包、个性化可达性与必要的兼容裁决独立记录，不扩大当前 Card 支持枚举。 |
| P2.5-T01 | 可刻画已知卡型和 AID 的 EF 路径、GET RESPONSE/READ BINARY 顺序、长度和状态字。可用固定输入准备路径和解码用例。 | 实施等 P2.1-T01、P2.2-T01。正式路径须用当前应用路由及真实 EF/AID/回包，物理在位不能推出命令可发。 |
| P2.5-T02 | 可刻画记录号边界、阶段失败、停止和晚回，准备按原操作交付的 Legacy/Host 负控。 | 实施等 P2.1-T01、P2.2-T01、P2.5-T01。使用原命令关联，并实测读写状态字、设备结束和停止。 |
| P4.3-T01 | 可刻画 Envelope、Terminal Response、Call Setup 及 EXT 分支。用已有 Card 状态区分在位和就绪，准备槽位、参数、返回与设备顺序的用例。 | 实施等 P2.1-T01。真实 STK/EXT 命令、设备目标、权限和失败路径需产品联验。 |
| P4.3-T02 | 可刻画主动事件、SessionEnd、订阅注销及晚回。以现有会话代次和邻槽样板验证事件关联及已注销时的抑制。 | 实施等 P2.1-T01。真实 STK/EXT 发布、换卡、会话结束和原通知交付需产品联验。 |
| P6.3-T02 | 可取证真实 Legacy Manager/Core 四项返回和 out、权限及 Stub/Proxy/ANI/EXT 的契约。可准备纯返回/out 适配和受控调用测试。 | 保持 P6.1-T01 硬前置。Card 公开适配需要 发现 1 复审及可信观察来源。真实 Binder/Parcel、权限、产品入口和外仓需实际环境。 |
| P6.4-T01 | 可与 P2.1-T02 共建双槽时轨。可用独立时序夹具核对六类意图的次数、载荷、偏序、快照和 watcher 取消/死亡，不写 Card 状态。 | 接线前核对实际来源及 发现 1 的换代输出语义。真实 Registry/Observer/CES/Hub/SA、死亡和重连待产品环境。 |

下一轮优先 **P2.1-T01 的 发现 1 修复、同 raw 换卡专项回归和 发现 2 断言恢复**，然后复审此组件。可信观察由 P2.1-T02 接续，公开返回/out 由 P6.3-T02 接续，通知交付由 P6.4-T01 接续。生命周期接线沿用 P6.1-T02 的停止/重建责任，真实产品矩阵继续在既有产品环境及 P7.1/P7.3 门禁下验证。
