# P2.1-T01 物理卡状态、锁因与卡型

起点 `e1ba02f753565b5e6771027d6cbcdf91a5e788ad`，开工时与远端一致。Legacy 未修改。从此起点继承 [批次 2E～2G 的 SHA、样本和真实入口证据](../../../../../../docs/reference_archive/execution/SIM_Migration_Batch_2E_2G_Status_Audit.md)。本轮生产实现 SHA 为 `7c8c840c2068157b6e20538096af38e9daa6d798`。工作限于 Card Owner 和两个 Host 测试目标，产品写权保留在 Legacy。

## 测试完整性

`test.py integrity` 原始失败来自普通 `cases/response_test.cpp` 直接引入 `core_service_errors.h`，同文件的 `sim_state_type.h` 也超出 `check_public_api.py` 的公开测试接口清单。GN 为组件目标提供这些头的可见性，因此编译能成功。完整性检查正确执行了普通用例只能通过公开测试协议及共享 Scenario 访问实现的约束。修复沿用 `StateProtocol` 的整数 ICC 观测，测试协议中的枚举明确固定原始码，映射返回仍断言成功码 0。原四个专项的断言、用例 ID、目标和检查规则都保留。隔离修复后 integrity PASS，`SimAdvancedTest.*` 原 9/9 PASS。

## 四个查询的分层契约

| 入口 | 返回与输出 |
| --- | --- |
| `SimStateManager` / `SimStateHandle` | StateManager 无 Handle 时返回 false、Unknown 状态、Unknown ICC 和 Unknown 类型。已经创建物理 Handle、尚无 RIL 响应时，实测仍为 false/Unknown/-1/Unknown。已观察 ABSENT 的 Handle 才有 raw 0 与公开 ABSENT。物理 UNKNOWN 可以有卡。 |
| `SimManager::HasSimCard` | Lease 失败、非法槽或 StateManager 缺失时返回 PTR_NULL 并保留 bool。有 StateManager 但无卡时返回 OK 并保留 bool。仅有卡时写 true。 |
| `SimManager::GetSimState/GetSimIccStatus/GetCardType` | Lease 失败时返回 PTR_NULL，三个 out 保留。Lease 成功而内部在位判定为 false 时，状态与 ICC 分别写 NOT_PRESENT 和 ABSENT 且返回 OK，卡型返回 NO_SIM_CARD 并保留 out。含非法槽分支。有卡时三个 out 取原 Handle 的独立字段。 |
| `CoreManagerInner` | 没有 Manager 的 ICC 查询返回 PTR_NULL、保留 out。有 Manager 时直接透传 Manager 契约。ICC 无对应独立公开 Binder 方法。 |
| `CoreServiceSim` | Has/State 先检查 Manager 和 callback，再检查调用者槽能力，随后异步准入。回调局部 bool 初始 false，状态初始 Unknown，只在业务成功时写载荷。卡型同步校验 Manager 和调用者槽能力，失败保持 out。现有真实 Core 直连用例证明准入、封口和任务拒绝。 |
| Stub / Proxy / Client | Stub 的 Has/State 回包是入队返回，业务结果经回调。Client 仅在回调业务成功时更新原 out，等待失败保留。CardType Stub 在业务成功时才写类型，Proxy 依据业务码读取。GetSimState Proxy 原日志和返回各调用一次 `ReadInt32`，游标是否推进需按原生编译日志设置实测。第三槽权限、原生 Binder/Parcel、回调载荷和传递失败未做产品测试。 |

直接 Manager 哨兵实测来自 `ShutdownExtra.StateQueriesPreserveCallerOutputOnUnavailableSlot`，物理 READY/UNKNOWN 四项成功来自 `RealStateQueries.RawUnknownWithPhysicalCard`。原记录已覆盖实际 Manager 与 Core 目标；本轮两套 Legacy 业务源码与这些用例未动。Stub、Proxy、Client 表中未实测部分为源码路径。

源码入口 [Manager](../../../../../../services/sim/src/sim_manager.cpp#L186) · [StateManager](../../../../../../services/sim/src/sim_state_manager.cpp#L82) · [Handle](../../../../../../services/sim/src/sim_state_handle.cpp#L404) · [Core](../../../../../../services/core/src/core_service_sim.cpp#L121) · [CMI](../../../../../../frameworks/native/src/core_manager_inner.cpp#L2422) · [Stub](../../../../../../services/core/src/core_service_stub.cpp#L661) · [Proxy](../../../../../../frameworks/native/src/core_service_proxy.cpp#L604) · [Client](../../../../../../frameworks/native/src/core_service_client.cpp#L326)。

## Card Owner 与行为矩阵

`SessionRegistry::ObservePhysicalCard` 在既有 Card 串行域使用原 Session 与槽内单调序号接纳外部物理观察。可信初始缺卡可在没有应用 Session 时接纳，存在当前应用时无来源缺卡被拒。每槽单独记录 raw ICC、公开状态、类型和锁因。存在性由已接纳的物理状态导出，不读取 Account。原 Session 失效时，旧在位状态不能继续作为当前会话查询结果。该实现只接纳本轮有实测的物理 UNKNOWN、ABSENT、READY、PIN、PUK 与 SIM/USIM 类型。返回可供输出层消费的状态载荷或类型变化标志。

`SessionRegistry::AcceptPinUnlock` 原有成功接受复用于 PIN/PUK。只对原 Session 条件成立的 LOCKED 投影转为 NOT_READY，保留原 ICC 和锁因。设备 READY 后再替换卡态。两套应用会话和物理状态使用同一个 Card Owner。现有查询与装配边界中，P2.1-T02 承接可信设备/映射事件接线，P6.3-T02 承接 `SimModule/LegacySimFacade` 到公开入口，P6.4-T01 承接产品通知。这三处保持各自的写入和维护责任，本轮 Host 差分只验证生产 Card 组件及其输出意图。

| 场景 | Legacy | Target | Both/Oracle |
| --- | --- | --- | --- |
| 未初始化或非法槽，哨兵与返回 | 继承真实 Manager/已封口 Core 用例，本轮场景复测 StateManager pending | 无已接纳观察返回空；原生 API 待接 | BLOCKED，公开 wrapper |
| ABSENT、物理 UNKNOWN、READY 及 SIM/USIM | 真实 StateManager、Handle 与旧 Manager 样板 | Card 实际投影 | MATCH（Card 投影） |
| PIN、PUK、PIN→PUK | 公开同为 LOCKED，raw 2→3，Registry 锁因变更 | 同输入，验证产出的锁因载荷 | MATCH（Card 投影） |
| PIN/PUK 成功及随后 READY | NOT_READY，raw 与锁因保留，独立 READY 才产生设备状态通知 | 原请求接受与随后设备观察分开执行 | MATCH（Card 投影） |
| 同 raw 的 SIM/USIM 变化、重复 PIN/PUK | 仅类型输出独立增加，重复 raw 不增状态输出。常规查询不触发通知 | 检查独立类型标志、重复不发状态载荷 | MATCH（Card 投影） |
| g1 状态回包晚到、邻槽隔离 | 保留实际请求，先给 g2，再交付旧 READY | 拒绝旧 Session，即使其序号更大。拒绝当前 Session 的已用序号 | MATCH（Card 投影） |
| 个性化锁、eSIM/vSIM、第三槽和真实产品通知 | 源码取证或产品阻塞 | 由 owning 实现或产品接线接续 | BLOCKED |

共享场景 `SIM-LEGACY-PHYSICAL-CARD-STATE` 含 18 步。新增两个 GTest 入口，分别为 `SimAdvancedTest.PhysicalCardStateProjection` 和 `MigrationP21T01.PhysicalCardStateProjection`。同输入比较已观察槽的在位、公开状态、raw、类型、状态输出次数/最后载荷、类型变化次数。Legacy 同时断言状态 Observer 计数和连续读取无副作用。Target 输出捕获仅记录真实生产返回的输出意图。Oracle 来自 T3 开始前的真实 Legacy 运行，固定首个已观察槽以及随后两槽数据。类型/锁因使用 Scenario 的规范化编号，raw ICC 保留原有数值。

## 执行结果与复现

| 运行 | 结果 |
| --- | --- |
| 隔离修复复跑 | integrity PASS，旧 `SimAdvancedTest.*` 9/9。原失败的检查日志独立归档。 |
| 最终目标回归 | Legacy `sim_test_host` 62/62，Target `sim_test_target_host` 285/285。当前变更只影响这两个目标及 Target 的 Card 逻辑。 |
| 实际 Both/Oracle | 单个共享场景，两端 2/2，18 步 MATCH，后端及 Oracle 零差异。APPROVED_DIFFERENCE 0、UNEXPECTED_DIFFERENCE 0。原生业务未执行，相关项 BLOCKED。 |
| LLDB | Legacy `SimStateHandle::ProcessIccCardState` 和 Target `SessionRegistry::ObservePhysicalCard` 均命中，两个被调试进程退出 0。 |
| ASan / TSan | 分别在独立 O0、无 LTO GN 输出上运行，共用场景和原 Session 解锁两例各 3/3。 |
| 工程门禁 | integrity、technical、架构依赖、迁移映射、GN 头检查及构建、JSON 和文档一致性通过。历史 Legacy Admission 继续引用原执行记录。 |
| 原生预检 | `test.py device` 返回 BLOCKED，缺匹配的 OHOS 产品树、组件挂载和 hb。 |

[原始 Host 证据包](host-evidence.tar.gz)含逐例 XML/日志、结果、断点、原始冻结 Legacy 观测、工程门禁和 `evidence-index.json`。索引记录执行 SHA、归档路径及文件哈希。完整性修复和冻结 Legacy 运行以入场 SHA 加测试工作区差异执行。最终专项、目标回归和断点对应本页的生产提交。

从根目录运行，`--out` 和 `--output` 可指定独立目录。

```sh
TEST=telephony_core_service/services/multisim/test
python3 -B "$TEST/scripts/test.py" integrity
python3 -B "$TEST/scripts/test.py" run --backend both --target sim_test_host sim_test_target_host \
  --filter SIM-LEGACY-PHYSICAL-CARD-STATE --compare-with-oracle --full-evidence
python3 -B "$TEST/scripts/test.py" debug --backend legacy --target sim_test_host \
  --filter SimAdvancedTest.PhysicalCardStateProjection \
  --breakpoint OHOS::Telephony::SimStateHandle::ProcessIccCardState
python3 -B "$TEST/scripts/test.py" debug --backend target --target sim_test_target_host \
  --filter MigrationP21T01.PhysicalCardStateProjection \
  --breakpoint OHOS::Telephony::MultiSim::SessionRegistry::ObservePhysicalCard
python3 -B "$TEST/scripts/run_architecture.py" --with-gn --migration
```

原交付时 T4 尚未运行。当前结论及阶段准入见 [最终独立复审](T4-review.md#t4-rereview)。产品门禁保留真实 RIL/HDI 请求版本、eSIM/ATR、原生 Binder/Parcel、第三槽调用者权限、Registry/Observer/CES、vSIM/MEP/TSTS 和原生配置/ABI/CFI。软件映射 ABSENT 的晚回契约交 P2.1-T02，个性化 raw 日志映射可达性和锁因交 P2.3-T02 联审。这两项保持原行为与裁决边界。

## 依赖接续

| 任务 | 本轮可复用 | 后续需要 |
| --- | --- | --- |
| P2.3-T01、P2.3-T02 | 原物理态、锁因、原 Session 样板及只读取证 | P2.1-T01 剩余适用公开契约，P2.2-T01 资源前置，真实安全命令、超时及通知。 |
| P2.5-T01 | 物理在位和原 Session 观察样板，可继续旧文件入口取证 | P2.1-T01 的兼容与可接线契约，P2.2-T01 物理路由，实际 RIL EF 输入和回包。 |
| P2.5-T02 | 同样可先做旧记录读取和回包取证 | 同上，另需 P2.5-T01 透明 EF 路径与命令关联。 |
| P4.3-T01、P4.3-T02 | 依据 Card 状态与会话区分在位和就绪，可开始 STK 旧入口取证 | 仍依赖 P2.1-T01 的适用卡态契约，真实 STK 和产品通知、权限及设备联验。 |
