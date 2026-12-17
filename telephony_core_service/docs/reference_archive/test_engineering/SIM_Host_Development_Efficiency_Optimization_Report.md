# SIM Host 开发效率专项报告

## 2026-11-29 最新 main 复核

输入为 `65a923d8bd056e49e2899ddb580df58898d55b58`。P1 发布
`8c86d0b42e5231b52adb69a9c8def773b8529268`，P2 发布
`a2376b869e2746632ec1f94bc6b984d1db6067da`。本轮只修改测试入口、GN
生成准备和 VS Code 配置，不修改 SIM 业务代码、Legacy 生产路径或 Verify
Full-LTO。

### 最新环境

源码与 Verify 输出仍为 `/mnt/e` 的 WSL 9p/DrvFS；Target Developer 输出迁到
`${HOME}/.cache/multisim/host` 的 ext4。主机为 8 个逻辑 CPU、7.7 GiB
内存，Python 3.12.3、Clang 18.1.3、GNU gold 1.16、GN 1000、Ninja
1.11.1。Remote-WSL 使用 VS Code 1.147.0、TestMate 4.27.1、CodeLLDB
1.12.3、clangd 0.6.0。GoogleTest 固定为 v1.15.2
`b514bdc898e2951020cbdca1304b75f5950d1f59`。

### 根因与已消除成本

1. Target TestMate Run 原来执行 `.host-out/build/sim_test_target_host`
   Verify ELF，只有手工 Debug 配置指向 `.host-out/debug/build`。
   Run/Debug 因此不是同一个产物，Run 仍承担 Full-LTO Verify 产物和相应
   DrvFS 链接成本。P1 将 Target Testing、Prepare、Run 和 Debug 统一到
   `${HOME}/.cache/multisim/host/debug/build/sim_test_target_host`。
2. 每次构建都重新 `stat` 全部 37 个测试 CPP 并遍历 Target 30 个生产
   CPP；Legacy-only 也执行 Target 生产清单扫描。P2 改为只枚举 CPP 成员
   路径，普通测试分类器仍按文件身份失效；Target 生产扫描只在选中
   Target 时执行。
3. TestMate Run 的前置任务经过完整 `test.py` 报告层。Target P2 直接调用
   原有 `build_replacement.py`，保留构建锁、固定依赖校验、GN、Ninja、
   ELF 身份及失败阻断，不为性能关闭检查。
4. Ninja 文件状态检查位于 9p/DrvFS 时波动。Target Developer ext4 输出
   的首建 60.50 秒，低于 DrvFS 97.63 秒；无修改直构热 P50/P90 为
   1.27/1.74 秒。

当前 317 ms 量级的单用例只覆盖 GTest 用例内部。工具链入口还需完成
TestMate/VS Code 前置任务、Python 构建检查、Ninja 状态检查、进程启动和
profile/XML 写入。本轮 Legacy 最新 GTest P50 为 0.051 秒、进程 P50 为
0.118 秒，但 TestMate 等价总链路 P50 为 3.00 秒，P90 为 4.02 秒。
因此业务用例执行不是主要等待来源。Target Developer ELF 的 GTest P50 已为
1 ms 量级，完整 CLI 等价链路 P50 为 1.01 秒。

### 2026-11-29 性能

下表单位为秒；P90 使用排序后第 18/20 个样本（下取整 ceil 约定与原始
JSON 一致）。`TestMate 等价` 为真实前置构建命令加直接 ELF 执行，不含
Windows VS Code 点击、扩展 UI 调度和结果渲染。

| 场景 | 优化前 P50 | 优化后 P50 | 优化前 P90 | 优化后 P90 |
| --- | ---: | ---: | ---: | ---: |
| Target Verify CLI 热 Run | 2.97 | N/A，默认面板已不走 Verify | 3.28 | N/A |
| Target Developer DrvFS 热 Run | 2.87 | N/A，输出已迁 ext4 | 3.53 | N/A |
| Target TestMate 等价热 Run | 同上，Developer DrvFS 2.87 | 1.01 | 3.53 | 1.24 |
| Target 无修改直构 | NOT_RUN | 1.27 | NOT_RUN | 1.74 |
| Legacy TestMate 等价热 Run | NOT_RUN | 3.00 | NOT_RUN | 4.02 |
| 修改单个 Target 测试 CPP | NOT_RUN | 26.16 | NOT_RUN | NOT_RUN |
| 修改单个 Target 生产 CPP | NOT_RUN | 21.11 | NOT_RUN | NOT_RUN |
| 修改公共头文件 | NOT_RUN | 62.74 | NOT_RUN | NOT_RUN |
| Target LLDB 到首个生产断点 | NOT_RUN | 1.00 | NOT_RUN | 1.36 |
| Debug CLI 从启动到测试完整退出 | NOT_RUN | 4.84 | NOT_RUN | 5.67 |

Target 新建 Developer ext4 首建为 41 个 CXX、1 次 LINK。单测试 CPP 与单生产
CPP 均为 1 CXX+1 LINK；公共头扩散到 8 CXX+1 LINK。由于当前源码仍位于
DrvFS，修改后的编译及无 LTO Gold 链接仍是 21–27 秒，公共头约 63 秒。
无修改热路径已达到目标，源码改动目标尚未达到，不拆分聚合 ELF。

### 文件系统、链接器与 Target ELF 规模

ext4 只用于 Developer 构建产物，源码、测试与工作区未复制。正式 Verify 仍
使用 `.host-out` 和 Full-LTO Gold；Developer/Verify 的 ELF、GN 参数和 `build`
结果不会混用。Target 聚合测试仍共用一个
`sim_target_production_host`，没有重复编译生产代码。

LLVM LLD 对照为 `LLD_BLOCKED`：Clang 18 要求的 `ld.lld` 在本机不存在，
`-fuse-ld=lld` 返回 `invalid linker name`。实验开关及失败构建未进入源码，
没有为此安装新依赖、改 Verify 或退化静态链接闭包。现有 Gold 下热运行已达
标，数据不足以证明拆分聚合 ELF 能进一步显著降低常用热反馈；未实施拆分。

### VS Code、XML、Debug 与负控

- Target Run/Debug 使用同一 ext4 Developer ELF、cwd、LD_LIBRARY_PATH 和
  LLVM_PROFILE_FILE；LLDB 关闭外部符号查询。
- Prepare Testing Panel 顺序执行 Legacy Verify 与 Target Developer XML
  准备，不把 `--debug-build` 应用于 Legacy。
- Developer `editor` 实测发现 Target XML 源文件和行号；`AF2Imsi` 与正式
  C0 单例运行 PASS。
- 新增、改名、删除测试 CPP 实测更新 `sources.gni`、GN、Ninja 和列表。
  删除后旧名称返回 UNSUPPORTED，不复用旧 ELF。
- 未登记逻辑 GN Owner 的临时生产 CPP 被 Host 闭包校验拒绝；删除后清单
  恢复且 Git 字节无变化。
- 编译或链接失败继续不运行旧 ELF；固定依赖 seed 缺失明确退出 2。
- GMock 日志未出现 `Times(0)` 与 `WillRepeatedly()` 冲突警告。

### 当前正确性结果

| 验证 | 状态 |
| --- | --- |
| Target Host / execution audit / architecture / technical / integrity | PASS，281 项 |
| Legacy 原始 Host | PASS，152 项 |
| Legacy CI admission | FAIL，4 个 WP-05 Primary 用例缺 `primary_evidence` |
| Frozen Both + Oracle | PASS，24 项（12 scenarios × 2），差异 0 |
| Target ASan / TSan | PASS，各 16/16 |
| GN/Ninja 与增量负控 | PASS |
| TestMate XML 与 LLDB 生产断点 | PASS，CLI 自动化 |
| VS Code GUI Run / Debug / 刷新 / 断点 | GUI_NOT_RUN |

CI admission 的 4 项为 `RealSimPrimary.ImsiRecordsValueContract`、
`FreshAccountReloadKeepsViewsIndependent`、
`SparseAccountReloadPreservesLegacyObservation`、
`SparseAccountsKeepTheirIdentityAfterProviderSlotRebind`；原始 GTest、
子命令、Profile Safety、Mutation、architecture、technical、device-static 和
migration 均 PASS。该缺口不因性能优化关闭。产品、SA/IPC、RIL/HDI、设备、
SO/ABI 与 GUI 验收仍分别保持既有边界。

原始样本、环境、full/Oracle/sanitizer 报告见
[2026-11-29 效率证据](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261129/README.md)。
以下 2026-11-24/25 内容保留为历史证据与设计演进，不冒充本轮基线。

## 基线与耗时定位

输入为本地与远端 main 的 `a3f94033cb66202f22ae2393b9611b58de51e1f1`，含 M3 实现 `e86d2fcf8`。工作区有两个用户未跟踪文件 `default.profraw`、`opencode.json`。AF-2 M3 验收证据单独保留在原目录。

仓库及默认构建输出位于 WSL 的 Windows E 盘 `9p/DrvFS`。验证也使用 WSL ext4 输出。CPU 亲和范围为 8 个逻辑 CPU，内存 7.7 GiB，常规 Ninja 并发为 3，可用 `--jobs` 调整。测试时 clangd 后台负载、Windows 主机磁盘吞吐及历史 GUI 秒表没有同时采样。

一轮常规 Legacy CLI 检查耗时 379.017 秒。七个目标分别执行 GN/Ninja，真实 Primary 切片的 Ninja 单次耗时 343.25 秒，包含 3 个 CPP 编译和 1 次链接。剩余时间包含其他切片、枚举、依赖准备和完整证据哈希。旧任务会重复执行这些阶段，即使源清单和编译数据库内容相同。379 秒样本与此前用户报告的 9 分钟来自不同的运行记录。此前 GUI 各阶段的精确耗时仍无原始记录。

真实 C0 日志记录初始化接纳时 3 个 `SimStateHandle` 的约 180 秒事件和 1 个 `RadioProtocolController` 的约 10 秒事件。常规通过样本在清理入口的通用队列及账户观察队列均为 pending=0、running=0。单激活 10 次均通过。双激活 10 次有 9 次通过，另一次在同时运行多个构建和验证期间出现意外 Radio 发令、请求未结及 3 秒清理屏障失败；进程在 81.618 秒退出，其中清理入口前已用 78.489 秒，3 个 180 秒事件仍未到期。保留该失败并单独跟踪。完整清理和退出计时见[原始证据目录](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124)。

## 执行路径

### 优化前

```mermaid
flowchart TD
  TM["TestMate Run / Debug"] --> B["Build Host：默认 Legacy"]
  LA["手工 LLDB"] --> BA["Build All SIM Host：Both"]
  SEL["Selected 任务 / CLI run、debug、list"] --> RES["配置、后端、过滤条件"]
  B --> LOOP
  BA --> LOOP
  RES --> LOOP
  CI["All / CI"] --> LOOP
  PR["Prepare Testing Panel"] --> LOOP
  LOOP["逐目标启动构建脚本"] --> LOCK["逐目标锁及依赖校验"]
  LOCK --> GN["重复源清单、GN gen、编译数据库及配置记录"]
  GN --> NINJA["逐目标 Ninja"]
  NINJA --> ENUM["枚举或 TestMate XML 定位"]
  ENUM --> EXEC["独立 GTest / CodeLLDB / LLDB"]
  EXEC --> REPORT["XML、日志、报告、Oracle、审计及门禁"]
```

旧 TestMate Run 和 Debug 均先执行各配置的 `runTask.before`。两组配置绑定默认 Legacy 构建，Target 可以读到旧 ELF。旧 CLI 在已存在 ELF 时仍受 `build_if_missing=true` 控制，每个候选先构建，再决定过滤器是否匹配。匹配后执行子进程再次枚举。Prepare 最后额外运行 Editor XML 检查。手工 LLDB 从启动配置选择 ELF，同时构建八个目标。旧 `Run All Tests` 默认 Legacy，发布政策与历史覆盖清单也以 Legacy 为准。

### 优化后

```mermaid
flowchart TD
  ED["Testing 单例 / 手工 LLDB"] --> EL["静态绑定所属 ELF"]
  CL["CLI 精确用例 / Scenario"] --> MAP["GN 源码归属 / 冻结 Scenario 映射"]
  ALL["Prepare / 回归 / Verify"] --> SET["显式后端目标集合"]
  EL --> PREP
  MAP --> PREP
  SET --> PREP
  PREP["一次锁、源清单和依赖检查"] --> GRAPH["仅按需 GN / 编译数据库"]
  GRAPH --> NI["一次 Ninja 构建选定集合"]
  NI --> D["发现与源码定位"]
  D --> EX["独立进程 Run 或 LLDB"]
  EX --> EV["开发报告、差分及完整验证"]
```

| 入口 | 后端和目标 | 发现、运行与报告 |
| --- | --- | --- |
| Testing Run / Debug | 每个 ELF 对应一个静态目标任务 | TestMate XML 枚举、单例精确过滤、独立 profile。Debug 由 CodeLLDB 启动 |
| Run Selected Test / CLI run | 显式目标或从普通 GoogleTest 声明与 GN 归属推导 | CLI 枚举一次后直接把清单交给进程 runner，保存 XML 和日志 |
| Debug Selected Test / CLI debug | 与 Run 共用选择 | LLDB 批处理验证断点、记录调用栈和首停耗时 |
| 手工 CodeLLDB | Legacy 双激活 C0，或独立 Target step-through 目标 | 精确过滤器和运行模型随启动配置传入 |
| Prepare Testing Panel | 一次构建所选后端，VS Code 使用 Both | 每个程序执行框架识别及带文件、行号的 XML 枚举 |
| Both | 由当前能力矩阵映射，两套实现分别运行 | 在冻结双激活前提下验证共有业务事实及 Oracle，未支持场景传播状态 |
| Verify / CI | Legacy 原准入入口，Target 独立验证 | 内容哈希、业务回归、实际链接与执行审计，以及适用的完整质量门禁 |

## 实现决策

- `build_replacement.py` 在一次交易中处理同配置目标。依赖签名使用全量内容校验后的文件身份、依赖根、锁内容和构建参数。快速构建发现身份变化后重新读内容校验。Prepare、标准 Verify/CI、独立脚本默认和双后端运行执行内容校验。丢失缓存可重建。
- `update_case_sources.py` 每个普通 CPP 只分类一次，内容变化才原子发布源清单。当前 GN 参数和 GN 生成项的依赖保持一致时，Ninja 直接使用已有图。统一入口只启动一次 Ninja，并记录 CXX、链接及生成计数。
- `test.py` 优先接受已知 ELF/target。精确名称用当前 GN 对象与测试声明缩小范围，最终由 GoogleTest 验证。参数化用例保留真实实例名。不能从声明推导时回到选定后端的构建与枚举。发现同一后端内同名选择，或自动路由跨后端同名，要求明确目标。
- `run_gtest.py`、`debug.py`、`check_editor.py` 复用发现结果和 Host 进程环境。确切单例的开发报告省去全仓源码内容哈希，`--full-evidence` 可启用完整证据。普通 GTest 日志和 XML 始终保留。CLI 构建和执行间复核 ELF 身份，运行中的 ELF 使用共享锁。链接成功后原子发布，Mutation 使用独立输出。
- VS Code 配置保留每例独立进程、串行限制和 `@doc`。TestMate 4.27.1 安装代码确认任务非零会中止 Run/Debug，GoogleTest XML 缓存依发现配置及 ELF mtime 判定。当前使用静态任务名。Target step-through 的 `-O0`、DWARF、no-LTO 输出独立于正常验收构建。
- Legacy 默认 single-active，冻结双激活场景显式选择 dual-active-primary0，Target 使用自有装配。冻结 C0 仍映射到 `TargetPrimary.C0AssignmentServiceAlreadyPrimary`；正式 M3 单例独立覆盖 `SimModule`。

[TestMate per-executable 前置任务](https://github.com/matepek/vscode-catch2-test-adapter/blob/master/documents/configuration/test.advancedExecutables.md) · [TestMate 缓存与调试配置](https://marketplace.visualstudio.com/items?itemName=matepek.vscode-catch2-test-adapter)

## 调试启动

同一 Target ELF 打开外部符号查询时曾测到 85.375 秒至正式主卡入口。关闭外部查找后，直接 LLDB 取样 0.52 秒命中，保留本机 DWARF。新版批处理 Target 首停 10 次，最小 0.709 秒、中位数 0.909 秒、P90 1.022 秒、最大 1.048 秒。TestMate 和手工 CodeLLDB 启动配置应用同一 LLDB 设置。Legacy 双激活断点及 Target 无优化单步均保存源码帧和原业务退出结果。[LLDB 原始取样](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/debug-timings.json)

## 性能对比

以下为同一 WSL 机器、对应同一用例与初始化模型的连续取样，单位为秒。Legacy ext4 前值以原 `a3f94033c` 脚本在同一个已预热的输出上重放，后值沿用该输出。Target 两次都使用同一 ext4 输出。每行 10 次，P90 取排序后的第 9 个样本。收集期间有其它验证任务，锁及实际编译次数用于识别异常值。原始 `before/legacy` 和 `before-ext4/legacy` 的部分轮次跨越了脚本切换，仅用于保留过程及首次定位。下表的 Legacy 前值使用独立的冻结脚本重放。 [逐次原始数据](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/bench-samples.json)

| 场景 | 最小 | 中位数 | P90 | 最大 | 目标/GN/Ninja/枚举 |
| --- | ---: | ---: | ---: | ---: | --- |
| Legacy ext4，旧 CLI | 32.090 | 39.596 | 43.182 | 43.974 | 7 / 7 / 7 / 8 |
| Legacy ext4，新 CLI | 2.353 | 4.149 | 4.264 | 4.273 | 1 / 0 / 1 / 1 |
| Legacy 默认 DrvFS，新 CLI | 3.874 | 5.248 | 11.109 | 15.426 | 1 / 0 / 1 / 1 |
| Target ext4，旧 CLI | 16.781 | 23.848 | 25.824 | 26.665 | 1 / 1 / 1 / 2 |
| Target ext4，新 CLI | 2.340 | 3.225 | 3.510 | 30.885 | 1 / 0 / 1 / 1 |
| Legacy ext4，旧脚本时期 ELF 直接运行 | 0.019 | 0.021 | 0.022 | 0.022 | 0 / 0 / 0 / 0 |
| Legacy ext4，新 ELF 直接运行 | 0.020 | 0.022 | 0.022 | 0.023 | 0 / 0 / 0 / 0 |
| Legacy 默认 DrvFS，新 ELF 直接运行 | 0.022 | 0.116 | 0.124 | 0.126 | 0 / 0 / 0 / 0 |
| Target ext4，旧 ELF 直接运行 | 0.004 | 0.005 | 0.005 | 0.005 | 0 / 0 / 0 / 0 |
| Target ext4，新 ELF 直接运行 | 0.003 | 0.003 | 0.004 | 0.004 | 0 / 0 / 0 / 0 |
| TestMate 旧 Legacy 前置任务，CLI 等价调用 | 11.146 | 15.762 | 16.647 | 18.915 | 7 / 7 / 7 / 0 |
| TestMate 新 Legacy 前置任务，CLI 等价调用 | 2.166 | 2.361 | 3.426 | 4.227 | 1 / 0 / 1 / 0 |

热运行 CLI 的 CXX 和链接次数均为 0。Legacy ext4 CLI 中位数约下降 90%，Target 约下降 86%。Target 新 CLI 最大值包含 25.27 秒构建锁等待，Legacy DrvFS 前两轮也各有超过 4 秒的等待。表中直接运行包含进程启动、测试、清理、profile 写入及退出。当前样本的 CLI 中位数仍超过 2 秒。前置任务的 CLI 等价调用只计构建，VS Code GUI 3 秒目标未测。

旧路径的 379.017 秒含三次 CXX、一次真实切片链接及其它目标准备，与热运行分开。新 Target 无优化调试目录的[首次构建](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/target-step-through-first-build.json)含 28 次 CXX 和 1 次链接，Ninja 用时 164.979 秒，整次持锁 167.390 秒。后续单目标构建复用该目录。普通源文件改动的实际 CXX 与链接耗时见下表，完整 LTO 下的单 CPP 场景仍有超过 10 秒的样本。

本机 `/mnt/c`、`/mnt/d` 也是 9p 挂载，源码实测位置为 `/mnt/e`。`/tmp` 是 ext4。默认构建目录内有 clangd 磁盘索引，热构建复用编译数据库。曾采样到 I/O PSI 的 full avg10=0.31，未作 GUI/clangd 活动的同步归因。依赖负控中 GoogleTest 内容校验约 0.06 秒，热身份检查约 0.003 秒。平台声明、OpenSSL、Native Runtime 及锁、源码清单和各子进程分别计时，原始数值随构建记录保存。完整证据生成在 Legacy Primary 全量试验中实测耗时 21.31 秒，Target 全量 21.97 秒。一个 Legacy 开发单例的对应阶段实测约 0.053 秒。 [依赖检查原始数据](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/dependency-controls.json)

## 增量与负控

| 改动或故障 | 当前实际结果 |
| --- | --- |
| 源码无变化 | PASS，退出 0，2.16 秒，GN 0 次，CXX 0 次，链接 0 次。 |
| Target 测试 CPP 改动 | PASS，退出 0，78.17 秒，GN 0 次，CXX 1 次，链接 1 次。 |
| Target 生产 CPP 改动 | PASS，退出 0，46.91 秒，GN 0 次，CXX 1 次，链接 1 次。 |
| Legacy Controller CPP 改动 | 同输出的 TestMate 前置任务等价调用先取得构建锁，1 次 CXX、1 次链接，234.92 秒。CLI 等锁 231.74 秒，随后使用更新的 ELF 运行 C0 并通过。恢复原 CPP 后再次实际编译及链接，Ninja 227.14 秒。 |
| Target 装配公共头改动 | PASS，退出 0，56.88 秒，GN 0 次，CXX 2 次，链接 1 次。 |
| GNI 改动 | PASS，退出 0，1.91 秒，GN 1 次，CXX 0 次，链接 0 次。 |
| Target CPP 编译负控 | FAIL，退出 1，7.10 秒，GN 0 次，CXX 1 次，链接 0 次。 |
| 恢复正确源码 | PASS，退出 0，52.08 秒，GN 0 次，CXX 1 次，链接 1 次。 |
| 新增普通 CPP 及用例 | PASS，退出 0，65.76 秒，GN 1 次，CXX 1 次，链接 1 次。 |
| 删除普通 CPP 后查询原用例 | UNSUPPORTED，退出 2，58.63 秒，GN 1 次，CXX 0 次，链接 1 次。 |
| 同一输出先 Legacy | PASS，退出 0，2.76 秒，GN 0 次，CXX 0 次，链接 0 次。 |
| 同一输出再 Target | PASS，退出 0，53.53 秒，GN 0 次，CXX 3 次，链接 1 次。 |
| Target 查询仅 Legacy 的用例 | BLOCKED，退出 2，1.54 秒，GN 0 次，CXX 0 次，链接 0 次。 |
| 两个同配置构建之一 | PASS，退出 0，1.37 秒，GN 1 次，CXX 0 次，链接 0 次，构建锁等待 0.000 秒。 |
| 两个同配置构建之二 | PASS，退出 0，2.17 秒，GN 0 次，CXX 0 次，链接 0 次，构建锁等待 0.840 秒。 |
| 已准备输出缺失 ELF | PASS，退出 0，12.75 秒，GN 1 次，CXX 3 次，链接 1 次。 |

各 CPP 和头文件的验证改动均为短期标记，已逐字恢复。固定依赖缓存损坏后重新验证。复制的 GoogleTest 头内容改变且保留原 mtime 时，快速构建仍检出并在 Ninja 前失败。编译负控保留失败进程状态及用例列表，已构建产物未被拿来执行。已对 Target 的临时 TEST_F 实际运行、改名并重建，XML 只给出该轮有效名称和行号。移除后按原名搜索退出 2。发现验证保留真实参数化实例名及源码行。 [增量和负控命令与结果](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/incremental-controls.json)

## 完整质量门禁

| 验证 | 本轮结果 |
| --- | --- |
| Legacy Host 全量及 CI 准入 | 140/140，历史覆盖清单、已解决缺陷策略、能力负控、4 组真实执行审计通过 |
| Target Host 全量 | 124/124，M1 6/6、M2 9/9、M3 7/7，3 组真实执行审计通过 |
| 六个冻结 Scenario 差分 | 两边 12/12，Legacy/Target/Oracle 差异 0 |
| M1/M2/M3 的 ASan / TSan | 各 22/22 |
| 完整性、架构与 GN/Ninja | 历史资产、源码规则、迁移检查、17 个结构检查、5 个声明编译负控、四组规则、97 个语法单元和 GN 对象构建通过 |
| Mutation | READY 与 PUK 两个变异均检出，恢复试验通过，隔离目录中正常 ELF 的 SHA 恢复 |
| Profile Safety | 通过，既有 `default.profraw` 原字节保持 |
| 八个业务 ELF 的测试发现 | 264 个有效文件与行号，Legacy 140、Target 124，覆盖参数化用例 |
| LLDB 业务验证 | Legacy 双激活进入真实 Core/Controller。Target 进入正式主卡、实时卡观察、原证据与 Stop 场景 |
| GUI | 窗口可访问，Windows 前台焦点检查失败，Run、Debug 和刷新未实测 |

正式 Target 主卡单步命中 `SimModule::SetPrimarySlotId`、`AssignmentService::RunTrackedC0`、`AssignmentStoreAdapter::WriteC0Parameter` 和 `LegacyCompletion::CompleteLegacyInt`，保留同一请求逐键凭证、槽号和同步返回。原业务测试继续断言四个参数、Primary/Data 投影、通知和零 Radio 发令。未决效果与 Stop 场景通过原测试断言。双激活直接运行的单次失败保存为独立风险，正式冻结差分及双激活 LLDB 均有各自的 PASS 报告。 [完整门禁原始结果](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/quality-gates.json) · [Target 主卡单步](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/target-local-step.log)

## 最短 VS Code 操作

1. 在 Remote-WSL 打开仓库。新输出首次运行 **Prepare Testing Panel**，当前机器的默认输出已准备完成。在 Testing 面板可用 `@doc` 筛选当前文件。
2. 打开 [Legacy 主卡用例](../../../services/multisim/test/cases/primary_test.cpp#L4)，在 `sim_primary_slot_real_test` 下运行 `RealSimPrimary.C0CoreToRealManagerAndController`。在 `CoreServiceSim::SetPrimarySlotId` 设断点后点击 **Debug Test**。
3. 打开 [正式 Target 主卡用例](../../../services/multisim/test/cases/target/infrastructure/sim_module_integration_test.cpp#L4212)，在 `sim_test_target_host` 下运行 `AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry`。在 `SimModule::SetPrimarySlotId` 设断点后点击 **Debug Test**。新增或改名用例后，构建所属后端并刷新 Testing。

冻结双激活模型及逐步观察点见[主卡调试](af2/M3_Primary_Debug.md)。完整任务范围见[Host 使用说明](../../../services/multisim/test/docs/Host_Usage.md)。

默认 `.host-out` 的 Prepare 已实际通过。构建一次 Ninja，核对 264 个源码位置。Windows 互操作可用，自动化能定位 Remote WSL 项目窗口。前台焦点检查失败，因此未发送按键，也未采集 GUI Run、Debug 或刷新结果。CLI、源码定位和 LLDB 有独立证据。 [默认 Prepare](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/default-editor-prepare.json) · [GUI 探测](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261124/vscode-gui-probe.log)

Host 证据对应 AF-2 M3 Host 实现，产品构建、SA/IPC、设备和生产迁移沿用原验收边界。

## 收尾：异步屏障与 Developer 构建

### Legacy 双激活因果分析

`a3f94033c` 到本轮输入 `920526203` 未改变 `primary_environment.h`、
`primary_api.cpp`、`MultiSimController` 或 `RadioProtocolController`，因此偶发失败
不是本轮 Python/GN/VS Code 优化引入的生产或夹具回归。触发条件是 Host 对
`TelLifecycle::Submit(..., detached=true)` 的不完整模型：生产源码在独立线程中投递
自动主卡校正，但 Host 的 `AwaitSchedulerReadyIdle` 只看 FFRT 队列，
`AwaitDetachedThreadsIdle` 只看由 `pthread_detach` 标记的线程；该 `ffrt::thread`
实际映射到 joinable `std::thread`，因而从两个计数都不可见。

双激活初始化在两次账户载入后产生自动主卡校正 callable。旧完成谓词可以在该线程仍
运行时宣布初始化完成。随后用户 C0 已进入，自动校正又根据实时卡、ICCID 和 Radio
映射调用 `CheckIfNeedSwitchMainSlotId → CoreManagerInner::SetPrimarySlotId`。
`MultiSimController::SetPrimarySlotId` 读到目标映射不是 `MODEM_ID_0` 后进入
`SetRadioProtocol`；Host 的业务严格断言把这组后到请求视为非预期。Strict RIL 未返回
该请求，Radio 控制器维持 45 秒通信窗口。原先的清理入口在 3 秒内无法停止仍持
RIL 引用和 owned thread 的生产图，所以 `manager->Stop`、scheduler drain 和 RIL
引用断言失败。非预期 Radio 与清理失败属于同一因果链；180 秒的卡状态和 10 秒
RIL 之外的正常定时器不是原因。

Host 修复将 `ffrt::thread` 的 callable 纳入 owned-thread 计数，并让
`GetDetachedThreadEvidence`、`AwaitDetachedThreadsIdle` 同时等待原 detach 线程与
joinable owned thread。稳定 revision 防止扫描与提交之间的空窗。测试完成谓词现在
先确认账户、卡状态、激活、Radio 映射、自动主卡校正 callable 及同步主卡 0
基线全部完成，才安装 C0 的 Times(0) 断言。没有扩大 timeout、删除断言、注入业务
结果或修改生产 SIM 代码。

确定性负控使用 Host 门控暂停已提交 callable，并恢复修复前计数视图；81.018 秒
内得到 4 次非预期 `SetRadioProtocol`、未完成 `manager->Stop`、scheduler 和 RIL
引用未排空。单独启用当前屏障后，同一 ELF、同一输入在 14 ms 通过。修复后
dual-active-primary0 在空闲 20/20、8 CPU 饱和 20/20、DrvFS 顺序 I/O 负载 20/20；
Original 2026-11-24 的一次 81.618 秒失败可由相同交错确定复现。原始证据见
[2026-11-25 收尾目录](../../../services/multisim/test/docs/evidence/sim_host_efficiency_20261125)。

结论：这是**既有测试 Host 同步模型缺陷**；不是 Legacy 生产业务并发缺陷，也不是
工具链优化回归。真实生产 `TelLifecycle` 拥有线程并在 Stop 时 join，但夹具此前把
“FFRT due work 为空”错误推演为“自动校正线程已结束”。该结论不改变产品 SA/IPC、
真实 FFRT 或设备 Radio 的验收边界。

### Developer 与 Verify

保留两种独立配置：

| 配置 | 当前参数 | 用途 |
| --- | --- | --- |
| Developer | `--debug-build`，独立 `<out>/debug/build`，`-O0 -g`，无 LTO | 日常修改、正式生产源码断点、局部变量及对象观察 |
| Verify | 默认输出，`-O1 -g`、full LTO、原质量门禁 | 业务回归、审计、sanitizer、完整验收及证据 |

两者记录不同 GN 参数和二进制，不能互相冒充。Developer 不启用 `-Og`：同一
`assignment_service.cpp` 的受控编译中，`-O0` 为 5.35–7.26 秒，`-Og` 为
8.31–12.74 秒，并且对象可观察性没有 O0 完整。编译缓存当前未安装，采用缓存不会
解决 9p 读源或 full LTO final link，故本轮不引入工具链依赖。

在源码继续位于 `/mnt/e`、输出移到 WSL ext4 后，Developer 首次构建为 28 个 CXX、
59.358 秒 Ninja。普通生产 CPP 改动首次为 4.537 秒构建加 0.353 秒执行；相同
环境的三次重复为 12.17–15.58 秒 CLI，Ninja 8.54–10.25 秒。Verify 同一改动的
Ninja 为 36.917 秒，LTO link 占 33.717 秒。`Developer` 的无 LTO link 明显低于
Verify，但源码从 DrvFS 读取使单 CPP 和 DWARF 时间仍波动；不宣称稳定达到 10
秒。正式构建输出仍可位于 ext4，但质量门禁配置不变。

热 Developer CLI 预热后的最后四次为 2.157–2.251 秒；测试进程自身为 6–9 ms。
构建清单生成现在只在脚本、测试 CPP 身份或生成文件身份变化时重读；Verify
仍始终全量重生成和校验。额外剩余约 1 秒来自 9p 文件身份扫描、平台头依赖扫描、
Ninja 的 depfile 检查及 Python/GoogleTest 发现。没有未解释的构建锁等待、clangd
或并发阻塞；抽样时 clangd 只有一个 `.host-out` 默认索引进程，I/O PSI avg10=0。
源码与输出同时置于 ext4 的实验 D 未执行，因为这需要复制源码，未经用户允许不
改变当前工作区。

### VS Code 与停止边界

配置路径仍按 ELF 分别绑定 Legacy/Target；Developer/正式 Target 的源码和调试
产物隔离。CLI 已确认 Target 修改后构建并运行最新 ELF，正式
`SimModule::SetPrimarySlotId` 入口、AssignmentService 和 StoreAdapter 的 LLDB
证据沿用上一轮，不重复全量 264 位置初始化。

本轮未再次尝试 Windows 前台 GUI 自动化。实际 GUI Run、Debug、源码跳转、
测试改名刷新仍为**人工未验收**。人工验收只需依次确认：双后端各自 target、
修改后 Target ELF、`SimModule::SetPrimarySlotId` 断点、进入
`AssignmentService`/`AssignmentStoreAdapter`、观察 `SessionRef`、`BindingRef`、
`AccountRecord`、`AssignmentAggregate`，以及新增/改名用例后的刷新。

P0 已转化为可确定复现并修复；Developer 快路径已实测；2 秒热运行仅差约
0.2 秒且受 9p/DrvFS 波动，10 秒单 CPP 目标存在读源瓶颈。停止继续优化不改变
业务真实性，也避免为性能数字复制源码、关闭 LTO 正式门禁或弱化测试断言。

最终必要回归为 Target 124/124、Legacy CI 140/140、六个冻结场景双方 12 次
执行及 Oracle 差异 0、ASan 22/22、TSan 22/22；架构、完整性、技术、生产执行、
Mutation、Profile Safety 和迁移等适用门禁均通过。GUI 保持未验收。该结果支持进入
AF-2 M4 的 Target Host/Data 业务开发，但不等于产品 SA/IPC、真实设备 Radio 或
Windows GUI 验收。需继续隔离跟踪的风险仅为 `/mnt/e` 单 CPP 性能波动、未执行的
源码全 ext4 复制实验，以及人工 GUI 边界。
