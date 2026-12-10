# Linux CMI IMS 读取替换专项

输入 main 为 `6b969b1fa4dfb6734e984d73899dae2d2a47e9ff`。
运行和调试可复用[测试工程命令](../../../../../../docs/SIM_Test_Engineering_Developer_Guide.md#linux-ims-replacement)。

两种配置编译同一个现行 `replacement_cmi` GN source set。
GN 实际依赖中，Legacy 经 `primary_real_support` 使用这个对象，Target 直接依赖它。
对两个 ELF 展开 Ninja 命令，CMI 的实际编译命令逐字节一致。命令 SHA-256 为
`f38ead2a1316da6ab459ecaedb7b5e5afe6f65810395721f0aa69bd082cf3e3f`。
Legacy 单活的实际调用经 SimManager、MultiSimController、SimRdbHelper 到 DataShare
边界。Target 由 IMS Manager 薄适配进入真实 SO，沿 SimModule、SimLegacyFacade、
SimTopologyService、SimAccountStoreAdapter 访问外部 metadata Provider。
现有私有 Factory 用原图处理启动证据。适配器的别名指针共享端口保活对象的控制块，
由该对象持有 discovery 与 metadata 端口。私有 startup 值类型增加可选字段，
两侧需要同版本重编。
公共 Manager、IPC 和业务导出签名保持原定义。
`CreateOwnedSimServices` 和 `AttachSimModuleToExisting` 在本候选仍只有声明。
本轮通过既有 `CreateSimServiceModule` 及其 `CreateCoreSimModule` 路径装配。

L3 以 CMI 为直接入口。同一场景覆盖缺 Manager、正常读取、更新后的外部值、未知值、
无行、查询失败、非法槽及停止后调用。CD-02 仅接受合法槽 0 的两端确切观测
`(0,-1,1 次空 ICCID 读取)` 与 `(-1,-1,0 次读取)`。
既有混合读写 IMS Oracle 与本轮读专项 Oracle 各自维护。

原首轮 eSIM-off 最小装配只提供查询所需依赖、串行发布和进程结束清理。
后续 Linux Host 生命周期候选以原 SO/业务图为基础增加 CMI Host publication token、
CoreServiceSim/CMI 联合封口、已接纳 IMS 帧 Drain、条件撤发及同进程重建；
不再用 `OnInit(nullptr, ...)` 证明撤发。真实 SA、Binder、HDI、额外槽、IMS Client、
NetworkSearch、eSIM-on 和设备结束凭据仍按原门禁验证。

实际双端查询及 Oracle 均通过。观察记录逐次列出槽 ID、初始 out、返回值、最终 out
及 Provider 读取次数，并保留双端 CD-02 结果与 ELF 边界摘要。
[实际 L3 观测](l3_observations.json)

独立 GDB 反审在 Legacy ELF 命中现行 CMI、SimManager、MultiSimController 和
SimRdbHelper，在 Target ELF 命中现行 CMI、真实 Target Manager 适配，以及实际加载的
SO 中的 CreateSimServiceModule 和 SimAccountStoreAdapter。两端测试正常退出。
独立反审前后核对调试工件哈希。VS Code GUI 未执行。

| GDB 工件 | SHA-256 |
| --- | --- |
| Legacy ELF | `96b9d30a857e6449f234ada55a37d836d6f1cfc3ab012bb1af43a67325b8c27b` |
| Target ELF | `ebae4dc1fb8fc7b8e030d0ce73e5e3a46fbd746710c61598bfc31d6a17fd21cb` |
| Target SO | `d880ae24afc4f7378796caa90b6c424aa70f7b475956c2b58b024cde5ab6b231` |

隔离负控拒绝了历史 CMI、丢失 SO、静态重链、直接编入 Legacy 或 Target 业务 CPP、
错误的 IMS 返回/out、漏读及扩大 CD-02。外部端口故障注入触发了 Provider 写与设备
命令断言，移除 Manager 对原库句柄的强持有也触发了保活断言。

本轮实际通过的 Target 全量共 295 个用例，含原 L2、新 L3 共同用例和纳入正式
Target ELF 的 T2 遗留用例 `MigrationP61T01.PreservesCharacterizedBehavior`。
Legacy 全量 Admission 通过，165 个 GTest 均通过，覆盖当前 Legacy 生产闭包和同一
L3 共同用例。
Target L3 与 SO 分别在 ASan 和 TSan 配置编译、链接并运行。ASan 保留 LeakSanitizer。
全量 Both/Oracle 比较通过 15 个共同场景，两端共执行 30 次，Oracle 差异与未批准
后端差异均为零。
Architecture/GN、Technical、Mutation、测试完整性与文档引用检查均已执行并通过。

## 后续 Host 生命周期验收

当前候选达到 `MULTISIM_LINUX_HOST_LIFECYCLE_READY`（不是完整产品替换状态）。
Legacy 与 Target 分别在同一个测试进程中完成实例 A 的发布、真实查询、Stop/Drain、
撤发、弱引用释放，以及实例 B 的重新发布和真实查询。Target 的 B 仍从
`CreateSimServiceModule` 进入 `libtel_sim_service_host.so`；ELF/DT_NEEDED/符号门禁
确认业务实现没有静态进入 Host ELF。

新增六项共同生命周期用例覆盖未发布、已创建未发布、发布关闭、在途 Provider 完成、
Drain 失败保活/重试、旧 token/EF ticket 隔离、共享外部资源和并发 Stop。Legacy
对 Target-only EF 负控记录 `NOT_APPLICABLE_LEGACY`，原 Legacy Manager 停止负控
由既有 shutdown suite 补证。Target 全量为 300/300，Legacy Admission 为 170 项。
Both/Oracle 仍为 15 个共同 Scenario、30 次执行，差异 0。ASan/TSan 各执行六项
真实 Target SO Host 生命周期场景并通过，ASan 保留 LeakSanitizer。

最终候选实际报告：原 IMS Oracle 包含于 `sim-yiyocz4l`，Legacy 全量
`sim-l6qr6jq1`，Target 全量 `sim-uk1lo_da`，Both/Oracle
`sim-yiyocz4l`，ASan `sim-_5w9kyvl`，TSan `sim-xb6tu_ti`。
这些 report 目录只记录本地候选运行，不替代交付 SHA。

## CoreManagerInner 生产兼容专项

修正候选将 `frameworks/native/src/core_manager_inner.cpp` 和
`interfaces/innerkits/include/core_manager_inner.h` 恢复为
`6d1f0b8fc11e0ff8be23113959fbdf844f89d2a8` 的源码字节。Linux Host
Registry/代次/调用帧不再位于生产 CMI；替换测试通过
`CoreManagerInnerHostLifecycle` 包装真实 `QueryImsSwitch`，只在两个替换 ELF
中编译。`OnInit(nullptr, nullptr, nullptr)` 仍令 CMI `IsInitFinished()` 为 true，
Host 专用 ready 由测试协调器单独记录。

专用 `sim_core_manager_inner_benchmark` 对同一测试源在基线、上一轮和修正候选
分别运行五次。平均中位调用时间为 `9.50 ns / 440.03 ns / 9.85 ns`，平均
P95 为 `11.33 ns / 497.09 ns / 12.76 ns`，四线程吞吐约为
`16.95M / 0.89M / 16.32M qps`。基线和候选在 200 万次测量中普通 C++
new/new[] 为 0；上一轮实现为 200 万次。交错运行的均值波动小于候选与上一轮
实现数量级差异，候选与基线均在微秒以下 Host 噪声范围内。
[原始五轮性能数据](cmi_performance.json)

正常 CMI 初始化/空注入退出、Host Publish/Close/Drain/Revoke 退出以及多代重建
均复用每例独立进程运行并由 ASan/LSan/TSan 覆盖。生产 CMI 无新增静态 Registry，
Host function-local state 不被 CMI 析构引用，因此不存在上一轮的跨静态对象反序
析构访问。

修正候选的目标全量报告为 `sim-2gfsz75_`，Legacy Admission 为
`sim-ia6q0yw0`，Both/Oracle 为 `sim-lx1wd7du`；兼容与生命周期 ASan/TSan
分别为 `sim-9hh98xzx` 与 `sim-2bibd6iw`。Target/Legacy 共同替换 ELF 分别
保持 303/173 个已发现用例通过，Both 仍为 15 个场景、30 次执行。

报告在提交前运行。`result.json` 的 `head` 字段保留输入 SHA。L3、Target 全量、
Legacy 全量、Both、ASan、TSan 和 T2 的报告目录依次为 `sim-eigldy7e`、
`sim-jigbobil`、`sim-c7mzuf_k`、`sim-xp135_ct`、`sim-bjtggib6`、
`sim-skbrk7m7`、`sim-gm3bxd1w`。
源码、构建接线和测试清单的工作区哈希清单 SHA-256 为
`fb40578286b9373e565c4d329662f243823b57f02ea1ac4bd95f637a83ed7d19`。
