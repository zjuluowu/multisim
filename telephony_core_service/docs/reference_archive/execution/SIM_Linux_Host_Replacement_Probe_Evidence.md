# Linux 生产宿主替换设计取证

2026-12-09，远端 main 前置核对为 `1aa7b981967313c2ed0cd0d5cafdcc491c754322`，隔离 Git 快照与之相同。原工作区存在已有改动，故在 `/tmp/multisim-design-src` 完成取证和文档交付。以下 Host 结果用 Clang 18.1.3、GN 1000、Ninja 1.11.1、Linux/glibc x86-64。初次构建因未提供 pinned GoogleTest 路径停止，随后显式使用依赖锁约定的本机缓存。探针和工件在 `/tmp/multisim-probes`，仅保留以下可复核记录。

## 复跑入口

从组件根目录执行。依赖路径按本机对应的 pinned 缓存设置。CLI 拒绝多个用例共用单次 ELF 运行，runner 按单个精确 GoogleTest 启动。

```bash
T=services/multisim/test
P=/tmp/multisim-probes
deps="$HOME/.cache/multisim/deps"
python3 -B "$T/scripts/test.py" --help
python3 -B "$T/scripts/test.py" integrity --output /tmp/multisim-integrity.json
python3 -B "$T/scripts/test.py" build --out "$P/verify" --output "$P/build.json" \
  --gtest-root "$deps/googletest-b514bdc898e2951020cbdca1304b75f5950d1f59" \
  --openssl-root "$deps/openssl" --runtime-root "$deps/runtime" --jobs 8 \
  --target sim_test_target_shared_host sim_primary_slot_real_test \
           sim_primary_slot_entry_test sim_bootstrap_characterization \
           sim_upstream_query_test sim_g2a_query_test
python3 -B "$T/scripts/test.py" list --out "$P/verify" --output "$P/list" \
  --no-build-if-missing --target sim_test_target_shared_host
python3 -B "$T/scripts/test.py" all --out "$P/verify" --output "$P/shared" \
  --no-build-if-missing --target sim_test_target_shared_host
python3 -B "$T/scripts/check_document_references.py"
```

构建、用例发现和跨 SO `all` 已完成。聚合结果 PASS，含共享 ELF、调用路径、5 个 Target 用例、integrity/引用、architecture/GN 及 technical。架构 GN 验证编译骨架，产品 link/启动仍按独立门禁。候选七份文档再执行引用检查，历史分类和豁免保持。

下表路径相对 `$P/verify/build`，SHA256 对应本轮 Verify 构建。

| 工件 | SHA256 |
| --- | --- |
| libtel_sim_service_host.so | `44432d0bf9ac9619d14aea214c4a3b2866f4d48bdaf374b72db225bab05e50a7` |
| sim_test_target_shared_host | `9c41d8d932a396f1c48cd31dc6563a040fea77a42794a6c3c167213f507d836d` |
| sim_primary_slot_real_test | `ec23675eeeec0f11788ec85c13e3974a521c8048dcd6febc7385b34b77c46ba3` |
| sim_primary_slot_entry_test | `5953aa3edec37332ebf49517344956067bd9166f9209d7610cd86ced2f952105` |
| sim_bootstrap_characterization | `e8cf087798eea6ce2cd8cb2b79e4898fb637af61500ce6d54879b3a7b6d1f628` |
| sim_upstream_query_test | `6838e1fc22c51d6fa4014b5e17c1152a6c145de2f56cf2ddab33147c2dea8934` |
| sim_g2a_query_test | `a3d53631de58c8d813443803961193319eeee47f7852c796b7a25b0e36311455` |

## Probe 1 现行 Core 复用与 G2a 鉴别

`ninja -C "$P/verify/build" -t commands <target>` 分别导出编译与链接输入，检查对应的 map 并用 GDB `set disable-randomization off`。现行 `services/core/src/core_service_sim.cpp` SHA256 为 `c879f68bc1650f6f952cc16efcd6ab1bce219bde79811020974c1d145d47a6f1`，G2a 冻结版为 `6bc4f83b79983b319e41572a6c8683808e4cd485d652eb531fc65a154376df34`。

| ELF | Ninja 编译与链接身份 | 运行证据 |
| --- | --- | --- |
| sim_primary_slot_entry_test / sim_primary_slot_real_test | `primary_slot_entry_production.core_service_sim.o`，现行 Core 源。real 的 map 同时来自真实 Legacy archive 与 `primary_real_support` 的 CMI | `break OHOS::Telephony::CoreServiceSim::SetPrimarySlotId` 和 `break OHOS::Telephony::MultiSimController::SetPrimarySlotId`，`run --gtest_filter=RealSimPrimary.C0CoreToRealManagerAndController`。命中现行 core_service_sim.cpp:517 → sim_manager.cpp:480 → multi_sim_controller.cpp:1495，slot=1，isUserSet=true，原用例正常退出 |
| sim_upstream_query_test | `upstream_query_core.core_service_sim.o`，现行 Core 源与局部 Legacy 查询闭包 | 本轮构建与链接输入核对，未运行厂商查询全套 |
| sim_g2a_query_test | `g2a_readonly_production_host.core_service_sim.o`，源路径在 `host/g2a_reference` | 在构建目录设置 `LD_LIBRARY_PATH=$PWD`，`break OHOS::Telephony::CoreServiceSim::GetRealSimCount`，`run --gtest_filter=Configurations/G2aReadOnlyQuery.OriginalManagerAttachment/dual` 命中冻结源码，原用例通过 |
| sim_bootstrap_characterization | bootstrap probe + primary_real_support + Legacy archive | `./sim_bootstrap_characterization --gtest_filter=SimCharacterization.BeforeInitialization` 通过，限初始化前刻画 |
| sim_initialization_link_probe | `ninja -C "$P/verify/build" sim_initialization_link_probe` | 链接失败，缺 CMI/平台符号，包括 WatchParameter、RemoveParameterWatcher、Configuration::AddItem、Registry 和字符串工具。本轮使用已打通的 Primary real 承担真实链路 |

真实消费对象可编链。入口独立性具备源码与编译依据，尚未以真实 Target Manager 做链接和业务验证。

## Probe 2 Manager 合约

从 `ninja -t commands sim_primary_slot_entry_test` 取同一现行 CoreServiceSim 编译命令，去掉 `-MMD -MF <depfile> -o <object>`，替换 `-c <生产文件>` 为 `-fsyntax-only /tmp/multisim-manager-contract.cpp`。临时单元包含真实 CoreServiceSim、SimManager 和 IEsimManager 头，以共享 ISimManager 参数编译调用 SetSimManager。编译期断言只声明一个覆写的 Target 派生类仍抽象，SimManager 可实例化且其 shared_ptr 可转换为接口，两个 Manager interface 无虚析构。退出码 0，原 Legacy 头有 override 警告。源头声明计数为 123 个 SIM/33 个 eSIM 纯虚槽。探针无方法返回值或业务替身，不创建 Target。另以 sim_primary_slot_entry_test 分别执行 `PrimaryEntry.ThirdSlotVisibilityFollowsCaller` 和 `PrimaryEntry.StopReopensOnlyOnNewManagerGeneration`，2/2 通过，范围为现有入口替身断言。原工厂控制块的运行期保活见 Probe 3/4。

## Probe 3 跨 SO

- `readelf -d <consumer-or-so>`：消费者 NEEDED `libtel_sim_service_host.so`，RUNPATH `$ORIGIN`。库 SONAME 相同，直接系统依赖为 libstdc++、libm、libgcc_s、libc。 `nm -D -C` 中消费者对工厂为 U，SO 定义唯一业务符号 `CreateSimServiceModule@@SIM_SERVICE_PRIVATE` 与版本节点。
- `ninja -t commands sim_test_target_shared_host` 的最终链接输入是共享用例对象、main、profile_startup、该 SO、GoogleMock/Test 和 dl。无 Target 静态业务输入。共同生产清单 32 个 CPP，ELF 门禁复验 32 个源、85 个解析或分类的动态导入。
- 在构建目录 `LD_DEBUG=libs ./sim_test_target_shared_host --gtest_filter=SimServiceSharedTestFixture.TwoCardDiscoveryAndRoleAssignment` 装载实际 `$P/verify/build/libtel_sim_service_host.so`。GDB 使用 `set breakpoint pending on`，在私有工厂和 `OHOS::Telephony::MultiSim::SimModule::SetPrimarySlotId` 下断点，执行同一个 filter。命中 `sim_service_module.cpp` 工厂入口与 `sim_module_factory.cpp:545` 真正业务，后者的直接调用者为 `SimServiceModuleBoundary::SetPrimarySlotId`。调试器显示相同 SO 路径，解除断点后原用例正常退出。沙箱直接 ptrace 被拒，按只调试本地测试子进程的授权重跑通过。
- 从 runner `all` 的共享库用例子阶段取得精确结果，5/5 均以 exit 0 完成。本项登记 L2。用例包括 `SimServiceSharedTestFixture` 的 FactoryIdentityAndPartiallyInitializedRelease、TwoCardDiscoveryAndRoleAssignment、CompletesOriginalEfDuringDrainAndRejectsItInNextInstance、CallbackFrameRetainsModuleAndHostPortsThroughDrain、ReconcilesOriginalDataWriteWhileStopped。 [原入口](../../../services/multisim/test/cases/target/shared/sim_service_shared_test.cpp)

## Probe 4 关闭与重建

在构建目录逐个运行 `./sim_primary_slot_real_test --gtest_filter="<下表 ID>"`。Legacy 9/9，runner 以相同九项 `--filter` 复验通过。普通业务、原回调保活、Stop 失败后重试、等待 Core 受理调用及重建均复用正式源码。Target 侧为上段 5 个用例中的 4 个生命周期路径。Legacy Host 和 Target 私有模块没有共享生产宿主关闭实例。现有 Legacy fixture 的部分发布顺序和撤发缺口见 [设计](../architecture/SIM_Linux_Host_Integration_and_Replacement_Design.md)。

| Legacy 精确 ID | 结果 |
| --- | --- |
| RealSimPrimary.C0CoreToRealManagerAndController | PASS |
| RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource | PASS |
| RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract | PASS |
| RealSimPrimary.DefaultVoiceProviderAndNotificationContract | PASS |
| RealSimPrimary.DefaultSmsProviderAndNotificationContract | PASS |
| ShutdownExtra.CoreLegacyHostCoordinatesRealManagerStop | PASS |
| ShutdownExtra.CoreLegacyHostRetainsManagerAfterStopFailureAndRetries | PASS |
| ShutdownExtra.CoreEntrySealDrainsAcceptedIpcBeforeLegacyStop | PASS |
| ShutdownContract.HDestroyAndCreateNewGraph | PASS |

## Probe 5 同一真实入口替换

**BLOCKED**。当前缺可发布的真实 Target ISimManager。最小后续闭环用 CMI IMS 入口接真实 Target 适配薄层，验证各阶段返回、out、Provider 直读与 CD-02，且 ELF 再次证明进入已装载 SO。Primary 还需要在位/活跃查询、原 caller 和 isUserSet 模式、偏好参数唯一写及写失败语义。默认角色须处理真实 CMI 与当前 Target 私有入口的准入差别。

## 固定证据、独立反审与范围

- P6.2-T01-A 的固定候选 `cc075480ea0371426440c5eb5144544b685f5c6b` 已运行 Legacy Admission 164/164、源码级 Target 288/288、Both 14 场景（28 次执行，Oracle 零差异），跨 SO Verify/ASan/TSan 各 5/5。当前仅文档与探针，不重跑全量 Legacy Admission、Target 静态回归、Both/Oracle、ASan/TSan、GUI 或产品环境。 [原始验收及 ELF/断点](../../../services/multisim/test/docs/evidence/p6_2_t01_a_shared_library/README.md)
- 独立反审 Agent 只读核对现行源码与 GN，支持方案 A。复核了当前 Core 与 G2a 的身份、共用测试工程、Target L2 边界、工厂与依赖方向、写权和后续硬前置。定向修正了 Primary 偏好键双写，Data/Voice/SMS 入口授权与合法输入，IMS 返回与 out，fixture 发布与 CMI 撤发差异，平台退订和业务 Drain 的独立条件，真实 B tracked 端口前置，L3 ELF 门禁和 WP1/P6.1 的依赖。没有借用审查结论提前登记实现就绪。
