# AF-2 M9 架构基础交付验收记录

## Architecture Ready 里程碑结论

**状态：`AF2_M9_ARCHITECTURE_READY`。** 固定候选为
`c2480eb29b18ec8a214096f9ad120f80e2715a4d`。D06 独立反审未发现
`ARCHITECTURE_BLOCKER`；H01～H10 的 Host 技术条件已经具备同候选源码和运行
证据。普通开发人员可按
[开发指导 v2.3](../migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md) 从稳定架构继续领取
32 个业务子包。该结论不表示产品 Provider、RIL/HDI、Core/SA/IPC、设备、SO/ABI
或 WU-01～WU-09 已验收，也不改变正式产品仍使用 Legacy 的事实。

| Gate | 最终状态 | 源码与运行证据 | 独立反审 / 剩余事项 |
| --- | --- | --- | --- |
| H01 | PASS | 正式 `CreateCoreSimModule`、T/A/O/R/C/I/H 单图、B/C1 正式入口；Target 281/281 | 唯一写权及成员来源无 blocker；产品装配独立 |
| H02 | PASS | 原票、Session/route/fence、资源、Store/Owner receipt、Refresh、双遍 Stop/Drain、跨实例 | 无 premature Drain/resource 或 late evidence blocker |
| H03 | PASS | 发现、查询/资料、偏好、四角色、B/C1、Show Number、PIN、EF/ICCID、Reload；PUK/IMSI 扩展 | 都通过正式生产 Host 路径，不再依赖测试替身创建业务状态 |
| H04 | PASS（Host） | Legacy/Target 独立 Host archive/ELF、30 个 Target Host CPP、7 个逻辑 GN CPP、遗漏负控 | 原生 OHOS 生产链接是产品门禁 |
| H05 | PASS（契约边界） | 12 个冻结 Oracle、2 个额外共同语义、14 个已审定共同语义；Both 24/24、Oracle 差异 0 | 不宣称所有历史测试共体或全部 B/C1/ICCID 体共享；更广去重是非阻塞改进 |
| H06 | PASS（M9 范围） | CLI/editor/precise debug/源码定位；Legacy 152/152、Target 281/281；架构负责人确认指定 GUI C0 场景 | 仅登记该 GUI 场景，不推定其他 GUI/设备场景 |
| H07 | PASS | GN/migration/architecture/integrity、运行时 mutation、执行审计、N01～N11 对应反例证据 | D06 无 blocker；负控必须失败且恢复通过 |
| H08 | PASS | 62 SIM、9 WU、32 P；109 文件 14,088/11,176 行；19,050 LOC/294 用例中心预算 | 范围及 ±25% 假设公开；未宣称历史测试已全部语义去重 |
| H09 | PASS（边界） | 产品责任、未切换 WU、Provider/RIL/HDI/设备/ABI/SA/HIL 清单明确 | 全部为 PRODUCT_GATE，不妨碍 Host 开发 |
| H10 | PASS（Host） | PUK 与 IMSI 独立分支已合入同一图，Target/Legacy/组合验证通过 | 业务错误码之外的产品扩展另行验收 |

同候选最终执行为 Legacy 152/152、CI Admission PASS、Target 281/281、
Both 24/24、Oracle differences=0。Target ASan/TSan 16/16 采用相关源码和执行
输入未变化的有效保留证据；Legacy ASan 保留既有 Host FFRT/符号闭包
BLOCKED，不冒充 PASS。静态、GN、migration、integrity、editor、mutation、
production execution audit 和 `git diff --check` 均通过。

证据、H08 清单、最终 62/9/32 台账及
[D06 独立反审](../../../services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/d06-independent-review.md)
已归档。

**实施检查点。** 输入 `bf7d0c689f7e12320c864a6866a2c8d92d0bd660`。
初次 Radio／工程成果为 `7264a3940595fa206c61583315338caae4ba269b`。
主体回归和目录实测候选为 `b6f6c25eed8b690da53f5b86ef3e7883cbe46916`。
后续完成 Submit 结果归属和 C1 同步回包修订。
[当前执行状态](../../SIM_Refactor_Execution_State.md#current-status) ·
[执行历史](../execution/SIM_Refactor_Execution_History_20261130.md#af2-m9-status) ·
[开发指导 v2.3](../migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md) ·
[原始命令和证据](../../../services/multisim/test/docs/evidence/af2_m9_20261126/README.md)

| 子阶段 | 实施及核对 | 状态 |
|---|---|---|
| M9.1 | 修复成员重复 Submit、部分未发提前归还资源、拒绝投递错删回执。预身份应用独立于账户发现 | B/C1 真实成员、路由、全图关闭收据未结 |
| M9.2 | 继承 M2～M8 样板。定位 Legacy UnlockPin 和 ICCID 解码入口 | UnlockPin、ICCID EF 至 Records、正式 B/C1 样板待补 |
| M9.3 | Legacy 根产品与 Host 共用 SIM 源定义，Host Legacy 拆分 archive，Target 独立 archive。54 个 Legacy 源及 eSIM 条件顺序核对 | 产品构建待环境 |
| M9.4 | Target CPP 自动发现，M6 两端复用操作序列、原返回及空名称断言 | 其他共同样板继续归一 |
| M9.5 | 复用 CLI、构建、LLDB 与自动化围栏 | 人工和技术分别验收 |
| M9.6 | 逐文件统计和 SIM/WU/P 候选台账 | 逐项证据、独立开发、正式签收未结 |

## 历史十项门禁记录

| Gate | 结果 | 实际证据及剩余事项 | 验收责任 |
|---|---|---|---|
| H01 | FAIL | 成员、投递、同步重入及 C1 成员快照负控已修复。B/C1 真实成员来源及 A 锁外逐步交接欠缺 | 架构师／Owner |
| H02 | FAIL | 已验证会话前置及成员配对。正式图 B/C1、PIN/EF、Refresh、全图关闭与重建待验证 | 架构师／测试负责人 |
| H03 | BLOCKED | M1～M8 调试记录可用。缺 UnlockPin、ICCID EF 和正式 B/C1 | 业务 Owner |
| H04 | BLOCKED | Host 独立链接及源表对照。缺匹配 OHOS 树和 hb，产品独立库及条件源未验收 | 构建负责人 |
| H05 | FAIL | 一个共同样板复用体，Target CPP 自动入 GN。其余仍有双实现业务测试体 | 测试负责人 |
| H06 | PENDING_MANUAL_ACCEPTANCE | CLI 技术证据独立保存，仍需真实 GUI Run、Debug、刷新、生产断点 | 开发组长／测试负责人 |
| H07 | FAIL | GN 与依赖围栏、Radio 正反运行有证据。构建遗漏负控已验证。全图卡态／Refresh／关闭仍需补齐 | 架构师／测试负责人 |
| H08 | FAIL | 62 个 SIM、9 个 WU、32 个 P 已建候选台账。入口、语义去重、认领及核销需逐项复核 | 架构师／组长 |
| H09 | PENDING_MANUAL_ACCEPTANCE | 下表记录证据责任和保留写权。外部负责人仍需认领 | 产品／外部接口负责人 |
| H10 | BLOCKED | 两项样板和非框架作者证据欠缺 | 开发组长／架构师 |

## 已完成的候选验证

Legacy 147/147、Target 171/171，M1～M8 与本轮负控执行。Legacy CI 和真实执行审计通过。
ASan、TSan 各 73/73。CD 独立回归 Legacy 2/2、Target 8/8。12 个共同契约场景
24/24，Legacy/Target 和 Oracle 差异均为零。独立 worktree 的 Target 冷跑、热跑（直接复用
ELF）、新增单 CPP 增量分别为 57.66、0.51、23.97 秒。LLDB 单步实际观察预身份应用、
原代次、TopologyService 发现和 Stop，过程退出 0。标准库字符串格式器有摘要解析错误。
后续修订直接返回每笔 Radio 交接结果。基线在同步回调重入时误报首笔未发，复验恢复
首笔成功、第二笔未发，原结果只投递一次。C1 修订后 Target 173/173，ASan 和 TSan 各 128/128，目标 B/C1 组件执行审计通过。

## 独立反向审查

独立 Agent 在冻结基线用真实资源运行代码复现两个竞态。原 P 发送两次，Q 未发时 K 提前
可用，原 P 序列丢失。修订后 P、Q 各一次，竞争请求零发令，P 可继续核对。投递负控基线
交付为 2、1、1，修订后为 2、1。原源码、失败输出和复验均已归档。

反查确认正式 SimModule 的 B/C1 尚未执行，旧 A 仍用目录和 Binding 代次构造成员及会话。
独立探针确认 C1 同步重入撤销原记录后旧循环崩溃。修订后每轮按值提交，核对原步骤，
6 次发令且单次完成。真实成员来源和锁外交接仍未接通。
LoadSession 资格逻辑仍待实际 EF 路径消费。遗漏源码负控另复现 archive 残留旧对象，修订
归档命令后实际链接失败，恢复源码则通过。附加 B/C1 执行审计曾记录 Debug inline 实例计数为零。终态提交集中至生产翻译单元后通过。所有技术门禁闭合后进行最终独立反审。

## 产品阻塞和责任

| 责任 | 待取证事项 | 可独立推进及切换边界 |
|---|---|---|
| Provider／T、A | 原写归因、读取因果、重建前驱 | Host 字段与 Reload 可继续。WU-01、02、03、05 保留原 writer |
| Device／R、G | RIL/HDI 原成员、结束和复用、原生 MSISDN | 受控 Host 协议及隔离可继续。WU-04、06、07 需实证 |
| 产品 H、C、构建 | Core/SA/IPC、共享 RIL、OHOS 构建、SO/ABI/CFI 及驻留 | Host 装配和构建可继续。WU-07、09 保留原重试及出口 |
| eSIM／F、外部平台 | 66250、eSIM/vSIM、通信共享、卫星及 EXT | EF/codec 可独立开展。WU-08 按实际共享资源和调用端验收 |

**前批记录的验收口径。** 在唯一执行状态记录冻结 SHA、H01～H10 的正反证据、真实 GUI、
两项独立演练的 PR 与实际开发者、最终反审和负责人确认。


## 架构基础交付

本批输入 `411b10672f8e119daa1ad21c9afd9984da99fe44`。B01 的完整 Host Legacy 归档包含
51 个原实现 CPP，Primary 与 Bootstrap 共同链接此归档。Target 归档仍独立编入 25 个 CPP。
生成 Host GN 图确认两个归档均为非 testonly。Legacy 和 Target 的 ELF 及代表生产符号
已实际核对。产品根入口继续使用 Legacy，OHOS 原生构建仍缺匹配环境。
[归档及 ELF](../../../services/multisim/test/docs/evidence/af2_m9_foundation_20261126/elf-and-archive.log)


### 当前 B01～B08

| 任务 | 证据和实际范围 | 当前结果 |
|---|---|---|
| B01 | Legacy 51 CPP 与 Target 25 CPP；独立 ELF、GN check、实际遗漏/恢复 | Host PASS；OHOS 产品 BLOCKED |
| B02 | 八个共用源码业务路径；Both 12×2、Oracle 差异 0；Reload 两端正向通过 | 稀疏 simId 已批准按 CD-04 执行独立契约 |
| B03 | 原 PIN 接入点、状态/剩余次数契约，已有 Legacy 回归。Target 只有预身份会话 | 原 PIN 传输、资源及完成责任缺证，局部 BLOCKED |
| B04 | 原 EF 解码链、LoadSession 纯规则、预身份发现 | 真实 EF 发令与 Records 接纳待接，局部 BLOCKED |
| B05 | 独立 worktree、CLI、增量、自动定位及两端 LLDB | CLI PASS；GUI 未执行 |
| B06 | 生产依赖、两端隔离、源码遗漏、实际链接、共用体依赖和冻结资产 | 静态 PASS |
| B07 | 实际枚举、源码位置、编译与受审计的方法、SIM/WU/P 对账 | 未归类业务语义和剩余预算尚未冻结 |
| B08 | B/C1、锁外交接、会话与 LoadScope、全图关闭和跨实例反例输入 | 已准备，组合验证未执行 |

### Architecture Ready 当前技术检查

执行 [AD-01～AD-04](../architecture/SIM_Target_Architecture_Design_v1.2.md#architecture-ready-decisions)。
下表记录当前 Host 技术检查。早期基础工程验证保留在本节末，后续变更见唯一执行状态。
当前业务任务见[开发指导 v2.3](../migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md#32-packages)。当时的施工输入见[历史 M9 实施与测试执行计划](https://github.com/zjuluowu/multisim/blob/f00732ac8c1aa1d737a3d690430217eefd9b2bfb/telephony_core_service/docs/reference_archive/milestones/SIM_AF2_M9_Implementation_and_Test_Execution_Plan.md)。

| 检查 | Host 完成条件 | 当前证据 |
|---|---|---|
| H01 | 正式 SimModule 对象图、核心职责和唯一写权，包括 B/C1、真实成员及锁外交接 | PASS，正式对象图、原成员/路由、锁外交接及 D06 同候选完成 |
| H02 | 卡应用会话、公共请求与资源、Refresh、关闭收据和跨实例重建 | PASS，原票/资源/Owner/Store 分责、字段 Refresh、双遍关闭与跨实例重建完成 |
| H03 | 九类样板通过正式生产入口执行 | PASS，正式样板及 PUK/IMSI 扩展在同一生产 Host 图通过 |
| H04 | 独立 Legacy/Target Host 生产库，源码归属、逻辑 GN 与真实链接核对 | PASS，独立归档、ELF、源码遗漏负控及当前编译闭包完成 |
| H05 | 适用的业务测试共用，兼容差异契约独立，业务与机制用例可追溯 | PASS，按契约复用 14 个已审定共同语义；12 Oracle + 两项额外契约，保持 B/C1 证据边界 |
| H06 | 双端 CLI、精确单例、生产与测试源码发现、增量、LLDB 和 VS Code 指导 | PASS（M9 范围），CLI/editor/LLDB 与指定 C0 GUI 人工验收完成，不扩大 GUI 覆盖 |
| H07 | GN、静态护栏及全图场景的确定性反例和运行时负控 | PASS，静态/迁移/完整性和运行时负控/变异/执行审计完成 |
| H08 | 剩余功能、源码及依赖、验收、代码与测试预算实质对账 | PASS，62 SIM/9 WU/32 P、实测规模、角色与区间预算完成 |
| H09 | 记载独立产品门禁及禁止提前切换条件 | PASS。原生 Provider、设备、Feature 矩阵及生产切换独立验证 |
| H10 | 两项独立 Agent 扩展及同候选组合回归 | PASS，PUK/IMSI 两支独立实施、合入同图并完成组合回归 |

基础工程阶段已收敛。全局为 `AF2_M9_ARCHITECTURE_READY`，后续进入可领取业务
特性补充，不自动进入产品替换或 WU 切换。
普通 Verify 已验证 Legacy 调试，Target 另有 Developer；Legacy 无 LTO 的产品专属符号、
GUI 与原生产品均在其证据边界内。当前样板及剩余时序见
[执行状态](../execution/SIM_Refactor_Execution_History_20261130.md#af2-m9-status)。

基础工程候选全量 Legacy 148/148、Target 174/174。12 个冻结 Oracle 共 24/24，差异为零。
另有一项连续 ID Reload 共用断言在两端通过。Legacy 稀疏历史 ID 的差异保留实测。
Legacy CI（含变异与恢复）为新增 Reload 前的 147 登记基线。ASan/TSan 各 130/130
为稀疏探针阶段专项。两个后端 LLDB、源码定位 322 个登记及归档遗漏负控已执行。
[原始证据及下阶段反例](../../../services/multisim/test/docs/evidence/af2_m9_foundation_20261126/README.md)
