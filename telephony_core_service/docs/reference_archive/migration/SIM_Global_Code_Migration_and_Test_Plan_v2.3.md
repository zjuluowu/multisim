# SIM 多卡实施基线与父包计划 v2.3

**正式状态：AF2_M9_ARCHITECTURE_READY。** 本版固定 Host Architecture Ready
候选 `c2480eb29b18ec8a214096f9ad120f80e2715a4d`，供普通开发人员在稳定架构基础上
并行补齐剩余业务特性。它不表示全部 SIM 功能已迁移、产品入口已切换、真实
Provider/RIL/HDI/设备已验收或 WU 写权已经转移。正式产品写权仍由
`services/sim/` 持有。

继承 [AD-01～AD-04](../architecture/SIM_Target_Architecture_Design_v1.2.md#architecture-ready-decisions)
及 [CD-01～CD-04](../architecture/AF2_Compatibility_Decisions_Approved_20261126.md)。
本版保留 M9 业务样板、32 个父包的已批准范围及切换边界。当前叶子任务的领取与进展见[迁移总览](../tasks/SIM_Multisim_Migration_Development_Guide.md)和[任务 JSON](../tasks/SIM_Multisim_Migration_Tasks.json)，项目及产品状态见[执行状态](../../SIM_Refactor_Execution_State.md#current-status)。
M9 门禁、阶段实施和运行结果见
[验收记录](../milestones/AF2_M9_Developer_Handoff_Acceptance_Report.md)、
[执行历史](../execution/SIM_Refactor_Execution_History_20261130.md#af2-m9-status)和
[最终候选证据](../../../services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/README.md)。

## 1. 已稳定的架构基础

后续业务开发直接复用以下机制，不重新建设第二套状态机或请求表：

| 能力 | 正式 Owner / 机制 | 开发约束 |
| --- | --- | --- |
| 账户与 Binding | T、`TopologyService`、Account/Binding 受控发布 | T 是账户事实唯一 Owner；适配器不缓存权威业务状态 |
| 角色与偏好 | A、`AssignmentService`、`AssignmentAggregate` | Primary/Data/Voice/SMS 写集由 A 唯一准入 |
| 卡应用与会话 | R、`SessionRegistry`、`SessionRef` | 原 epoch/session/route 必须关联原请求 |
| 卡命令 | `CardCommandTransport`、`CardCommandTicket` | kind、Owner、fence、route 及设备结束不能互换 |
| 设备资源 | `ResourceBarrier`、`ResourceRadioRuntime` | 命令返回不等同资源可复用；资源证明先于后继准入 |
| 异步责任 | O、`RuntimeOperationStore`、Completion | 原请求、业务效果、Owner 收据和设备结束分别结清 |
| EF / Records | `LoadSession`、`EfRecordsRuntime`、字段级 Refresh | 只消费当前字段、当前轮次；旧会话不能污染新对象 |
| Store 责任 | 原逐键 receipt 与恢复证据 | Unknown/部分效果不得由缺失证据恢复成功 |
| 关闭与重建 | `PrimaryHostLifecycle`、`StopAcceptingAndDrain` | 未结业务/Owner/Store/设备责任不得返回 `Drained` |
| 装配 | `CreateCoreSimModule` | 复用既有对象图；普通业务不增加第二模块、Manager 或屏障 |

正式产品入口仍未切换。新增功能只能进入五组源码目录
`account/`、`role_assignment/`、`card/`、`device/`、`infrastructure/`，
并先确定业务事实 Owner，再接逻辑 GN、Host 源图与真实用例。

## 2. 业务样板索引

| 业务类型 | 正式生产 Host 入口 | 复用机制 | 参考用例 |
| --- | --- | --- | --- |
| 账户发现与绑定 | `TopologyService` / `CreateCoreSimModule` | T 原票、Store receipt、Binding、A 初始投影 | `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding` |
| 同步查询与资料修改 | `LegacySimFacade` / Account compatibility entry | T 字段资格、原返回、逐列 Store | `AF2AccountMetadata.LiveDualSimMetadataAndFourRoles` |
| 持久偏好 | `SimModule::SaveImsSwitch` / query entry | 原 Binding、T Store、旧错误顺序 | `AF2ImsPreference.LiveDualSimSavesAndQueriesProviderPreference` |
| 四角色选择 | `SimModule::SetDefault*SlotId` / Primary entry | A 写集、T 资格、原参数/Provider 适配 | `AF2VoiceSms.LiveDualSimSelectsFourRolesThroughLegacyEntries` |
| B/C1 异步主卡 | `SimModule::SetPrimarySlotId` | A 成员、R 传输、ResourceBarrier、原 Completion、整轮恢复 | `AF2Primary.FormalThreePhaseUsesTwoNativeMembersAndOriginalWait` |
| Show Number 组合 | `SimModule` number entry | 原账户固定、卡写、T 字段级回写、原回调 | `AF2ShowNumber.LiveCardNumberWriteUpdatesAccountAndCompletes` |
| UnlockPin | `SimModule::UnlockPin` | CardApplication、共享卡请求、资源和原等待 | `AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract` |
| UnlockPuk 独立扩展 | `SimModule::UnlockPuk` | PIN runtime、同一请求/资源机制 | `AF2UnlockPuk.WrongThenSuccessfulUsesOriginalApiContract` |
| ICCID / GID1 EF | `SimModule::LoadIccid` / `LoadGid1` | CardApplication、LoadSession、透明 EF、Records/Refresh | `AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight` |
| IMSI EF 独立扩展 | `SimModule::LoadImsi` | 同一 EF transport、LoadSession、Records | `AF2Imsi.ImsiRecordsValueContract` |
| Account Reload | `TopologyService` / Store adapter | Current/Historical 独立视图、原账户 ID 与字段隔离 | `AF2Reload.FreshAccountReloadKeepsViewsIndependent` |

开发时从
[测试工程入口](../../../services/multisim/test/README.md)选择命令。精确用例支持
`test.py list/run/debug`；VS Code 使用现有 Prepare Testing Panel、生产源码定位和
LLDB。共同场景优先放在 `cases/shared/`；Target 机制专项放在 `cases/target/`。

## 3. 剩余业务特性

### 3.1 功能与写权对账

原 62 项 SIM 功能已逐项登记在
[最终任务台账](../../../services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/task-inventory-final.json)：

- 20 项具有 Target Host 切片或样板证据；
- 1 项为只读参考 Host，1 项为 Host 组件证据；
- 1 项保留外部责任，1 项为未构建源；
- 38 项尚无完整 Target 业务用例，是后续业务补充；
- WU-01～WU-09 全部保持 `LEGACY_ACTIVE`，任何一项都没有因本里程碑提前切换。

这里的“20/1/1”是架构基础与样板覆盖，不等同完整生产功能完成度。

<a id="32-packages"></a>

### 3.2 32 个可领取子包

| 子包 | 责任田 | 范围 / 目标目录 | 复用机制与前置 | 净增 LOC / 新用例 |
| --- | --- | --- | --- | ---: |
| P1.1 | A | 查询/CRUD、未知身份恢复；`account/` | M9 T/Store/Binding | 150 / 6 |
| P1.2 | A | 探测、缺卡展示、Reload；`account/discovery/` | M8、P1.1、P2.1 | 330 / 7 |
| P1.3 | A | 标签、历史、eSIM 资料；`account/`/`profile/` | P1.1、M6/M7A | 400 / 5 |
| P1.4 | A | 初始化号码、回退、后台回写；`account/number/` | M7B、P2.5/P2.6 | 280 / 8 |
| P2.1 | B | 卡态、锁因、换卡、映射；`card/state/` | SessionRegistry、观察 | 620 / 10 |
| P2.2 | G | 真实资源键、结束与复用；`device/resource/` | 唯一 Barrier | 150 / 10 |
| P2.3 | B | PIN2/PUK2、锁、认证、SIM IO；`card/security/` | UnlockPin/PUK、会话、请求 | 770 / 13 |
| P2.4 | C | 字符/号码/PLMN/TLV codec；`card/records/codec/` | 现有 codec 样板 | 800 / 6 |
| P2.5 | C | 透明/线性 EF I/O；`card/records/files/` | ICCID、资源、LoadSession | 1,450 / 8 |
| P2.6 | C | Records、Refresh、IMSI/SPN/GID/MSISDN；`card/records/` | EF、LoadSession、字段刷新 | 1,560 / 13 |
| P2.7 | C+H | 逐个迁移消费者，清理已无调用的 runtime 接缝 | P2.1～P2.6 | -620 / 0 |
| P3.1 | D | 激活/停用/卫星；`account/activation/` | T active、P2.1/P2.2 | 650 / 15 |
| P3.2 | D | 写集、建行、重载并发；`role_assignment/` | M9 A/T | 50 / 6 |
| P3.3 | D | B/C1/Product 策略、DSDS；`role_assignment/primary/` | M9 B/C1、P2.2/P3.4 | 500 / 14 |
| P3.4 | G | 原生成员、路由、交接；`device/radio/` | ResourceRadioRuntime、P2.2 | 700 / 13 |
| P3.5 | D | Voice/SMS/Data 恢复与通知；`role_assignment/` | M4/M5、P3.2 | 450 / 6 |
| P4.1 | E | ADN/FDN/PBR、ANR/IAP 多 EF 部分写；`card/phonebook/` | P2.3/P2.5/P2.6 | 1,900 / 15 |
| P4.2 | E | 卡短信；`card/sms_storage/` | P2.5/P2.6 | 400 / 7 |
| P4.3 | E | STK；`card/stk/` | P2.1、事件端口 | 850 / 10 |
| P4.4 | E | 运营商配置/APN/能力；`card/carrier/config/` | Records、事件/重连 | 850 / 10 |
| P4.5 | E | OpKey/规则/字段输出；`card/carrier/matching/` | codec、P1.2 | 900 / 10 |
| P4.6 | E | 证书/ARA-M 权限；`card/carrier/privilege/` | P2.2/P2.4/P5.1 | 450 / 9 |
| P5.1 | F | eSIM 通道/APDU/Close；`card/esim/channel/` | P2.1/P2.2 | 1,000 / 16 |
| P5.2 | F | Profile/EID/库存/Port；`card/esim/profile/` | P5.1、T/A 契约 | 1,500 / 18 |
| P5.3 | F | 认证/Prepare/BPP；`card/esim/provisioning/` | P2.4、P5.1 | 1,400 / 13 |
| P5.4 | F+H | 外部 Hook/事件；`card/esim/` | P5.1～P5.3 | 150 / 6 |
| P6.1 | H | 真实启动/关闭/重建；`infrastructure/assembly/` | M9 H/O/R | 200 / 10 |
| P6.2 | H | 条件源/库/ABI；`infrastructure/assembly/exports/` | 迁移源表 | 30 / 2 |
| P6.3 | H | 兼容 API/SA/IPC/EXT；`infrastructure/compatibility/api/` | 各业务 Owner | 720 / 12 |
| P6.4 | H | 通知/回调/重连/诊断；`infrastructure/compatibility/events/` | 各业务输出契约 | 340 / 10 |
| P6.5 | H | 原等待/定时/效果收据；`infrastructure/request/` | O 机制、FFRT/Binder | 100 / 5 |
| P6.6 | H | 纯身份类型/依赖收敛；`infrastructure/` | ABI 与原调用者 | 20 / 1 |

中心预算合计 **19,050 净增生产 LOC / 294 个新增用例**。M9 交付后的规划区间为
14,300～23,800 LOC（中心值 ±25%）和 235～353 个用例。区间反映尚未展开的
产品协议、卡型矩阵和调用者差异，不是代码填充目标。

### 3.3 M9 候选实测与目录预算

| 目录 | 当前文件 / 物理行 / 有效行 | 预计新增净 LOC | 中心最终物理行 | 测试预算 |
| --- | ---: | ---: | ---: | ---: |
| account | 33 / 3,938 / 2,997 | 1,810 | 5,748 | 41 |
| role_assignment | 19 / 3,743 / 3,160 | 1,000 | 4,743 | 26 |
| card | 25 / 2,137 / 1,604 | 13,980 | 16,117 | 164 |
| device | 4 / 1,314 / 1,187 | 850 | 2,164 | 23 |
| infrastructure | 28 / 2,956 / 2,228 | 1,410 | 4,366 | 40 |
| **合计** | **109 / 14,088 / 11,176** | **19,050** | **33,138** | **294** |

Target Host 当前真实编译 30 个 CPP；另有 7 个 CPP 只参与逻辑 GN。测试
`cases/` 与 `framework/` 当前为 178 个 C/C++ 文件、28,944 物理行和 24,618
有效行。Legacy/Target 分别注册 152/281 项测试；已审定 14 项共同语义去重，
不把 433 个后端注册相加成 433 个独立业务。

## 4. 并行开发与集成

- A 可并行推进 P1.1/P1.2，B/C/G 先固定 P2.1/P2.2/P2.3/P2.5 的会话与资源契约。
- D 可复用现有 B/C1 框架推进 P3.2/P3.3；G 单独承担成员、路由和真实资源证明。
- E 的 P4.1～P4.6 依赖相应 EF/codec/安全基础，不复制 `Records` 或电话簿算法。
- F 的 P5.1～P5.4 只建设卡侧协议/库存；已接纳 Profile 绑定仍归 T，偏好仍归 A。
- H 只维护公共入口、通知、装配、生命周期及请求基础；Owner 业务写点不得移入 H。

以下共享文件由架构师或指定 Owner 合入，普通业务 PR 不单独改造公共机制：

- `SimModule` / `sim_module_factory.cpp` 的 API 注册和装配；
- `CardCommandKind`、请求票、Session、ResourceBarrier；
- `AssignmentService` 的写集/准入契约；
- `EfRecordsRuntime`、`LoadSession` 和字段 Refresh 契约；
- Legacy/Target shared scenario、Golden、Oracle、compatibility contract。

并行子切片按实际入口或能力族分派，同一子切片记录主负责人、评审者、输入 SHA 和共享修改点。
各分支或 worktree 使用独立 Host 输出。涉及共同契约时，由负责 Owner 先明确消费者、
失败/失效及关闭语义，合入公共契约后，各业务分支更新基线并在合入版本上复验。

## 5. 每项业务验收

从[开发指导](../../SIM_Development_Guide.md)查源码和实施流程，从
[测试工程开发指导](../../SIM_Test_Engineering_Developer_Guide.md)查场景和回归方法。
旧入口、兼容行为及写权逐项查[功能台账](SIM_Architecture_Refactor_Design.md#feature-mapping)。

1. 先登记对应 SIM/WU/P 编号、事实 Owner、旧入口及冻结行为。
2. 复用或建立单个 Target 正式 Host 入口；不以测试替身直接写 Owner 状态。
3. 共同外部语义优先用一份 Scenario，已批准差异保留独立契约和 Oracle。
4. 验证原请求/epoch/session/route、失败、部分效果、迟到证据与 Stop/Drain。
5. 跑精确用例、Target 全量、适用 Legacy/Both、架构护栏及必要 sanitizer。
6. 记录复用和新增的独立用例 ID、实际净增、证据 SHA，以及 Host、产品、切换三项状态。
   新增用例按共同业务契约、Target 机制和产品专属契约登记。同一语义的后端执行、
   配置变体与 sanitizer 复跑共用用例 ID。

## 6. 产品与生产切换门禁

以下不占普通业务预算，也不因本里程碑推定完成：

- 真实 DataShare Provider 的写入归因、权限和读取因果；
- RIL/HDI 成员、结束、资源复用、厂商 Feature；
- Core/SA/IPC、共享 RIL 生命周期、注册/销毁顺序；
- 原生 OHOS `hb` 构建、SO/ABI/CFI、条件源码与卸载；
- eSIM/vSIM、66250、通信共享及 EXT/卫星真实平台；
- 真实设备/HIL、产品超时与物理资源关系；
- WU-01～WU-09 的入口、背景、恢复、重试及旧 writer 退出闭包。

产品切片按[切换顺序和完整写权单元](SIM_Architecture_Refactor_Design.md#writer-cutover)验收。
P7 核对全部原功能和条件源，完成旧入口、写者、发令者和重试者的退出及未决责任移交后，
再清理旧生产实现和过渡接缝。离线差分继续引用固定 Legacy 基线。

## 7. 最终候选边界

H01～H10 的 Host 条件已在固定候选通过，D06 未发现
`ARCHITECTURE_BLOCKER`。最终验证为 Legacy 152/152、Target 281/281、Both
24/24、Oracle 差异 0，架构/GN/migration/integrity/execution audit/editor/
mutation 均通过。Target ASan/TSan 保留相同输入范围的 16/16 证据；Legacy
ASan 仍为已登记的 Host 支撑层 BLOCKED。

H05 只确认 12 个冻结 Oracle 和 2 个额外共同语义契约，不宣称所有历史业务
共用测试体；H08 使用 14 个已审定共同语义和后端注册的执行边界。 GUI 仅保留
架构负责人确认的 C0 场景，不扩大范围。后续开发从本版开始领取 P1～P6
子包，产品切换另走 P7 与 WU 门禁。
