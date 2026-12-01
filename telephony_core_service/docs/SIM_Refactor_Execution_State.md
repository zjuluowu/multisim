# 多 SIM 重构执行状态

<a id="current-status"></a>

## A. 当前项目状态

最近核实日期：**2026-12-02**。

| 基线 | SHA / 结论 |
| --- | --- |
| 最新官方上游 | GitCode `master` `26ab42bff524c23a080609d730ac750e97a47fae` |
| 上游同步与适配代码提交 | `9a9d4f9e2d9cc22e506b87f3d3899aac5fa03633`，Legacy Admission 155/155 |
| Round 1.1 文档核验输入基线 | `50aed35be0bb00ab99a148a2ae696136e74ece49`。该文档核验轮开始时 `HEAD == origin/main`，未重跑全量 Host 测试。 |
| Round 1 Developer Onboarding Parent | `9a20f41335cd5668f4514724d9bb5929eaae326d`；历史上是首轮优化提交 `50aed35b` 的 Parent |
| 最近正式 Architecture Ready 候选 | `c2480eb29b18ec8a214096f9ad120f80e2715a4d`；是当前 main 的祖先，下面结果只属于该候选 |
| 独立 Legacy 入口审查输入 | `bab197e9573ef9ce9c7c81faf33746b0b4ecf273` |

输入基线、正式候选和历史审查输入用途不同，不能互相替代。Round 1.1
提交后的新 SHA 不在文档核验开始时预先写入。候选证据可以保留和引用，但不能
描述为输入基线刚刚执行通过；开发变更需根据实际影响范围重新执行适用测试。

| 维度 | 当前状态 |
| --- | --- |
| 架构 | **AF2_M9_ARCHITECTURE_READY** |
| 业务开发 | M1～M9 已建立可执行框架与样板；进入剩余 P1～P6 业务补齐 |
| 生产写权 | WU-01～WU-09 全部 `LEGACY_ACTIVE` |
| 产品迁移 | 未接入正式生产切换；Provider/RIL/HDI/Core/SA/IPC/SO/设备分别待验 |
| 当前生产入口 | 仍主要由 `services/sim/` 承担；`services/multisim/` 为目标 Host 骨架和已接入切片 |

`AF2_M9_ARCHITECTURE_READY` 只关闭 Host 架构基础验收，不关闭产品
Provider、RIL/HDI、Core/SA/IPC、真实设备、eSIM/vSIM、SO/ABI/CFI、生命周期
或 WU 写权切换。

## B. 已完成

- AF-1 核心架构签收：T/A 事实 Owner、原票、Binding、角色准入、资源资格和关闭契约。
- AF-2 M1～M9：正式 SimModule 对象图、账户发现、Primary、Voice/SMS/Data、
  资料/IMS/号码、Reload、UnlockPuk/IMSI、共享资源和独立回归已建立 Host 样板。
- AD-01～AD-04 与已批准的
  [CD-01](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-01)、
  [CD-02](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-02)、
  [CD-03](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-03)
  和 [CD-04](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md#cd-04)
  已进入兼容回归。
- Legacy/Target 双后端、共享 Scenario、精确 Oracle、架构/GN/迁移护栏、
  ASan/TSan 适用样板、VS Code/LLDB 调试链路已建立。
- CLI/LLDB、编辑器发现与 Legacy Primary 证据加固专项完成。原始自动化采集
  保留当时的 `GUI_NOT_RUN`；后续指定场景
  `RealSimPrimary.C0CoreToRealManagerAndController` 的 Windows VS Code
  Testing 面板 Debug Test 为 `GUI_MANUAL_VALIDATION = PASS`，来源为
  `ARCHITECTURE_OWNER_MANUAL_CONFIRMATION`。该结论只覆盖这一 Legacy C0
  场景，不证明全部 Legacy/Target GUI、产品设备或 HIL 通过。
- 五组一级目录 `account`、`role_assignment`、`card`、`device`、
  `infrastructure` 及源码/测试导航已固定。

固定候选 `c2480eb29b18ec8a214096f9ad120f80e2715a4d` 的最终 Host 证据：
Legacy 152/152、Target 281/281、Both 24/24、12 个冻结 Oracle、Oracle
differences=0；架构、GN、migration、integrity、technical、execution audit、
editor discovery、mutation 均通过。Target ASan/TSan 为相同输入范围 16/16；
Legacy ASan 仍受既有 Host FFRT/产品符号限制，保持 BLOCKED。

完整时间线和原始固定输入移入
[执行历史](reference_archive/execution/SIM_Refactor_Execution_History_20261130.md)；
候选原始证据见
[AF-2 M9 evidence](../services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/README.md)。

## C. 当前有效架构基线

- Account、Card、Role Assignment、Device 各自拥有业务事实；公共 Request、
  Store、Adapter、Compatibility、Assembly 没有业务写权。
- 对外身份与内部实现身份分离；稀疏 `simId` 合法。
- Binding、Owner、Session、epoch/request/step/attempt 和 route 按原请求保存；
  晚到结果只能结清原责任。
- CD-01～CD-04 兼容行为只在对应 Host/外部契约范围生效。
- Radio/卡命令先取得 `ResourceBarrier`；等待返回、设备返回、通道关闭和
  资源静止分别证明。
- Stop/Drain 必须覆盖已接纳业务、Owner/Store/请求、设备责任和共享宿主生命周期。
- eSIM Profile 协议/库存归 Card，已接纳绑定归 Account，偏好归 Role
  Assignment；不复制高层 66250 状态机。
- 生产切换按完整 WU 关闭初始化、重载、后台、恢复、厂商入口和查询回写；
  不允许出现双 writer、双执行或双重试。

详细规则见[架构快速指南](SIM_Architecture_Quick_Guide.md)。

## D. 剩余任务

| 任务包 | 状态 | 主要依赖 | 下一步 | 验收重点 |
| --- | --- | --- | --- | --- |
| P1 Account：P1.1～P1.4 | 可领取，未完整完成 | M9 T/Store/Binding；P2.1/P2.5/P2.6 按具体能力 | 从 P1.1 开始补查询/CRUD 与未知身份恢复，再推进发现、历史/eSIM 资料和号码后台回写 | 旧入口、稀疏身份、字段写权、Reload/晚到、Legacy/Target 差分 |
| P2 Card/Records/资源：P2.1～P2.7 | 部分样板已完成，业务未完整 | Session、LoadSession、ResourceBarrier、EF/Codec | 固定卡态/真实资源契约，补 PIN2/PUK2、EF、Records、Refresh | 设备成员、会话代次、Unknown、字段隔离、资源复用 |
| P3 角色/Radio：P3.1～P3.5 | M3/M4/M5/C1 样板完成，业务未完整 | P2.1/P2.2、M9 A/T/Radio | 补激活、并发写集、Primary/产品策略、DSDS、角色恢复 | 旧返回/通知、冲突准入、重试唯一责任、设备结束 |
| P4 Phonebook/STK/Carrier：P4.1～P4.6 | 未完整 | P2.3/P2.5/P2.6/P5.1 按项 | 按真实 EF/codec DAG 迁入，不复制 Records/电话簿算法 | ADN/PBR/SMS/STK/运营商/ARA-M 原路径和权限 |
| P5 eSIM：P5.1～P5.4 | 未完整 | P2.1/P2.2/P2.4、T/A 契约 | 补通道/APDU/Profile/Port/Provisioning Hook | 共享资源、66250 边界、外部任务、T/A 事实写权 |
| P6 生产兼容与装配：P6.1～P6.6 | Host 机制部分完成，生产未接入 | 对应 Owner、WU predecessor | 推进真实启动/关闭、条件源、API/SA/IPC、事件与 ABI | 原接口、初始化顺序、进程单例、RIL 生命周期 |
| P7 产品切换与 WU-01～WU-09 | 阻塞/待完整产品门禁 | P1～P6 对应切片、真实产品输入和外仓证据 | 按 WU 逐项冻结全部旧写者、执行者和重试者 | 根 GN/OHOS build、SO/ABI、Provider/RIL/HDI、真实设备 |

完整 P 子包范围、预算和旧功能编号查
[开发指导 v2.3](reference_archive/migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md#32-packages)
与[功能/WU 台账](reference_archive/migration/SIM_Architecture_Refactor_Design.md)。

## E. 下一步推荐任务：P1.1

**目标：** 在现有 Account Host 对象图中补齐账户查询/CRUD 与未知身份恢复，
不改变公开接口或生产写权。

- 前置条件：M9 T/Store/Binding、CD-04 稀疏 simId、当前 Provider 契约。
- 交付：确定旧入口；Account 正式用例；逐字段 Store receipt；Current/
  Historical 查询；Target/Legacy/Oracle 场景。
- 验证：精确用例、Target 全量、适用 Legacy/Both、架构/GN/migration/
  integrity；验证稀疏 ID、未知 ID、删除、Reload、晚到结果和 Stop。
- 验收：每类资料仅由 Account 写入，公开返回顺序不变，Host PASS 仍只登记
  Host，WU-01/02 写权保持 `LEGACY_ACTIVE`。

若账户切片被产品输入阻塞，可优先推进独立的 P2.1 卡状态/映射契约，但不得
重新建立第二套账户或请求机制。

## F. 禁止重复开展

- 已关闭的 AF-1 架构设计收敛、AF-2 M1～M9 Architecture Ready。
- 已批准的 AD-01～AD-04、CD-01～CD-04。
- 已关闭的 Legacy C0 失败修复、CLI/LLDB Debug、Legacy Primary 证据加固、
  M9 分支收敛和测试导航整理。
- 发现新缺陷时只建立针对该缺陷的最小修复与验证，不重开整个专项。

## G. 产品接入边界

以下任一未完成时不得宣称产品或最终迁移 PASS：真实 Provider 事务/权限与
读取因果；RIL/HDI 厂商实现、资源结束和硬件静止；Core/SA/IPC/初始化顺序；
原生 `hb`、条件编译、SO/ABI/CFI/卸载；eSIM/vSIM/66250/通信共享外仓契约；
真实设备/HIL；WU-01～WU-09 所有写入口、执行入口、后台、恢复和旧重试退出。

Host ASan/TSan、Oracle 或 GUI 的通过结论只覆盖已记录的输入、二进制和场景。

## H. 最近状态更新

| 项 | 结果 |
| --- | --- |
| Git 可达性 | 审查输入 `bab197e9573ef9ce9c7c81faf33746b0b4ecf273`；历史恢复块已重新核对 |
| SetPrimarySlotId | Legacy Host 恢复原入口后 152/152 + CI Admission；Target 281/281、Both 24/24、12 个 Oracle 场景 differences=0。Proxy/Stub helper 用例被独立审查判为非生产入口测试并删除 |
| Legacy 入口审查 | `6172c7adb`、`d6b895cb1` 的 Legacy 生产 helper 已撤销；真实 Proxy/Stub 测试移入既有 OHOS 原生 gtest，当前环境不将其标为已运行 |
| 上游同步验收 | Legacy 实装官方增量，Target 适配调用方可见槽数。Legacy CI Admission 155/155，Target 282/282，Both 26/26，13 个 Oracle 场景零差异。原生产品验收 BLOCKED。 [测试 SHA 与证据](../services/multisim/test/docs/evidence/upstream_sync_20261202/README.md) |
| 下一任务 | P1.1 Account 查询/CRUD 与未知身份恢复 |

## I. 历史 G2a 恢复检查点

<!-- sim-refactor-recovery-v1 -->
```json
{
  "schema_version": 1,
  "main_baseline": "5eed2181628e9e74f618231007d927ebd5cb92cd",
  "g2a_base": "9f58c9727c7455d01cae6b739e75db7b294a6358",
  "g2a_branch": "work/g2a-readonly-checkpoint-20261030",
  "g2a_commit": "cc787945792527eeb94bc20a5e955315d6269e83",
  "evidence_path": "telephony_core_service/test/systemtest/configs/g2a_checkpoint_evidence.json",
  "required_code_paths": [
    "telephony_core_service/services/core/src/legacy_sim_query_binding.cpp",
    "telephony_core_service/services/multisim/application/query/real_sim_count_query.cpp",
    "telephony_core_service/test/systemtest/scripts/run_g2a_query.py",
    "telephony_core_service/test/systemtest/scripts/audit_initialization.py",
    "telephony_core_service/test/systemtest/scripts/prepare_dependencies.py",
    "telephony_core_service/test/systemtest/scripts/prepare_openssl.py"
  ]
}
```

该块仅固定历史祖先和 G2a 只读证据，不是当前 HEAD，也不循环记录本文
自身提交 SHA。历史路径可以从检查点恢复；当前源码路径以五组目录和迁移
记录为准。恢复工具验证 Git 可达性与已保存证据，不能替代当前业务测试。
