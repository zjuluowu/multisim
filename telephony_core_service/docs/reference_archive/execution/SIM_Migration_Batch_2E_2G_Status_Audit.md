# SIM 多卡迁移批次 2E～2G 状态审计

## 基线与判定

2026-12-02 开工时，本地 `main`、`origin/main` 与 `git ls-remote origin refs/heads/main` 同为 `c05e9f84ed8b3c160c43210257b7450229d5f709`，工作区干净。部件约束来自 [AGENTS.md](../../../AGENTS.md)。项目仍为 `AF2_M9_ARCHITECTURE_READY`，WU-01～WU-09 均为 `LEGACY_ACTIVE`。项目里程碑见[执行状态](../../SIM_Refactor_Execution_State.md)，领取状态、执行命令、硬前置和写权以[任务 JSON](../../SIM_Migration_Tasks.json)为准。本报告固定本次审计观察。

下表的审计阶段描述证据达到的范围。PLANNED 指尚未开始正式任务，SOURCE_AUDIT 指已做定向源码核对，BASELINE_CAPTURED 指已固定范围内的 Legacy 行为，HOST_EVIDENCE 指有实际进程和断言记录，ORACLE_VERIFIED 指对应可比场景已有双端及 Oracle 结果，PRODUCT_BLOCKED 指适用的剩余验收依赖产品环境。整卡 COMPLETE 要求全部适用条件满足。台账仍用原有 `status` 领取枚举和 `stage_status.T1…T4`，其中 T3 是实现阶段，Both/Oracle 结果随实际证据记录。一次场景通过只覆盖该场景。本批整卡 COMPLETE 为 0。

<a id="matrix"></a>

## 任务状态矩阵

注册量按本表所引用的 Host 专项 GTest 入口和场景计数。同一 GTest 在两种初始化模型执行仍算一个注册。同一 GTest 被 Both 调用时只另计一个场景。带“样板”的数量只表示可复用邻接覆盖。提案量按现有卡中的独立名字或过滤器去重，已经编译发现的旧提案已转作正式入口。原生测试另列。产品列为本次环境的验收状态。

| 批次 / 任务 | 审计阶段，Legacy 基线 / Target 实现 | 已注册 L / T / Both，未注册提案 | 实际 Legacy / Target / Both | 证据有效性 / 产品 | 缺口、前置与下一步 |
| --- | --- | --- | --- | --- | --- |
| 2E · P1.2-T01 | SOURCE_AUDIT，样板 HOST_EVIDENCE。部分 / 部分 | 2 / 3 / 0，1 | 稀疏刷新和重绑历史通过 / 发现建行、重插去重和旧身份拒绝的样板通过 / NOT_RUN | 样板有效，探测闭环缺失 / BLOCKED | P1.1-T01 和 P2.1-T02 为硬前置。先刻画探测、已知行／新行／占位与可信失效，固定同次 Provider、Binding 和公开投影。 |
| 2E · P1.2-T02 | SOURCE_AUDIT，样板 HOST_EVIDENCE。部分 / 部分 | 3 / 9 / 0，1 | 当前／历史视图、稀疏及重绑 3 个样板 / AF2Reload 9 个样板 / NOT_RUN | 样板有效，产品查询因果缺失 / BLOCKED | 硬前置 P1.1-T01、P2.1-T02、P1.2-T01。先刻画 Legacy 两次读的部分效果，随后用原 LoadAttempt 验证成员、字段、角色以及切用户。 |
| 2E · P1.3-T01 | ORACLE_VERIFIED 限资料样板。部分 / 部分 | 2 / 4 / 1，1 | 历史 2/2 / 历史 4/4 / SIM023 2/2，Oracle PASS | 有效于历史及定向复核范围 / BLOCKED | P1.1-T02 硬前置，P5.2 共享档案/标签输入。复用 CD-01，落实实际占位、未挂槽 eSIM、历史标签入口及角色列边界。 |
| 2E · P1.3-T02 | ORACLE_VERIFIED 限已绑定样板。部分 / 已实现 Host 偏好，产品桥待验 | 1 / 6 / 1，0 | 历史 1/1 / 历史 6/6 / SIM024 2/2，Oracle PASS | 有效于历史及定向复核范围 / BLOCKED | P1.1-T02 硬前置。复用 CD-02 和原票隔离，联验真实 CMI、Binder 调用者及 Provider error、UNKNOWN 和部分效果。 |
| 2E · P1.4-T01 | SOURCE_AUDIT，查询样板 ORACLE_VERIFIED。部分 / 部分 | 1 / 2 / 1，1 | EF 失败后账户回退样板 / 同一回退、三来源读取样板 / 仅 EF 失败回退 2/2，Oracle PASS | 查询样板有效，初始化证据缺失 / BLOCKED | P2.6-T02 硬前置。分开初始化读卡落库与查询回退，测来源冲突、全空、读失败和序列。 |
| 2E · P1.4-T02 | SOURCE_AUDIT，回写样板 HOST_EVIDENCE。部分 / 部分 | 1 / 10 / 1，1 | 失败及账户回退样板，旧槽漂移交错 NOT_RUN / AF2ShowNumber 10 个样板 / 仅同上回退场景 | CD-03 回写样板有效，生产接线及同账户交错验收未闭合 / BLOCKED | P2.6-T02 硬前置。复用 CD-03，补无变化零写、队列拒绝、后继写、重建和真实落库效果。 |
| 2F · P2.1-T01 | BASELINE_CAPTURED → HOST_EVIDENCE。部分 / 部分 | 12 / 3 / 0，2 | 原 8/8 加补充 4 个去重入口 / 原 3/3，补充重复其中 2 例 / NOT_RUN | Legacy 物理卡和 Target 原 Session 样板有效，公开对照缺失 / BLOCKED | T1/T2 无新增硬前置。优先补公开输出可比工程，测 PIN/PUK 成功到设备 READY 的中间截面和同 raw 异型；P6.3-T02/P6.4-T01 接续产品。 |
| 2F · P2.3-T01 | SOURCE_AUDIT。部分 / 未实现指定入口 | 0 / 0 / 0，1，另有 2 个 Target PIN1/PUK1 样板 | NOT_RUN / NOT_RUN / NOT_RUN | 指定操作证据缺失 / BLOCKED | P2.1-T01、P2.2-T01 硬前置。等期间读原生用例，冻结 PIN2/PUK2、改码、PIN/FDN 状态的返回、剩余次数和公开态独立性。 |
| 2F · P2.3-T02 | SOURCE_AUDIT。部分 / 未实现指定入口 | 0 / 0 / 0，1，另有 2 个 Target PIN1/PUK1 样板 | NOT_RUN / NOT_RUN / NOT_RUN | 指定操作证据缺失 / BLOCKED | P2.1-T01、P2.2-T01 硬前置。先固定个性化枚举可达性、认证 AID 和 SIM IO 包装，复用原请求关联和资源。 |
| 2G · P2.1-T02 | HOST_EVIDENCE，D1～D5 受控范围。部分 / 部分 | 7 / 8 / 0，0 | 原 4/4，D3/D4/D5 为 4/4 含两模型 / 原 6/6，D1/D2 新增 2/2 / NOT_RUN | 各专项有效，统一时轨缺失 / BLOCKED | 无新增整卡硬前置。与 P6.4-T01 合成两槽每步快照，先验 D3/D4 在同交错的可观测结果。 |
| 2G · P6.4-T01 | HOST_EVIDENCE 限回调/注销。部分 / 部分 | 4 / 0 / 0，1 | 四个 watcher/observer 用例 / NOT_RUN / NOT_RUN | 单项有效，同轨与原生证据缺失 / BLOCKED | 可与 P2.1-T02 并行准备，联合交付通知偏序、快照及注册后回放。 |
| 2G · P2.2-T01 | HOST_EVIDENCE 限声明资源域。部分 / 部分 | 0 / 6 / 0，1，含 2 个机制样板 | NOT_RUN / 历史 4/4 / NOT_RUN | 机制有效，物理域证据缺失 / BLOCKED | 无新增硬前置。以真实 RIL/HDI 拓扑核对共享域、路由和组准入。 |
| 2G · P2.2-T02 | HOST_EVIDENCE，Primary 超时样板 ORACLE_VERIFIED。部分 / 部分 | 1 / 6 / 1，1，含 2 个机制样板 | 历史 1/1 / 历史 4/4 / Primary 超时 2/2，Oracle PASS | 受控完结机制有效 / BLOCKED | 与 T01 并行取证。真实资源复用验收须引用 T01 真实物理域及 P6.5-T01 等待/回执证据。 |
| 2G · P7.3 | PRODUCT_BLOCKED。组合基线未完成 / 产品未接入 | 0 / 0 / 0，0 | NOT_RUN / NOT_RUN / NOT_RUN | 产品组合证据缺失 / BLOCKED | P7.1 与全部 63 张 P1～P6 叶卡的适用证据。通过后才进入 P7.2 试切与回退。 |

P1.2、P1.4 的旧任务表只有排期，发现、Reload 或号码样板来自此前里程碑。本次推进至取证，四张卡的完整迁移均未开工。P2.3 同样只做本轮取证。P2.1-T01 旧卡的 “T3” 和审计问题里的 “T3 Both/Oracle” 指向不同维度，实际卡态 Both 差分仍为 NOT_RUN。

<a id="evidence"></a>

## 证据有效性

### SHA、源码及构建输入

| 输入 | 核验结论 |
| --- | --- |
| `c2480eb29b18ec8a214096f9ad120f80e2715a4d` | Architecture Ready 固定候选的 Legacy **152/152 + CI Admission PASS**、Target 281/281、Both 24/24 属历史实测，已保留总报告、执行审计和阶段日志。到审计基线跨越上游同步，Legacy Provider 用户上下文、Records/RIL、eSIM、权限、生产与 Host 构建图及测试均变动。历史签收继续成立，当前 HEAD 无全量 Admission 新结论。本轮未重跑。 [固定候选](../../../services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/README.md) |
| `9a9d4f9e2d9cc22e506b87f3d3899aac5fa03633` 和 `6f19852fdb02c9f172e1e9d2e31dfb77a6c6097f` | 前者实际 Legacy CI Admission 155/155，后者实际 Target 282/282、Both 26/26。两者差两个 Legacy 测试源，最终 Admission 已覆盖这两个调整。到本次基线又加入定向 Host 测试和夹具。保留历史全量范围。 [同步报告与原始索引](../../../services/multisim/test/docs/evidence/upstream_sync_20261202/test_results.md) |
| `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9` | 初版 2D 和 2F 第一段实际测试输入。2D 最终轨道的 G、K、Count、Timeout 等也复用了该归档。Legacy 组件、真实 Manager 和 Target Verify 从三套独立进程运行。纯源码比较从该 SHA 到审计基线无生产 C/C++、GN、源表、依赖锁、Backend 配置或 Oracle 文件变化，共有九个测试/夹具源码变更。 |
| `de265c5061c9ec60b19375de00d3c6dc53e7df93` | H/E 报告的 `head`，实际使用 `baf5e8f4c` 冻结 ELF。D1～D5 和 F 新用例的报告亦记此 HEAD，构建输入含当时工作区的新增测试。台账 10 条专项执行记录的 `source_sha256` 与这个提交的 blob 不同，全部与 `1974a6b59` 提交后及现行源码字节相同。以实际源哈希和原始 ELF 对应运行，而非用报告 HEAD 代替输入。 |
| `1974a6b595cccc0a7417647dbc586e36a358cad3` | 上述测试与夹具入库。逐段检查 `response_test.cpp`、`sim_test.cpp`、`state_platform_spy.*`、`sim_protocol_test.h`、`unsupported_state_protocol.cpp`、`internal/{primary_initialization,shutdown}_test.cpp` 和 `target/primary/c0_topology_integration_test.cpp`。Legacy 状态 Spy 增加计数和失败注入，Target Store 样板增加拒绝写计数，另有新用例和头文件。该提交至当前基线只改文档。冻结结果可证明对应历史执行，受影响夹具用当前 GN 定向复核。 |

以 Git 路径比较 `services/sim`、`services/core`、`services/multisim`、`frameworks`、`interfaces`、`utils`、GN/GNI、Host 依赖及测试源。复核 `args.gn`、`compile_commands.json` 和历史编译采集，使用 Linux x86_64、GoogleTest/OpenSSL/FFRT 固定依赖的 Host Verify 组。Legacy `SimStateHandle` 的 Host 翻译单元无 `CORE_SERVICE_SUPPORT_ESIM` 和 `OHOS_BUILD_ENABLE_TELEPHONY_VSIM`。产品宏来自 `telephony_core_service.gni`，须按实际产品配置核验。

### 实际执行与原始记录

- **2D 初次与 2F 第一段。** 独立打开 `/tmp/sim-migration-b2d` 的两份结果及 10 份 XML，`/tmp/sim-migration-b2f1` 的三份结果及 11 份 XML。校验 XML 名、退出码、报告后端和逐例日志。2D 为 Legacy 4/4、Target 6/6；2F 为 Legacy 8/8、Target 3/3。两组无适用 Both。原精确用例、ELF 哈希、构建记录和命令见[批次 2D](SIM_Refactor_Execution_History_20261130.md#batch-2d-p2-1-t02)、[批次 2F](SIM_Refactor_Execution_History_20261130.md#batch-2f1-p2-1-t01)。
- **2D 最终轨道。** 核对归档索引 16 个 `result.json` 及 48 份逐例 XML/日志。索引列出的 46 为筛出的 PASS 例次。原始 dual-active Manager 组 `sim-lmg57py6` 实际有三项，D4 PASS、输出哨兵重复 PASS、物理 UNKNOWN 夹具 FAIL。最终物理 UNKNOWN PASS 来自另一份 single-active 结果 `sim-sxxjq3j4`，初次双活失败仍保存。D1、D2 在 `sim-yyq5rbj3`（Target），D3、D5 在 `sim-88fx6pu6`（Legacy 组件），D4 单活在 `sim-thg495f1`，双活从混合结果逐例读取。 [固定执行索引](SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)
- **P1.3。** H/E 实际执行历史标签、字段/行隔离、换卡、无 Binding IMS、原查询/in-flight/Unknown 回执隔离。两个注册场景为 `SIM023-LEGACY-ACCOUNT-METADATA-DUAL` 与 `SIM024-LEGACY-IMS-PREFERENCE-BOUND`，各为双端 2/2、Oracle PASS，属于常规可比路径。CD-01/02 的批准差异由定向用例及各自行为契约证明。 [CD-01/02 原收据](../../../services/multisim/test/docs/evidence/af2_compatibility_20261126/README.md) · [H/E 精确入口与日志](SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)
- **P1.2 / P1.4 样板。** 从 M9 核对 Discovery、Reload 两视图、稀疏身份实际执行。两端 Reload 共用断言可复用，无对应 CLI Both/Oracle 注册。M7B 的号码 EF 失败后账户回退有独立 Legacy XML 及 `SIM023-LEGACY-SHOW-NUMBER-AFTER-CARD-FAILURE` Oracle，Target 另有原目标和字段版本回写回归。历史较早构建要经上游及夹具变化重新核对，优先复用最新定向结果。 [Reload 证据](../../../services/multisim/test/docs/evidence/af2_m9_foundation_20261126/README.md) · [稀疏重绑](../../../services/multisim/test/docs/evidence/af2_m9_d00_sparse_rebind_20261128/README.md) · [号码原始报告和断点](../../../services/multisim/test/docs/evidence/af2_m7b_20261125/README.md)
- **P2.2 / P6.4。** G 组 7 个 Target，用例涵盖实际组成员、原提交权、共享 PIN/EF、隔离和 Drain。Timeout 两端比较的是 Primary 等待退出，真实硬件完结证据仍缺。Klegacy/Kobs 四个专项有效地覆盖 watcher 停止、晚回、注销及局部初始化，产品远端回调死亡与六类通知顺序待证。所有精确用例与 SHA 在原始索引及台账 `batch_2d_final_evidence` 中。 [G、Timeout、K 轨道](SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)

<a id="replay"></a>

### 本轮定向复核

新建独立 Host Verify 输出，使用 Clang 18.1.3、GN 1000、Ninja 1.11.1、WSL2 6.18.58.1 x86_64。三个所选目标构建成功，Ninja 执行 145 个 CXX 和 3 次链接。对照三处历史 `args.gn`，冻结归档与本轮只差 `production_root` 路径，其他参数一致。执行期仓库生产、测试、GN 和依赖配置与输入 SHA 一致，报告可能记录审计文档工作区差异。

| Evidence 包内运行组 | 目标与范围 | 实测 |
| --- | --- | --- |
| `d-and-f-component`、`d-legacy-baseline` | `sim_test_host`，D3/D5、Legacy 状态/锁因/类型及原拔卡过滤 | Legacy 13/13 |
| `d-f-notice-manager`、`d-manager-dual`、`dual-unknown` | `sim_primary_slot_real_test`，D4 单活/双活、F Manager 查询、回调/注销 | Legacy 11/11。物理 UNKNOWN 的单活、双活本轮均通过。 |
| `legacy-reload` | `sim_primary_slot_real_test`，Current/Historical、稀疏 simId 及重绑 | Legacy 3/3 |
| `target-state-resource`、`d-target-baseline` | `sim_test_target_host`，D1/D2、旧观察、原 Session 和资源夹具 | Target 10/10 |
| `target-account` | `sim_test_target_host`，Discovery 2、Reload 9、ShowNumber 10 | Target 21/21 |
| `metadata-both`、`ims-both`、`number-both` | 三个已注册资料、IMS 及号码回退场景，单独 Legacy 与 Target 进程 | Both 6/6，三个 Oracle PASS，后端间与 Oracle 均零差异 |
| `debug-legacy`、`debug-target` | Legacy `SimStateHandle::ProcessIccCardState`，Target `SessionRegistry::AcceptPinUnlock` | LLDB 两处命中真实源码。Target Verify 在调用者帧显示内联栈，两进程退出码均为 0。 |
| `inventory-legacy`、`inventory-target` | 三个选定目标实际发现 61、65、284 条。核验矩阵中的正式入口与提案。 | 注册发现，执行状态 NOT_RUN。 |
| `integrity` | `check_public_api.py` 在 `cases/response_test.cpp:2` 拒绝 `core_service_errors.h`，第 3 行 `sim_state_type.h` 同样不在允许清单。 | **FAIL**。两个 include 来自 `1974a6b59`，在输入基线已存在。本轮未改测试。 |

总计 64 个定向执行例次，Legacy 单后端 27、Target 单后端 31、Both 两端共 6。按进程核验退出码、XML 中唯一对应的 testcase、零失败/跳过及配套日志。另有 2 次 LLDB 运行。完整性检查失败与所列业务断言结果分别保留。包内 `evidence-index.json` 逐例给出结果/XML/log 位置及 SHA-256，`source-checksums.json` 保留执行输入哈希，`replay.sh` 记录过滤器。执行路径在原始 JSON 中保留，本地提取时按包内相对位置查文件。 [原始复核证据](SIM_Migration_Batch_2E_2G_Host_Evidence.tar.gz)

<a id="account"></a>

## 2E 账户行为与最小后续工作

- **P1.2-T01。** Legacy 的 `MultiSimMonitor::InitData` 以在位、卡文件变化和 loaded 截面触发，禁用 Profile 不初始化。Controller 的 `InitIccId` 先按 ICCID 查 Provider，分重挂和新建，随后现用列表、历史列表、激活、号码和主卡依次处理。空 ICCID、已有 eSIM 行装入非 eSIM 槽、读失败、`emptyiccid` 占位和已匹配行的部分效果各走独立分支。`RefreshData` 对 ABSENT 或已初始化的 UNKNOWN 清卡文件、清该槽旧位置并分别重读，主卡切换中的 UNKNOWN 有较窄的效果。Target `CardObservationRuntime::AcceptIdentity` 接原应用观察，`TopologyService::DiscoverAccount/ContinueDiscovery/FinalizeDiscovery` 匹配持久账户和原 Provider 回执，AccountRegistry 发布身份与视图，BindingIndex 按槽和 Session 单独发布关系。可信撤权只撤原有效关系，硬清理受 P2.1-T02 的公开契约约束。下一步沿现有原票增加同一探测时轨的零行／匹配／冲突／可信缺卡断言，比较查询、匹配、匹配后的 `simId`、Provider 写列、Binding 和公开投影。 [Legacy Controller](../../../services/sim/src/multi_sim_controller.cpp#L235) · [Monitor](../../../services/sim/src/multi_sim_monitor.cpp#L324) · [Target 发现](../../../services/multisim/account/topology_service.cpp#L101)
- **P1.2-T02。** Legacy `GetListFromDataBase/GetAllListFromDataBase` 是两次独立读，成功各自替换且排序，部分失败可保留旧视图并按保护开关重试。`SortCache` 的有槽缺行投影与空结果分支也需分测。稀疏 `simId` 与排序位置分别追踪。Target `PrepareAccountReload/AcceptAccountReload` 检查 view、epoch、attempt、图像位置、成员唯一性和必要字段，`AccountRegistry::AcceptReload` 在提交锁内按视图接纳成员和字段版本，保留待决写保护。角色以独立 `RoleReloadDelivery` 交原 Owner，需单验接受、拒收和重读。最小延伸是用现有 LoadTicket/Store 图像补同一读失败、查询跨用户、乱序、并发写及旧结果零副作用的场景；真实 DataShare 用户与事务因果另验。 [Legacy 两次读取](../../../services/sim/src/multi_sim_controller.cpp#L742) · [Target 接纳](../../../services/multisim/account/topology_service.cpp#L501) · [AccountRegistry](../../../services/multisim/account/account_registry.cpp#L416)
- **P1.3-T01。** Legacy `SetSimLabelIndex` 对 eSIM 历史 simId 的入口与 `SetSimLabelIndexByIccId` 不同。占位的 EqualTo 与清理的 Contains、未挂槽 eSIM 插入的 operatorName、label、活动和角色字段是否保真均待验。Target `topology_metadata.cpp` 已允许已知历史 ICCID 在无 Binding 时写单列，并按 CD-01 拒绝未知 ICCID、Provider 零写。既有字段隔离及兼容样本可直接复用。后续在 Account 保持资料写权，依 P5.2 提供 Profile/Port 事实，核对 CMI 调用者及真实标签键前后缀。 [旧标签和 eSIM](../../../services/sim/src/multi_sim_controller.cpp#L550) · [占位入口](../../../services/sim/src/multi_sim_controller.cpp#L2191) · [Target 资料](../../../services/multisim/account/topology_metadata.cpp)
- **P1.3-T02。** Legacy 从 Current 槽复制 ICCID 后执行原 Provider 查询/更新。空槽内空 ICCID 可能被旧路径使用，读失败/空值沿用 UNKNOWN。Target 已冻结原账户和 Binding，查询换卡后仍交付原调用结果，更新仅在原绑定和资格仍成立时接纳版本。CD-02 无 Binding 时保存 `-1`、查询 `(-1,-1)`、Provider 零调用。真实权限、调用方容错及原写票未知效果仍要确认，IMS Preference 与 IMS 服务状态各自验收。 [Legacy IMS](../../../services/sim/src/multi_sim_controller.cpp#L1902) · [针对性取证](SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)
- **P1.4-T01。** `InitShowNumber` 的真实初始化只读卡文件 MSISDN，空值不落库，失败不阻断之后的主卡步骤。公开 `GetShowNumber` 顺序为卡缓存 → 账户显示 → IMPU，单独 `GetSimTelephoneNumber` 直接走 IMPU 并可能回写。Target `ShowNumberQuery::ReadAtLegacyExecutionPoint` 实现查询的三来源顺序和可控 Host 端口，当前未接完整 InitData 的时序。还须测两来源都非空、初始化空值是否保留已有字段、错误与 out，以及 Legacy 忽略 IMPU 服务返回而 Target 传 Host port 的 `legacyResult` 是否造成公开差异。最小实现位置应在 Account 的初始化消费点，输入复用 P2.6-T02 的 MSISDN LoadToken。 [旧初始化](../../../services/sim/src/multi_sim_controller.cpp#L722) · [旧回退](../../../services/sim/src/multi_sim_controller.cpp#L1731) · [Target Query](../../../services/multisim/account/number/show_number_query.cpp)
- **P1.4-T02。** Legacy `GetShowNumber/GetSimTelephoneNumber` 的任务捕获槽和号码，`SetShowNumberToDB` 执行时取账户 ID，先写 Provider，再更新槽缓存，最后可能在历史下标处返回越界。显式设置先写原卡 MSISDN，失败不写 Provider。由源码可推出延迟重解槽与晚写风险，旧版换卡写错交错仍 NOT_RUN。Target 在兼容任务执行点固定 Binding、Session、identityRevision 与双视图号码版本，独立回写在原资格下调用 `WriteNumber`，旧绑定/同 Binding 旧字段版本被拒绝；超时和结清沿用原请求。测试已覆盖部分 Provider 效果及拒绝旧结果，后续用一条交错验 P2.6-T02 的旧 MSISDN 加载、同账户较新写及 Provider 回执的可见顺序，另验 slot-based IMPU 读的返回资格。套用 CD-03，按原字段和 receipt 扩证。 [Legacy 落库](../../../services/sim/src/multi_sim_controller.cpp#L1785) · [Target 目标与版本](../../../services/multisim/account/topology_metadata.cpp#L75) · [已批准 CD-01～03](../architecture/AF2_Compatibility_Decisions_Approved_20261126.md)

<a id="security"></a>

## 2F 公开卡态与安全调用链

| 任务 | 当前源证据与边界 | 下一次验证条件 |
| --- | --- | --- |
| P2.1-T01 | 真实 `CoreServiceSim::{HasSimCard,GetSimState,GetCardType}` → `SimManager` → `SimStateManager` / `SimStateHandle`。无卡时布尔与类型保留规则、状态与 raw ICC 输出、Core 初始值及异步返回分别刻画。物理 UNKNOWN 可仍有卡，`HasSimCard` 的 eSIM 判断经 CMI/Controller/Helper，而 `ProcessNewSimStatus` 的 eSIM 是 Handle 自身参数＋ATR路径。公开卡型与应用类别、形态、锁因是不同字段。raw ICC 由内部 CMI 的 `GetSimIccStatus` 单独读。Target `CardObservationRuntime` + `SessionRegistry` 记录原 Slot/Application/Generation 和 Unknown/Locked/NotReady，`HasVerifiedCard` 可早于身份和 Binding。当前缺对外 public state/type/reason 适配。 | 冻结同输入两端的返回、out、Registry 和 Observer 载荷。先利用 Host 物理卡和哨兵，再用原生 eSIM 能力＋ATR 配对。重点把成功 PIN1/PUK1 后 `NOT_READY`、原 raw ICC 和 Registry reason 仍留，以及独立设备 READY 放进同一时轨。 |
| P2.3-T01 | `CoreServiceStub::OnUnlockPin2/OnUnlockPuk2/OnAlterPin2/OnGetLockState/OnSetLockState` → CoreService → CoreServiceSim 准入、权限、槽及异步回调 → SimManager 在位校验 → SimStateManager 等待及结果映射 → SimStateHandle → TelRilManager/TelRilSim → HDI。PIN2/PUK2/AlterPin2 使用普通等待，成功只映射结果和剩余次数；PIN1/PUK1 成功在原公开态 LOCKED 时转 NOT_READY。SetLockState 限 PIN/FDN、ON/OFF，PIN 和 FDN facility 不同；GetLockState 无效类型设 LOCK_ERROR，等待超时返回 LOAD_FAILED，并与设备命令失败区分。Target transport 仅有 PIN1/PUK1 样板，缺 PIN2/PUK2、改码和锁状态入口。 | 先查原生 `sim_gtest`、`raw_parcel_core_service_gtest`、`tel_ril_gtest` 的 mock/设备边界，复用已有生产 Handle/Manager Fixture 刻画无账户但有应用、错码/剩余次数、超时、FDN、并发/迟到与公开状态零变更。按原 Session 关联收据，批准后从已有 `CardCommandTransport` 扩一个最小窄能力。 |
| P2.3-T02 | `OnUnlockSimLock/OnSimAuthentication/OnGetSimIO` → CoreService/Sim/Manager → StateManager/Handle → TelRilManager → `TelRilSim` 的 IRil 请求 → `TelRilCallback` / `TelRilSim::*Response` → 原事件 `GetUnlockSimLockResult/GetSimAuthenticationResult/GetSimIOResult`。个性化锁返回口分 wrapper、结果和剩余次数。认证按公开卡型选择 AID。SIM IO 先检查在位和最小长度，再拆 P1/P2/P3、fileId、command、path 和余下数据。认证及 IO 等待后复制 SW1/SW2/response 并返回原投递码，Stub 写出输出字段，Proxy 按实际游标核对。Target 无三路接口，也不能直接用内部 EF 原票替代公开 SIM IO。 | 先固定角色/权限、空/异常/晚回和输出哨兵，逐项比 wrapper、SW 和载荷；原生产品补 AID、命令发令和实际设备响应。个性化 PN/PU/PP 的六种 raw 在 `SimLockStateEscape` 有分支，但日志映射表只列 0–3 和 UNKNOWN，`ProcessIccCardState` 查找后未判 `end()`；先确认 HDI 枚举、诊断宏及路径可达性并最小复现，缺结果时不把源码分支记为通过。 |

关键定位：[Core SIM](../../../services/core/src/core_service_sim.cpp#L880) · [Stub](../../../services/core/src/core_service_stub.cpp#L1656) · [StateManager](../../../services/sim/src/sim_state_manager.cpp#L317) · [StateHandle](../../../services/sim/src/sim_state_handle.cpp#L404) · [TelRilSim](../../../services/tel_ril/src/tel_ril_sim.cpp#L470) · [TelRilCallback](../../../services/tel_ril/src/tel_ril_callback.cpp#L576) · [状态日志映射](../../../utils/common/include/enum_convert.h#L350) · [Target 已编进传输的命令集](../../../services/multisim/card/runtime/card_command_transport.h#L19)。

生产断点按已有脚本用 `debug --backend legacy --target sim_test_host --filter SimAdvancedTest.RawLockChangesAndRepeatedObservations --breakpoint OHOS::Telephony::SimStateHandle::ProcessIccCardState`。真实 Manager 查询还可从 `sim_primary_slot_real_test` 断在 `SimManager::GetSimState`；Target 使用 `SessionRegistry::AcceptPinUnlock` 或 `CardObservationRuntime::AcceptApplication`。待注册安全用例沿同一机制选 `SimStateManager::UnlockPin2`、`SimStateHandle::GetUnlockSimLockResult`、`GetSimAuthenticationResult`、`GetSimIOResult`，原生再断 Stub/Proxy 和 TelRil，当前无这些指定 Host 用例的断点命中证据。

<a id="combination"></a>

## 2G 两槽组合、通知与发布门禁

### 两槽时轨

| 已取得的受控截面 | 组合缺口与验收 |
| --- | --- |
| D1 检查同 ICCID g2 和不同 ICCID g2 两支。旧 g1 重放及更大序号晚到后，双槽 Binding 三字段、来源和 Session 保持，相关身份、两视图、字段版本及 Store 写数均无变化。 | 两槽分别作为事件发生槽并交叉投递插、拔、换卡、状态变化。同一时钟记录两槽公开 Has/State/ICC/Type、原 ICCID 与可信来源、Card Session、Binding 版本、Current/Historical、Provider 效果、角色、loaded 与六类通知。反向验证每一步邻槽不变的字段。 |
| D2 当前可信失效只撤对应 Binding 与来源，保留当前/历史记录；旧/重复失效无新增，g3 正常接纳。 | 与账户侧删除/转历史区分，验证原 Session 的失效不能破坏新 Binding；真实有效清理只作用于对应账户和位置，邻槽记录、角色和版本不变。 |
| D3 Legacy 纯 StateManager：软件 ABSENT 不推进设备水位，等待的旧 READY 可恢复，Registry 2→3、状态 Observer 1→2、类型 Observer 1→2、全局 CommonEvent 3→4。更晚设备 ABSENT 先到后旧 READY 被拒。 | 复用 D3 的同序列和 D4 的真实 Manager/Monitor Fixture，补软件 ABSENT→清理／失败→晚 READY 的单次交错。现阶段两边输出不可直接设为等效，旧公开效果的改变按 D2D-01 裁决。 |
| D4 Legacy 单活及双活：Provider 写失败且两次查询失败时可留下旧位置，同时公开态已 ABSENT、账户通知仍尝试一次；成功时两视图位置 -1，历史标签留存。D5 真 ABSENT 重复正常零增量，Registry IPC 失败后重复仅 Registry 重试。 | 观察卡文件与账户 loaded 消费、Provider 写列、Current/Historical 读、公开事件、失效和 Registry 重连的偏序。D2D-02 的部分效果与产品映射原因需真实对照。 |

### 通知次数、负载、偏序

下列源码顺序以调用或入队时刻为准。Observer 实际消费、Binder/CES 传递及跨槽先后需在同一时轨另外取样。Legacy 按 raw 状态、映射类型、是否重试和订阅时的快照决定增量。状态相同并不足以判断通知次数。

| 输出 | Legacy 当前契约与已有覆盖 | 2G 待补 |
| --- | --- | --- |
| Registry | status 变化后 `UpdateSimState(slot,type,externalState,reason)`。PIN→PUK 同为 LOCKED 仍更新 reason。D5 重复时的 IPC 连接失败仅重试 Registry，Monitor 另有服务重连重发。 | 核每次尝试与交付的 slot/type/state/reason 及调用时快照。补真实故障/重连与两槽隔离。 |
| 通用状态 Observer | 状态分派及 ABSENT 处理之后入队 `RADIO_SIM_STATE_CHANGE`，正常发生在 Registry 调用前。D3/D5 与 F 已有计数。 | 捕捉入队/消费、槽 routing、当时卡态和清理是否完成。 |
| 公共 SIM 状态事件 | `SimStateEscape/SimLockStateEscape` 内发布，早于通用状态 Observer；动作、状态 code、空 data，非 ordered、sticky。Host D3 使用全局计数。 | 保留发布次数、payload 和 correlation，避免从全局计数推导某一槽归属。真实 CES/Hub 交付另验。 |
| ICCID_LOADED | raw 状态改变分支中且 ICCID 非空时，在通用状态 Observer 后入队；注册时可从现存 ICCID 回放。Kobs 仅验证注销/清理。 | 有／无 ICCID、重复状态／注册、晚到及槽载荷，和 Registry/Account 清理在同一图观测。 |
| CARD_TYPE_CHANGE | `CardTypeEscape` 先于状态分派，比较转换后的 CardType，使用槽所属 Observer 对象且通知调用无显式槽实参。F 已证同 raw READY 的卡型独立增量。 | 分开计 raw type 改变但映射同类、同 raw state 换类型、邻槽回放和调用瞬时状态。 |
| READY / LOCKED / SIMLOCK | READY、PIN/PUK LOCKED 各有专用 Observer，入队早于公共状态事件，注册时存在条件性的 READY/LOCKED 回放。SIMLOCK 有独立分支。 | 补专用挂起、回放、普通状态变化、晚到的计数与原时快照；SIMLOCK 受 2F 可达性核验。 |
| 账户回调 | Monitor 在锁下复制名单，在锁外调用，随后 `UpdateIccAccount`；快照复制后注销无法撤回该份调用。 | 真 Binder 死亡、并发注册和重连、清理失败和 loaded 先后。Target `legacy_completion` 的专项端口按已有 Owner 消费，不以单端口模拟整条链。 |

[Legacy 状态及事件](../../../services/sim/src/sim_state_handle.cpp#L404) · [Observer 注册](../../../services/sim/src/sim_state_handle.cpp#L1060) · [Monitor 通知](../../../services/sim/src/multi_sim_monitor.cpp#L794) · [Target 兼容输出](../../../services/multisim/infrastructure/compatibility/events/legacy_completion.cpp) · [D2D-01～07 及原观测](SIM_Refactor_Execution_History_20261130.md#batch-2d-final-closure)。

### 产品门禁

| 门禁 | Host 已有或可继续的验证 | 产品验收输入与当前判定 |
| --- | --- | --- |
| RIL/HDI | 受控序列、原 Session/route、声明物理域、资源竞争、Quarantine、Drain。 | BLOCKED。实际双栈/四端点硬件域、物理路由、HDI 请求和结束、热插、恢复及真实资源可复用凭据。 |
| Provider/DataShare | 有行/无行、原票、版本交错、模拟多视图/失败/回写。 | BLOCKED。真实用户、权限、事务/部分写、切用户、重连恢复、查询因果及标签/号码实际持久化。 |
| Registry/CES/Hub/Observer | 真实业务调用打到 Spy，能够记录尝试、载荷及按槽快照。 | BLOCKED。服务实际接收、进程死亡、重连重发、跨队列偏序及产品订阅者的可观察结果。 |
| SA/IPC 与宿主生命周期 | Core 直连、可控排队/回调、Stop/Drain。 | BLOCKED。真实 Caller、Stub/Proxy Parcel、FFRT 时间单位与队列、死亡和复建。 |
| HIL 与两槽设备 | 双槽 Fixture 以及单活/双活初始化、可控晚回。 | BLOCKED。真实双 pSIM、适用 pSIM+eSIM/MEP、交叉换卡与独立消费、共享资源的热拔及产品接入。 |
| eSIM/vSIM 与外仓 | 可预备 ATR/状态投影输入和接口核对。 | BLOCKED。真实 eUICC/ATR、eSIM/vSIM 能力、Profile/Port、MEP/TSTS、厂商/66250/通信共享协议及设备退出收据。 |
| 多配置、SO/ABI/CFI | Host GN 依赖、源表、编译单元和测试链接可查。 | BLOCKED。按 P7.1 产品宏矩阵执行原生 hb/GN、导出符号/ABI/CFI、生成物、启停与装卸。 |

本机 `/mnt/e/OpenHarmony` 只有部分独立子仓目录，未发现可用的完整产品树、`hb` 或 `hdc` 命令。本轮产品实测均 NOT_RUN，环境判定 BLOCKED。适用 P7.3 产品门禁汇合业主收据之后，再办理 P7.2/P7.4。正式生产写入、执行和重试的唯一权属仍由各 WU 记录。

<a id="dependencies"></a>

## 依赖与下一轮验收

图为本批及所需祖先节点的硬前置。所有 63 张 P1～P6 叶卡都直接汇入 P7.3，图中将其余 46 张合并为一个节点。台账 67 个节点、182 条直接硬边保持原样。

```mermaid
flowchart LR
    A["P1.1-T01"] --> E1["P1.2-T01"]
    M["P2.1-T02"] --> E1
    A --> E2["P1.2-T02"]
    M --> E2
    E1 --> E2
    B["P1.1-T02"] --> H1["P1.3-T01"]
    B --> H2["P1.3-T02"]
    S["P2.1-T01"] --> K1["P2.3-T01"]
    S --> K2["P2.3-T02"]
    R["P2.2-T01"] --> K1
    R --> K2
    S --> EF["P2.5-T01"]
    R --> EF
    EF --> LOAD["P2.6-T02"]
    LOAD --> N1["P1.4-T01"]
    LOAD --> N2["P1.4-T02"]
    ALL["其余 46 张 P1～P6 叶卡"] --> P73["P7.3"]
    A & M & E1 & E2 & B & H1 & H2 --> P73
    S & K1 & K2 & R & EF & LOAD & N1 & N2 --> P73
    END["P2.2-T02"] --> P73
    NOTIFY["P6.4-T01"] --> P73
    P71["P7.1"] --> P73
    P71 --> P72["P7.2"]
    P73 --> P72
    P72 --> P74["P7.4"]
```

| 先后 / 优先级 | 可直接执行的工作与完成条件 |
| --- | --- |
| **第一优先 P2.1-T01** | 先固定 Host 可复现的公开状态／raw ICC／锁因／类型和返回/out，再补同一输入的公开输出接纳路径和差分。先收物理卡和 PIN/PUK 前中后两个观察点，eSIM/ATR 和真实 IPC 待产品。先处理下列测试头文件完整性缺口。该任务直接解锁 P2.3 和 EF/Records 链，改变对外状态的风险高，已有真实 Legacy Fixture 和 Target Session 机制可用，增量集中于公开输出与 Oracle。 |
| **并行 P2.1-T02 + P6.4-T01** | 分别准备两槽快照和通知采集，合并一条 D3+D4 同轨 Probe。重放 g1→g2、另一槽交错、可信当代失效、重复状态/Registry 重试，记录事件及当时全量双槽快照。未获新裁决的 D2D-01/02 保留分端观察；有可比契约的分支登记 Oracle。 |
| **并行 P2.2-T01/T02、Account 与安全前期取证** | Device 分别核实实际拓扑/路由和结束责任，真实复用证据依赖 T01 确认的物理域。Account 可先做 P1.1-T01/T02 缺口及 P1.2/P1.4 的 Legacy 窄取证；P2.3 两卡可并行读旧包装和测试入口，优先列 PIN2/FDN 和个性化枚举验证。 |
| **实施必须等待** | P1.2 先等 P1.1-T01 和 P2.1-T02 可交付的失效契约，再先 T01 后 T02。P1.3 继承样板，等 P1.1-T02 的资料写兼容边界再联产品。P2.3 等 P2.1-T01 与 P2.2-T01 的可用公开状态/资源契约。P1.4 等 P2.6-T02 的 MSISDN 加载与原票，并复用 CD-03。 |
| **产品阻塞及暂缓** | 双槽真机、全通知产品链、真实 Provider/RIL、eSIM/vSIM、ABI/CFI 和 P7.3 等产品矩阵。暂缓 P1.4 两卡完整迁移、eSIM 库存产品桥、新写权切换，以及基于旧定点结果启动整套测试新建设。历史 Admission、P1.3 现有断言、CD-01～03 和 D1～D5 已覆盖输入继续复用。 |

软依赖和共享修改按证据维护。P2.1-T02 与 P6.4-T01 无互相硬边，复用同一个事件记录与快照定义；P6.3-T02 承接真实公开 IPC。P2.2-T02 与 P6.5-T01 共享等待/结束结论，和 T01 可并行取证。P1.3-T01/P5.2 共用 Profile 与标签事实，P1.4 两卡共享 Query、Number 和 Card Records，P2.3 两卡共享 CardCommandKind/原票，避免并行修改同一接纳入口。按 `shared_file_ownership` 由 P2.1-T02 维护 SessionRegistry、P2.2-T02 维护 ResourceBarrier/Runtime、P2.3-T02 维护卡请求票、P6.1-T01 维护 SimModule 装配。共同 Scenario/Oracle 和源表分别由 P7.3 与 P6.2-T01 指定维护人归并。Legacy 状态专项集中在 `response_test.cpp`／`state_platform_spy.*`，账户及 Session 样板集中在 `c0_topology_integration_test.cpp`，先对齐修改点再各自作业。

### 需复核或裁决的最小变更

| 事项与承接 | 后续可执行动作 |
| --- | --- |
| P2.1-T01/T02 · 测试完整性 | 复用现有专用协议夹具，保留状态、回包和次数断言。将需要原始生产枚举/返回码的四个高级用例归入既有内部状态测试边界，或由现有 StateProtocol 返回对应稳定的测试观察类型。按最小改动选择，先确认源表自动发现范围。验收包括 `test.py integrity`、D3/D5 与 F 定向复跑，不放宽公开头文件规则。 |
| P2.1-T02 / P6.4-T01 · D2D-01、D2D-02 | 在旧真实 Manager/Monitor 路径加一次受控早晚回包与清理失败合流。保留旧公开结果和 Target 新 Binding 的原位隔离证据。若映射水位或清理回滚要改公开行为，提交两端结果和可达条件给行为负责人。 |
| P2.2-T01/T02 · D2D-07 | `ResourceRadioRuntime` 先 Acquire 再登记 group。分配异常时的 InFlight 回收仍是 SOURCE_AUDIT。用原组注册/租约 Fixture 最小触发未发令失败，确认无遗留及 Stop 可结清，再判断是否需要调整原租约回收。 |
| P2.1-T01 / P2.3-T02 · 个性化 raw | 先对照 `icc_state.h`、`enum_convert.h`、HDI 入口及日志编译设置，验证原枚举是否进入状态处理。若确认缺项可达，最小修复为覆盖实际已支持的值或安全处理日志查找，并单独审查对外锁因和事件。 |
| P1.4 · 号码回写 / P1.2 · Provider 原票 | 使用现有版本保护和 LoadTicket，构造同一账户连续写、跨用户重读和旧结果。先保留现有 Legacy 与 CD-03 结果，再根据失败断言修订目标接纳或产品适配。 |
