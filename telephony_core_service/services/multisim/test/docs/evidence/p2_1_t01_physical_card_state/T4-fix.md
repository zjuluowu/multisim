# P2.1-T01 会话隔离修复候选

2026-12-03。从干净的本地及远端 `main` 基线 `bf3850f014a2b193a75488f7c2875a7d145d569a` 开工。生产与测试候选为 `70fa0031e1beb49f057549e1a47cbf8c9fe5e317`。历史独立 T4 结论为 BLOCKED。本轮的修复及回归已完成，候选等待独立复审。 [独立 T4 历史报告](T4-review.md) · [本轮原始证据、命令和反例](t4-fix-evidence.tar.gz)

## 根因与修复

`SessionRegistry::ObservePhysicalCard` 用槽内旧 raw 判定常规状态输出，同时在 raw 相同时沿用旧快照的公开态。原逻辑在来源已经从 g1 换成 g2 时仍沿用旧状态，再把 `NOT_READY` 写入 g2 的应用锁。真实命令结果可以成功返回，`AcceptPinUnlock(g2)` 却返回有值的 `false`，跳过该请求的状态变更和成功凭据发布。 [Card 状态接纳](../../../../card/state/session_registry.cpp#L120) · [PIN/PUK 命令完成](../../../../card/security/pin_unlock_runtime.cpp#L65)

修复以同一来源 Session 和相同 raw 为保留解锁中间态的条件。g2 的首条可信 PIN/PUK 从其 raw 独立投影为 LOCKED，其成功回包再将同代状态改为 NOT_READY，仍保留 raw、卡型和锁因。后续 READY 作为独立设备观察处理。槽内观察水位、应用失效规则、raw 变化输出和卡型输出沿用原条件。生产变更仅在 `session_registry.cpp`，调用接口、Legacy 业务、生产写权和兼容裁决维持原样。 [生产改动](../../../../card/state/session_registry.cpp#L120) · [追加的架构源演进记录](../../../cases/architecture/p2_1_t01_t4_fix_source_evolution.json)

## 修复前后与回归范围

| 检查 | 修复前 | 修复后 |
| --- | --- | --- |
| g2 同 raw PIN 首报的公开投影 | 错误沿用 NOT_READY | 建立 LOCKED，保留 g2 的 raw、卡型和锁因 |
| g2 应用锁 | 错误进入 NOT_READY | 建立 LOCKED |
| `AcceptPinUnlock(g2)` | 有值的 false，缺少本代状态转换 | 有值的 true，g2 进入 NOT_READY |
| g1 PUK 成功后换入同 raw 的 g2 | 正式回归复现相同三项失效 | g2 自己建立 LOCKED 并接纳成功结果 |
| 原票和成功凭据 | 命令完成返回成功，缺少 g2 状态变更及凭据 | g1 晚回结清原 callback，g2 成功凭据和状态变更只发布给 g2，重复回包无额外输出 |
| 同代重复 raw、槽内序号及晚回 | 原探针已通过同代重复和旧源拒绝 | 重复 raw 保留同代 NOT_READY，同/旧序号拒绝，旧来源高序号观察及旧解锁结果也拒绝 |
| 初始可信 ABSENT、无来源缺卡及会话失效 | 原探针已通过这些负控 | 无 Session 的初始可信 ABSENT 可接受，存在当前应用时拒绝无来源 ABSENT。失效在位快照隐藏，新代以自身观察建态 |
| 双槽和首步邻槽 | 原探针确认邻槽隔离，共享差分漏掉首步邻槽 | 组件回归逐字段检查邻槽，Both 实际读取首步 ABSENT 后的 pending 及零输出 |

开工后，原探针直接链接基线的生产 `session_registry.cpp`，退出 1，重现三个失败。随后仅加入正式测试，保持生产源码为基线，两例 Target GTest 失败。修复后同一探针退出 0，正式回归通过。组件测试覆盖同 raw PIN 和 PUK。命令链测试复用既有 Card runtime、transport、PIN runtime、LegacyCompletion 和受控端口，验证 PIN 成功凭据归属。既有 PUK 命令用例验证 PIN 改码凭据及迟到命令责任。 [组件回归](../../../cases/target/migration/p2_1_t01_test.cpp) · [命令链回归](../../../cases/target/primary/c0_topology_integration_test.cpp) · [基线与候选原始输出](t4-fix-evidence.tar.gz)

## 跨代输出和 Both/Oracle

真实 Legacy StateManager/Handle 的新用例在 g1 完成后换入不同 ICCID、相同 raw PIN 或 PUK 的卡，观测到 Legacy 槽缓存的公开态仍为 NOT_READY，常规 Registry、State Observer 和 CES 次数保持。卡型变化的 PIN 分支独立增加一次类型 Observer，卡型相同的 PUK 分支为零。Target 在这两个同 raw 分支保持相同的常规状态输出去重与卡型变化意图。Target 会话的 LOCKED 是 Card 组件内按代次重新建立的投影。P6.3-T02 应按真实公开入口验证返回值与 out，若要改变既有公开语义，须另取兼容证据并按既有裁决流程办理。 [Legacy 生产输出](../../../../../sim/src/sim_state_handle.cpp#L404) · [同 raw 实测](../../../cases/response_test.cpp) · [公开适配责任](../../../../../../docs/SIM_Development_Guide.md#p63-t02)

原 `SIM-LEGACY-PHYSICAL-CARD-STATE` 保留 18 步和全部原有断言，只把首步的邻槽空行补回冻结 Legacy 实测值 `[0, 0, -1, 0, 0, -1, -1, -1, 0]`。Legacy 取得实际 pending 默认值和零 Registry/两类 Observer，Target 断言该槽无物理观察，并读取实际输出计数后规范化 pending 默认字段。冻结报告 SHA-256 与 GTest XML 一致，现行 Oracle 去掉新增邻槽元组后与原文件内容等价。端间差分及 Oracle 均为零差异。扰动首步邻槽状态、输出次数或最后一步状态均能触发 Oracle 失败。 [共享 Scenario](../../../cases/shared/physical_card_state_scenario.h) · [Oracle](../../../cases/data/physical_card_state_contract.json) · [冻结来源](host-evidence.tar.gz)

## 验证

Linux x86_64 WSL2 6.18.58.1，Clang 18.1.3、GN 1000、Ninja 1.11.1、Python 3.12.3。修复后的常规目标、Both 与两份 sanitizer 报告对应生产与测试候选 SHA。ASan/TSan 在各自 GN 输出重编 Target，执行相同的 Card、PIN/PUK、Drain/重建定向集合。

| 运行 | 结果 |
| --- | --- |
| 原独立探针 | 修复前 3 项失败，修复后 0 项失败 |
| 两项正式 Target 阻塞回归 | 修复前 2 例失败，修复后 2/2 |
| Legacy 卡态专项 / 受影响 `sim_test_host` 全目标 | 11/11 / 63/63 |
| Target Card、PIN/PUK 与生命周期专项 / `sim_test_target_host` 全目标 | 14/14 / 287/287 |
| Both/Oracle | 两端 2/2，18 步 MATCH |
| ASan / TSan | 各 14/14 |
| integrity、technical、架构及迁移、GN、JSON、文档一致性、`git diff --check` | PASS |
| 公开 API、真实产品 IPC 和通知 | NOT_RUN。原生预检 BLOCKED，未取得可运行 ELF 和设备 |

[复现命令、报告、测试前后日志和哈希](t4-fix-evidence.tar.gz)

## 独立复审范围

1. 核对状态接纳条件、应用失效和锁状态写入。复跑原探针及正式 Target 用例，确认 g2 从本代事实进入 LOCKED，g1 晚回不改变 g2，新代成功凭据归本代请求。
2. 复核同 raw 换卡真实 Legacy 输出、Target 组件的代次建态及 raw/卡型输出去重。按原冻结来源检查首步邻槽、原 18 步及两端零差异。
3. 复核 ASan、TSan、受影响目标全回归和架构/GN 证据。独立复审按组件和 Host 范围签收。

可信观察、映射和双槽接线由 P2.1-T02 承接，公开返回/out 由 P6.3-T02 承接，产品 Registry/Observer/CES 等通知由 P6.4-T01 承接。P2.3-T02 承接个性化 raw 和锁因取证。原生 RIL/HDI、eSIM/ATR、ABI/CFI、第三槽等由既有产品门禁与各 Owner 联验。任务硬依赖、整卡条件及历史 T4 BLOCKED 记录保持。 [任务台账](../../../../../../docs/SIM_Migration_Tasks.json)
