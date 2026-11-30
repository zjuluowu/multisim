# SIM 多卡 M9 后续实施与测试执行计划

[唯一执行状态](../execution/SIM_Refactor_Execution_History_20261130.md#af2-m9-implementation-ready)记录阶段、源码基线及验收状态。本页定义施工顺序、接口和测试，用于从现有源码继续开发。技术完成口径沿用[主设计 AD-01～AD-04](../architecture/SIM_Target_Architecture_Design_v1.2.md#architecture-ready-decisions)、[兼容决策 CD-01～CD-04](../architecture/AF2_Compatibility_Decisions_Approved_20261126.md#inheritance)、[源码详细设计](../architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#source-tree)和[现行 H01～H10 检查](AF2_M9_Developer_Handoff_Acceptance_Report.md)。Implementation Ready 是架构基础交付中的工程检查点。Architecture Ready、业务特性补充和完整生产替换仍按原条件执行。

## 输入与已验证能力

- `dbc15f72087ffbc3d9a84d09a4d7319215f8ae68` 是两项独立扩展的共同父版本。正式 Host 具备账户发现和重载、角色和元数据、B/C1、PIN、EF ICCID/GID1、MSISDN、局部 Refresh 和跨实例资源核对。该版本的 Target 全量 266/266，专项 ASan/TSan 各 133/133。历史冻结用例双端 24/24，Oracle 差异为零。[正式混合图证据](../../../services/multisim/test/docs/evidence/af2_m9_d04_mixed_graph_20261128/README.md) · [C1 完成与 Owner 收据](../../../services/multisim/test/docs/evidence/af2_m9_d04_c1_completion_receipt_20261128/README.md)
- `1dabd6f1eb2346021cf489ff27b57f03ca411938` 补齐 CD-04 换绑双端证据。共同输入为 41、49、未知 42、物理位置交换、Provider 记录顺序变动和重复独立刷新。Target 保存 Historical，Legacy 原始遗漏按批准差异保留。最终候选仍需回归全部批准契约。[CD-04 原始结果](../../../services/multisim/test/docs/evidence/af2_m9_d00_sparse_rebind_20261128/README.md)
- 独立 UnlockPuk 源码为 `875c9be7a40f3fd38325c6fd683765117417b57e`，证据和差异探针为 `c1914548c654588498628edef19a4c2667430ab3`。Legacy 4/4、Target 3/3 记录了当前行为。其中缺卡和无回包用例分别刻画差异，兼容修复按 WP-02 执行。
- 独立 IMSI 源码为 `c2d3ab9897e53346b77e7667f556c361503961dc`，测试为 `b4cec01b1e384fc3de1dbc716d121ca0ad8da3e8`。恢复后 Target 4/4。首次 Legacy 用例缺 Host 身份环境，安装现有 `PrimaryEnvironment` 后 1/1，修复和证据在 `8a4af0e7be8de20544da3a2afafe47b4b702d8d7`。
- 本轮前移的反审覆盖 R→Owner 投递、A 关闭动作、T 的已证原 Store 重放和只证明列未证明分配 ID。明确了设备结束与业务收据的独立性，未改变正式模块装配、旧生产写权或资源屏障的归属。[反例和专项验证](../../../services/multisim/test/docs/evidence/af2_m9_ir_20261129/README.md)

持久根为 `/mnt/e/sim-m9-recovery-20261128`。已注册的工作树 `puk` 和 `imsi` 分别对应 `work/af2-m9-d05-puk-recovery-20261128` 和 `work/af2-m9-d05-imsi-recovery-20261128`。沿用 `main-legacy`、`main-target`、`imsi-build`、`puk-results`、`imsi-results`、`d06-ir`、`native-runtime`。关联的二进制必须与源码和构建库相符，`--no-build-if-missing` 仅用于已原样验证目标的定点运行。执行前运行 `git diff --check`、`git worktree list`、`git fetch origin main`，保护现有修改、冻结资产和历史证据。当前 main 的后续检查点见唯一执行状态。

持久根中的 `d05-independent-20261129.bundle` 包含两个分支，依赖共同父版本 `dbc15f720`。可用 `git bundle verify` 核验，以仓库已有 worktree 和分支为开发入口。

## 工作包与依赖

| 编号 | 目标 | 依赖及产物 |
| --- | --- | --- |
| WP-01 | 最终候选复核 CD-01～CD-04 | D00 定点已结束。WP-05 完成后与 WP-07 并行，保存各精确用例和错误码 |
| WP-02 | PIN/PUK 兼容补充和独立复验 | 从现有 PUK 分支继续。WP-03、WP-04 可并行 |
| WP-03 | IMSI 兼容补充和独立复验 | 从现有 IMSI 分支继续。WP-02、WP-04 可并行 |
| WP-04 | 正式 B/C1 和 ICCID 共用业务样板 | 测试分支从最新 main 出发，先完成驱动和共用断言，可与独立扩展并行 |
| WP-05 | 合入两个扩展及全图组合复验 | WP-02、WP-03 独立证据先完成。并入 WP-04，形成单一候选 |
| WP-06 | 静态、运行时负控、源码归属与执行审计 | 设计已确定。WP-05 候选后与 WP-07 并行 |
| WP-07 | 最终候选全量、本机构建调试和 sanitizer | WP-05 候选后并行执行各独立输出，汇总前固定被测输入 |
| WP-08 | 状态与预算对账、独立反审输入 | 收齐 WP-01、WP-05～07，再由独立高能力模型核验 |

### WP-02 · PIN/PUK 安全兼容

保留 `SimModule::UnlockPuk(slot, newPin, puk, caller, callback)`，沿用 system app、设置权限、非空回调、槽资格和 PIN 队列。旧接口在任务执行点解析 card application。进入执行后固定原 `SessionRef`，`UnlockPuk` 原票与 `UnlockPin` 独立，但共用局部请求号、`CardCommandTransport`、`ResourceBarrier` 和 `LegacyCompletion`。PUK 设备参数采用 `puk, newPin`，错误密码返回 API 成功和 `UNLOCK_INCORRECT`、剩余次数。完成采用确证的原设备结果，成功在原会话将 LOCKED 变为 NOT_READY，READY 由卡状态输入发出。迟到证据按原票结清设备，不改变当前会话、已交付结果或已确认状态。

1. 在 `card/security/pin_unlock_runtime.h` 将 `ResolvePinRoute` 改为 `std::variant<PinIoRoute, PinRouteFailure>`，`PinRouteFailure` 包含 `NoCard`、`Unavailable`。`NoCard` 只由端口的当前设备/初始化观察给出，与 Legacy `HasSimCardInner` 对该槽的结果一致。Host 用受控端口表示已知空槽和已证拔出。无 Binding、单纯缺少卡应用会话、无路由、端口抛出异常都不足以证明空槽。正常物理 SIM 的 UNKNOWN 由旧 `HasSimCard` 规则处理，不转成 absent。
2. `pin_requests.h`、`legacy_boundary_ports.h` 加入对应 `NoCard`，`LegacyCompletion::CompletePin` 映射至 `TELEPHONY_ERR_NO_SIM_CARD`，无结果字段。不存在合格模块、回调、投递或平台基础能力时沿用原入口或端口的不可用错误。只更新 `PinIoPort` 的真实调用者与 Host 实现，保持其他卡命令接口。
3. 区分设备适配器在调用原 RIL 前确认未交接及实际调用原 RIL 后无回包。后者沿用 `PinIoPort` 既有的原票等待到期证据，Legacy 预算为 20 秒，Host 用受控时钟显式递送 `PinReplyStatus::TimedOut`，对应 `CORE_ERR_SIM_CARD_UPDATE_FAILED`。若设备效果无法确认，同票仍保留设备责任；仅在端口已有未发/未应用且可复用证明时记录其真实结束。设备已回报通用失败仍为 `TELEPHONY_ERR_RIL_CMD_FAIL`。保留原队列边界；等待事实由原 PIN/PUK 设备适配器提供，共用传输只解释原票及效果。当前 Target 探针的 `false` 表示已确证未交接，应保留为架构专项。真实 Legacy 无回包比较改用真正的超时输入。
4. 可选厂商凭据缓存通过 `LegacyPinHostPort` 的窄方法接收原 Session、操作种类和本次成功 PIN。复用原扩展接缝，PIN 传 `PIN_ENABLE` 与输入 PIN，PUK 传 `PIN_ALTER` 与新 PIN。由设备适配器从原卡应用选择原 ICCID，沿用旧可选钩子的输入和调用顺序。仅在同一原会话首次接纳成功准入，锁外调用；失败、晚到、换卡和重复回包均无写入。密码仅随原在途请求传递，首次业务终结后释放，不输出到日志或新增持久存储。Host 用受控 spy 验证调用；厂商扩展产品实测保留为独立门禁。

流程为 `校验/排队 → 读取原路由事实 → 分派缺卡或查当前应用 → 登记原步骤 → 传输领取许可 → 按同票结清物理 → 首次业务资格/状态/可选钩子 → 唯一 Completion`。原设备交接允许同步回包，业务处理仍等公共传输接纳。不得用 slot 重新找回包目标，不引入 PIN 专用请求表、计时表、资源锁或新的安全状态缓存。工作包完成需 P01～P04，独立构建、逻辑 GN 和精确 LLDB。

### WP-03 · IMSI Records 兼容

保留独立分支的 `LoadImsi/RefreshImsi/ReadImsiRecords/AcceptImsiIoEvidence`、`EfField::Imsi`、`CardCommandKind::ReadImsi`。唯一数据 Owner 为 `EfRecordsRuntime` 当前 CardApplication 的 IMSI 字段。使用 `CardApplicationTarget`、原 `SessionRef`、路由版本、`LoadSession` 的 IMSI scope 及成员、原请求下独立 GET RESPONSE/READ BINARY steps。按原卡型选择路径，`0x6F07` 透明 EF 需 9 字节。第一字节表示有效 Mobile Identity 字节数，首位高半字节，低半字节含奇偶及类型，后续低半字节先读，未用半字节为 `F`。严格检查 IMSI 类型、位数、奇偶、十进制数值、填充和输入长度，保留前导零。规范及现有独立测试见分支证据。

`EfRecordsRuntime::AcceptRead` 在当前 IMSI scope 一次消费后，仅有效新值覆盖旧记录。普通设备失败或原始编码失败结束当前加载，同一当前会话的已确认值保留。这对应 Legacy `SimFile::ProcessObtainIMSIDone` 无字符串回包时提前返回。明确观察到的 Legacy 成功空字符串随后触发 DelayGetImsi，属于产品现有 RIL 重读衔接；畸形 raw EF 不能解释为这类字符串成功。显式 IMSI Refresh 使旧值和旧加载失效；换卡后新会话读空，旧回应只能结原租约。单独字段加载不发 ICCID 可信观察，不建 Account/Binding，不将整个 Records 宣告 LOADED。MCC/MNC、IMSI 加载通知和产品查询入口按源能力台账补充。

在 `ef_records_runtime.cpp` 将读失败的清除策略限定为既有 GID1。保留既有 ICCID 成功身份发布和 GID1 语义。已修复的 `RealSimPrimary.ImsiRecordsValueContract` 通过 `PrimaryEnvironment` 为 `SaveCountryCode` 提供平台输入，从真实 `SimFile::ProcessReloadImsi` 请求 `GetImsi`，把原回包送给该 `SimFile`。Legacy 接收 RIL 字符串，Target 驱动原 EF 字节。完成条件为 I01～I04 两端适用断言、单字段无 Store 效果、独立构建和实际 LLDB。

### WP-04 · 正式入口的共用业务样板

冻结 12 个既有场景继续运行原源码和原 Oracle。另新增共同测试体，以普通 C++ 输入和业务断言表达 B 成功、C1 成功和 ICCID 透明读取。Legacy/Target 的端口驱动留各自内部测试目录。一次试验比较业务投影和可观察通知，设备票据、时钟和错误注入保持后端各自的机制断言。新场景所有输入和断言由两端复用，无既有冻结 Oracle 的场景以两端共用断言验收。

- B 从 `RealSimPrimary.BDirectRilSuccessCommitsAfterReply` 和 `AF2Primary.DedicatedSwitchAwaitsOriginalCompletionThroughFormalModule` 的真实入口提取业务读数。C1 使用 `RealSimPrimary.C1ThreePhasesWithStaleCheckResponseRejected` 和 `AF2Primary.FormalThreePhaseUsesTwoNativeMembersAndOriginalWait`。从原选卡方法触发，设备回复前原公共结果未完成、可见角色未变，只有原合资格反馈使结果交付一次。C1 Check、Update/Notify、Complete 逐阶段执行。
- ICCID 新增 `cases/shared/iccid_ef_scenario.h`，从 `SimFile::ProcessReloadIccid` 和真实 `SimFileController` 驱动 Legacy，使用原 `IccToRilMsg::controlHolder`、`IccFromRilMsg` 回两步；Target 用 `SimModule::LoadIccid`、原 EF 票、`ReadIccidRecords`。比较首次空值及 RAW `980000000000000000F1` 的 full `8900000000000000001F`、decimal `8900000000000000001`；Legacy 读 `ObtainIccId` 和 `ObtainDecIccId`。Target 已有发现专项继续独立断言同一 Records 原 ICCID 只建一行和一个 Binding。
- 将新增的确实共用源码的用例和两个 D05 用例登记到 `handoff_inventory.py`，沿用后端自动发现。用 `check_public_api.py` 保护共同断言的依赖。已知 CD-04 差异另外登记，不计入等结果语义。

### WP-05 · 顺序合入和组合图

使用原 main 工作区承载发布，两个 D05 工作树只承载独立实现。先核对各分支的证明和差异，先合 PUK 后合 IMSI。公共修改集中在 `CardCommandKind`、`SimModule.h`、`sim_module_factory.cpp`、测试源与源演进清单。保留两个分支独立原 SHA 及测试，合入阶段按实际父版本重新计算当批演进指纹。若 D05 任一分支需要补改共同架构契约，先回到主线固定契约并从同一新基线复验两支。单纯修正已批准机制的缺陷和业务注册按正常增量合入。

构造真正正式 Host 图，由现有 `PinFixture`、`EfDevice`、`DedicatedPrimaryFixture`、Store、Owner/等待控制和 `ResourceBarrier` 组合。EF/RIL 入参只能是原平台证明、原响应或受控失败。组合测试 M01/M02 使用现有屏障和独立资源，保持各执行方的完成谓词。D05 合入后仍只有原 Transports 和原模块关闭入口。

## 详细测试规格

所有竞态用受控队列、future 或屏障固定交错。断言队列入口、原票和物理效果次数、对原对象的写权限、原终态及关闭收据。适用 Legacy/Target 的用例使用同一输入及业务断言；Target 内部机制保留单列。P01～I04、M01～M02 连同现存 D04 混合图进入适用 ASan 和 TSan。

| 用例 | 输入、步骤和故障注入 | 关键断言及负控 |
| --- | --- | --- |
| P01 双端成功、错 PUK | 无 Account 的锁卡，先错 PUK 且剩余 2，交一次正确 PUK。设备 spy 检查实际 `puk,newPin`，单次同步回包 | API 成功，错码和次数正确。正确后只到 NOT_READY，原 READY 单独观察。密码参数对调或把错密码映射为 RIL 错误，双端共用断言失败 |
| P02 双端错误分类 | 单激活 Host 分别输入确认缺卡、无有效回包至期限，以及当前卡收到通用 RIL 错。Target 增加路由错、预先未交接、缺回调、未授权 | 缺卡 `83886104`、原等待 `84344834`、通用 RIL 失败 `83886107`，失败不序列化结果字段。缺卡零设备调用。归并超时与设备失败会破坏精确码 |
| P03 Target 原会话与物理资源 | A 锁卡 PUK 保留原设备效果，PIN 同卡竞争被原资源阻止，EF 在另一路径可推进。A 换卡和 Stop，交错误 kind、旧 fence、原超时后晚到终止证据 | 新会话不获解锁或事件，原回调最多一次，原复用需结束证明。变异用 slot 决定响应归属或去掉原票类别，旧票被错误接纳 |
| P04 凭据钩子 | Legacy spy 与 Target 业务适配器，成功 PIN、成功 PUK、失败、超时及已换卡的旧成功各一次 | 仅前两项保留原 Session、新 PIN/操作种类，钩子各一次。Host spy 无产品写入。移除首次成功守卫时重复钩子断言失败 |
| I01 双端有效 Records | 初始空值，依次 15/14 位含前导零及受规范支持的短值，沿用分支 `imsi_records_scenario.h` 输入 | 字符串等于共同期望。两个平台各执行其真实路径；Target 零 Store、零账户发现、零 ICCID 发布。错误 BCD 位序/奇偶会失败 |
| I02 Target 无效与上一成功值 | 先获取有效 IMSI。以错误长度、非十六进制、错误类型/填充或非十进制半字节回 GET RESPONSE/READ BINARY；再真实 Refresh | 读取失败不产出新值，已确认值保留到 Refresh。失效后返回空。错误 size 不发 READ BINARY，重复响应拒绝。用 GID1 清除规则替代 IMSI 会失败 |
| I03 Target 局部 Refresh | 卡 A 在途 IMSI 与 ICCID 及卡 B IMSI 使用明确资源，A IMSI Refresh 后先交 B、A ICCID，最后旧 A IMSI，启动新 A IMSI | 邻卡与 ICCID 正常，旧 IMSI 不提交，原租约可按有效证据结束，新轮成功。放宽 LoadScope 会污染或丢失相邻字段 |
| I04 Target 换卡与 Stop | A 的 IMSI READ BINARY 已送，替换 A 应用，新会话读空；Stop 后交旧的有效物理结束回包，再重复 | 旧回包只结原设备，新会话无 IMSI，重复拒绝，最终 Drained。放宽代次会把旧 IMSI 写入新卡 |
| S01/S02 正式双端 B/C1 | 双激活，原选卡接口切 0→1，控制首条 Wait、分阶段反馈和同一原结果。C1 两个协议成员覆盖多端点；过时事件不得推进。 | 对完成前后角色和外部通知执行同一断言。冻结 Oracle 仍为零差异。误将槽数当协议成员会破坏冻结成员及发令数 |
| S03 双端 ICCID | 调正式 EF 入口，注入真实 GET RESPONSE 及原 READ BINARY 原十六进制。Target 附加独立错票/账户发现 | full/decimal 共用断言，仍在受控 Host。改为已解码注入应在生产执行审计检测 |
| M01 Target 新旧图 | 使用 C1、PIN/PUK、A ICCID、A IMSI、B IMSI 和未知 Store 数据。暂停 Owner，Refresh、换卡、Stop，先结原资源后交原 Store 证明 | 只关联原工作，Owner 未消费和未完成 Store 仍阻止 Drained，释放原租约后才允许受证后继。旧 epoch 无法释放新租约、写 IMSI/ICCID 或角色 |
| M02 Target 关闭组合 | 确认卡物理结束但阻塞一次 Owner，模拟已入队却抛异常；以两次 Stop 与队列消费固定次序。再做未入队及 Cancel 异常 | 原回执一次，成功封口或取消不重复，Drained 只在两遍稳定且所有责任已结时返回。删掉二遍或原关闭确认会失败 |

### WP-06 · 运行时负控和产物

在隔离诊断输出使用原测试输入，一次只变异一个生产判断。记录修改文件、精确测试、变异前和恢复后二进制标识、失败断言和退出码。编译失败或无测试匹配不能充当负控。

| 控制 | 最小变异及必须失败的断言 |
| --- | --- |
| N01 | `CardCommandTransport::AcceptEvidence` 弱化原票比较。P03/M01 的错 kind、fence 原票出现错误接纳 |
| N02 | 放宽原卡发送许可或 Radio send permit 的同域资格核对。现有换卡/路由变化用例收到额外真实发令 |
| N03 | 放宽 `WithCurrentApplication` 的代次检查。I04 的新会话读到旧值 |
| N04 | `EfRecordsRuntime::Refresh` 取消非当前字段。I03 同卡 ICCID 不再正常写入 |
| N05 | 跳过 `LoadSession::TryConsumeRead` / Records 当前字段检查。畸形、过时、重复结果错误提交 |
| N06 | 让 C1 资源在 CHECK/UPDATE 中间归还。现存 `AF2Primary.FormalC1RetainsSharedCardResourceAcrossOwnerStageGaps` 提前接纳竞争卡请求 |
| N07 | 将已接纳传输等同结束。P03/M01 过早归还原效果租约 |
| N08 | 抛错时丢掉未消费 Owner 回执。正式 `OriginalRadioDeliverySurvivesUnacknowledgedOwnerPost` 不能完成一次原交付 |
| N09 | 删除 H 稳定的二遍观察。现存 D04 确定性二遍用例或 M02 提前 Drained |
| N10 | `ResourceBarrier::AcceptInitialRecoveryEvidence` 跳过原前驱证明。M01 在冲突责任存在时创建后继 |
| N11 | 将空原 Store 证据解引用恢复，或把缺分配身份当作完整效果。两项本轮 Discovery 专项分别出现断言和无法排空 |

静态跑 `run_architecture.py --with-gn --migration` 和 `check_test_integrity.py`。按新一轮 `compile_commands.json`、GN `desc`、归档 `ar t` 和实际 ELF 核对独立 Legacy/Target 生产归档。八个逻辑 GN 专用 CPP 按现行 manifest 重新分类，保留实际源与路径统计。生产执行审计 `audit_replacement_execution.py` 已有 formal B、C1、EF Refresh、UnlockPin。增加 Target PUK/IMSI slice 与 Legacy ICCID/IMSI 的真实业务方法。使用每个切片独立 LLVM profile，确认正式入口、解码和接纳方法各有调用数。独立审查按证据切片逐项核对。

### WP-07 · 最终候选的执行方式

在仓库根设置依赖与仓外输出。下面三组普通 Host 构建使用同一 build root，原脚本负责增量和加锁。保留 `result.json`、适用逐例 XML/日志、二进制及源码输入摘要。只有所有预期用例实际执行，且状态和退出码一致，才记录通过。

```bash
T=telephony_core_service/services/multisim/test
O=/mnt/e/sim-m9-recovery-20261128
G=/mnt/e/sim-guard-round2-artifacts/deps/source/googletest-b514bdc898e2951020cbdca1304b75f5950d1f59
S=/mnt/e/sim-guard-round2-artifacts/deps/openssl
R="$O/native-runtime"
D=(--gtest-root "$G" --openssl-root "$S" --runtime-root "$R")
B="$O/final-host"
python3 -B "$T/scripts/test.py" all --backend legacy --ci --out "$B" --output "$O/final/legacy" "${D[@]}"
python3 -B "$T/scripts/test.py" all --backend target --out "$B" --output "$O/final/target" "${D[@]}"
python3 -B "$T/scripts/test.py" run --backend both --init-model dual-active-primary0 \
  --compare-with-oracle --out "$B" --output "$O/final/frozen" "${D[@]}"
python3 -B "$T/scripts/run_architecture.py" --with-gn --migration --output "$O/final/architecture"
python3 -B "$T/scripts/check_test_integrity.py"
```

WP-01 根据 `approved_compatibility_contracts.json` 分别运行 Target 各指定组和 Legacy `legacy_host`、`legacy_additional_host`，按每行的 init model 构建精确 `--filter`。CD-03 保留已定 Legacy 源参考，并运行共同号码场景。各已实现样板、D05 的共同用例和专用机制用例也分别跑精确入口。冻结 12 个场景保持预期 24/24 和零 Oracle 差异。

ASan/TSan 各使用独立输出运行，记录确切覆盖、诊断 exit code 和未覆盖路径。基础 GN 参数沿用 `gtest_root`、`production_root`、`host_debug=true`、`host_step_debug=true`，分别添加 `host_asan=true` / `host_tsan=true`，由 `ninja -C … sim_test_target_host` 生成真实生产归档和 ELF。使用 `run_gtest.py --binary …/sim_test_target_host --filter '*' --output …` 的逐进程入口。对 Legacy 也实证可运行 sanitizer 目标；受既有 Host 支撑层限制的实际路径保留具体失败或覆盖空缺。不要把历史的 133/133 写成最终候选 sanitizer 数据。

按 [Host 使用说明](../../../services/multisim/test/docs/Host_Usage.md) 执行独立输出构建、`list`、精确 `run`、`editor --backend both`、生产 CPP 和测试的自动发现、Ninja 增量及归档对象归属。用 `test.py debug --backend target --filter <用例> --breakpoint <生产方法>` 验证 PUK 的 `PinUnlockRuntime::UnlockPuk`、IMSI 的 `EfRecordsRuntime::AcceptRead`，再单步至原请求/Records 接纳。保留输出和退出码，GUI 实际未操作维持 `GUI_NOT_RUN`。

## WP-08 · 状态、缺陷与后续独立反审

1. 固定候选 Git 提交及输入摘要，清点源归档、用途、独立样板和测试分类。运行 `handoff_inventory.py --compile-db … --baseline 9615088e8d006efaca071c61a490e427c6232e60 …`，接入实际两端全量报告、editor 和执行审计。原 62 功能、9 WU、32 子包、八个责任田逐项核销。最终规模按实际实施校准，已核销功能不得重复列预算。冻结输入与历史归档保留原字节。
2. 独立 Agent 从固定候选复核正式装配、协议成员来源、A 锁外原责任、Card 资格、EF scope、已证 Store 和 Owner 关闭以及两次实例的原证据隔离。专门复查两项扩展只需业务代码和注册，兼容错误码/空值无未批准变化。检查实际执行的 production symbol、两端全量、负控失败点、三类证据和历史记录。能构造反例时修复并对同一候选复跑。
3. 将 H01～H10 的 `PASS/FAIL/PARTIAL/BLOCKED/NOT_RUN` 写回执行状态。全部 Host 条件有同一候选证据后，才生成 v2.3 和记录 `AF2_M9_ARCHITECTURE_READY`。产品 Provider、RIL/HDI、Core/SA/IPC、原生 OHOS 构建、eSIM/vSIM、通信共享、厂商 Feature、SO/ABI/CFI 生命周期和 WU-01～09 继续独立取证。正式生产入口和写权仍走 Legacy。

任一工作包失败时先保存实际输入和最小失败。按本页明确的契约修复。若发现不能同时满足的权威契约或新的可观察兼容差异，暂停该局部并提交源码与最小反例，继续其他独立工作。常规编译、测试和接口接线失败直接处理。发布按根及部件 AGENTS 逐文件暂存、验证、提交、常规推送并复核远端；保护原工作区的用户文件。

## 可直接提供给 Copilot 的执行提示词

> 从当前原 main 工作区恢复 OpenHarmony 多 SIM M9。先读 `telephony_core_service/AGENTS.md`、`docs/SIM_Refactor_Execution_State.md` 的 M9 Implementation Ready 段和 `docs/SIM_AF2_M9_Implementation_and_Test_Execution_Plan.md`。文档路径相对 `telephony_core_service/`。核对真实远端 SHA、原工作树和 `/mnt/e/sim-m9-recovery-20261128` 的已有结果。优先复用有效构建和两个已注册 D05 分支。基于原始证据确认 WP-02、WP-03 的现状，并可并行执行 WP-04。照计划中的接口、数据归属、错误码、时序、断言和负控实现确定性修改。完成独立用例与证据后执行 WP-05 合入，再执行 WP-01、WP-06、WP-07。用固定实际候选完成 WP-08 的证据及剩余预算对账，交由独立高能力模型开展最终反审。保持 AD-01～AD-04、CD-01～CD-04、唯一写权和既有共用运行机制。冻结 Oracle、Golden、历史证据和 Legacy 生产路径保持原状。常规失败直接改正并复跑，遇到新的实质性契约矛盾保留最小反例并继续其他工作包。每批核对有效原始输出、执行状态和 Git 文件范围，遵循已有阶段发布授权。以证据记录真实状态，产品和 GUI 未执行按各自状态记录。候选全量及独立验证完毕前保持 `AF2_M9_IN_PROGRESS`。
