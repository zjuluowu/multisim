# SIM 多卡迁移本轮变化报告

## 批次 1 基线

| 引用 | 实际核实 |
|---|---|
| 原分析及本批源码基线 | `7e4b665bea670307cc7f2d709302cc86cc9a7519`。本地提交对象存在，为当前 HEAD 的祖先。 |
| 本地 HEAD 与跟踪引用 | `main` 的 HEAD 和 `refs/remotes/origin/main` 均为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`。 |
| 远端 `main` | `git ls-remote --exit-code origin refs/heads/main` 返回 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`。 |
| 工作区 | 根目录为 `/home/luowu/workspace/multisim`。开工时暂存、未暂存和未跟踪列表均为空。按完整文件名查找（含未跟踪和忽略路径），三份成果各找到一份，均位于 `telephony_core_service/docs/reference_archive/tasks/`。 |

读取了适用的组件 `AGENTS.md`、开发与测试入口、执行状态、现行 v2.3 计划、M9 最终台账和 CD-01～CD-04。复核了 M9 证据索引及上游同步执行摘要。原分析 SHA 至 HEAD 的 Git 差异只新增这三份成果，开发入口、计划、测试索引、证据和源码引用继续使用原分析 SHA。各历史结果使用相应执行 SHA、后端及环境，JSON 增补了环境索引。批次 1 的文档修改列在此次未暂存差异中。

## 批次 1 修订与校验

| 项目 | 修订与复查 |
|---|---|
| 任务和映射 | M9 与 v2.3 对账为 32 个父包、63 个 P1～P6 叶子、4 个 P7 产品门禁、62 个 SIM 和 9 个 WU。67 张卡通过双向映射和父子校验。按任务职责标注 51 个业务叶子和 12 个横切叶子，分别关联 49 和 24 项 SIM，合计为 61 项不同 SIM 的规划关联。SIM-062 只有 P7 门禁关联，启用状态待核。P7.2～P7.4 的全量 SIM 汇总用于产品门禁。所有 WU 均为 `LEGACY_ACTIVE`。 |
| 依赖与执行 | 67 张卡的硬前置目标、无自依赖、无环、最长路径深度、反向后继和 Wave 表复核通过。移除五张卡中的 47 条跨 Wave 候选配对，两张 Mermaid 领域图改用可回查的叶子边。共享接口冻结和串行维护仍由原负责人协调。P7.3 候选证据先进入 P7.2，后者保留获准试切、实际写权回归和回退证据，完成后进入 P7.4。 |
| 引用 | 修好 8 个失效的组内片段链接，改指固定设计文档的原锚点。补上 P1.1-T01 的 `SortAllCache` 定义。37 个 Target C++ 单元的 GN 源表行和所属 `source_set` 已对账，22 个尚缺明确 SIM 文件关联。原分析的 33 个行为片段与 29 个推断保留原状态，逐方法与逐分支验证仍开放。 |
| 测试和证据 | 逐项核对精确测试的源文件、显式源表、后端和命令，Both 按 `backend_capabilities.json`，任务引用的 7 个 CLI Both 场景均能由 `compare_backends.load_oracle` 读取现有期望。四张账户卡把历史 Reload 共用断言改为 Legacy、Target 精确用例分别执行。61 个提案的 183 处发现、运行、调试命令移入注册后入口。同步记录的 `resume/final-records-focus` 在仓内只提供两例汇总，三个引用保留原执行 SHA 并标明粒度。对应逐项 PASS 追溯到 `qualified/final-admission` 的实际执行 SHA。 |
| 提示词与领取 | 268 个 T1～T4 入口均校验任务、阶段、Owner、SHA、硬前置、许可范围、断言及完整 Legacy 锚点。T1 只读取证，T2 经任务许可只改测试，T3 按实际证据和门禁进入实现，T4 独立复审。产品操作需独立授权，P1.1-T03 的正式取证和测试等候 P1.1-T02。 |

审计脚本及记录位于 `/tmp/sim-migration-b1/`。从根目录执行 `python3 -B /tmp/sim-migration-b1/audit.py /tmp/sim-migration-b1/before` 检查开工快照，发现见 `before.log`。原 JSON 无重复键，编号、硬前置和 WU 双向结构通过。修订后以 `python3 -B /tmp/sim-migration-b1/audit.py` 复跑，`after.log` 中结构问题为 0，继续列出 SIM-062 产品取证项。`git diff --check` 通过。最终暂存为空，分支和 HEAD 同开工，工作区差异只有这三个文件。

## 领取演练

| 任务 | 领取与源码 | 实际验证及完成条件 |
|---|---|---|
| [P1.1-T01](SIM_Multisim_Migration_Development_Guide.md#p1.1-t01) | Wave 1，`T1_T2_READY`，复用 M9 Account、Store、Binding、CD-04。沿 Core Stub、CoreServiceSim、SimManager 至 Controller 核对 `GetSlotId` 调用点，并静态检查 `GetSimId`、`GetTargetSimId` 的本地分支。Target 许可文件为卡片列出的 Account 文件及精确测试文件。Account 维护人协调与 P1.1-T02 的重叠，装配、源表、共同注册分别找 P6.1-T01、P6.2-T01、P7.3 指定维护人。 | Legacy 与 Target 各发现一例。现有测试为近邻证据，精确新提案 `MigrationP11T01.PreservesCharacterizedBehavior` 注册后可运行。验收须区分活动槽、Current 与 Historical、负槽错误、输出初值及 Provider 边界，按 T3/T4 记录实际后端和产品缺项。 |
| [P2.4-T01](SIM_Multisim_Migration_Development_Guide.md#p2.4-t01) | Wave 1，`T1_T2_READY`，复用 M9 共用机制。静态确认 `SIMUtils::Cphs7bitConvertToString` 调用字符解码以及 `SimFile` 的两处消费者。Card 范围为 `card/records/codec/` 与拟新增测试。源表交 P6.2-T01 指定维护人，共同 Scenario 交 P7.3 指定维护人，Records 消费联验交 P2.6-T04。 | Legacy 发现一例 CPHS。Target `MigrationP24T01.PreservesCharacterizedBehavior` 实现并注册后可运行。验收包括首个 FF、扩展与连续 ESC、奇数半字节，保留字节级断言与适用平台核验。 |

已用指导中的 Python 命令读取两张卡的全部 8 段提示词。从仓库根目录执行了如下发现命令。三次均退出 0，报告状态均为 `NOT_RUN`。报告头记录发现操作的 HEAD，环境为 Linux x86_64 / WSL2 6.18.58.1，使用现有 `.host-out` ELF 并禁用增量构建。发现 3 例，运行 0 例，已有 ELF 的构建 SHA 待另行确认。另执行了 `test.py list --help`、`test.py device --help` 和 `run_architecture.py --help` 验证 CLI 入口。

```sh
TEST=telephony_core_service/services/multisim/test
OUT=/tmp/sim-migration-b1
python3 -B "$TEST/scripts/test.py" list --backend legacy --target sim_primary_slot_real_test \
  --filter RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind \
  --no-incremental-build --out "$PWD/.host-out" --output "$OUT/discover-account-legacy"
python3 -B "$TEST/scripts/test.py" list --backend target --target sim_test_target_host \
  --filter AF2Reload.SparseAccountsRebindToTheObservedApplications \
  --no-incremental-build --out "$PWD/.host-out" --output "$OUT/discover-account-target"
python3 -B "$TEST/scripts/test.py" list --backend legacy --target sim_primary_slot_real_test \
  --filter SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte \
  --no-incremental-build --out "$PWD/.host-out" --output "$OUT/discover-card-legacy"
```

## 批次 2 接续

**首个接续任务为 P1.1-T01 的 T1，优先级最高。** 从 `core_service_stub.cpp:820`、`core_service_sim.cpp:347` 和 `sim_manager.cpp:691` 跟到 `multi_sim_controller.cpp:897/915/1220/1270`，再从 `:742/768/795/826` 追 Current 与 Historical。分别核对稀疏 ID 7/101、空缓存、inactive 同槽、无当前 Binding 的历史账户、负槽及重复活动匹配的可观察轨迹。静态已见 `GetSlotId` 取首个活动匹配，`GetSimId` 经 denied 账户投影，内部 `GetTargetSimId` 先置输出 0，并按槽边界判参数错。还需核对上层权限和异常返回先后、历史读失败与资料保留，以及 Target `account_registry.cpp:66`、`binding_index.cpp:30`、`topology_service.cpp:463` 附近的投影消费者。交付逐入口输入、返回值、Provider 副作用和批准差分断言，并标明 Caller/Host/产品证据边界。CD-04 批准纠正 Historical 丢行，原返回和未知身份语义仍须逐入口取证。

| 优先级 | 任务 / SIM | 缺失证据与下一步 |
|---|---|---|
| 高 | P1.1-T02、P1.3-T01、P1.4-T02 / SIM-023、031、055 | `multi_sim_controller.cpp:1785/1836` 静态可见 Provider 和当前缓存更新先于历史界线检查。用稀疏键复现返回码、提交与读回、通知、失败重试。若需调整兼容行为，提交定向裁决。 |
| 高 | P1.1-T03、P1.2-T01/T02、P6.4-T02 / SIM-020、021、034、035、056 | 从 `multi_sim_monitor.cpp:388/573` 和 `telephony_data_helper.cpp:20` 查 ready、切用户、重连与固定 URI 的因果。补 Provider 读写顺序、原票身份未知的实际轨迹。用 `topology_metadata.cpp` 与 `sim_state_tracker.cpp` 核对 P1.2 和 P4.5 消费的 OpKey 观察，再区分接口冻结和实现依赖。 |
| 高 | P2.5-T01、P2.6-T01/T02、P1.4-T01/T02 / SIM-013、015、016、023、058 | `sim_file.cpp:176` 起核实 READY、当前及旧串号，沿 MSISDN 原入口确认号码任务依赖 RIL IMSI 重取的具体理由，或定位真正需要的 Records/EF 能力。 |
| 高 | P2.2-T01/T02、P3.4-T01/T02、P3.3-T02、P5.1-T01/T02、P4.6-T01/T02 / SIM-029、030、043、048、057 | 以 `resource_barrier.cpp`、`resource_radio_runtime.cpp` 和 `esim_file.cpp:77` 核对成员组、开关通道、超时晚回及真实结束。补 RIL/HDI、厂商拓扑和同 AID 安全复用证据，明确 ARA-M 消费的通道能力。 |
| 中 | P2.3-T01、P2.6-T01、P4.1-T01/T02、P4.2-T01/T02 / SIM-008、013、036～038 | 查卡侧入口 `sim_file_manager.cpp`、`sim_file.cpp` 与 `sim_state_manager.cpp`。按 ADN、FDN、PBR 和短信区分 PIN2、Records readiness、线性 EF 的真实调用前置，保留现有排期直至证据齐备。 |
| 中 | P7.1 / SIM-062 | 按 SIM-062 卡片与条件源 GN 验证全配置启用，由负责人裁决支持态及后续承接。 |

全仓逐分支、完整 Target 逐方法反查以及全量 Host 与产品回归留给后续批次。

<a id="batch-2a-p1-1-t01"></a>

## 批次 2A P1.1-T01 行为基线

开工在 `main`，本地 HEAD 和跟踪引用 `refs/remotes/origin/main` 均为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`。远端广告核验沿用批次 1。三份成果仍在 `telephony_core_service/docs/reference_archive/tasks/`，开工各有批次 1 未暂存修改，暂存和未跟踪列表为空。源码结论使用 `git show` 所读的 `7e4b665bea670307cc7f2d709302cc86cc9a7519`。对比 `git diff --name-status 7e4b665… HEAD`，只有三份成果新增，本任务的生产链路、CD-04、测试、GN 源表及 fixture 无差异。下表源码均属原分析 SHA，精确测试的执行 SHA 单独列出。

表中 `Stub`、`Core`、`CoreSim` 指 `services/core/src/core_service_stub.cpp`、`core_service.cpp`、`core_service_sim.cpp`。 `Manager`、`Controller`、`Rdb` 指 `services/sim/src/sim_manager.cpp`、`multi_sim_controller.cpp`、`sim_rdb_helper.cpp`。 `Client`、`Proxy`、`Inner` 指 `frameworks/native/src/core_service_client.cpp`、`core_service_proxy.cpp`、`core_manager_inner.cpp`。符号前的类名与这些源文件对应。路径相对 `telephony_core_service/`。

| 入口 | 前置状态 | 输入 | Legacy 返回或输出 | 副作用 | Target 投影 | 证据 | 测试状态 |
|---|---|---|---|---|---|---|---|
| Client → Proxy → Stub → Core → CoreSim → Manager 的 `GetSlotId` | IPC 或本地入口，EXT 可能存在 | `int32_t simId` | Client 无代理给 `TELEPHONY_ERROR`。Proxy 先拒绝非正数，再写 token、参数并发送，token/remote/传输失败给 `ERROR`。Stub 校验描述符后写一个业务整数，写失败给 `ERR_FLATTEN_OBJECT`。Core 直转，CoreSim 无 Manager 给 `TELEPHONY_ERR_LOCAL_PTR_NULL`。Manager 先取 Read lease，拒绝给同错误，再问 EXT，命中直接返回，未命中且无 Controller 给 `TELEPHONY_ERROR`。Inner 无 Manager 也给 `TELEPHONY_ERROR`，有 Manager 直转。 | 本地回退路径只读。该 ID 入口没有账户权限裁剪或第三槽能力过滤。EXT 的实际产品结果和副作用待验。 | Host 有按槽的 Binding 投影，待补公开返回和 EXT 桥证据。 | SOURCE_CONFIRMED Client:530、Proxy:909、Stub:327/820、Core:533、CoreSim:347、Manager:691、Inner:2267 | Stub/EXT/初始化错误 NOT_RUN |
| Controller `GetSlotId` | 无 EXT 命中，Current 缓存可能为空或仍存旧槽 | 7、101、未知 42、已知 inactive、同 ID 重复 active | 空、未知或只有 inactive 均 `INVALID_VALUE`（-1）。按缓存顺序首个 ACTIVE 且 ID 相等返回行的 `slotIndex`。不看 ICCID、实际卡态或 Historical。经 `SortCache` 则槽序遍历，同槽重复行后者覆盖，两个不同槽换行序不会改变排序后的选择。两个槽同 ID 只作异常假设，正常产品路径可达性待证。 | `mutex_` 共享锁读 `localCacheInfo_`，无 Provider 查询/写入、缓存写入或通知。 | Rebind 用例遍历 `Catalog().Slots()` 再读 `FindBinding` 得到槽，该测试逻辑没有实现 Legacy active 筛选、首命中或业务错误码。 | SOURCE_CONFIRMED Controller:795 `SortCache`、897 `GetSlotId`；INFERRED 重复 ID 的产品可达性。 | TEST_CONFIRMED 41/49 槽 0/1 互换和 42 无匹配，重复 active、空及已知 inactive 直接断言 NOT_RUN。 |
| Client → Proxy → Stub → Core → CoreSim → Manager 的 `GetSimId` | 有或无 Manager，EXT 可能存在 | `int32_t slotId`，例如 -1、越界、0、1 | Client 无代理给 `TELEPHONY_ERROR`。Proxy 先按 `GetCurMaxSimCount` 校验槽，失败或 IPC 失败给 `ERROR`。Stub 写一个业务整数，传输规则同 `GetSlotId`。CoreSim 无 Manager 给 `TELEPHONY_ERROR`。Manager 外层 Read lease 失败给 `TELEPHONY_ERR_LOCAL_PTR_NULL`；EXT 成功优先返回。回退调用 **Manager 自己的** `GetSimAccountInfo(slotId, false, info)`，成功取持久 ID，其余合并为 `TELEPHONY_ERROR`（-1）。内层账户查询再次取 Read lease，再检查 `0 <= slotId < slotCount_` 及 Controller，失败给账户查询的 `LOCAL_PTR_NULL`。Inner 直达 Manager。 | 该路径不走 CoreSim 公开账户 DTO 的 GET_TELEPHONY_STATE 或第三槽过滤。本地回退读缓存；不返回 DTO。 | `FindBinding(slot)` 提供已接纳关系；槽有持久资料但无 Binding 时可单独读账户投影。两者均未证明公开 `GetSimId` 错误优先级。 | SOURCE_CONFIRMED Client:540、Proxy:936/1490/3731、Stub:832、Core:538、CoreSim:356、Manager:405/708/1374、Inner:2276。实际内部消费者还有 `esim_manager.cpp:116` 和 `sim_manager.cpp:542/579/615`。 | TEST_CONFIRMED Manager 正常槽间接证据；Proxy、权限上下文、EXT、异常矩阵 NOT_RUN。 |
| Controller `GetSimAccountInfo` 与同名 `GetSimId` 支路 | 无卡、无状态对象、缓存范围不足、槽占位、已加载 active/inactive | `int32_t slotId`、`bool denied`、`IccAccountInfo&` | 先 `IsValidData`，负槽/状态向量越界/缺状态对象或 `HasSimCard()==false` 给 `NO_SIM_CARD`。卡判断通过后，加锁检查缓存越界给 `SLOTID_INVALID`，范围内 ICCID 为空给 `CORE_ERR_SIM_CARD_LOAD_FAILED`。有卡且 ICCID 非空时填 ID 和 active 等字段，inactive 也成功。Controller 自己的 `GetSimId` 传 `true`，任何失败给 `INVALID_VALUE`。单独的 DTO API 经 CoreSim 先算 denied，再检查 Manager、第三槽能力；denied 时 Controller 跳过写 ICCID/号码字段，预填 DTO 保持原值。Stub 新建 DTO 并写业务码和 DTO，Proxy 仅在业务成功时读取 DTO。 | 卡判断读 `simStateManagerMutex_` 下的状态，随后读 `mutex_` 下的 Current 缓存。StateHandle 将 ABSENT 或 eSIM 的 UNKNOWN 判为无卡，普通 UNKNOWN 不能一概视为无卡。例中的查询无 Provider/通知。 | Target 的 `AccountView.active`、`FindBinding` 可分别观察，卡存在、权限、副作用和协议返回仍须在真实入口补证。 | SOURCE_CONFIRMED Controller:854/915/1220、`sim_state_manager.cpp:82`、`sim_state_handle.cpp:165`、Proxy:1147、Stub:963、Core:589、CoreSim:434、`common/capability_mgr/src/multi_sims_capability_manager.cpp:28`。 | TEST_CONFIRMED 有卡正常槽的近邻证据；各 DTO 错误、inactive、占位及 denied 失败顺序 NOT_RUN。 |
| 私有 Controller `GetTargetSimId` | Current 缓存为空、越界、真实 row、或 SortCache 填充槽 | `int32_t slotId, int &simId`，预填输出、-1、上界、active/inactive 有效行 | 取共享锁后先置输出 0。把负槽转换为 `uint32_t` 后与长度比较，越界给 `TELEPHONY_ERR_ARGUMENT_INVALID` 且保留 0。范围内直接复制行 ID 并返回 SUCCESS，真实行不查 active、ICCID 或卡态。纯占位的 `SimRdbInfo::simId` 无初始化，不能把读到的整数冻结成 0 或有效持久 ID。 | 本方法只读缓存并写调用方 out。 | Target `FindBinding` 的无绑定是 `nullopt`，不能用于证明 Legacy 缓存范围内的返回或 out。占位的可支持行为需另行核实。 | SOURCE_CONFIRMED Controller:795/1270、`services/sim/include/sim_rdb_info.h:24–57`；DECISION_REQUIRED 若产品依赖占位读取。 | NOT_RUN，需真实调用者和断点。 |
| `GetTargetSimId` 的五个实际消费者 | 按调用者各自门禁进入 | 普通/卫星激活、查询号码、写号码、写名称 | `SetActiveSim` 先检查卡或 eSIM，缺失给 NO_SIM_CARD，再把解析失败或 ID<=0 归入 ARGUMENT_INVALID；卫星激活先查卡，再检查解析 status，无同样的 ID<=0 门槛。`GetShowNumber` 先查卡和 FileManager，有卡号走自己的分支，走缓存回退才调解析。`SetShowNumberToDB` 先做自身槽边界，失败返回整数 `false`（0），后续解析失败才映射为 ARGUMENT_INVALID。`SetShowName` 非 force 先查卡，force 可达解析，失败映射为 ARGUMENT_INVALID。 | 到达解析失败分支时尚未提交资料写。成功后执行各自动作，名称/号码可先更新 Provider 和 Current 后因 Historical 下标越界报错。 | 无直接公共等价入口证据。真实激活、号码与资料操作各有原边界，保留独立验收。 | SOURCE_CONFIRMED Controller:1037/1056/1731/1785/1836；DECISION_REQUIRED 若拟改变资料写已生效的返回，移交 P1.1-T02。 | NOT_RUN |
| `GetAllSimAccountInfoList` 与对照 `GetActiveSimAccountInfoList` | Historical/Current 分别加载，有或无在位和 active | 两个输出 `std::vector<IccAccountInfo>&` API，调用者可扫描持久 ID | JS `getAllSimAccountInfoList` → Client → Proxy → Stub → Core → CoreSim → Manager → Controller。All 对 `allLocalCacheInfo_` 不筛 active，不按单个 ID 查询；Active 按 Current 缓存筛 ACTIVE。空源给 NO_SIM_CARD，Controller 首段失败不清已有输出；非空源重建 DTO，最终按输出数量决定 SUCCESS 或 NO_SIM_CARD。两者 denied 均把结果中的 ICCID 和号码清空；CoreSim 调用后按槽能力过滤，返回原结果码。All Stub 先写业务码，仅 success 写长度，否则返回 WRITE_REPLY_FAIL，Proxy 将非零传输返回映射为 IPC_CONNECT_STUB_FAIL。Active Stub 即使业务非零也会写长度，成功传输时 Proxy 读业务码。Inner 的 All 以 `denied=false` 直达 Manager。 | Controller 两段独占锁重建和裁剪 DTO 缓存并更新输出，查询不直接打 Provider，也不发通知。Historical 槽字段可能是 -1；持久 ID 与活跃和在位独立。 | `ReadAccount({id}, Historical)` 按持久 ID 查资料；Host 尚未证实生产全列表、DTO 裁剪或 IPC 映射。 | SOURCE_CONFIRMED `frameworks/js/sim/src/napi_sim.cpp:3143/3177/3643`、Client:1708、Proxy:1417/3347、Stub:1319/1929、Core:641/1140、CoreSim:706/1604、Manager:681/1623、Controller:869/1985/2005、Inner:2724。 | TEST_CONFIRMED 两侧 Host Current/Historical 名称与 membership 证据，公开 DTO/权限/空列表 IPC NOT_RUN。 |
| 把 7 从槽 0 变成 Historical-only，101 后续占槽 0 | 原成功读 7@0、101@1，准备把 7 的 Provider 槽改 -1、101 改 0，有卡态与关系另行记录 | Reload 前、只刷新 Current、再刷 Historical；对照失读和成功空集 | Provider 已换图像而缓存未刷时，`GetSlotId` 保持原命中。Current 查询条件 `SLOT_INDEX > -1`，成功后旧 7 无槽、101 为 0；若槽 0 有卡且 ICCID 非空，`GetSimId(0)` 取 101（inactive 也取）。Historical 单独刷新，`SortAllCache` 用行数和 `simId-1` 排列，少量稀疏行可能全丢，数组仍有占位，不能据此认定 All 返回空向量。失败（helper/结果集为空）保留该缓存，可安排保护重试；成功空结果集清空该缓存。 | 两次手动 Reload 都只读 Provider，分别替换内存快照。`InitData` 先 Current，成功才尝试 Historical，后者返回未检查；`RefreshData` 在 absent 或已初始化 modem 的 UNKNOWN 路径先清卡资料、调用 `ForgetAllData(slot)`，再依次 Reload。Forget 写槽 -1，active/标签按条件，未删持久行。 | Reload 可分别发布按 ID 的快照，只有接受卡证据才建立 Binding；原槽被其他卡接纳不改旧 ID，仍按已接受的 Historical 读。Target 拒绝不完整、错 view/票的读证据。 | SOURCE_CONFIRMED Controller:151/235/742/768/795/826、`multi_sim_monitor.cpp:388`、Rdb:465/492/600、`services/multisim/account/topology_service.cpp:460/465/517/530`、`account_registry.cpp:66`、`binding_index.cpp:30`；INFERRED 7/101 组合的期望。 | TEST_CONFIRMED 41/49 换槽、分视图、删除输入与缺失 ID。7/101 同时换卡及历史无绑定的组合、Legacy 失读/空集和真实产品下的通知先后 NOT_RUN。 |

**CD-04 的差分边界。** 合法持久 simId（含空洞）应保留，读取顺序不改变账户身份，Current/Historical 独立，活动位置仍由有效当前关系解析，未知标识保持不匹配。批准修正范围是 Historical 丢行。列表的 IPC 错误、权限裁剪、占位整数、资料写后报错及真实 Provider/产品导入删除仍按各自门禁验收。Target 通过 `SimModule::FindBinding`、`ReadAccount`、`ReloadAccounts` 调用正式 Owner；其 Host 投影的 `std::optional` 之外仍缺三个 Legacy ID 入口的兼容返回证据。本次对应的 Legacy/Target 用例复现了 CD-04 所覆盖的 Historical 稀疏丢行。Target Reload 拒绝重复订阅或证据不完整的图像是 Owner 机制，若产品支持异常重复 Provider 行，应另行证明实际可达性、返回影响及兼容处置。 [CD-04](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-04)

### 批次 2A 实际测试

执行 SHA 为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`，树 `bfc1c8d4e56dac7564b282b022dc5ed9f7879024`。从该提交导出临时归档，使用现有依赖路径种子新建 Host 构建目录，两套 ELF 均重新编译和链接，两个源表生成检查均无变化。Host 构建的归档所有权检查与锁定依赖验证通过。运行前后的临时源码 Git 状态均为空，底层报告各留有 ELF SHA-256 和 1,306 项源码哈希。环境为 Linux x86_64 / glibc / WSL2 6.18.58.1，Clang 18.1.3、GN 1000、Ninja 1.11.1，GoogleTest 锁定到 `b514bdc898e2951020cbdca1304b75f5950d1f59`，OpenSSL/Host runtime 取已验证缓存。Legacy 使用 fixture 的双槽容量和默认 `single-active` 初始化模式，独立 Controller reload 用例单独提供 Provider 行。实际 10 例均为 TEST_CONFIRMED，Legacy 4/4、Target 6/6。Reload 共用断言没有 CLI Both 注册，Both/Oracle、产品 Provider、权限/EXT/SA/IPC 均为 NOT_RUN。

| 后端与目标 | 精确用例 | 源码断言与证据边界 |
|---|---|---|
| Legacy `sim_primary_slot_real_test` | `RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind` | `primary_initialization_test.cpp:626`，真实 Controller 经 Provider 结果集、两次缓存读和共享断言，证明 41/49 从 0/1 交叉换位及缺失 42，Legacy Historical 看不到两行。fixture 无 SimStateManager，未过 GetSimId、IPC、真实拔插。 |
| 同上 | `RealSimPrimary.SparseAccountReloadPreservesLegacyObservation` | 同文件 :619，经 :514，41 Current 可定位、历史 49/未知 42 无活动槽，Historical 稀疏记录缺失，模拟删除 49 及逆序读。比较名称，未逐项断言占位内容、实际 Provider 删除和失败读。 |
| 同上 | `RealSimPrimary.FreshAccountReloadKeepsViewsIndependent` | 同文件 :612，经 :514，稠密 1/2 的两视图由各自 reload 推进，精确 Provider 查询契约和严格 RIL 边界。未断言公开全列表及失败与空集差别。 |
| 同上 | `RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract` | 同文件 :187，真实 `PrimaryEnvironment::StartLockedCard` 接 Manager/Inner；正常槽 ID 为正且与默认数据订阅一致。槽 0 的角色结果以当前 GetSimId 值为条件，未独立钉住空槽、inactive 或权限返回。 |
| Target `sim_test_target_host` | `AF2Reload.SparseAccountsRebindToTheObservedApplications` | `c0_topology_integration_test.cpp:5608`，失效旧 Session、观察不同槽应用，Binding 按原持久 ID 换位，两侧名称可读，未知 42 无匹配，Store 未新增行。位置按 FindBinding 扫描，未检验 Legacy active/顺序及协议返回。 |
| 同上 | `AF2Reload.SparseAccountReloadKeepsPersistedIdentity` | 同文件 :5603，经 :5542，41/49 查 Historical、逆序及删除图像，保留 41 且 49 消失，Current 与 Historical 独立，读图像不创建 Binding。未走公开列表、真实 Provider 和权限。 |
| 同上 | `AF2Reload.FreshAccountReloadKeepsViewsIndependent` | 同文件 :5598，经 :5542，稠密账户分视图更新，未产生卡 Binding；与 Legacy 共用 `cases/shared/account_reload_scenario.h:20`。未证协议错误码。 |
| 同上 | `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding` | 同文件 :1976，真实 Host Module 观察卡后用测试 Store 的确定回执创建 41，Current/Historical 与槽 1 Binding 同时可读。含一次真实业务写的仿真回执，不能当作读操作无副作用证据。 |
| 同上 | `AF2Reload.LiveAccountsAndRolesSurviveStaleReload` | 同文件 :5673，旧图像保留新名称、采纳有覆盖的号码字段并拒绝旧角色，较新图像可推进，Binding 身份及版本不倒退。未覆盖 GetTargetSimId、公开列表和产品读因果。 |
| 同上 | `AF2Reload.IndependentViewsValidateCompleteMembershipAndExactRoleIdentity` | 同文件 :5776，拒绝不完整 Current/错误 view 图像，Historical 可独立接纳，角色 ID 错位不接纳，读图像不创建 Binding。Target 测试 Store 可构造 `-2/legacyReturn=true`，Legacy 正常 Rdb 路径在本切片只观察到 SUCCESS 或 INVALID_VALUE。 |

从工作仓根目录制作归档并使用其源文件构建和运行。以下命令里的输出路径对应本轮实际使用目录。

```sh
B=/tmp/sim-migration-b2a
T=telephony_core_service/services/multisim/test
mkdir -p "$B/input"
git archive baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9 | tar -xf - -C "$B/input"
cp .host-out/replacement.json "$B/dependency-seed.json"
SIM_GIT_DIR=$(git rev-parse --absolute-git-dir)
cd "$B/input"
python3 -B "$T/scripts/build_replacement.py" --out "$B/host" \
  --dependency-config "$B/dependency-seed.json" --jobs 5 \
  --target sim_primary_slot_real_test sim_test_target_host --result "$B/build.json"
export GIT_DIR="$SIM_GIT_DIR" GIT_WORK_TREE="$B/input" GIT_OPTIONAL_LOCKS=0
python3 -B "$T/scripts/test.py" run --backend legacy --target sim_primary_slot_real_test \
  --filter 'RealSimPrimary.SparseAccountReloadPreservesLegacyObservation:RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind:RealSimPrimary.FreshAccountReloadKeepsViewsIndependent:RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract' \
  --no-incremental-build --full-evidence --out "$B/host" --output "$B/legacy-results"
python3 -B "$T/scripts/test.py" run --backend target --target sim_test_target_host \
  --filter 'AF2Reload.SparseAccountsRebindToTheObservedApplications:AF2Reload.SparseAccountReloadKeepsPersistedIdentity:AF2Reload.FreshAccountReloadKeepsViewsIndependent:AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding:AF2Reload.LiveAccountsAndRolesSurviveStaleReload:AF2Reload.IndependentViewsValidateCompleteMembershipAndExactRoleIdentity' \
  --no-incremental-build --full-evidence --out "$B/host" --output "$B/target-results"
```

原始输出：[构建摘要](/tmp/sim-migration-b2a/build.json) · [ELF 哈希](/tmp/sim-migration-b2a/elf.sha256) · [Legacy 汇总](/tmp/sim-migration-b2a/legacy-results/sim-8lhyb0jf/result.json) · [Target 汇总](/tmp/sim-migration-b2a/target-results/sim-63v4nrx_/result.json)。XML 与逐例日志在各报告会话的后端/目标子目录。

**P1.1-T01 T1 状态为 `BASELINE_CAPTURED_WITH_GAPS`，T2 可按已证实的确定性 Host 分支开工。** 三个 ID 入口的返回、顺序及读取对象已登记。产品 IPC/EXT、歧义记录可达性和无确定值的占位分支保留待证。T2 先补 Legacy 刻画，再对照 Target 正式投影，详见任务卡四个提案。T3 仍需相应断言、契约和原授权；WU-01 仍为 `LEGACY_ACTIVE`。

**P1.1-T02 首个待核入口。** 从 `CoreServiceSim::SetShowName`（CoreSim:633）跟到 `SimManager::SetShowName`（Manager:501）、`MultiSimController::SetShowName`（Controller:1836）及 `SimRdbHelper::UpdateDataBySimId`（Rdb:526）。先固定稀疏键、Provider 结果及槽缓存，核对 `UpdateDataBySimId` 谓词、成功提交后的 Current 更新、Historical 越界报错、Manager 仅在成功时通知，及 CoreSim 的异步回调错误传播。该影响保持 DECISION_REQUIRED，CD-04 只授权 Historical 丢行修正。本批在 P1.1-T01 停止。

复查执行了 `python3 -B /tmp/sim-migration-b1/audit.py`、`python3 -B /tmp/sim-migration-b2a/check.py` 和 `git diff --check`。批次 1 一致性检查问题为 0，批次 2A 的执行证据、登记和修改边界核对通过。工作区仍只有三份成果的未暂存修改。

<a id="batch-2b-p1-1-t02"></a>

## 批次 2B P1.1-T02 单字段 CRUD 与部分写入

开工在 `main`。HEAD 和跟踪引用 `refs/remotes/origin/main` 为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`，暂存和未跟踪列表为空，三份成果在 `telephony_core_service/docs/reference_archive/tasks/` 且均有批次 1/2A 未暂存修改。用 `git show 7e4b665…:<path>` 核对源码，分析 SHA 仍为 `7e4b665bea670307cc7f2d709302cc86cc9a7519`。用 `git diff --name-only 7e4b665… HEAD -- <本任务路径>` 核对 Core/Framework、Legacy SIM、Target、相关接口、CD-04、测试及 GN 源表，结果为空。2A 的 4/4 和 6/6 仍按原执行范围登记。

### SetShowName 的入参、回包和部分效果

下文文件和行号均以原分析 SHA 为准，相对 `telephony_core_service/`。卡片矩阵记录可冻结的行为、待证状态和 Target 对照。

1. **公开受理。** JS 和 ANI 先校验自己的槽输入，转为 UTF-16 后交给 `CoreServiceClient::SetShowName(int32_t, const std::u16string &, int64_t)`。Proxy 检查槽和 0～36 UTF-16 代码单元，再写 token、槽、名称、回调并发请求。Stub 校验接口描述符后解包并经 Core 直转，用 reply 写受理结果，写失败是传输错误 `TELEPHONY_ERR_WRITE_REPLY_FAIL`。CoreSim 依次校验系统调用方、`SET_TELEPHONY_STATE`、Manager/回调是否存在、槽能力及异步受理。受理成功返回 0，稍后执行 Manager。若任务内弱引用已失效，回调发送 `IPC_CONNECT_STUB_FAIL`；否则原样发送 Manager 的业务整数。Client 等回调成功时返回该值，传输失败或等待超时可见 IPC 错误。JS 和 ANI 共用的错误转换对 `ARRAY_OUT_OF_BOUNDS` 没有专门映射，按源码落到 `JS_ERROR_TELEPHONY_UNKNOW_ERROR`（8300999），实际设备上的回调/转换为 NOT_RUN。另有 `CoreManagerInner::SetShowName` 直接调用 Manager 并返回业务值，绕开这层公开包裹。锚点 `frameworks/js/sim/src/napi_sim.cpp:1808/1827/268`、`frameworks/ets/ani/sim/src/cxx/ani_sim.cpp:52/628`、`frameworks/native/src/core_service_client.cpp:765`、`core_service_proxy.cpp:1380/1524`、`core_manager_inner.cpp:2062`、`services/core/src/core_service_stub.cpp:327/1270`、`core_service.cpp:630`、`core_service_sim.cpp:71/633`、`frameworks/js/napi/napi_util.cpp:527/1053`。
2. **门禁与目标。** Manager 取 Business lease、检查槽范围和 Controller，失败给 `LOCAL_PTR_NULL`。它以默认 `force=false` 调 Controller。Controller 先通过 `IsValidData` 检查卡状态，失败给 `NO_SIM_CARD`，未读目标、未调用 Provider。沿用 2A 的解析契约，`GetTargetSimId` 在共享锁内只按槽界线读 Current ID。解析失败为 `ARGUMENT_INVALID`，缺 RdbHelper 为 `LOCAL_PTR_NULL`。已加载的 inactive 行若卡仍在位、缓存有效，可达到原 ID 写入，路径没有另查 active。只有无槽的历史账户时，公开名称接口不能按该持久 ID 指定它。若本槽已被其他卡加载，本次解析使用当前槽的 ID。内部 `force=true` 可跳过卡判断，仍需缓存和 helper；固定树内核到的 Legacy 生产调用链只传默认值。锚点 `services/sim/src/sim_manager.cpp:501/1374`、`multi_sim_controller.cpp:854/1270/1836`、`services/sim/include/multi_sim_controller.h:67`。
3. **写入及返回顺序。** Controller 发送单列 `SHOW_NAME`（UTF-8），RdbHelper 用 `SIM_ID = decimal(curSimId)` 调一次 DataShare Update 并 Release。Update 调用返回 `-1` 或建连失败归 `DATABASE_WRITE_FAIL`，本次没有缓存写和 Manager 通知，但负返回本身不足以证明真实 Provider 无效果。0 和正数均进入缓存阶段。Provider 返回后重新取得 Controller 的独占锁，只复查槽边界，未核对槽当前 ID 与原 ID 是否相同。若并发刷新使槽索引越界，已发生的 Provider 效果仍在，Current/Historical 均未由本次调用更新，返回 `ARGUMENT_INVALID`。否则先改 Current 名称，然后查 `0 <= curSimId-1 < allLocalCacheInfo_.size()`。越界则返回 `ARRAY_OUT_OF_BOUNDS`，Historical 未更新。范围内只按下标写名称，代码没有再核对 Historical 身份。无补偿 Update、回滚、成功去重或自动补发通知。本次独立重试仍会重新解析并重新执行 Update，若缓存形态相同仍报相同错误；如果缓存和条件变化并返回 SUCCESS，则该次可通知。锚点 `services/sim/src/multi_sim_controller.cpp:1836–1869`、`sim_rdb_helper.cpp:120/526`。
4. **通知。** Manager 只有业务返回 0 且 monitor 存在才调用 `NotifySimAccountChanged`，Monitor 还需 Callback lease，复制回调登记后通知订阅者并调用 Registry Client 的 `UpdateIccAccount`。这些动作在 CoreSim 发送业务回调前。Provider 若有自己的数据观察者，其通知与 Manager/Registry 门控分开验。名称写后越界时 Manager 无账户通知，CoreSim 已受理的同步 reply 仍是 0，条件成立且回调按时送达时 native 最终收到 `ARRAY_OUT_OF_BOUNDS`。锚点 `services/sim/src/sim_manager.cpp:508`、`multi_sim_monitor.cpp:800`、`frameworks/native/src/telephony_state_registry_client.cpp:189`、`services/core/src/core_service_sim.cpp:652`，状态 SOURCE_CONFIRMED。

**稀疏形态与实际观测。** 现有 Legacy `SparseAccountReloadPreservesLegacyObservation` 的 `CheckAccountReload(true)` 给真实 Controller 两条 Provider 行，41@1 和历史 49@-1。`QueryAllValidData` 只取槽大于 -1 的行，`QueryAllData` 取两行；`SortAllCache` 分配两项，以 40/48 作下标均不入表。Host 实测了 Current 41 查槽与 Historical 名称丢失；该 fixture 构造 Controller 时传空状态向量，无法通过正常写名称的卡门禁。另一个现有名称用例经 `PrimaryEnvironment::StartLockedCard` 和 `CoreManagerInner` 确认有卡的真实 Manager/Controller 写链、谓词、观察到的 Current 与通知，但它采用普通 ID，Provider mock 返回整数而非实现实际数据库提交。组合分支取两个原始行 101@1、7@-1（Historical 长度 2），等待 1 号槽在位、Current 确有 101 后，在一个允许真实匹配行变更、返回 1 的仿真 Provider 内验证一次 Update、读回新值、Current 改变、Historical 不接纳和零 Manager 通知。**本轮无现成用例执行这个组合，尚无已观测的稀疏写入或 native/JS 错误回包。** 组合轨迹为源码推导，产品能否以合法导入/删除产生同一形态并走公开入口仍待证。造数与入口机制见 T2 提案。

**裁决。** CD-04 已批准保留合法持久 ID 与 Historical 资料，原有证据证明读取丢行。写入成功后，旧外部 API 是否应继续报告 `ARRAY_OUT_OF_BOUNDS`、抑制通知及允许重试重写，维持 DECISION_REQUIRED。Target 若已保留 101 的 Historical 投影，两视图可能接纳并成功、通知；这与可达的旧轨迹有潜在差异。需先补成对 Host 和产品 native/JS/实际 Provider 观测，再由负责人决定保留原写后返回或调整错误与通知契约。CD-03 的原目标约束仅按号码既定范围延续。 [CD-04 原文](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-04)

### CRUD 的生产入口与 Target 边界

- **DataShare 返回与资源。** 固定仓代码调用 `DataShareHelper::Insert/Query/Update/Delete`。建连 URI 为 `datashare:///com.ohos.simability?user=100`，操作 URI 为 `datashare:///com.ohos.simability/sim/sim_info`。成功取 helper 的单次 Insert、Update、Delete 调用返回后 Release。Query 取得非空 ResultSet 时 Close 再 Release，null ResultSet 只 Release。OpenHarmony 接口声明把 Insert 返回描述为插入索引、Update 和 Delete 返回描述为相应影响记录数。该外部接口用来区分返回口径，产品 Provider 的错误值/提交因果以实际验证为准。仓内 `PrimaryEnvironment` 默认仿真更新匹配行后返回 0，按 fixture 的状态码口径；未知 ICCID 用例则无谓词匹配也回 0。两种观测应分别保留。名称仅检查 `-1`，所以原始 0 仍尝试缓存更新，绝不能据此断言已改动持久行。标签的旧 ICCID 写则要求原始 0。 [OpenHarmony DataShareHelper 固定源码](https://github.com/openharmony/distributeddatamgr_data_share/blob/560c5cdadf08b4beeb691e93d70ff32cc2dca8bd/interfaces/inner_api/consumer/include/datashare_helper.h#L159)
- **Insert/Query 交界。** `MultiSimController::InitData` → `InitIccId` 持 `writeDbMutex_`，按原始 ICCID 查。helper 建立失败返回 -1，null 或空游标都返回 SUCCESS 且不填身份，重复匹配时逐行覆盖同一个结构，最终留最后读到的记录。现有读 API 不携带唯一判据或因果凭证。匹配已存在身份按 ICCID 写槽和条件标签，单卡初始化还可写角色列；未知则走 `InsertData`，新桶包含槽、ICCID/cardId、active、eSIM、标签及初始角色。RdbHelper 的 `int64_t &id` 在本实现从未赋值，原样返回底层 Insert 整数。普通 `InitIccId` 只将 -1 当失败，随后经生产 Reload 取回持久 simId。eSIM `InsertEsimData` 与在位占位建行的成功门槛是返回 >0，按原入口重载 Historical。锚点 `multi_sim_controller.cpp:235/425/474/526/550/569/2191`、`sim_rdb_helper.cpp:97/350/430/541`。Adapter 的 Match/Write 测试所用 Rdb mock 与真实 DataShare 游标/连接分别取证。
- **Delete 界线。** 固定树中的 `SimRdbHelper::ClearData`（700）用 `SIM_ID > -1` 批删、原样返回行数并 Release，直接消费者只查到 `test/unittest/core_service_gtest/zero_branch_test.cpp:2117` 与 `test/unittest/sim_gtest/sim_manager_gtest.cpp:857`。当前源码/装配无本切片的生产单账户 Delete 消费者。生产启动和拔卡实际走 `ForgetAllData`（Rdb:557/600），更新槽、标签及条件 active，保留持久行，经 Reload 更新视图。产品上的 eSIM Profile 删除另外属于卡侧协议。交付关注已存在的解绑、字段更新和可观察效果。Target `AccountStoreAdapter::WriteRemoval`（70）目前返回未实现。
- **其他资料与写权。** Legacy `SetShowNumberToDB`（Controller:1785）同按 simId 只写 `PHONE_NUMBER`，也先改 Current 再检查 Historical；前置首次槽越界直接返回整数 0，写后 Current 越界则是 `NO_SIM_CARD`。号码设备执行、回写的原 Session 及 CD-03 联验由 P1.4 承接。标签可经 `CoreManagerInner::SetSimLabelIndex` → Manager 的 ICCID 路径，Controller 在独占锁内只认可 Update 原始 0，按 ICCID 更新两视图；未知 ICCID 的旧成功/零行和 Target 的已批准拒绝见 CD-01。探测的 `CardFileDetectManager::SaveCardFileDetectData`（127）也可能写标签并触发 Historical reload，交 SIM-056 对账；`sim_cache_sync_manager.cpp:255/349` 存在名称/号码/标签值桶，在当前引用和 GN 源表未找到运行接入，交 SIM-062 核实配置。名称与资料为 WU-05，建行/解绑 active 才涉及 WU-02，卡态/EF 为 WU-06 交界。角色字段由 Role Assignment 决定；建行可包含其授权片段。现有生产写权全是 `LEGACY_ACTIVE`。
- **Target 真实执行链。** `SimModule::SetShowName`（`services/multisim/infrastructure/assembly/sim_module_factory.cpp:419`）→ `LegacySimFacade::SetShowName`（`legacy_account_entry.cpp:83`）→ `TopologyService::SetDisplayName/UpdateMetadata`（`account/topology_metadata.cpp:28/135`）。Account 用在位、已接纳 Binding、持久 ID/identity revision 与字段冲突门控发原票，StoreAdapter 的带 `AccountMetadataOperation` 重载（`account/account_store_adapter.cpp:40/48`）只向注入端发对应单列。带原票的、已返回且 `ConfirmedApplied` 的效果，加上名称原始结果 != -1（标签 ==0），才进 `AcceptMetadata`（247）。原身份或 Binding 变更给 Conflict，兼容层映射 FAIL。分别接纳原 Current/Historical DTO，原名字段变更由 `AccountRegistry::AcceptDisplayName`（217）按 ID 与版本接纳。Historical 缺失时先接纳 Current 再回 `HistoricalMissing`，Host 错误表将它映射为 `ARRAY_OUT_OF_BOUNDS`；两视图存在且接纳时成功。真实 `Rejected/ConfirmedNotApplied/NotSent` 已结清时给 `DATABASE_WRITE_FAIL`，不更新投影；未返回或 Unknown 先给失败、保留原票和冲突资格。对同原票的后续确证只结清及保护 Reload，`ReconcileMetadata`（321）不会重发、补通知或直接把旧值写到视图。Target 通知由 `LegacyCompletion::CompleteLegacyInt`（`infrastructure/compatibility/events/legacy_completion.cpp:64`）门控。无原票的简易写入重载为占位，实际产品 Provider 接入与效果证据待补。
- **Target 建行和字段收据分别取证。** Adapter 的可执行注册读/建行样板，位于测试工程 `framework/internal/host/primary/legacy_account_store_provider.cpp:41/58/66`，按图像匹配验证原 ICCID/ID/槽/active 等；先写一次，再读原 ICCID，须原写返回 >0 且读回符合原计划才建立 ConfirmedApplied。0 后看到匹配行仍是 Unknown。这个 Host 样板和资料端口的明确效果回执属于不同路径。真实产品 Provider 给出可归属于同一请求的提交、行数、零行与读回证据仍为待证。

### 批次 2B 复跑

使用 2A 已从 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`（树 `bfc1c8d4e56dac7564b282b022dc5ed9f7879024`）归档构建的 `sim_primary_slot_real_test` 和 `sim_test_target_host`。本轮对照归档 Git 状态、构建记录、目标、依赖锁验证和两 ELF SHA-256，执行前后哈希相同。环境为 Linux x86_64/glibc/WSL2 6.18.58.1、Clang 18.1.3、GN 1000、Ninja 1.11.1。统一入口按后端实际发现后运行，用 `--no-incremental-build --full-evidence` 保存二进制/源哈希与 XML。独立 Legacy 7/7、Target 6/6；已登记 Both 场景另跑两端 2/2，Oracle 与后端比对均零差异。总执行 15 例次、13 个不同的后端用例。所有下列用例均有该 SHA 的 TEST_CONFIRMED。

| 目标 / 用例 | 实际断言和边界 |
|---|---|
| Legacy / `RealSimPrimary.AccountMetadataUsesLegacyPredicatesAndFieldCaches` | `primary_initialization_test.cpp:340`。Inner→Manager→Controller，名称按 simId、标签按 ICCID，单列桶。0 可更新 Current，-1 失败，共 7 次 Provider 调用、5 次账户通知代理观测。未改变 mock 持久行，未证明两缓存都更新、稀疏写后错误或公开 IPC。 |
| Legacy / `RealSimPrimary.SparseAccountReloadPreservesLegacyObservation` | 同文件 :619，经 :514，41/49 对两条 Provider 图像与 Historical 丢行，未执行名称写入。 |
| Legacy / `RealSimPrimary.UnknownIccidLabelCanSucceedWithoutChangingAccount` | 同文件 :399。明确无谓词匹配，Mock 返回 0，Inner 仍成功，Current 原账户/标签未改。未观测真实 Provider 提交或权限。 |
| Legacy Host Adapter / `AccountProviderHost.AdapterMatchDistinguishesFailureFromConfirmedNoRow`、`AdapterUsesOneInsertThenReadBackIdentity` | `shutdown_test.cpp:45/110`。分别测 -1、无匹配和命中；一次 Insert、同 ICCID 读回 41。测试 Rdb 代做回传，不证明生产 `int64_t&` 写入、重复游标或关闭。 |
| Legacy Host Adapter / `AccountProviderHost.AdapterFailedWriteWithMatchingReadBackStaysUnknown`、`AdapterDoesNotTurnUnknownReadBackIntoSuccess` | 同文件 :136/158。0 后读回符合计划与 0 后读失败都保留 Unknown，分别有/无身份。未接入业务原票重试或真实 Provider 归因。 |
| Target / `AF2AccountMetadata.LegacyFieldContract` | `c0_topology_integration_test.cpp:4608`。Slot 0、ID 40，模拟明确成功/Rejected，Current 字段修订、重复写行为、7 次写及 5 次通知。Both 比较这项和 Legacy 普通 fixture 的有限观察，未验证同一稀疏 Provider 图像。 |
| Target / `AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding` | 同文件 :4666。权限/槽门槛、失效绑定、名称拒绝，历史已知 ICCID 标签一次写入，未知 ICCID 零写。Host 权限端口及 CD-01 行为。 |
| Target / `AF2AccountMetadata.FieldAndRowIsolationWhileOriginalWriteIsInFlight`、`ReplacementDoesNotReceiveTheOriginalSlotWrite` | 同文件 :4707/4779。单字段/同行隔离、另账号可独立写、换卡确认不污染 56 或历史 41，不通知；Provider 结果由测试端口注入。 |
| Target / `AF2AccountMetadata.UnknownRequiresExactOriginalEvidenceAfterStop` | 同文件 :4746。资料 Unknown 时原字段零重发，错误 attempt 不结清，正确迟到证据结清且不补写投影或补通知。属于资料收据，发现原票留给 P1.1-T03。 |
| Target / `AF2Reload.IndependentViewsValidateCompleteMembershipAndExactRoleIdentity` | 同文件 :5776。失读、错图像、角色成员匹配的接纳边界，未执行名称写入或证明产品读回因果。 |

实跑命令均以 `python3 -B "$TEST/scripts/test.py" run` 开始，指定 `--backend`、`--target`、精确 `--filter`、`--no-incremental-build --full-evidence --out /tmp/sim-migration-b2a/host` 和本轮独立 `--output`。实际过滤和命令见 [复跑命令](/tmp/sim-migration-b2b/replay.sh)，逐项结果见 [Legacy 1](/tmp/sim-migration-b2b/legacy-results/sim-ntv9yzgd/result.json) · [Legacy 2](/tmp/sim-migration-b2b/crud-results/sim-4q_6ran9/result.json) · [Target 1](/tmp/sim-migration-b2b/target-results/sim-4a4u_xc9/result.json) · [Target 2](/tmp/sim-migration-b2b/receipts-results/sim-456c8jhg/result.json) · [Both/Oracle](/tmp/sim-migration-b2b/both-results/sim-nzgoz3hn/result.json) · [构建溯源](/tmp/sim-migration-b2a/build.json) · [ELF 哈希复验](/tmp/sim-migration-b2b/elf-validation.log)。

**T1 `BASELINE_CAPTURED_WITH_GAPS`。T2 `READY_FOR_HOST_CHARACTERIZATION`。** 可使用现有 Host fixture 开工刻画零写前置、原始 -1/0/1、明确稀疏输入和独立收据。涉及公开 native/JS、持久化因果、Provider/产品稀疏数据或真实缺卡通知仍为 NOT_RUN。新用例均为提案，Target 兼容验收中写后错误的期望须等裁决。样板无生产侧写权变更。

**P1.1-T03 首个接续入口。** 从 `TopologyService::ReconcileDiscovery(DiscoveryCallRef)`（`account/topology_service.cpp:351`）与 `DiscoveryObservationLedger::RetryAfterKnownNoEffect`（`account/discovery/discovery_observation_ledger.cpp:138`）起步。首条断言为同一卡、同一 Session/观察序列在原 Insert/Update 效果 Unknown 时再次观察，写次数保持为 1、原 `DiscoveryCallRef` 仍可追溯且无新 Binding；匹配值的无归因读回不得结清。之后另验原票确证后只接纳一次、换卡/Stop 时仅结算旧责任。

复查 `python3 -B /tmp/sim-migration-b1/audit.py`、`python3 -B /tmp/sim-migration-b2b/check.py` 和 `git diff --check` 均通过。开工快照与最终 Git 状态对照仍只有三份成果的未暂存修改，P1.1-T01、P1.1-T03 及既有执行证据保持原记录。

<a id="batch-2c-p1-1-t03"></a>

## 批次 2C P1.1-T03 发现原票恢复

开工在 `main`，本地 HEAD 与跟踪引用为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`。三份成果在 `telephony_core_service/docs/reference_archive/tasks/`，仅有批次 1/2A/2B 已留的未暂存修改。暂存和未跟踪列表均为空。`git diff --name-only 7e4b665bea670307cc7f2d709302cc86cc9a7519 HEAD --` 限于 Legacy SIM、Target、测试、架构裁决和 GN 源表为空。此前执行输入与本轮 HEAD 相同。以下源码按原分析 SHA `7e4b665bea670307cc7f2d709302cc86cc9a7519` 用 `git show` 核对。2B 的 15 例次及名称写后返回的 `DECISION_REQUIRED` 保留原记录。

### 契约和代码闭环

- **Legacy 外部事实 · SOURCE_CONFIRMED。** `services/sim/src/multi_sim_monitor.cpp:324–361` 按槽、已加载/卡状态门控 `InitData`。失败时按余量安排 `INIT_DATA_RETRY_EVENT`。Controller 在 :235、:425 读 ICCID、按原 ICCID 查账户并选更新/建行，之后先取 Current 再尝试 Historical，才进入激活/号码/主卡后续。可观察的是原持久 ID、缓存与加载事件，Monitor 成功后才标已加载并在 observer 存在时通知。结果集上的可见行与建行因果不同，旧接口没有对外发现原票或按列归因机制。读取口径继承 2A，Insert 返回、ID 读回及部分写风险继承 2B。
- **批准设计 · APPROVED_CONTRACT。** AF-1 的 T 私有协议把发现原票和当前观察分开，A 持有初始角色预留，T 同域接纳账户、Binding 和见证，直到 A 的最终处置交还才释放。产品桥缺乏因果证据时必须保留 Unknown，旧观察失效也仍需收原效果。CD-04 约束合法稀疏持久 ID 和分视图读取。M2 的正式模块 Host 结果与 M9 Architecture Ready 候选是历史证据，分别使用各自执行 SHA，产品 Provider、原生接入和写权仍按独立门禁。 [AF-1 T 私有协议](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md#af1-final-topology) · [M2 记录](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/docs/evidence/af2_m2_20261124/README.md) · [M9 记录](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/README.md)
- **原票和发送权 · SOURCE_CONFIRMED。** 下文 Target 源文件相对 `services/multisim/`。从 `infrastructure/assembly/sim_module_factory.cpp:750/765` 进入观察或核对。 `card/runtime/card_observation_runtime.cpp:13/37/91` 验物理槽和应用，SessionRef 带 epoch、slot/applicationKey、bindingGeneration，T 接收再加 observationSequence 和 ICCID。 `account/discovery/discovery_observation_ledger.cpp:32/95/103` 只接纳新观察，按当前应用的 admission 阻同观察，并用 `activeIccids_[iccid]` 保护在途身份。 `account/topology_service.cpp:101–188` 产生 `DiscoveryStoreTicket{observation, admission, bindingRevision}` 和 `DiscoveryCallRef{epoch,admission}`。T 的 `pendingDiscoveries_` 保留原票、匹配结果、计划、原结果和逐列证据（`account/topology_service.h:160`）。Match 后核对 ICCID、已有持久 ID 和当前位置，再取 A 角色 token/revision。发送前同提交域复核 Stop、当前观察和绑定资格，只在授权阶段调用一次 `WriteDiscoveredAccount(plan)`。同 Session 的直接重复先被 `IdentityPublished` 拒绝；即使到 T 层，原 admission/ICCID 占用仍挡住新写。 `RetryAfterKnownNoEffect`（Ledger:138）属于低层规则，正式 `DiscoverAccount/ReconcileDiscovery` 未调用它。
- **归因而非同值 · SOURCE_CONFIRMED。** `ReconcileDiscovery`（Topology:351/389）只接同 epoch、同 admission、非执行态、非歧义的原票。观察重载入口还要匹配整个 Session、序列和 ICCID。 `WaitingMatch` 查原 Match 是否真正返回，结束这次读责任，原票不会续写。 `WaitingEvidence` 要求 Store 通过 `ReadDiscoveryEvidence(call)` 给原操作证据；已取得完整证明可重试接纳而不再读取 Store。 `ContinueDiscovery`（Topology:233）只对相同 call 累加计划掩码内的 applied/notApplied 与 callFinished，旧整数或 `writeConfirmed/effect` 单独不足以提交。全 notApplied 且已返回可无 Binding 结清；全 applied、已返回且 assigned 有效才进入接纳。错 call 或缺证据保持挂账。跨计划位、应用/未应用矛盾、与已接纳 assigned 或计划既有 ID 冲突会置 `ambiguous`，后续普通核对拒绝；互不冲突但混合 applied/notApplied 即使已覆盖全部也不进入任何最终分支，保留责任。累加证明与覆盖位置分开，当前只在一次回报覆盖全部 applied 时记录其 StorePosition。无匹配/重复结果行必须由 Store 证明是否可归因，匹配回读与返回空缺本身不构成完成。
- **发布、预留交还和 API 语义 · SOURCE_CONFIRMED。** 完整原写先由 A 的 `AcceptDiscoveredRoleProjection` 按预留与已分配身份核对，之后 T 持提交锁检查 `CanPublish/CanObserve`，有效才用原 revision `PrepareBinding`。若资格仍有效但位置/身份冲突或 Registry 拒接，票留在 `WaitingEvidence`。 `AccountRegistry::PublishDiscovery`（:95）核对持久 ID/ICCID、更新原视图及读保护，T 随后调用 `BindingIndex::PublishBinding`（:84）一次并保存 `pending.published`。对失效的原观察只提交 Historical 侧的效果记录，传 `historicalOnly` 给 A，不写 Current/Binding。A（`role_assignment/account_role_protocol.h:28/49/68/93`）对相同计划和处置幂等留收据，经 `ConfirmInitialRoleReceipt` 确认后 T 才释放 ICCID 索引并移除原票（Topology:328）。如果 A 尚未交还，`Finalizing` 原票可查；重试只续交还，Binding revision 不变。 `ObserveVerifiedCard` 返回 Session，`DiscoveryAcceptance` 分开给观察受理、原存储结果和 bindingAccepted。 `ReconcileDiscovery=true` 表示自己的票已结清，已过时或全未应用时本来就可能没有 Binding。正常的原观察一直有效且成功接纳时，代码先发布 Binding 再释放，未发现该分支直接清票而跳过发布。A 的布尔收据、原票消失或 Store 回值不能代替 `FindBinding`。
- **Reload 和 Stop · SOURCE_CONFIRMED。** `AcceptAccountReload`（Topology:530/579）校验 view/attempt/epoch/图像，把已知待发现 ID 的槽位、active、可选标签列交给 `AccountRegistry::AcceptReload`（:416/486/515/579）。任何待发现票都会阻止新成员和移除并阻角色整组发布；旧已知成员仍按覆盖、版本与未决列处理。读取不接纳 Binding，也不构造原写收据。 `StopAcceptingAndDrain`（`sim_module_factory.cpp:620/665/683/706/736`）封新观察、写发送和 Reload，但未 Drained 时给原核对和失效入口准入。仍在执行帧里时 `CallbacksStillInFlight`，执行返回后未决 T 票或 A 预留给 `BusinessEffectsUnresolved`，由 `ReadDiscoveryReceipt`、`ReadCloseReceipt().discoveries/assignment.discoveryRoles` 定位。票收据公开阶段、executing、掩码、roleToken、已发布 Binding；不公开私有 ambiguous/assigned 字段。若 Stop 后原会话仍有效，可收原证据并发布原绑定，然后排空。若已失效，仍处理 Historical 和角色处置；所有收据关闭且两次关闭观测稳定后才是 `Drained`。

### 四类场景与最小反例

| 场景 | 已证实的观测 | 仍缺的断言 |
|---|---|---|
| 同一卡同一 Session，原 Store Unknown 后重复观察 | `WrongProofAndPartialEvidence…` 验证原票可查、角色预留 1、同值行不可使核对成功、部分列无 Binding、最终 Store 只写 1。 `KnownCardReinsert…` 验已成功 Session 的直接重复被拒。 | 两项各自为 TEST_CONFIRMED，但 Unknown 窗口内的同一次重复观察组合 NOT_RUN。T2 需要直接重复 `ObserveVerifiedCard`，核实返回空、旧票与 token 不变、写数 1 且无 Binding。 |
| 原写证据可归因且原资格仍有效 | `WrongProofAndPartialEvidence…` 初次证明错 epoch 与部分列，最终补齐后 `Reconcile=true`、`FindBinding` 非空且 revision 1、权责清零，重复核对 false、总写 1。 `CompleteColumnEvidence…` 明确缺 assigned 时禁止 Binding，Stop 后同原票补身份可发布 41。 | 已证正向路径。增强后核对全列首次证明与重复证明前后完整 `BindingRef`、`published` 和原票/角色接续的关键截面。Binding revision 证明一次版本变动，产品发布次数仍需独立取证。 |
| 已替换/已失效，晚到旧证明 | `SameSlotOriginalsRecoverIndependentlyInBothResultOrders` 在同槽不同 ICCID 两种回包顺序中实际查 Binding。旧先结清仍为空，新后结清绑定 41；反序仍保留 41；旧 40 只在 Historical，角色见证 historicalOnly，两个原 Store 写各一次。 | 显式 invalidate 无后继时的旧票结清，以及同 ICCID 新 generation 的续行需独立测试；新旧会话不可共用原票。 |
| 回读不足、角色交还或 Stop | 同值行、错 epoch、缺身份、尚未返回 Match 和在飞写各自有测试。Stop 分别验证 CallbacksStillInFlight、BusinessEffectsUnresolved、原证据结束和 Drained；丢 A 收据时 Binding 可见但责任未结，重复核对不增加写入、不变 revision。Reload 测了过期和 Stop 拦截。 | Unknown 写中插入真实 Reload 再补原证据的联合试验未运行。全未应用、矛盾 assigned/掩码、已返回混合效果、不同 ICCID 宣称同一持久 ID 的责任与诊断仍要定向补证。 |

- **同 ICCID 新 generation 的续行缺口 · SOURCE_CONFIRMED 控制流，组合 NOT_RUN。** 最小反例从公开 Host `SimModule::ObserveVerifiedCard` 出发，槽 1/USIM/g1 的 ICCID X 写入返回 Unknown。槽 1 同应用 g2 仍观察 X，Card 路径先失效 g1、发布 g2 身份，T 的 `BeginStore` 因 `activeIccids_` 拒绝 g2，直接入口忽略未受理结果并返回 g2 Session。给 g1 完整原证据后，g1 只结清 Historical；释放旧 ICCID 预留。再报相同 g2 时， `IdentityPublished(g2)` 仍为真并拒绝。旧票已结清，g2 从未取得 Store 票，Binding 仍为空。这是旧票合法结清、新观察没有 Store 责任接续的边界。Records 的 `PublishRecordIdentity` 对未受理观察会撤销身份发布，现有 `FreshReadCanDiscoverAfterPriorMatchReleasesSameIdentity` 证的是未发写的 Match 窗口和下一次 EF，覆盖不了直接入口的 Unknown 写。交 P1.1-T03 定向复现，完成条件为旧票零重发/零误绑，新 g2 经下一次受支持观察能独立受理且只按 X 的旧持久 ID 绑定一次，或得到明确可追溯的待处理状态。核对入口 `card/runtime/card_observation_runtime.cpp:13–51/115–121`、Ledger:103/119、Topology:291/328，联验 Card 观察负责人。
- **Legacy Rdb 适配缺口 · SOURCE_CONFIRMED 接口断点，产品 NOT_RUN。** Host Legacy Bridge（`test/framework/internal/host/primary/legacy_account_store_provider.cpp:58/66–104`）能读回行并以原返回 >0 且行字段匹配判断 `writeConfirmed/effect`，没有填 `DiscoveryWriteEvidence`；`AccountStoreAdapter(SimRdbHelper&)` 的 `ReadDiscoveryEvidence` 返回空（`account/account_store_adapter.h:52/75`）。把这种结果交给正式 T 时，即使标 ConfirmedApplied 也没有原列掩码，成功发布条件缺失并保留票。零/负写返回、无匹配或重复行同样不能由普通 Match/Reload 归因。初始 Match 的查询失败还有独立边界。桥在 :62 返回 callFinished=false，适配器在 :73 的 Legacy 形态无法补同票的读取完成证据，因此 T 会保留 WaitingMatch、零 Store 写及零 A 预留。保持保守挂账，生产桥需证明原 call 与真实 Store 写的归因及实际返回，再通过公开 `FindBinding` 与 Drain 验收。由 P1.1-T03 联验 P1.1-T02 的 Store 边界，名称部分写裁决继续独立。
- **阻塞处置 · DECISION_REQUIRED。** 同票相互矛盾的证明会永久进入普通核对拒绝路径，完整混合效果也不会自动闭合。原票和 A token 仍可定位，Stop 须报告未结。现行端口维持安全挂账；真实产品要定义可审计的有权处置/隔离，不能把它处理成整组成功或零效果重发。是否支持部分列修复，以及阶段、冲突/身份信息是否需额外公开，留 P1.1-T03 与 Store/Role 负责人验证。

### 批次 2C 复跑

使用先前从 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`（树 `bfc1c8d4e56dac7564b282b022dc5ed9f7879024`）归档重建的两套 ELF。归档开工和运行后状态均空，依赖锁、构建记录、目标及 ELF 哈希相符。Linux x86_64/glibc/WSL2 6.18.58.1，构建工具 Clang 18.1.3/GN 1000/Ninja 1.11.1。Legacy `sim_primary_slot_real_test` SHA-256 `3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3`，Target `sim_test_target_host` 为 `81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b`。使用统一入口 `test.py run --backend <legacy|target> --target <实际目标> --filter <精确名称> --no-incremental-build --full-evidence --out /tmp/sim-migration-b2a/host --output <本批目录>` 发现并执行。**Target 12/12、Legacy 3/3。** 等待交错由 fixture 回调与 future 门控。发现原票无登记 Both 场景，Reload 共用断言也没有本任务的 CLI Both 注册，Both/Oracle、产品与新增用例均 NOT_RUN。 [实际命令](/tmp/sim-migration-b2c/replay.sh) · [Target 结果](/tmp/sim-migration-b2c/target-results/sim-9t2ikwjo/result.json) · [Legacy 结果](/tmp/sim-migration-b2c/legacy-results/sim-_md_3hr1/result.json) · [构建](/tmp/sim-migration-b2a/build.json) · [哈希复验](/tmp/sim-migration-b2c/elf-validation.log)

| 精确用例与位置 | 实际断言与边界 |
|---|---|
| `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding` :1976 | 正式模块，单写/单插入，两视图、Binding 41、原角色见证、票释放和 Drained。首次返回直接确认。 |
| `AF2Discovery.CompleteColumnEvidenceStillNeedsOriginalSubscriptionAfterStop` :1998 | 全列但无 assigned 仍无 Binding，Stop 未结，原票补 41 后绑定，单写，重复 false 并排空。 |
| `AF2Discovery.KnownCardReinsertKeepsIdentityAndRejectsDuplicateAndOldSource` :2021 | 已成功 g1 重复被拒，已知 77 失效/重插，保持身份、版本 +2、旧撤销不动新绑定，两次更新零 Insert。 |
| `AF2Discovery.WrongProofAndPartialEvidenceKeepOriginalUntilAllColumnsAreProven` :2049 | 同值回读、错 epoch 与部分证明不结清，补齐后 `FindBinding` 且 revision 1，单写及预留归零。未在 Unknown 窗口重复观察。 |
| `AF2Discovery.SameSlotOriginalsRecoverIndependentlyInBothResultOrders` :2085 | 不同 ICCID 原票独立、两顺序，旧先空、新后 41；旧 40 仅 Historical，A 见证及最终排空。 |
| `AF2Discovery.UnreturnedMatchKeepsOriginalAndNeverAuthorizesWrite` :2131 | WaitingMatch 与 Stop，ReadReturned 后结清，零写、零 A 预留、无 Binding。 |
| `AF2Discovery.StopBeforeSendGrantSealsNewWork` :2150、`StopWhileWriteExecutesWaitsForRealReturnAndAllowsOriginalDisposition` :2163 | Match 中封发送时零写/空绑定；写已执行用 promise 控时，提前核对失败且拒新，真正返回后仍有效的原绑定可见、一次写、Drained。 |
| `AF2Discovery.LostRoleReceiptIsReReadWithoutReplayingPublishOrWrite` :2188、`ReconcileUsesOriginalConfirmedStoreProofAfterRoleDeferral` :2208 | 真实 Topology/A 与注入 drop/refuse，前者 Finalizing 已有 published、Binding revision 不动，后者 WaitingEvidence 后补发布，第二次只结清角色；各一次写。两项使用 Topology fixture，无模块 Stop 断言。 |
| `AF2Iccid.FreshReadCanDiscoverAfterPriorMatchReleasesSameIdentity` :1807 | 真实 Records 重读，在旧 Match 未发写时零 Binding，原票释放后新 EF 重新进发现，一次写后确有 Binding。未验证 g2 的直接 verified 入口。 |
| `AF2Reload.LaterAttemptAndStopPreventAnInFlightReadFromPublishing` :5850 | 同 view 新票压旧、Stop 拒新和撤销原读接纳，Account 不清空；本例不含 pending discovery write。 |
| `AccountProviderHost.AdapterFailedWriteWithMatchingReadBackStaysUnknown` :136、`AdapterDoesNotTurnUnknownReadBackIntoSuccess` :158 | 原写返回 0 加同值读回或读失败，均 Unknown，不同 assigned 可见性；仅 Legacy 链接的桥隔离测试。 |
| `RealSimPrimary.SparseAccountReloadPreservesLegacyObservation` :619 | 真实 Legacy Controller 的 Current 与历史持久归属/稀疏丢行，fixture 无活体发现原票断言。 |

Target 行号为 `test/cases/target/primary/c0_topology_integration_test.cpp`，Legacy 为 `test/cases/internal/shutdown_test.cpp` 或 `primary_initialization_test.cpp`，均位于 `services/multisim/` 下。原始 XML、逐例日志和源码/ELF 哈希在各报告的 backend/target 子目录。

### P1.1 收口状态与下一审计

| 任务 | T1 已确认 | 可开展的 T2 | 进入 T3 的缺项 |
|---|---|---|---|
| P1.1-T01 | 三个查询入口的检查顺序、返回和 Current/Historical 读关系，CD-04 读取差分。 | 确定性查询、稀疏输入和分视图测试。 | Legacy 未加载/inactive/私有 out，Target 对等回包，歧义记录及产品权限/IPC/EXT 证据。 |
| P1.1-T02 | 单列 Provider 写入、两个缓存写序、错误/通知，以及读/Insert/解绑界线。 | 普通 -1/0/1、零写前置、稀疏组合和对照收据。 | Legacy 稀疏已写仍报错的组合、真实 Provider 归因和公开回包，写后返回/通知的独立裁决。 |
| P1.1-T03 | 原票、逐列证据、A 角色交还、当前/失效的 Binding 与 Stop 路径，已有正反向实体绑定断言。T1 `BASELINE_CAPTURED_WITH_GAPS`。 | `READY_FOR_HOST_CHARACTERIZATION`，先补 Unknown 窗口重复、同 ICCID 新代次、原票单次 Binding、Reload/Stop 的最小试验。现有 2B 字段证据支持本批取证。 | 硬前置 P1.1-T02 维持，需补两个组合缺口及其修复验收，补产品 Store 原票归因与歧义处置。保持 WU 现有写权。 |

**下一项可独立审计为 P2.1-T02 的 T1。** 从 Legacy `SimStateHandle::ProcessIccCardState`（`services/sim/src/sim_state_handle.cpp:404`）对照 Target `CardObservationRuntime::InvalidateVerifiedCard`（:144）及 `TopologyService::AcceptCardSessionInvalidation`（:447）。首条断言为同槽 g2 已接纳后，晚到的 g1 失效不撤 g2 的 Binding，也不影响邻槽。另区分软件映射触发的 ABSENT 与真实拔卡。本批停在 P1.1-T03。

复查运行了 `python3 -B /tmp/sim-migration-b1/audit.py`、`python3 -B /tmp/sim-migration-b2c/check.py` 和 `git diff --check`。结构检查无发现，专项核验通过 20 个固定源码锚点、15 份逐例 XML 与双后端 ELF 哈希、四类场景和五项未注册提案。与开工的 `git status --porcelain=v2 --branch --untracked-files=all` 及文件快照对照，改动仅在三份成果，先前各批证据和暂存状态均保留。

<a id="batch-2d-p2-1-t02"></a>

## 批次 2D P2.1-T02 拔卡、映射与会话代次隔离

开工分支 `main`，本地 HEAD 与跟踪引用 `origin/main` 为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`，树 `bfc1c8d4e56dac7564b282b022dc5ed9f7879024`。开工仅有前三份成果的未暂存改动，暂存和未跟踪列表均为空。原分析 SHA `7e4b665bea670307cc7f2d709302cc86cc9a7519` 到 HEAD 的定向 diff 在本任务涉及的 Legacy SIM/Core、Target、测试、架构和 GN 中为空。批次 2C 执行提交与本轮相同。下文源码锚点均用原分析 SHA，测试结果单列执行 SHA。P2.1-T02 无新增硬前置，沿用 M9；`CardObservationSink` 的来源契约变更由 Card 与 Account 共同维护，产品接线及通知验收分别接 P6.3-T02、P6.4-T01。卡态枚举、锁因与查询回包矩阵余项归 P2.1-T01，卡型 Records/LOADED 分支续归 P2.4-T01。

### Legacy 卡态、清理及输出

- **设备状态输入 · SOURCE_CONFIRMED。** `services/sim/src/sim_state_handle.cpp:127/537/559/878` 注册 RIL 状态和 Radio 状态事件。普通查询或实时查询在请求时分配 `++statusRequest_`，响应回到 `GetSimCardData`（:640）。先拦正序号小于 `appliedStatus_`、再拦 SenseSwitch、空或错误载荷，最后核对指定 ICCID。错误载荷仅走双 Modem、已启用 vSIM 且非 vSIM 槽的窄分支，以原类型/当前缓存 ICCID 合成 ABSENT。通过过滤后才推进正序号水位并为实时响应写成功，然后调用状态写点。相同序号以及零序号未由该比较拒绝。SenseSwitch 普通查询与回复均受过滤；Primary 控制器在切换开始置位，完成清除，非用户路径补查询与刷新（`multi_sim_controller.cpp:1429/1469/1522`）。软件、Radio unavailable 直达路径另述。
- **ABSENT 和重复 · SOURCE_CONFIRMED。** `ProcessIccCardState`（:404）先按 ICCID 变化或跨 ABSENT 增本地 `cardEpoch_`，写原始 `iccState_`，卡型变化独立发布。状态转换锁内更新 modem 初始化标志，raw status 变化时更新对外 ICCID/状态并发送公共状态事件。同 raw READY 而 ICCID 变化时，原始 ICCID 和 epoch 先改，公开 iccid_ 会沿用原值，晚回/同态换卡组合留 T2；随后释放锁，初始化匹配诊断并写 `oldSimStatus_`。进入 ABSENT 向 Core/Manager 同步请求复位 Monitor 的账户 loaded 和重试预算，可选触发 eSIM 验证复位、EXT PIN 缓存；复位结果被忽略。接着调用 `RADIO_SIM_STATE_CHANGE` Observer，ICCID 尚非空才另发 `RADIO_SIM_ICCID_LOADED`，再调用 Registry、最后 EXT 热插拔。该顺序指调用或入队，Monitor 的后续消费另有事件段。重复 raw ABSENT 不重走 loaded 重置、状态变化 Observer 或热插拔；卡型改变仍可出卡型通知，Registry 先前 IPC 连接失败留 `needReupdate_` 时可重发。Registry 重新上线也有独立回调重发（`multi_sim_monitor.cpp:499/897`）。`cardEpoch_` 在 PIN 结果处另外核对（Handle:208/747）；卡态查询走请求水位。
- **查询与 UNKNOWN · SOURCE_CONFIRMED。** `HasSimCard` 检查原始状态，ABSENT 或 eSIM 的 UNKNOWN 视为无卡。Manager 按同一有卡门槛合成 NOT_PRESENT/ICC_CARD_ABSENT 成功值；`GetCardType` 无卡返回 NO_SIM_CARD。物理卡正常 UNKNOWN 读取外部 UNKNOWN，公共事件发布 NOT_READY。设备 UNKNOWN 在 eSIM 加已初始化时可维持 modem ready，原状态为 READY 时触发主卡重查；其余会清 modem ready。Radio unavailable（Handle:1161）先清 modem ready，只有当前 raw 非 ABSENT 才填空 ICCID/未知型 UNKNOWN，绕过状态回复过滤。Monitor（`multi_sim_monitor.cpp:118/388/842`）用事件槽重读当时公开状态。ABSENT 或 UNKNOWN 且 modem 已初始化走完整清理；UNKNOWN 且主卡切换中仅清卡文件和账户 loaded；其他 UNKNOWN 不走这两类清理。进入末尾仍可能重查 Primary 并通知账户。公开 LOADED 还有独立的 `IccFile::NotifyRegistrySimState`（`icc_file.cpp:777`）先经 StateManager 写 Handle，再发 Registry；SIM 通路由 `sim_file.cpp:251–275` 的文件完成/映射参数门槛控制。Registry 状态、账户通知及 Card 文件 loaded 是不同观测。
- **映射来源和部分效果 · SOURCE_CONFIRMED。** `frameworks/native/src/core_manager_inner.cpp:2760` 直接委托 Manager。 `sim_manager.cpp:1608` 先作 Read lease/有卡/依赖检查，分别可返 LOCAL_PTR_NULL、NO_SIM_CARD、INVALID_VALUE。然后先置 `isSimSlotsMapping_[slot]`，再由 StateManager:632 构造 `SetIccCardState`（Handle:1206）的未知卡型、空 ICCID、modemInitDone=true 的软件 ABSENT，走同一状态写点，完成即回成功。该调用不发 RIL、无映射事务/完成标识，也不更新状态请求水位。若第二次判定时 Handle 缺失，StateManager 返回 LOCAL_PTR_NULL，Manager 原位标志无回滚；初始 HasSimCard 已会检查 Handle，故“标志已置后 Handle 缺失”需有中间生命周期变化或可控测试注入。正常宿主 Stop/lease 下产品能否出现该窗口保持未证；不要用开工时就缺 Handle 来假造部分效果。Registry/Monitor 后续失败也不反向改变本调用返回。
- **随后到达的最小反例 · SOURCE_CONFIRMED 路径，组合 NOT_RUN。** 物理 READY X 已提交，普通 RIL 请求 seq=k 在发起时保存 READY X 且 k 大于已接纳水位。先执行软件 ABSENT，再在无 SenseSwitch/指定 ICCID 拒绝且未到达更高设备回复时释放旧 k。软件路径只更新本地 Card epoch，旧 status 回复校验只用请求序号，故旧 READY 可重写公开状态并再触发 READY、状态/ICCID Observer 和 Registry。若以更高序号的真设备回复先占水位，旧 k 才被序号挡住。现有 DEFECT 用例验证后一种，前一种交 P2.1-T02 定向刻画。Monitor 的异步 Refresh 会重读当前状态，T2 要分别在清理已执行和清理事件尚未消费的时点观察，不能从 Observer 入队推断 Provider 已清理。
- **清理写点 · SOURCE_CONFIRMED。** Monitor 完整分支先 `SimFileManager::ClearData`，Records（`icc_file.cpp:804`）重置文件 loaded/IMSI/ICCID/号码等，再 `MultiSimController::ForgetAllData(slot)`（:151），最后分别重读 Current/Historical（:742/:768）、复位 Primary 重试及 loaded/重试预算。按原槽命中的 Provider Update 始终把 SLOT_INDEX 置 INVALID_VALUE；标签受卡型、MEP、全局映射参数和每槽标志门控，TSTS 槽 2 可强制清标签。active 受全局映射参数和 vSIM 条件控制，允许写时写 **ACTIVE**（保留历史账户而解除原位置）。每槽标志在尝试 Provider 前消费；helper 尚缺时则在消费前返回。Provider 或查询失败无事务回滚，已执行 ClearData/标志消费仍可见；失败重读保留旧缓存、可排保护重试，Monitor 不依返回阻断 `NotifySimAccountChanged`（:800，应用账户回调后 UpdateIccAccount，受 Callback lease）。系统参数 `persist.telephony.is_simslots_mapping` 与每槽软件标志是两种输入，仓内查得 Controller 与 SIM File 读点，真实参数写入端留产品取证。 [映射行为裁定索引 SIM-031.c](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sim-031-c)

### Target 的接纳和实际写点

- **已签收边界 · APPROVED_CONTRACT。** Card 签发和撤销受影响应用的 Session，Account 在提交域撤销原 Binding；历史账户、邻槽以及无关应用保持原资格。可信撤销匹配原来源，重新接纳经空位水位推进。单独的软件 ABSENT、Profile 返回或 ICCID 相同均不能证明物理换卡。来源缺号或暂缺可信证据需保留原修订并暂停相关新业务。旧回包的关联来自发送时上下文；无代次的 unsolicited 观察需要原来源和可达重查。批准设计的 `MappingTransition` 由映射入口携原因送给 Card，Card 写原公开态，Account 持过程标志及关联的账户清理，兼容出口承接原通知节点。 [AF-1 来源撤权](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/architecture/SIM_Target_Architecture_Design_v1.2.md#af1-final-target) · [SIM-031.c](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sim-031-c)
- **进入 Card · SOURCE_CONFIRMED。** 以下 Target 路径相对 `services/multisim/`。`infrastructure/assembly/sim_module_factory.cpp:56/743/750/758` 实际装配 `CardObservationRuntime`，对观察先作 Module lease，对原失效用允许关闭处理中原责任的 lease。入口由调用者提供槽、应用键、generation，模块补自身 epoch，发现另需非空 ICCID。 `card/runtime/card_observation_runtime.cpp:13/37` 在 Card 锁内校验物理槽、应用键、代次和序号余量。 `card/state/session_registry.cpp:36/48/54/112` 以槽+应用存 Session 和最高代次，旧代次只允许完全相同且仍在位的应用观察幂等。新同应用 g2 先向 Account 同步提交原 g1 的失效，再擦 g1、发布 g2；显式失效（Card:144）在同一把锁内从 `StillCurrent` 到最终删除再核原元组，旧 g1 在读取/准入就返回 false，尚未进入 T。 `ObserveVerifiedCard` 在释放 Card 锁前登记原观察，之后才调用长 Store 路径。同槽其他应用可有独立 Session；Binding 已有来源时 T 的 CanObserve 限对应应用。R 的 `HasVerifiedCard` 只判断有任一 Session，不能代替物理有卡、IdentityPublished 或 Binding。
- **进入 Account 与提交 · SOURCE_CONFIRMED。** `account/topology_requests.h:124` 的失效包只带原 Session 和观察序号，无 raw state、来源原因或映射票。 `TopologyService::AcceptCardSessionInvalidation`（`account/topology_service.cpp:447`）持同一个 commitLock 判定 Ledger（`account/discovery/discovery_observation_ledger.cpp:51`）并调用 BindingIndex，无判定后解锁的写窗口。Ledger 先验 epoch 和非零序号；同应用若已有记录，须更大序号及完全相同 Session，旧 g1 即便人为给大序号也不能抹 g2。无记录可留 tombstone；针对同键同已失效会话的更高序号可再记 tombstone，Binding 不重复撤。 `BindingIndex::InvalidateSource`（:99）再比原 slot、epoch、应用、generation，以同域当下 BindingRef 查询匹配订阅和 revision，:118 清 source 与 Binding、空位置水位 +1。发现真正接纳前另核原观察和 Binding revision（Topology:287–319，Ledger:95 与 ledger.h:49），迟到 Store 确证仅可能结原历史责任，边界见 P1.1-T03。 `AcceptCardRemoval(BindingRef)`（Topology:454）是按键独立入口；已见 Host 测试消费者，不能当成设备失效桥。显式会话失效路径没有 Provider 写、AccountRegistry 清理、角色/参数更新或对外通知。单次可信撤销可令 FindBinding 空，同时 Account 的 Current/Historical 仍可读；查询是否暴露业务无卡由各兼容入口负责。
- **公开状态与映射接纳缺口 · BLOCKED 产品。** 正式 Host Module 的 `ReadLockState(session)` 经 Card 锁读原 Session 的 Unknown/Locked/NotReady，能够验证原 Session 已消失；没有经该模块发布公开 READY/ABSENT/LOADED 或旧 Registry/Observer 通道。 `card/runtime/card_runtime.cpp:34/44` 的原生产适配草案也在失效消息中只送原 Session+序列，未纳入 `sim_target_sources.gni` 或正式 Module。适用窄路径未发现 Target 的 RIL 卡态、SenseSwitch、映射软件原因或 Registry 接线；当前 Ledger 检验递增和身份，未证明设备侧连续来源、缺号暂停或映射事务已完成。Primary 的路由快照验证经 `device/resource/resource_radio_runtime.cpp:125` 读当前 Modem，属于路由观察；`TopologyService::BeginRouteMapping`（:47）为未接入异常出口。不能从路由快照、Host Session 或 Binding 消失推导公开卡态与通知。此缺口由 P2.1-T02 协同 Account 来源端口、P6.3-T02/P6.4-T01 取真实接线；软件 ABSENT 映射后旧设备回复由何种原生关联/重查保护保持待证。P1.1-T03 的同 ICCID 旧票结清后 g2 续行仍由原任务跟踪。

### 四类场景

| 场景 | 已证实的观测 | 还须区分的断言 |
|---|---|---|
| 同槽 g1 → g2 已绑定，g1 晚失效 | TEST_CONFIRMED Target 直接旧 Session 拒绝，g2 保持原 77；旧 EF 晚回不能发布身份。Legacy 旧 READY 在更高新卡设备序号到达后不改新卡公开 LOCKED。 | 槽 0 的完整 Binding/Session 以及 g2 的完整 BindingRef、锁态在旧消息前后对比仍 NOT_RUN；Legacy 现有案例主验单槽末态。无 Target 公开状态/通知端口，产品反向断言 BLOCKED。 |
| 当前 g2 可信失效 | TEST_CONFIRMED 单槽当前 g1 确认失效后实际 FindBinding 为空、Historical 可读且名称查询无卡；另一测试验证同槽 ISIM 失效不清 USIM Binding。两个已绑定槽按序换位置已有稀疏账户回归。 | 指定当前 g2 二次失效的精确水位、旧兼容输出调用次数、邻槽与跨视图不动仍要联合验。名称用例的通知计数来自之后的标签写，不给拔卡归因。 |
| 软件映射 ABSENT 后旧设备观察晚到 | SOURCE_CONFIRMED Legacy 的置标志、软件 ABSENT 和后继清理分支。Target 复跑只验注入当前 Modem 路由与 Primary 回包。 | Legacy k 在无较新设备响应时可重新 READY 的最小反例及标志部分失败的组合 NOT_RUN；产品映射来源和 Target 真实通知 BLOCKED。 |
| UNKNOWN、过滤、重复 ABSENT 和换卡 | SOURCE_CONFIRMED 原始态/公开态/loaded 的不同写轴。TEST_CONFIRMED 当前错误与重复 READY 的测试到达终态，另一槽 PIN 不妨碍真实 ABSENT。 | 指定 ICCID/SenseSwitch 抑制所有状态副作用、重复 ABSENT 无常规通知但只重试 Registry、UNKNOWN 各清理条件的计数及邻卡观测未联验。 |

### 复跑与 T2 提案

在归档 `/tmp/sim-migration-b2a/input` 验证 HEAD、树与归档状态，复用 2A 的 GN/依赖锁定。Target 使用原归档 ELF，Legacy `sim_test_host` 用同一归档按 GN 增量构建（22 CXX、1 LINK，未重生成源表）。Linux x86_64/glibc/WSL2 6.18.58.1，Clang 18.1.3、GN 1000、Ninja 1.11.1。执行 SHA 为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`；源表 `services/multisim/test/cases/sources.gni:2/21/45`、Host GN `test/framework/internal/host/BUILD.gn:49/459/530`。两套分别用 `test.py list` 发现与 `test.py run --no-incremental-build --full-evidence` 执行精确过滤。**Target 6/6、Legacy 4/4。** Target ELF SHA-256 `81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b`，Legacy ELF SHA-256 `9bb714bedaf7227638ba02a354d71268e5d70c149d31fcf423f37707be0ee0c4`，执行记录的二进制与源码哈希可核。旧结果和覆盖按各批单列。现有配置无适用的同一已登记卡态失效/软件映射 Scenario，Both/Oracle 为 NOT_RUN。 [实际命令](/tmp/sim-migration-b2d/replay.sh) · [Legacy 构建](/tmp/sim-migration-b2d/legacy-build/sim-vu0vf7xu/build.json) · [Target 构建](/tmp/sim-migration-b2a/build.json) · [Target 结果](/tmp/sim-migration-b2d/target-results/sim-_n9g3tdl/result.json) · [Legacy 结果](/tmp/sim-migration-b2d/legacy-results/sim-kbrtrpvb/result.json)

| 用例 | 实际断言与证据边界 |
|---|---|
| `AF2Discovery.KnownCardReinsertKeepsIdentityAndRejectsDuplicateAndOldSource` :2021 | 同槽先 USIM g1 绑定 77；重复拒绝，ISIM 无法抢占，失效 ISIM 时 USIM revision 保持；真实失效 g1 清 Binding 并保留历史；g2 同 ID revision +2，g1 晚失效 false 后仍读 77。缺完整 g2 BindingRef、Session、邻槽及通知对照。 |
| `AF2Discovery.ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding` :1481 | `ObserveCardApplication` 可先建会话，g1 late identity 无 Store/Binding，g2 身份完成后绑定 41；没有“g1 已绑定、g2 再接续”或邻槽输入。 |
| `AF2Iccid.ReplacedApplicationCannotPublishOldIdentity` :1907 | 可控旧 EF 在 g2 后到达可结传输，旧/新的 ICCID Records 均空，零写，无 Binding；正式 g2 EF 完成后单写并有 Binding。无旧设备状态响应或映射原因。 |
| `AF2Reload.SparseAccountsRebindToTheObservedApplications` :5608 | 两槽两个 ID 41/49 经显式失效、重新观察、交换位置和 Reload，查真实 Binding、两视图和最终持久记录。只验顺序互换，无旧观察和一次只移除一个槽的联合断言。 |
| `AF2Module.AlreadyPrimaryUsesLiveModemMappingAfterEndpointRemap` :1066 | fixture 预置槽与 RIL instance 的交换配置，查询实际 Primary 分支给 {0, -1}、零设备命令。无软件 ABSENT 事件、会话失效或映射前后 Binding 比较。 |
| `AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding` :4666 | 显式当前失效后槽 1 Binding 空，名称查询/写入回 NO_SIM_CARD；已绑定的历史身份仍可按 ICCID 写标签。Provider 写一次、账户通知一次来自后续写标签，未单独截取失效时点的通知次数。 |
| `SimAdvancedTest.DEFECT_001_StaleReadyAfterRemoval` :58 | 旧 READY 请求已在途，用回复选择器先交付真实设备 ABSENT，再送旧 READY，公开态保持 ABSENT。单槽，无映射标志、账户或 Registry 次数断言。 |
| `SessionLifecycle.DEFECT_002_ReadyReplyFromReplacedCard` :135 | 真实 ABSENT 再新 PIN 锁卡回复，旧 READY 晚到，两截面维持新 LOCKED。单槽，只核快照，未验证迟到阶段是否零通知。 |
| `SessionLifecycle.DUAL_002_PinWhileOtherCardRemoved` :121 | 以 PIN 回调门控，槽 1 拔卡、槽 0 正常完成 PIN 并变 READY。证明两槽公开末态与解锁可完成，未观察账户/中间通知。 |
| `SimAdvancedTest.RIL_001_DuplicateAndError` :44 | RIL 错误作为观察，随后正确 READY 再重复交付，末态 READY。无错误前后强相等断言、无重复通知计数，未覆盖重复 ABSENT。 |

Target 源位置为 `test/cases/target/primary/c0_topology_integration_test.cpp`。Legacy 为 `test/cases/response_test.cpp`、`test/cases/lifecycle_test.cpp`。Legacy `StateProtocol` 用真实 `SimStateManager/Handle`，观测生产 Registry 调用的 Host spy；不含真实 DataShare、Target Session 或 Binding。本批 trace 中的回包交错由 `RespondMatching`、`Settle`、EF 逐段响应及 PIN 回调门控，无任意 sleep。

T1 为 `BASELINE_CAPTURED_WITH_GAPS`，T2 为 `READY_FOR_HOST_CHARACTERIZATION`。五项用例均为 `PROPOSAL_NOT_RUN`，fixture、双槽数据、事件顺序、断点和注册后命令列在任务 JSON 的 `t2_proposals`。Target 的代次隔离、自身可信失效及 Legacy 过滤刻画可先开工。Legacy 映射窗口和后置 Provider 失败可用受控 Host 补证；其中 Handle 缺失的生产可达性单列，模拟错误只证调用顺序。产品映射来源、真实公开通知与对等 Both 维持 BLOCKED 或 NOT_RUN。T3 需要补齐两槽精确反向断言、复现映射窗口、确认来源及通知端口的维护边界，涉及改变 Legacy 外部行为时先按兼容裁决流程确认。2C 的发现续行和 2B 已登记的写后返回裁决各沿原任务。

**下一项可独立审计为 P2.1-T01 的 T1。** 从 `SimStateHandle::HasSimCard`（`services/sim/src/sim_state_handle.cpp:165`）、`SimManager::GetSimState/GetSimIccStatus/GetCardType`（:208/219/230）和 Core 投影起步。首条断言为同一个 raw UNKNOWN 在物理卡与 eSIM 下分别如何投影到 HasSimCard、公开状态、ICC 状态和类型 out，同时用 Registry 捕获同一次原 UNKNOWN 输出。此处停在 P2.1-T02。

复查执行 `python3 -B /tmp/sim-migration-b1/audit.py`、`python3 -B /tmp/sim-migration-b2d/check.py` 和 `git diff --check`，均通过。专项核验对照开工快照，覆盖 34 个 Legacy 锚点、20 个 Target 锚点、四类场景、五项未注册提案、10 份逐例 XML 与双后端 ELF 哈希。工作区仍仅三份成果未暂存，先前各批记录保留。

<a id="batch-2f1-p2-1-t01"></a>

## 批次 2F 第一段 P2.1-T01 卡态、锁因与卡型查询

开工分支 `main`，本地 HEAD 和跟踪引用 `origin/main` 为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`，树 `bfc1c8d4e56dac7564b282b022dc5ed9f7879024`。只有三份成果的原有未暂存修改，暂存与未跟踪列表均空。从原分析 SHA `7e4b665bea670307cc7f2d709302cc86cc9a7519` 到 HEAD，SIM/Core/RIL、Native 接口、状态/观察相关 Target、测试、GN 与架构的定向 diff 为空。本节源码锚点均指原分析 SHA，复跑另记实际输入 SHA。当前硬前置仍仅 M9，保持既有接口和写权。映射晚回、Session 失效与 Binding 撤销续归 P2.1-T02。

### 查询入口与输出哨兵

下表 `OK`、`PTR`、`INVALID`、`NO_CARD`、`IPC` 分别指 `TELEPHONY_ERR_SUCCESS`、`TELEPHONY_ERR_LOCAL_PTR_NULL`、`TELEPHONY_ERR_SLOTID_INVALID`、`TELEPHONY_ERR_NO_SIM_CARD`、`TELEPHONY_ERR_IPC_CONNECT_STUB_FAIL`。除另标，均为 SOURCE_CONFIRMED。

| 入口 | 校验顺序、读取、返回及 out | 固定源码位置 |
|---|---|---|
| Manager `HasSimCard` | Read lease → Manager 共享锁 → 槽属于 `[0,slotCount_)` 且有 StateManager → StateManager 单独加锁读 Handle raw。拒绝入场、非法槽或 StateManager 缺失返 PTR 并保留 bool。StateManager 在但 Handle 缺失或报告无卡时 OK，**原 bool 保持**，只有有卡才写 true。 `HasSimCardInner` 自备 false 并忽略业务码。 | `services/sim/src/sim_manager.cpp:186/201/1374`；`sim_state_manager.cpp:82`；`sim_state_handle.cpp:165` |
| Manager `GetSimState/GetSimIccStatus/GetCardType` | 各自先 Read lease，拒绝均 PTR、out 不动。随后走 HasSimCardInner，false 时前两项各 OK 并写 NOT_PRESENT/ICC_CARD_ABSENT，类型 NO_CARD 并保留 out。true 时分别从 StateManager 的独立锁段读取 `externalState_`、`oldSimStatus_`、`externalType_`，OK 并赋值。StateManager 直接调用在 Handle 缺失时各有 UNKNOWN 默认；这些默认不等同 Manager 的无卡投影。同步 getter 无状态通知。eSIM 判定本身可能读 ATR/产品支持，支持探测可读 EID、缓存支持位。 | `sim_manager.cpp:208/219/230`；`sim_state_manager.cpp:92/102/130`；`sim_state_handle.cpp:175/180/190`；`esim_file.cpp:1588` |
| 内部 `CoreManagerInner` 与 STK | Inner 四入口只检查共享 Manager 指针，再透传，不带 Stub/Proxy 能力门。 `GetSimIccStatus` 在 `ISimManager` 和 Inner，未见公开 Core IPC/Client 对应交易。STK 的实际状态变更/加锁消费者直接读 StateManager ICC，绕过 Manager 的 eSIM 或无卡合成，使用与 ABSENT 的数值比较。 | `frameworks/native/src/core_manager_inner.cpp:2404/2413/2422/2431`；`interfaces/innerkits/include/i_sim_manager.h:38`；`services/sim/src/stk_controller.cpp:203/352` |
| 外部 HasSimCard / GetSimState | Stub 先校验描述符，读取 slot/callback，Core 转同名 CoreServiceSim。先 Manager/Callback 非空（PTR）、再第三槽调用者能力门（INVALID）、再入队（失败 PTR）。其余槽由各层各自检查，能力门本身只特判数值 3。Stub 同步 parcel 仅写入队码，写不成走 WRITE_REPLY_FAIL。任务实际执行才初始化 bool=false 或 state=UNKNOWN 并弱引用读取 Manager，过期 IPC；回调首字段业务码，仅 OK 带值。Client 等待并只在业务 OK 更新自身 out，超时/连接失败保留。Proxy 单独给 GetSimState 作有效槽范围门；HasSimCard 不作同样的范围预查。 | `services/core/src/core_service_stub.cpp:327/661/673`；`core_service.cpp:478/483`；`core_service_sim.cpp:71/121/149`；`common/capability_mgr/src/multi_sims_capability_manager.cpp:28`；`frameworks/native/src/core_service_proxy.cpp:575/604/1490`；`core_service_client.cpp:326/364` |
| 外部 GetCardType | 同步 CoreServiceSim 先 Manager 再第三槽能力门，委托 Manager，无 callback。Stub 内置类型哨兵 UNKNOWN_CARD，仅业务 OK 附类型，Proxy 仅业务 OK 赋 caller out。无和 GetSimState 相同的 Proxy 范围前置。确认无卡与不可见第三槽的不同业务码，传输失败独立。 | `core_service_stub.cpp:700`；`core_service.cpp:493`；`core_service_sim.cpp:196`；`core_service_proxy.cpp:663`；`core_service_client.cpp:1449` |

`CoreServiceProxy::GetSimState`（:632–633）把一次 `reply.ReadInt32()` 放进日志参数，再读取一次作为返回。仓内日志宏会传参数给 `HILOG_IMPL`，实际求值与 parcel 读空行为需对应原生构建实测。若日志实参被求值，第一次消费入队码，返回读取的将是下一字段。源码确认两次调用点，产品返回未实测。归 P2.1-T01/P6.3-T02 获取 parcel 单值、日志配置与回包；此前直连 Host 结果不覆盖此处。

### 设备接纳、状态快照和通知

- `TelRilSim::SimStateUpdated` 发状态变化事件（`services/tel_ril/src/tel_ril_sim.cpp:32`），Handle 发 GetSimStatus 再接响应（`sim_state_handle.cpp:537/559/878`）。RIL 源码有 `CardStatusInfo` 和带 ICCID 的 `SimCardStatusInfo` 两个具体出口（`tel_ril_sim.cpp:151/159/510/524`）。本任务按 Handle 实际读取的 `SimCardStatusInfo/RadioResponseInfo` 取证，Host 注入前者。产品回包版本与真实发送关联仍需实测。Handle（:640）依次检查正的过旧请求序号、SenseSwitch、载荷/窄 vSIM 错误转换和指定 ICCID，随后推进已接纳序号。拒绝路径不进入状态写点；软件 ABSENT 的另一路径见 2D。
- `ProcessIccCardState`（:404）先写 raw，ICCID 变化或跨 ABSENT 推本地 epoch。卡型变化先写 `externalType_`、独立发 CARD_TYPE_CHANGE，随后在 `simStateInitMutex_` 内更新 modem 初始化和切换状态。raw 状态变化刷新公开 ICCID 与 `externalState_`，发专门 READY/LOCKED/SIMLOCK Observer 和公共事件。释放该锁后才写 `oldSimStatus_`，再做 ABSENT 清理、发 STATE_CHANGE 和可选 ICCID_LOADED，以当时外部类型/状态及本次 reason 触发 Registry，并调用可选 EXT。Registry 的 reason 缓存到 :485 才写。重复 raw 状态不重新写公开状态/ICCID，独立卡型变化仍可能通知；`needReupdate_` 命中 IPC 连接错误时允许 Registry 重发，另有 Registry 重连触发（`multi_sim_monitor.cpp:499/897`）。
- Handle 公共事件（:834）为 sticky、unordered，载荷是事件名/原状态码（UNKNOWN 对应 NOT_READY）和空字符串。Registry（:483）单独发 `{slot,externalType,externalState,reason}`；STATE_CHANGE Observer 送槽，接收者随后可重读当前状态。专用 SIMLOCK、CARD_TYPE_CHANGE 是另一 Observer 事件。注册 READY、LOCKED 或 ICCID_LOADED 的订阅在已有对应状态时可补发（:1060）。`IccFile::NotifyRegistrySimState`（`icc_file.cpp:777`）经 StateManager 写同一公开态，并独立发 LOADED 通知；原始状态与 ICC 状态不随此写变，文件完成细节留 P2.4-T01。
- **非同一快照。** Core 异步 getter 在执行时读取，排队间可到新设备观察。Manager 的有卡判断和业务 getter 是分开的 StateManager 锁段；Handle 的 raw/type 写、公开态与 oldSimStatus_ 写之间可插入读。例：READY→ABSENT 已写 raw 后查询会走无卡投影，即使 Registry 还未发布；READY→PIN 在公开态已 LOCKED 而 oldSimStatus_ 尚未更新时，ICC 查询仍可取原 READY。另一个稳定分离是成功 PIN/PUK 将公开态直接改 NOT_READY 但 raw/oldSimStatus/Registry reason 保持原值，直到独立状态观察。具体调度组合 NOT_RUN，测试应用可控回调和快照边界。
- **两个 eSIM 判断。** 查询有卡走 Handle:165 → `CoreManagerInner::IsEsim`（:3068）→ Manager（:1633）→ Controller（:2181）→ `MultiSimHelper::IsEsim`（:302）。开启 `CORE_SERVICE_SUPPORT_ESIM` 才核真实 eSIM service 支持、槽位 ATR 参数和 `IsEsimSlot` 的 TSTS/MEP/标签/SCI 条件。Handle 内部处理 UNKNOWN 的 `IsEsim`（:1254/:1266）用自己的产品支持条件和 ATR；两条路径应各断言，卡应用为 USIM 或 ISIM 都无法代替形态证据。现有 Legacy ELF 无该编译宏，`StateProtocol` 可造同一 UNKNOWN payload 和 SIM/USIM 类型、固定邻槽，无产品 eSIM 形态。配对测试先分别核实形态，再比较完全相同的响应，eSIM 组合当前 BLOCKED。 [本轮归档编译标志](/tmp/sim-migration-b2f1/state-compile-inputs.json)

### 行为矩阵

下表以已经存在且准入正常的 Manager 为入口，四个结果依次为 **HasSimCard / GetSimState / GetSimIccStatus / GetCardType**；`keep` 表示保留调用前哨兵。除特别标注，行结论为 SOURCE_CONFIRMED，复跑只覆盖下文列出的格子。

| 设备输入或初始条件 | 接纳后的缓存 | API 返回／输出 | 该次输入的通知与证据 |
|---|---|---|---|
| Q1 同一 raw UNKNOWN(-1)，从 READY/USIM/X 切入，真实物理卡 | raw/old ICC=UNKNOWN，公开 UNKNOWN，外部类型 USIM，reason NONE；通常清 modem ready | OK/true · OK/UNKNOWN · OK/ICC_UNKNOWN · OK/USIM | Registry UNKNOWN/USIM/NONE；公共事件 NOT_READY；STATE_CHANGE，X 非空另 ICCID_LOADED，无 READY/LOCKED。 |
| Q2 与 Q1 完全相同的 payload，eSIM 判定确证 | 公开与 ICC 的底层缓存和 Q1 同，Handle 独立 eSIM/初始化条件可保留 modem ready 并触发主卡重查 | OK/keep（Client 初始化 false）· OK/NOT_PRESENT · OK/ICC_ABSENT · NO_CARD/keep | 状态转换发 Registry **UNKNOWN/USIM/NONE**，Observer 与公共状态事件同 Q1。查询的 NOT_PRESENT/ICC_ABSENT 来自有卡门槛。eSIM 产品实测 BLOCKED。 |
| Q3 真实 ABSENT，配 UNKNOWN_TYPE、空 ICCID | raw/old ABSENT、公开 NOT_PRESENT、外部 UNKNOWN_CARD，账户 loaded 按 2D 处理 | OK/keep · OK/NOT_PRESENT · OK/ICC_ABSENT · NO_CARD/keep | 从其他 raw 状态进入时一般 Registry NOT_PRESENT/UNKNOWN_CARD/NONE、STATE_CHANGE、公共 ABSENT，空 ICCID 无 ICCID_LOADED。ABSENT 携原类型时 Registry 类型跟 payload 转换。 |
| Q4 空槽未接纳设备回复 / 缺 StateManager 或 Handle / 非法槽 / lease 拒绝 | Handle 正常 Init、尚无回复时 raw 缺省 ABSENT、old ICC UNKNOWN、external UNKNOWN/UNKNOWN_CARD；没有 Handle 时走 StateManager 默认 | 缺有效状态实例 bool 可能 PTR/keep（StateManager 缺失）或 OK/keep（Handle 缺失或无卡），其余走无卡合成；非法槽 Manager 等同缺 StateManager；Read lease 拒绝四项均 PTR/keep | getter 无新增通知。Init 只有初始 UNKNOWN 行为统计，设备回复前无状态转换事件。尚无 Core Manager 时 Core/Inner 提前 PTR；Proxy 范围门和 Core 能力门各自报 INVALID。 |
| Q5 同卡 PIN→PUK→READY，最后重放同 raw | LOCKED/PIN→LOCKED/PUK→READY/NONE，raw/old ICC 分别为 2/3/1，类型按本次 raw type 转换 | 有卡均 true，state 分别 LOCKED/LOCKED/READY，ICC 保留本次原码，CardType 取外部类型，四项均 OK | PIN→PUK 虽公开状态相同，raw 变化仍分两次通知，各有 LOCKED Observer 和不同公共码/Registry reason；READY 另发 READY。重复同型同 raw 不发常规输出，可仅重发 Registry。 |
| Q6 个性化锁 6–11；PIN2/PUK2 4/5 或未知 raw 值 | 分支意图为 PN/PU/PP PIN/PUK → LOCKED；PIN2/PUK2 或未特判则落 UNKNOWN，reason NONE | 仅在安全完成状态接纳后，拟按公开态与原 ICC 码对读 | **已确认源码缺口。** Handle:414 日志对未经检查的 `map.find` 返回解引用，映射表 `utils/common/include/enum_convert.h:350` 只有 -1/0/1/2/3。依赖日志求值的产品实际行为待证，不能把分支意图当稳定回包或保证产生 SIMLOCK 通知。 |
| Q7 同卡 USIM→SIM 仍 READY，或同槽新 ICCID；邻槽稳定 | 类型立即随本次转换，状态不变时 `iccState_.iccid_` 及 epoch 可先变而公开 `iccid_` 留旧。正常 ABSENT→新 READY 则刷新两者。| READY 同态通常仍 OK/true、READY、ICC_READY、新 CardType；邻槽保留各自状态 | 同 raw 的类型改变只触发 CARD_TYPE_CHANGE，Registry 在原重发门外不会立即更新；FileManager 接收后重读当前 Type，按 :927 更换并 UnInit 旧文件。不同 ICC 族建立或复用各类 File/Controller（`sim_file_manager.cpp:60/113/154/874/927/950`）；SIM/USIM 共用 SimFile，GSM/USIM Controller 分开，RUIM、ISIM 各有对象，默认 USIM。 |
| Q8 成功 PIN/PUK 回包到达，随后才有 READY | `SimStateManager::UnlockPin/UnlockPuk`（:199/:239）在原公开 LOCKED 时经 SetSimState 写 NOT_READY，raw/old ICC 及 reason 不改 | Has true；state OK/NOT_READY；ICC 仍原 PIN/PUK；类型不变 | 该写点没有 Registry/公共状态发布。设备独立 READY 观察才进 Q5；同 raw PIN 重报也不会重置此前的公开 NOT_READY，Registry 如需重发使用当时公开态及缓存 reason。解锁请求执行归 P2.3。 |

Q1–Q5 的共同锚点是 `sim_state_handle.cpp:165/404/464/483/923/961/1009`、`sim_manager.cpp:186–238` 和 `icc_state.cpp:20`。Q6 的预期分支与日志缺口、Q7 的缓存交错均未用现有用例宣称覆盖。Legacy 行为矩阵保持原证据，任何兼容变更依现有裁决流程确认。 [固定版本查询源码](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L186) · [固定版本状态写点](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L404)

### Target 对照及 P2.3 接续

- **实际 Host · SOURCE_CONFIRMED。** `services/multisim/infrastructure/assembly/sim_module_factory.cpp:56/743/750/758` 装配并调用 CardObservationRuntime。观察提供 `slot/applicationKey/generation`，入口补 epoch，核物理端点，已验证身份另需 ICCID。SessionRegistry（`card/state/session_registry.cpp:36/48/54/112`）按槽+应用存记录与代次水位，当前记录的初始锁态 Unknown。 `HasVerifiedCard`（`card/runtime/card_observation_runtime.cpp:138`）经 SessionRegistry:42 只查槽内是否存在任一已登记应用 Session。该结果也可在发现身份和 Binding 之前为真，无法据此合成 Legacy HasSimCard。
- **锁态可表达范围 · SOURCE_CONFIRMED / TEST_CONFIRMED。** `SimModule::ObservePinLocked/ReadLockState`（Factory:377/384）进入 Module lease，再持 Card 锁匹配确切当前 Session（Card:60/66/72，Registry:85/92/101）。Host 状态枚举仅 Unknown/Locked/NotReady，无 PIN/PUK/个性化 reason、raw ICC、公开 READY/LOADED/ABSENT 或卡型。成功且明确归因的原会话才转 NotReady；Target `pin_unlock_runtime.cpp:70–76` 随后从窄口发送带原 Session 的通知，`legacy_completion.cpp:142` 交 Host 边界；当前未接 Legacy Registry/Observer 载荷。缺/旧 Session 的 `nullopt` 只证会话失效。真实 Binding 查询保持独立，责任见 2D。
- **批准设计及缺口。** AF-1 的 Card 原状态写点、兼容输出和有来源的会话代次，仍是目标契约。当前 Host 图未接实际 RIL/ATR、公开状态和 CardType 查询、原有锁因注册或 Registry 重连。Q1/Q2 的投影和 Q3/Q4 的接口返回只有 Legacy 源码证据；Q5/Q8 的 Target 验证止于内部锁态及 Host 通知测试。公开协议、eSIM 成对观测、真实通知和 RIL 回包版本均为 BLOCKED。 [AF-1 来源撤权](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/architecture/SIM_Target_Architecture_Design_v1.2.md#af1-final-target)
- **P2.3 可复用断言。** 正确 PIN/PUK 可使公开态从 LOCKED 到 NOT_READY，原 ICC 与 Registry 锁因暂留；READY 是后续独立设备观察。密码错误未进入该成功写点。Target 匹配原 Session，Host 正向通知携原 Session，旧会话迟到结果不写新锁态、不出新通知。网络/子集/服务商等个性化支持以实际枚举与生产输入为证，PN/PU/PP 对应的六分支及日志表缺口交 P2.3-T02；P2.3-T01 的 PIN2/PUK2 和锁状态仍独立验，勿套用 PIN1/PUK1 的公开态写点。P2.1-T02 保留映射和 Binding 隔离向下接续。

### 实际复跑与 T2

实际执行 SHA `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`。复用该固定归档和 Linux x86_64/glibc/WSL2 6.18.58.1 的 GN/Clang/Ninja 既有构建。Legacy 卡态 `sim_test_host` 由 2D 增量构建，SHA-256 `9bb714bedaf7227638ba02a354d71268e5d70c149d31fcf423f37707be0ee0c4`；Legacy Core 入口 `sim_primary_slot_real_test` 与 Target `sim_test_target_host` 由 2A 归档构建，哈希分别 `3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3`、`81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b`。先后核对归档状态和 ELF 哈希，用 `test.py list` 确认精确用例，再指定各 backend/target，以 `run --no-incremental-build --full-evidence` 逐例留 XML。**Legacy 8/8，Target 3/3。** 配置中下列用例无适用的同一已登记双后端 Scenario，Both/Oracle 为 NOT_RUN。 [卡态与 Target 命令](/tmp/sim-migration-b2f1/replay.sh) · [Core 入口命令](/tmp/sim-migration-b2f1/replay-core.sh) · [Legacy 卡态结果](/tmp/sim-migration-b2f1/legacy-results/sim-panhtem1/result.json) · [Legacy Core 结果](/tmp/sim-migration-b2f1/core-results/sim-2923zqm9/result.json) · [Target 结果](/tmp/sim-migration-b2f1/target-results/sim-k03ccp0q/result.json)

| 用例与源码位置 | 实测断言与未覆盖 |
|---|---|
| `SimTest.LIFE_001`，`sim_card_test.cpp:4` | Q3/Q5：真实 StateManager/Handle 的 ABSENT→PIN LOCKED→READY→ABSENT，查有卡/公开态/类型快照及 Registry spy 的对应 state/reason。存在性断言未计次数，Registry 类型未在该 helper 比较，未读 ICC。 |
| `SimTest.PUK_001`，同文件 :37 | Q3/Q5：真实 PUK LOCKED 的 Registry PUK 与拔卡后 ABSENT；无同态 PIN→PUK、原 ICC、无卡错误回码。 |
| `SimTest.LIFE_002`，同文件 :20 | Q7：SIM READY→ABSENT→换 USIM READY，公开类型快照随换卡，另检查对应 Registry 状态/锁因；无同 raw 应用变化或 File 对象断言。 |
| `SimTest.DualSimPinUnlock`，同文件 :47 | Q5/Q7/Q8 邻槽。真正调用 PIN、另拉设备状态后双槽 READY，先观察过 PIN 通知。helper 自行触发设备重查，未在成功到 READY 之间取 NOT_READY。 |
| `SessionLifecycle.INIT_DUAL_002_ReversedEnumeration`，`lifecycle_test.cpp:50` | Q4/Q7：两槽 RIL 回包乱序，先查已完成的槽 1 Locked/SIM，后查槽 0 Ready/USIM。初始 pending 只断言槽数量，无未初始化返回或哨兵。 |
| `SessionLifecycle.DEFECT_002_ReadyReplyFromReplacedCard`，同文件 :135 | Q7：新设备状态先到，旧 READY 晚回维持新 Locked/SIM。单槽，未按通知、原 ICC 或缓存原始字段计。 |
| `ShutdownExtra.CoreEntrySealDrainsAcceptedIpcBeforeLegacyStop` / `CorePostTaskFailureReturnsNoCompletionOwnership`，`internal/shutdown_test.cpp:454/493` | Q4 的 Core 入口。实际 CoreServiceSim+Manager 验封口前接纳的 HasSimCard 回调等待并只传送一次、任务提交失败回 PTR 且零回调。Core 直连/Host 回调边界，无真实 Binder、Proxy 或调用者 out 检查。 |
| `AF2Discovery.ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding`，`c0_topology_integration_test.cpp:1481` | Q7 的 Target 接纳。Session 早于身份与 Binding；g1 迟到身份零写，g2 绑定持久 ID 41。无公开类目/Registry。 |
| `AF2UnlockPin.PreIdentityApplicationCompletesInlineAndMovesOnlyToNotReady` / `ReplacedApplicationKeepsItsOwnLockedState`，同文件 :3635/:3722 | Q8 的 Target 内部状态。无 Binding 的原会话可转 NotReady 并发一次原 Session 的 Host 通知；g2 替换后 g1 晚回保留 g2 Locked 且零通知。无原 ICC、真实 Registry 或用户态查询。 |

Legacy 状态用例的生产断点为 `OHOS::Telephony::SimStateHandle::GetSimCardData`、`ProcessIccCardState` 或 `UpdateSimStateToStateRegistry(int32_t,LockReason)`；Core 队列用例可断 `OHOS::Telephony::CoreServiceSim::HasSimCard`；Target 切 `OHOS::Telephony::MultiSim::CardObservationRuntime::AcceptApplication` 或 `SessionRegistry::AcceptPinUnlock`。既有原生 `raw_parcel_core_service_test` 的 HasSimCard/GetSimState 用例多走 mock Manager 或 mock Proxy，定位于 `test/unittest/raw_parcel_core_service_gtest/core_service_test.cpp:1025–1086`、`core_service_client_test.cpp:1745/1853`。本批未运行该原生目标，也未声称覆盖 Proxy 实际 parcel 游标。

T1 为 `BASELINE_CAPTURED_WITH_GAPS`，T2 的物理 UNKNOWN、无卡/非法槽/未加载哨兵，PIN→PUK 的同公开态不同锁因、重复输出、类型切换以及 Target 内部 Session 观察均可开工。未注册提案的 fixture、断点和运行命令见任务 JSON。eSIM 配对须有编译配置、产品能力和 ATR 证据，锁枚举 4–11 须先确定日志对接纳的影响，真实 Parcel/Registry 联验仍缺产品输入。T3 还需这些证据、短域交错反向断言与对外适配契约，未经裁决的行为缺口独立保留。停在 P2.1-T01。

复查 `python3 -B /tmp/sim-migration-b1/audit.py`、`python3 -B /tmp/sim-migration-b2f1/check.py` 和 `git diff --check` 均通过。专项校验覆盖 51 个 Legacy 与 13 个 Target 固定锚点、8 条矩阵、6 个未注册提案、11 份逐例 XML、归档编译标志和 3 个 ELF 哈希。开工与收口状态对照仍仅三份成果未暂存，P2.1-T02 记录和此前批次执行证据保留。

<a id="batch-2d-final-closure"></a>

## Batch 2D Final Closure and Parallel Audit Launch

开工工作区干净，`git fetch --no-tags origin main` 得到本地及远端 `de265c5061c9ec60b19375de00d3c6dc53e7df93`。原分析基线继续使用 `7e4b665bea670307cc7f2d709302cc86cc9a7519`。上次构建输入 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9` 至本轮开工 SHA 只有三份文档变化，按 ELF 哈希继承旧归档；新增测试注明开工提交和实际源码哈希。产品写权维持 Legacy。

### 并行审计证据

- **P2.2-T01 · SOURCE_CONFIRMED。** Legacy `radio_protocol_controller.cpp:41/68/104/271` 在原两槽协议组内处理 modemId/phase/session，`radioProtocolMutex_` 和 `isCommunicating_` 限制同控制器轮次。由此不足以推导卡应用、四端点或物理资源独占。Target `device/resource/resource_barrier.h:33` 以 verifiedPhysicalDomain 为键，`resource_barrier.cpp:54` 校验全组后在锁内发布同一不可变租约；重复域、未知或非 Available 成员导致整组拒绝。实际 Radio 在 `resource_radio_runtime.cpp:199–250`（等成员/原路由、组许可）通过已注册物理组发令，多应用的 PIN/EF 同用屏障。Host 证明已声明的共享组竞争与原生协议成员选择，产品四端点/双栈和共享物理域证据 BLOCKED。组申请原子性与已开始发令后的部分设备效果是两个验收点。
- **P2.2-T02 · SOURCE_CONFIRMED。** Legacy `radio_protocol_controller.cpp:104/251/421` 的同步等待会先结束，协议超时按原 session 清上下文，再走 COMPLETE；`multi_sim_controller.cpp:1531/1547` 另有业务失败处理和重试。Target `resource_barrier.cpp:144/159/176/190` 按原持有者/fence 区分未发送、真实结束、隔离及回收；`resource_radio_runtime.cpp:400/646/714/735/770/793` 保留原传输、投递和设备责任，Stop 可先封入口。取消或调用方超时不能证明真实设备可复用。产品完结证据仍 BLOCKED，最终资源判断继承 P2.2-T01 的真实共享身份，DAG 保持现状。
- **P6.3-T01 · SOURCE_CONFIRMED。** Legacy `core_service_sim.cpp:1656` 在无 Manager 时从默认槽数读起；有 Manager 时 `sim_manager.cpp:1735` 经 Read lease 和厂商输出取原值。仅原值等于 3 且本调用者无第三槽权限才投影 2，Stub :2003 单整数回复。Target `infrastructure/compatibility/api/real_sim_count_query.cpp:19/24` 每次读 Host port 并使用本调用者布尔权，未接真实默认值/EXT/调用者权限。Host 对照中的计数序列为 `2,3,2,0,2,-31,5`；真实无 Manager、厂商返回、原生 IPC 与权限切换仍须产品证明。
- **P6.4-T01 · SOURCE_CONFIRMED。** `multi_sim_monitor.cpp:725/764/794/800` 以远端对象判重，AddDeathRecipient 失败后仍可登记，死亡从 `sim_account_callback_death_recipient.cpp:23` 回原 unregister。通知在锁下复制登记再锁外逐个回调，随后 UpdateIccAccount。复制后反注册无法撤回该份快照，Registry 重连由 monitor :499/897 从状态重发。Target `legacy_completion.cpp:64/95/110/132/142/152` 分路由转原结果、账户及卡输出，未见承接整个远端登记/死亡及六类输出组合的产品接线。Watcher Host 只证明晚到、解绑失败保留 stopping 后重试，不能作为 Binder 静默死亡或 Registry/Observer 顺序的通过证据。
- **P6.5-T01 · SOURCE_CONFIRMED。** Legacy `core_service_sim.cpp:71–85` PostTask 失败退回准入，回调持已接纳帧直到交还；`frameworks/native/src/raw_parcel_callback_stub.cpp:41/48` 在原回调上等待，形参叫 timeoutMs 但实现构造 microseconds，单位与调用方实际超时需原生实测和裁决。Target `resource_radio_runtime.cpp:400/419/646/683` 早回按原传输暂存，提交归类后再投递，迟到/重复不新开执行；投递失败归原责任。设备结束及租约释放由 ResourceBarrier 核原证据，业务重试由原 Assignment 用例承担，不能由 H 或回调另发。FFRT/Binder 和真实设备停止仍 BLOCKED。

### H / E 并行轨道源码与 Host 证据

轨道以三份文档现行分析 SHA 7e4b665bea670307cc7f2d709302cc86cc9a7519 取证。当前 HEAD / 执行报告 head 为 de265c5061c9ec60b19375de00d3c6dc53e7df93，实际测试源码归档与 ELF 构建 SHA 为 baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9。以生产、测试、utils 和 GN 路径 diff 为空继承 ELF；脚本执行前后校验冻结归档及 ELF，未启动新增测试。Legacy `sim_primary_slot_real_test` SHA-256 `3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3`，Target `sim_test_target_host` `81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b`。精确 list/run 带 `--full-evidence --no-incremental-build`，注册 Scenario 再执行 Both/Oracle。实际 14/14 例次。 [命令](/tmp/sim-2d-final-tracks/replay.sh) · [双 ELF 校验](/tmp/sim-2d-final-tracks/elf-check.log)

| 任务 | Legacy → Target 双向源码证据 | 实测及待续 |
|---|---|---|
| P2.4-T01 | Legacy `services/sim/src/sim_file.cpp:1591/1610` 首先处理原 RIL CPHS 长/短名回包，`sim_file_parse.cpp:30` 的普通 SPN 先读状态并跳过首标识字节，复用 `sim_utils.cpp:273` 的 UCS80/81/82 或 CPHS 回落，`sim_utils.cpp:212/234` 为逐字符 CPHS 解码。CPHS 空入为空，首 FF 截断，扩展 ESC 查表且未命中回落，连续 ESC 变空格，奇数尾半字节丢弃，非法 hex 字符由 :28 转 0。压缩 GSM7 用 :168 的位级处理和末尾位数裁剪，消费者包括 PNN :84/95。ADN/扩展号码从 `icc_dialling_numbers_handler.cpp:504/538` 到 `sim_number_decode.cpp:154/177/201/242`，低半字节先于高半字节，末字节高 F 为填充；无国际前缀路径忽略 section 的 false，坏码可留部分号码，不能直接改成全失败。Target 编译源表 `sim_target_sources.gni` 与 Target ELF 未见这组消费/算法，EF Records ICCID/IMSI 属另外机制。 | Legacy `SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte` （`test/cases/internal/primary_initialization_test.cpp:103`）5 个向量 PASS。明确已执行向量 41FF0042→A、FF41→空、1B6542→€B、1B1B42→空格+B、410→A。空串、非法码、压缩 GSM7、UCS、ADN 十六进制/结果关联继续准备。Target / Both/Oracle NOT_RUN。 |
| P2.4-T02 | Legacy `sim_file.cpp:732/1529/1560/1629` 分别消费设备 SPDI/PNN/OPL/OPL5G；`sim_file_parse.cpp:59/103/142/180/195` 先按原调用入口清对应缓存，再处理完整记录。PNN 按 tag 与有效记录长度判 long/short name；足够长但未识别的记录仍可能保留空名条目。OPL/5G 先验固定 16/20 hex 字符，截断记录跳过。BcdPlmnConvertToString（`sim_utils.cpp:152`）依半字节次序重排，首位大写 F 跳过该记录、末 MNC 的大写 F 省略，大小写行为须保留。SPDI 处理 A3/80，只有完整 6 字符 PLMN；`tag_service.cpp:31/71/89/110` 一字节 tag，00/FF 终止，长度支持单字节和 81+单字节，边界检查后取值。ASN.1 沿 `esim_file.cpp:514/604/3036` 到公共 `utils/codec/src/asn1_decoder.cpp:26/47/83`，检查 tag/长长度/节点窗口，未知 tag 可作为普通节点；`asn1_node.cpp:188` 懒解析子节点，遇坏子项断开但返回成功、保留已接纳前缀。公共工具链接归 `utils/BUILD.gn:84`，`utils_codec_gtest` 是另一个原生目标。Target 未发现上述解析消费者或可直接做对照的 Target ELF 用例。 | NOT_RUN。任务现有 CPHS test/command 属 P2.4-T01，不能当 PLMN/TLV/ASN.1。原生 `Asn1DecoderTest.Asn1NextNode_001～006` 与 `BranchTest.Telephony_TagService_001` 有源码但未在本轮 CLI 目标构建执行。无双后端已注册场景。先为 PNN 空名条目、SPDI 截断及 ASN.1 子项前缀分别固定 Oracle，严格拒绝或保持部分结果须单独决策，公共 utils 维持链接归属。 |
| P1.3-T01 | `frameworks/native/src/core_manager_inner.cpp:2742/2751/3086` 分别进 ICCID 标签、eSIM 资料插入和占位展示。Legacy `services/sim/src/sim_manager.cpp:1589` 先校验标签范围/空 ICCID，Controller :616 持锁向 Provider 写单列标签，成功后扫描历史及当前缓存；未知 ICCID 可按 Provider 0 得到成功和通知。simId 入口 Controller :598 另限定 eSIM 历史记录。Target `infrastructure/assembly/sim_module_factory.cpp:439` → `legacy_account_entry.cpp:97` → `topology_metadata.cpp:34/135/247`，历史 ICCID 足以固定原账户 ID，未找到拒绝并零 Provider，已知写入只动原字段与可用视图。Provider 写/返回边界 :198/225，后台角色任务走独立入口。Legacy 展示使用 `INVALID_ICCID+slot`，已知占位用 EqualTo，清理用 Contains 批量匹配；Controller :2191、`sim_rdb_helper.cpp:677`。建占位行用 slot=-1、非 eSIM、有 active、预置 role 默认（`multi_sim_helper.cpp:192`）；eSIM 库存插入 :550/:569 用未挂槽 ICCID、保留 operatorName、label 和单/双槽 role 初始化默认，区别于单字段更新。未发现 Target 两个 CoreManagerInner 对等桥。P5.2 继续核对 `esim_file.cpp:832` 命令前两个槽键、`esim_manager.cpp:108` File 返回后无后缀键、`multi_sim_controller.cpp:647` 历史标签读者。Profile/Port 与路由事实独立于展示标签。 | CD-01 Legacy + Target 差异实测，Target 历史标签 1 Provider 写、1 通知，未知和空 ICCID 无额外写。SIM023 Both/Oracle PASS，字段/行隔离和卡替换样板 PASS，产品 Provider `Contains`、真实 Profile/Port、旧标签键前后缀和公开 simId 入口仍 BLOCKED；保留 P1.1-T02 硬前置。 |
| P1.3-T02 | Legacy CMI `core_manager_inner.cpp:2589/2598` → `sim_manager.cpp:1408/1418` 准入/无效槽 → Controller :1902 在锁内取 Current 槽 ICCID，释放锁后 :1956 按原 ICCID 只写 IMS_SWITCH，:1970 查 Provider，读失败/空值沿用 UNKNOWN 默认并返回 0；缓存槽缺行与槽内空 ICCID 应分开，后者旧路径可能地址为空。Target `sim_module_factory.cpp:401/410` → `legacy_account_entry.cpp:69/76` 核槽 → `topology_metadata.cpp:41/46/135/247` 在原 Binding/当前 Account 上冻结 ICCID、身份和请求；无 Binding 返回 save=-1 和 read=(-1,-1)、零 Provider。执行成功后仅在原 Binding/身份仍有效时接受字段版本，保留原 raw 返回；不会把值写入 Current/Historical 值缓存（`account_registry.cpp:273`）。查询在换卡后仍回原 ICCID 原结果；无通知。Unknown 原票的效果须靠精确 evidence 结清，不能从新槽或一次读值补造。 | SIM024 Both/Oracle PASS，Target CD-02 缺 Binding 实测、原 query/in-flight write/Unknown 证据隔离 PASS。真实 Provider 部分失败/未知效果和原业务链尚属产品输入，不声明产品通过。保留 P1.1-T02 硬前置。 |

其余 PASS 用例位置见逐例报告。Legacy 精确 `RealSimPrimary.UnknownIccidLabelCanSucceedWithoutChangingAccount`、`SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte`。Target 精确 `AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding`、`FieldAndRowIsolationWhileOriginalWriteIsInFlight`、`ReplacementDoesNotReceiveTheOriginalSlotWrite`、`AF2ImsPreference.MissingBindingDoesNotAddressEmptyIccid`、`FieldIsolationAndStopDuringOriginalWrite`、`ReplacementDuringQueryKeepsOriginalIccidAndOpenCall`、`UnknownKeepsTheExactOriginalWriteUntilEvidenceAfterStop`、`ConfirmedWriteAfterReplacementKeepsRawReturnWithoutAdvancingVersions`。 [Legacy 2/2](/tmp/sim-2d-final-tracks/legacy/sim-99ws05v5/result.json) · [Target 8/8](/tmp/sim-2d-final-tracks/target/sim-acloh21i/result.json) · [SIM023 Both/Oracle 2/2](/tmp/sim-2d-final-tracks/both-meta/sim-k_fqdtfi/result.json) · [SIM024 Both/Oracle 2/2](/tmp/sim-2d-final-tracks/both-ims/sim-qnhmhfl1/result.json)

### D1–D5 收口结果

| 项 | 实测与结论 | 仍开放的边界 |
|---|---|---|
| D1 | `MigrationP21T02.PreservesCharacterizedBehavior` PASS。Target 同 ICCID 的槽 1 快照为 `(77,1,3)`，换 ICCID 为 `(101,1,3)`。两者保存原来源与当前 Session `(epoch 5/9,slot 1,USIM,g2)` 和 Locked；槽 0 一直为 `(49,0,1)`、原来源/Session `(5/9,0,USIM,g1)`、NotReady。重放原 g1 失效序号 3，再送序号更大的旧 Session 6，完整两槽、两视图字段版本、Provider 行和写数 3 均不动；Ledger 保留 g2。 | 真实设备来源、Registry/Observer 产品桥 BLOCKED。 |
| D2 | `MigrationP21T02.TrustedCurrentInvalidationClearsOnlyItsBinding` PASS。槽 1 `(77,1,3)/g2/Locked` 首次可信撤销后 Binding、原来源、Session/锁态读均为空；旧 g1 与重复 g2 无进一步效果。Current/Historical 按 ID 仍读同记录，槽 0 `(49,0,1)/g1/Locked` 全程不变。Store 写次数 `3→3→4`，最后一次属于正常接纳 g3，`(77,1,5)/g3/Unknown`，印证空位 revision 4。 | Legacy 真拔卡后 Monitor 可清旧位置并重读。Target 本用例只撤 Binding，产品账户清理与通知须另对照。 |
| D3 | `SimAdvancedTest.MappingAbsentDoesNotAdvanceDeviceStatusWatermark` PASS，**旧 READY 可重新覆盖软件 ABSENT。** 槽 1 k=2 已挂起，软件 ABSENT 无新设备请求，ICC=0、公开 ABSENT、ICCID 空、类型 Unknown、modemReady=1。释放 k 后 ICC=1、READY、原 ICCID/USIM 恢复，Registry `2→3`、状态 Observer `1→2`、类型 Observer `1→2`、全局 CommonEvent `3→4`。对照先交付 k+1=3 的设备 ABSENT，再交付 k，两次后均保持 ABSENT，三类通知均无增量。邻槽 SIM/PIN 锁定、ICC=2，按槽 Registry/Observer 不变。 | 水位按受控序号行为验证，未读私有 `appliedStatus_`。StateManager 组件没有 Monitor/Provider，D4 另验完整图清理，尚无二者与 k 同一交错的证据。改外部晚回行为须 **DECISION_REQUIRED**。 |
| D4 | `RealSimPrimary.MappingFlagAndCleanupExposePartialEffects` 双活与单活均 PASS。双活观察在位邻槽；单活另触发合法空槽。非法槽/受控无卡时未触发清理写或账户通知，后续 GetSimState 在 Provider Update 回调内已是 ABSENT。模拟 Update -1 加两次查询失败时，Current/Historical 仍为槽 1，Provider 行保持原值，账户通知仍尝试 1 次；成功对照两视图均为 -1，旧标签保留。值桶断言 SLOT_INDEX=-1、IS_ACTIVE=1、无标签列；双活邻槽状态和账户视图保持。 | 过程标志置位/消耗由源码顺序与桶的分支效果取证。后置 Handle 缺失未造假注入，仍 `PRODUCT_REACHABILITY_OPEN`。独立的卡文件/账户 loaded 截面、MEP/vSIM/TSTS 和独立参数组合未全跑。 |
| D5 | `SimAdvancedTest.UnknownFilteredAndRepeatedAbsentKeepSeparateEffects` PASS。SenseSwitch/指定 ICCID 拒绝维持过滤前的 READY 快照和通知计数。真 ABSENT 写公开/接受 ICC，常规重复零额外输出。首次 Registry IPC 失败累计 4 次，下一重复仅该计数至 5，状态 Observer=3、CommonEvent=5 保持。物理 raw UNKNOWN 为有卡、ICC=-1、modemReady=false，Radio unavailable 另清 ICCID/类型且不发新状态请求；邻槽不变。 | 真实主卡切换窗口 UNKNOWN、独立 Monitor 消费/Provider/loaded 链及真正两槽并行消费尚未实测。Observer 的入队和消费只在 fixture 可控范围内度量。 |

**固定源码对应。** Legacy `sim_state_handle.cpp:404–449/640–701/1161/1206`、`sim_state_manager.cpp:632`、`sim_manager.cpp:1608`，Monitor `multi_sim_monitor.cpp:388/800/842` 和 Controller `multi_sim_controller.cpp:151–177`。Target `card_observation_runtime.cpp:13–50/144–150`、`topology_service.cpp:447–473`、`discovery_observation_ledger.cpp:51–65`、`binding_index.cpp:99–129` 及 `topology_metadata.cpp:69–73`。Target Fixture 使用实际 R/T/A 组件和可控 Store，BindingRef 三个实际字段外另比来源与完整 SessionRef。全量快照保存在逐例 XML 和任务 JSON。Logger 的全局 CommonEvent 次数不能归因邻槽。本批没有 D 项已注册 Both。

### F 取证及后续门禁

Host 可重跑真实 Manager 输出哨兵、物理 UNKNOWN、PIN→PUK（公开均 LOCKED、ICC 2→3、Registry 锁因变化，重复无新增）、同 raw READY 类型改变与单独 CardType observer，以及 Target 原 Session 锁态隔离。测试仅真设备边界注入，保留原 GN 和业务规则。初次 Manager UNKNOWN 尝试因 READY 触发 Fixture 未声明的 IMSI/EF 调用失败，保留报告；最终重跑显式声明这些真实请求并返回设备不可用，以隔离待测查询。 [初次 Fixture 失败](/tmp/sim-final-2d/F/sim-4nrgyg5u/result.json)

产品要求分别保留。eSIM 需真实能力/ATR 和同 raw 配对；RIL/HDI 需实际映射原因、发起关联、共享物理域和路由；IPC/Parcel 需真实 Caller、超时单位、死亡/断连和结果读游标；Provider/Registry/Observer 需真实写效果、加载前后截面和调用/消费次序；设备回收须真实命令、eUICC 通道结束及组可复用证据。Host、Both 或源码均不替代这些门禁。

### 隔离问题与接续

| 编号 | Legacy / Target 影响 | 决策与承接 |
|---|---|---|
| D2D-01 | Legacy 软件 ABSENT 后 k 可恢复 READY 并补通知；Target 原 Session 校验保护新绑定，尚缺原生映射观察接线。外在状态和回调次数可能不同。 | P2.1-T02 与 P6.4-T01 补真实桥及覆盖。兼容性裁决前保持原行为。 |
| D2D-02 | Legacy 清理可在 ABSENT/账户通知均已发生时留旧 Provider/缓存；Target 的原 Session 失效保留账户记录，不发 Store 更新。 | P2.1-T02 联 P1.2-T01 等原硬前置满足后取产品清理因果。部分失败和回滚策略需裁决。 |
| D2D-03 | Legacy 协议等待退出与设备结束分开，Target 保留租约直到原证据。潜在后续请求时延/可用性不同。 | P2.2-T01 先补产品物理域，P2.2-T02／P6.5-T01 用原协议完结和等待单位收口；禁止第二重试人。 |
| D2D-04 | Legacy ADN/ASN.1 可保留部分解码，PNN 可能产空名项；Target 对应消费者待接。 | P2.4-T01/T02 先固定边界 Oracle，丢弃部分结果需要兼容裁决，公共 utils 维持归属。 |
| D2D-05 | Legacy Binder 登记、死亡与快照交付各有独立行为，Target 只见分支输出端口。 | P6.4-T01 取得六类通知和横跨死亡/重连的偏序证据。 |
| D2D-06 | Legacy 占位/eSIM 资料走独立 Provider 入口，Target 历史标签/IMS 样板覆盖既有字段契约，未见完整占位/库存桥。 | P1.3-T01 联 P5.2 在各自硬前置满足后确认身份映射、标签键与角色列边界。CD-01/02 保持原裁决。 |
| D2D-07 | Target 先 Acquire 再插入 Radio group（`resource_radio_runtime.cpp:218–223`）；最低反例为组注册分配抛异常，屏障已 InFlight 而组尚未登记。Assignment :1655 只能按 HandoffUnknown 回原责任，Drain :793 仍查屏障。Legacy 协议控制器没有这个租约/组双登记点。 | SOURCE_CONFIRMED 顺序、NOT_RUN 异常注入。P2.2-T01/T02 定向复现后，再裁定未发送前的回收和 Stop 责任。可能影响后续可用性；本轮未改行为。 |

DAG 校验保留 67 个叶任务的原边。P1.3 两项仍依赖 P1.1-T02。P2.2-T02 与 T01 可以并行取证，最终资源结论引用 T01。P1.2、P2.3、P1.4、P2.7、P5.2–P5.4 和 P7.3 未提前进入实现/验收。下一批优先并行补 **P2.1-T02/P6.4-T01** 的同轨产品通知，**P2.2-T01/T02** 的真实物理域和完结证据，以及无新增硬前置的 **P2.4-T01/T02** 窄边界 Oracle。P2.1-T01 的真实 eSIM/IPC 可独立补证，P1.3 仍按原硬前置推进。

### 执行证据索引

| 组 | 发现并执行 | 结果 | 报告 |
|---|---|---|---|
| G | 7 | PASS 7 | [JSON](/tmp/sim-final-2d/G/sim-kg_97_tb/result.json)。ELF SHA-256 sim_test_target_host 81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b |
| Klegacy | 4 | PASS 4 | [JSON](/tmp/sim-final-2d/Klegacy/sim-n25dsmgc/result.json)。ELF SHA-256 sim_primary_slot_real_test 3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3 |
| Ktarget | 3 | PASS 3 | [JSON](/tmp/sim-final-2d/Ktarget/sim-debmge41/result.json)。ELF SHA-256 sim_test_target_host 81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b |
| Kobs | 2 | PASS 2 | [JSON](/tmp/sim-final-2d/Kobs/sim-8fs2pgpy/result.json)。ELF SHA-256 sim_primary_slot_real_test 3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3 |
| Count | 2 | PASS 2 | [JSON](/tmp/sim-final-2d/count/sim-1ahqs2s6/result.json)。ELF SHA-256 sim_primary_slot_entry_test eb6ae017f735707199339f6dce4bf9eb3b650fcc320da82c81eb22fe5feb3439；sim_test_target_host 81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b |
| Timeout | 2 | PASS 2 | [JSON](/tmp/sim-final-2d/timeout/sim-ttk0ur59/result.json)。ELF SHA-256 sim_primary_slot_real_test 3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3；sim_test_target_host 81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b |
| Ftarget | 2 | PASS 2 | [JSON](/tmp/sim-final-2d/Ftarget/sim-ungdew29/result.json)。ELF SHA-256 sim_test_target_host 81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b |
| F | 2 | PASS 2 | [JSON](/tmp/sim-final-2d/F/sim-sxxjq3j4/result.json)。ELF SHA-256 sim_primary_slot_real_test 0edc286e764e5670e6897624adbde421929c69051ae57e3a75f81e065ca6d808 |
| H/E Legacy | 2 | PASS 2 | [JSON](/tmp/sim-2d-final-tracks/legacy/sim-99ws05v5/result.json)。ELF SHA-256 sim_primary_slot_real_test 3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3 |
| H/E Target | 8 | PASS 8 | [JSON](/tmp/sim-2d-final-tracks/target/sim-acloh21i/result.json)。ELF SHA-256 sim_test_target_host 81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b |
| CD01 Both | 2 | PASS 2 | [JSON](/tmp/sim-2d-final-tracks/both-meta/sim-k_fqdtfi/result.json)。ELF SHA-256 sim_primary_slot_real_test 3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3；sim_test_target_host 81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b |
| CD02 Both | 2 | PASS 2 | [JSON](/tmp/sim-2d-final-tracks/both-ims/sim-qnhmhfl1/result.json)。ELF SHA-256 sim_primary_slot_real_test 3e38a6e518e5dc48431693ade91b4a92fab5e8402cd9510a47bd830c230934e3；sim_test_target_host 81974efd2ad87dd60419c12b7020478fa3efb99525a4cf94d6a8dcde2e091c9b |
| D Target | 2 | PASS 2 | [JSON](/tmp/sim-final-d1d2/target-results/sim-yyq5rbj3/result.json)。ELF SHA-256 sim_test_target_host b6950e88fe67cc9100b9c502864b0b61cd1cb74e388e21b1f35280c37251e507 |
| D Legacy component | 4 | PASS 4 | [JSON](/tmp/sim-2d-final-legacy/component/sim-88fx6pu6/result.json)。ELF SHA-256 sim_test_host 99fbed6af26574c2242192375165dd1b1b6aa43580f3e70d8ab3c2a3fb1b7885 |
| D Legacy manager | 1 | PASS 1 | [JSON](/tmp/sim-2d-final-legacy/real/sim-lmg57py6/result.json)。ELF SHA-256 sim_primary_slot_real_test 9c7a3abd8d86e969cfa91ba0ec44eb39d4facac03ec9cba432e5c3bce5a54101 |
| D4 single-active | 1 | PASS 1 | [JSON](/tmp/sim-final-2d/single-active/sim-thg495f1/result.json)。ELF SHA-256 sim_primary_slot_real_test 0edc286e764e5670e6897624adbde421929c69051ae57e3a75f81e065ca6d808 |

实际测试例次 46，按上表区分重复运行、Both 和未执行项。逐例的测试源哈希、开工基点、报告和 XML 已同步到任务 JSON。

[资源及横切命令](/tmp/sim-final-2d/parallel.sh) · [槽数 Both](/tmp/sim-final-2d/count.sh) · [超时 Both](/tmp/sim-final-2d/timeout.sh) · [补充命令](/tmp/sim-final-2d/supplement.sh) · [Target D1/D2](/tmp/sim-final-d1d2/replay.sh) · [Legacy Manager F](/tmp/sim-final-2d/replay-f.sh) · [Legacy D3/D4/D5 精确过滤](/tmp/sim-final-2d/replay-legacy-d.sh)

开工/收口检查仅涉及三份成果和定向测试。既有三文件审计、专项 DAG/证据/XML 校验以及 `git diff --check` 均通过。首次构建与 Fixture 失败保留独立报告，未计作本表通过例次。

## 原分析记录

原分析在 2026-12-02 核实的主线为 [`7e4b665bea670307cc7f2d709302cc86cc9a7519`](https://github.com/zjuluowu/multisim/commit/7e4b665bea670307cc7f2d709302cc86cc9a7519)。

以下保留首次建立这三份成果时的分析和证据。代码和文档变化参照已知开发者上手核验点 [`f00732ac8c1aa1d737a3d690430217eefd9b2bfb` 到原分析 SHA](https://github.com/zjuluowu/multisim/compare/f00732ac8c1aa1d737a3d690430217eefd9b2bfb...7e4b665bea670307cc7f2d709302cc86cc9a7519)。Git 比对为 141 个文件、7,835 行新增、8,611 行删除，包含归档清理和原生测试新增。同期业务状态仍为 AF-2 M9 Host Architecture Ready，各 WU 仍为 `LEGACY_ACTIVE`。

## 应纳入现有任务的变化

| 域 | 当前代码和开发要求 | 任务影响 |
|---|---|---|
| 账户与 Provider | 创建 SIM/OPKEY DataShare 使用固定 `?user=100`。Monitor ready 和切用户的入口以 `-1` 区分无效用户，后续仍按原条件更新。核对真实 URI、原业务谓词和用户切换期间的读写归属。 | P1.1-T02、P1.2-T02、P6.4-T02 保留各自责任；联验加入多用户和重连。 [Monitor](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L573) · [Provider helper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L20) |
| Core 槽数权限 | 原值为 3 时按调用方能力决定返回 2 或 3。无 Manager 用配置值；其他值沿原投影。Target 已实现 Host 读投影和共同用例。 | P6.3-T01 标为复用 Host 样板，T3 仅在实际发现语义差异时需要；P6.3-T02 验原生 caller、SA/IPC、App UID、ANI/JS 边界。 [Legacy](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L1656) · [Target](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp#L24) |
| Records/语音邮箱 | Legacy 新增 READY 清理与 RIL serial 界线。语音邮箱及 CFIS/CFF 处理移至 `SimFileVoiceMail`。Target 已有 EF/会话保护样板，尚待补齐的行为包括全卡加载、RIL IMSI 重取、语音邮箱和呼转。 | P2.6-T01～T03 细分为加载/Refresh、RIL IMSI/输出、邮箱/呼转。P2.5 串号桥和 P6 产品接入联合验证。 [Records](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L176) · [Voicemail](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L67) |
| CPHS 名称 | 七位解码遇首个 FF 停止，保留转义和半字节行为；Target Records 完整 CPHS/SPN/EONS 映射仍待开发。 | P2.4-T01 复用纯算法及字节断言，P2.6-T04 消费解码输出；P4.5 只接收对应观察。 [CPHS codec](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) |
| eSIM 与厂商 | eSIM 开通道失败也可结清等待，迟到仍处理原清理。能力检查和设备资源结束各自验证。厂商多调制解调器换槽仍需产品拓扑。 | P5.1-T01/T02、P6.3-T02、P3.3-T02 保留原编号。用真实设备通道、RIL/HDI 和厂商路径完成验收。 [EsimFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [上游适配矩阵](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/docs/evidence/upstream_sync_20261202/adaptation_matrix.md) |

## 文档与任务变化

- `20c2438` 删除 v2.1 与部分被替代设计，v2.3 维持为当前导航指向的任务计划。v2.1 以 M9 前后计划、分段预留和条件预算为主，v2.3 归拢 32 个开发包、现有样板和当前产品边界。SetPrimarySlotId 的证据与设计入口随后整理。 [归档清理](https://github.com/zjuluowu/multisim/commit/20c243883b1c516eda9601519c05d3a68ad41a4f) · [文档索引](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/README.md)
- 本轮提出 63 个叶子任务并保留全部 32 个父编号，P7.1～P7.4 仍负责产品闭环。P1.1 按查询、CRUD、原票恢复拆分。P1.3 的 IMS 分支使用既有回归，P6.3 的槽数投影使用既有 Host 样板。无证据证明整个父包完成，未宣告废弃任何现有父包，也未重开 M1～M9。
- 依赖区分实现硬前置与接口冻结。具体体现为 Card 的 OpKey 观察与 Account 资料接纳可先冻结接口，避免 P1.2 与 P4.5 互等；ARA-M 的业务接入消费 P5.1 通道，P5.1 不等待 ARA-M 业务实现；产品写权变更前先执行 P7.3 的原生影子或候选验证，不同时启用双 writer。P7.2 在试切前已有候选证据，试切后再记录真实写权与回退证据。
- 本轮发现的是既有包中的场景缺口，主要为全卡 Records 串号、RIL IMSI 空响应重取、CFIS/CFF 及 MWI、第三槽真实调用方权限、eSIM 开通道失败/晚回和多用户 Provider。这些差异没有引出重新批准 CD-01～CD-04 的证据。
- 新发现一处需要补证的兼容风险。Legacy `SetShowName` 和 `SetShowNumberToDB` 在 Provider 与槽缓存写后，才以 `curSimId - 1` 检查历史缓存界线。稀疏键在特定缓存形态下可能出现已写入仍返回越界。P1.1-T02、P1.3-T01、P1.4-T02 先冻结调用者可观测的返回和持久化轨迹，CD-04 的批准范围仅含 Historical 丢行修正。资料写返回若需改变，应提交单独裁决。该发现来自源码分支，尚无本轮运行复现。 [名称写路径](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1836) · [号码写路径](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1785)
- 保留待裁决项。SIM-062 先证明全配置启用状态；原生设备协议如何证明可安全复用与终止，由 RIL/HDI 负责人核证；当候选实现与已批准契约或受支持产品上的历史行为冲突时先取得定向业务裁决。真实产品样本和环境仍是缺项。

## 原分析验证与历史结果

| 检查 | 实际结论 |
|---|---|
| 原分析 SHA 结构、迁移映射和结构规则 | 结构 109 个文件、193 条 include、25 个目标，迁移检查和 23 条结构规则通过。补取仓库检查点分支后消除了浅克隆和缺对象错误。 |
| 原分析 SHA 完整 architecture | 默认编译器 Clang 缺失。用 G++ 复核开放/封闭声明及 5 个编译负向对照通过，后续 topology 构建在 `account/account_registry.cpp:500` 因 `-Werror=extra` 中止。GN 全量未执行。 |
| 原分析 SHA integrity | 执行进入原生测试 GN 格式检查时缺少 `gn`，未完成。 |
| 原分析 SHA 槽数 Both | 命令已实际调用，因缺少仓库锁定的 GoogleTest 源而未构建、未执行用例。全量 Host、产品和设备均未重新执行。 |
| 既有同步候选 | `9a9d4f9e2` Legacy CI Admission 155/155。Target 282/282、Both 26/26、13 个 Oracle 零差异及 Target ASan/TSan 各 10/10 属于 `6f19852fd`。公开证据按实际输入标注，不能替代当前 HEAD 重跑。 [同步执行记录](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/docs/evidence/upstream_sync_20261202/test_results.md) |

原分析引用了 62 项功能映射，为全部项重定位至少一个源码入口，并对其中 33 项核对了代表性分支。剩余 29 项维持历史契约线索与 T1 审计。反查覆盖 37 个 Target C++ 实现单元和各自的 GN source_set，其中 22 个尚缺明确 SIM 文件关联。完整逐分支审计、跨仓检验和逐方法 Target 反查仍未完成。开发者可从任务卡领取取证和测试设计，只有前置与契约明确后才进入实现。原分析的执行结果归原分析 SHA 或表中列出的候选及各自环境。
