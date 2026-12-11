# Linux Host Primary 替换

本轮基线为 `783f35a1aadf148605375e72f528c8ef52a21c15`。本地 HEAD、main、origin/main 和
GitHub 的 `refs/heads/main` 在开始时一致。现有两个替换可执行文件各自装配一个 SIM 图。
里程碑 `MULTISIM_LINUX_PRIMARY_REPLACEMENT_READY` 以双端真实入口、顺序 Oracle、工程门禁和最终 SHA 为准。

## 调用链与职责

两端都执行 [CoreServiceSim::SetPrimarySlotId](../services/core/src/core_service_sim.cpp#L516)。
Core 依次检查系统应用、权限、Manager、能力、卡在位和激活，然后写用户偏好并调用 Manager。
Legacy 进入 [SimManager](../services/sim/src/sim_manager.cpp#L469) 和
[MultiSimController](../services/sim/src/multi_sim_controller.cpp#L1494)。
Target Manager 转发三个实际使用的接口给
[SO 的私有接口](../services/multisim/infrastructure/assembly/exports/sim_service_module.h)，
经唯一的 `CreateSimServiceModule → CreateCoreSimModule` 创建同一个 `SimModule`。
系统入口经实际 `CoreManagerInner::SetPrimarySlotId` 传递原来的 `isUserSet` 值。

| Legacy 业务责任 | Target 对应位置 | 基线及本轮变化 |
| --- | --- | --- |
| 权限、能力和用户偏好 | 原 Core | 复用现有生产对象和相同的前置校验 |
| 卡在位和激活 | Card Observation、Topology 和 Account 视图 | Manager 在 SO 内分别查询 Card 会话和当前 Account 激活；槽目录只界定合法位置 |
| 当前 Primary 目标 | `SimPrimaryTopologyPort` | 继续携带当前 Binding 修订与 ICCID，提交时由 Owner 复核 |
| 分支计划和角色写集 | `PlanPrimarySwitch`、Assignment Service 和 Aggregate | 复用 C0、B、C1 分支与 Primary/Data 写集 |
| RIL 请求与回执 | `SimResourceRadioRuntime`、ResourceBarrier、RuntimeOperationStore | 复用原票、阶段、成员、Owner 调度和排空责任 |
| 参数与广播 | Assignment Store 和输出端口、Legacy Completion | Manager 路径传递原偏好写权，Primary 联动 Data 后继续发原 Data 行为事件及成功后的账户通知 |
| 扩展卡槽和厂商调度 | 既有设备和产品边界 | 产品待验，Linux 成功场景使用双物理槽 |

| 写入 | Legacy | Target |
| --- | --- | --- |
| `persist.telephony.userPreferPrimarySlot` | Core 在所有校验通过后写一次 `true`，已返回的参数错误不阻止 Manager 调用；Manager 入口本身不写 | 同一个 Core 持有写权。可信 Manager 路径为 `CALLER_OWNED`，系统操作不写该参数；已有独立权限门面仍持有原偏好写入契约 |
| Primary 槽和 ICCID | C0 立即保存；B 成功回执后保存；C1 CHECK 前保存，失败按旧值恢复 | 原 Assignment Owner 经 Store adapter 投影槽和 ICCID；继续使用 Legacy SHA-256 大写十六进制 |
| 默认 Data | Primary 成功路径中主卡广播后写入，随后发送 Data 广播及行为事件 | 同一 Assignment 写集和输出端口；原成功条件下账户变化通知先于 API 返回 |

C0 已在主 modem 的路径没有切换命令。相同 Primary 身份和槽的重复请求抑制主卡广播，
仍执行参数、Data 广播、行为上报和 Manager 账户通知。B 的设备失败返回旧错误，
不提交 Primary/Data；B 状态广播携带用户标志。C1 的 CHECK 使用旧能力，UPDATE
通过通知回执关联，COMPLETE 携带原协议轮标识。C1 状态广播的用户标志是 `false`。
C1 同步返回前 Legacy 还发起卡状态回取和缓存刷新。实际驱动这段刷新和后续账户变化，
以及厂商 `SendSimChgTypeInfo`，需要分别验证。Legacy 共同用例观察到三个
`GetSimStatus` 请求及双卡的电话簿 EF 查询。Target 的现有 `EndLegacySenseSwitch`
端口完成了 Radio 收尾，Linux 共同用例尚未证明等价的 Card/Account 刷新。

## 本轮证据范围

共同用例位于 [PrimaryReplacement](../services/multisim/test/cases/target/replacement/primary_replacement_test.cpp)，
通过现有替换工程编译至两个独立进程。C0 校验重复调用、Preference 写失败及非法位置。
B 比较失败与成功回执的持久化和通知顺序。C1 记录六条有序命令及回执。独立空槽场景
检验已配置但没有卡的物理槽。共同顺序契约取自 Legacy 真实入口的 XML，见
[Primary Oracle](../services/multisim/test/cases/data/primary_replacement_contract.json)。
冻结的 SIM028 用例、断言和 Golden 继续保留。

四个共同场景各自在 Legacy 和 Target 通过，Oracle 对写参数、主卡/默认 Data
投影、六条 C1 切换命令及回执、业务通知和返回值的有序比较为零差异。
C1 对照还确认，旧参数快照必须先读 ICCID 再读槽位。对照范围包括 Primary 切换，
Legacy C1 收尾发出的 Card/Account 刷新单独保留为待验证项。
全量回归还复现了既有 `HostLifecycleConcurrentStopCannotDrainBeforeSeals` 测试的不确定性。
用例现在保持 Owner 队列关闭直至第一次 Stop 返回，原 GTest ID、观察值和断言均保留。
全量模式把 Legacy 子报告交给历史迁移比较器，Both/Oracle 继续使用两个后端的报告。
两个进程可使用相同 GTest ID，历史迁移比较器仍检查 Legacy 子报告中的重复 ID。

Legacy 允许普通协议和专用 RIL 的不同准入点。自动 C1 已发出 CHECK 时，用户请求可
到达 Core 并尝试 B，两个流程分别持有各自的等候状态。现有源码不足以确定这种交错
在产品上的统一胜出次序。Linux Target 现有独占 Primary 准入的交错目标仍待裁决。
本轮未定义用户抢占或自动覆盖规则。卡应用尚未验证时的物理在位、卡在位但未激活、
绑定在校验与提交之间失效，以及真实 Core 请求在途时的 Stop/Drain 和同进程
旧 Radio 票隔离，仍需补充替换级证据。已有组件和跨 SO 生命周期回归继续覆盖各自边界。

<a id="primary-build-debug"></a>

## 构建与诊断

```bash
TEST=telephony_core_service/services/multisim/test
OUT=.host-out
python3 -B "$TEST/scripts/test.py" build --backend both --out "$OUT" \
  --target sim_test_replacement_legacy_host sim_test_replacement_target_host
python3 -B "$TEST/scripts/test.py" run --backend both --out "$OUT" \
  --target sim_test_replacement_legacy_host sim_test_replacement_target_host \
  --filter SIM-CORE-PRIMARY --compare-with-oracle --full-evidence
python3 -B "$TEST/scripts/test_flow_catalog.py" --check \
  --binary "$OUT/build/sim_test_replacement_target_host"
```

Legacy 断点为 `CoreServiceSim::SetPrimarySlotId`、`SimManager::SetPrimarySlotId`
及 `MultiSimController::SetPrimarySlotId`。Target 从相同 Core 方法进入 Manager
转发，经 `SimModule::SetManagerPrimarySlotId` 到 `SimAssignmentService::StartPrimarySwitch`。
在 GDB 用 `bt` 和 `info symbol $pc` 确认实际源码路径与 ELF 归属。优化构建可能折叠
转发帧，在 `StartPrimarySwitch` 停住能观察 SO 中的实际实现。端口参数与重复/晚到反馈
可从 `SimResourceRadioRuntime::SwitchPrimaryRadio` 和 `AcceptDeviceResult` 观察。

本轮 GDB 在 Legacy 的 `MultiSimController::SetPrimarySlotId` 命中时，上两帧是
`SimManager::SetPrimarySlotId` 和 `CoreServiceSim::SetPrimarySlotId`，代码位于
`sim_test_replacement_legacy_host`。Target 在 `SimAssignmentService::StartPrimarySwitch`
命中时，`bt` 显示 `SimLegacyFacade::SetPrimarySlotId`、`SimModule::RunPrimarySlotSwitch`
和原 Core 入口，`info symbol $pc` 和 `info sharedlibrary` 将 Assignment 实现定位到
`libtel_sim_service_host.so`。两端使用带符号的普通 Host 构建。

OpenHarmony 产品侧的 Core 发布、共享库 ABI/CFI、真实 SA/IPC、通信栈和厂商设备验证继续待验。
现有 CD-ROLE-02 记录仍适用。
