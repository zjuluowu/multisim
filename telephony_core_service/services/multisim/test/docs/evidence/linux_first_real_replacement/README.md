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

eSIM-off 最小装配只提供查询所需依赖与串行发布。现有 Drain 和弱引用检查用于释放
观察，CMI 的空引用清理属于进程结束前的串行清理。真实 SA、Binder、HDI、额外槽、
IMS Client、NetworkSearch、并发撤发与同进程重建继续按原门禁验证。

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

报告在提交前运行。`result.json` 的 `head` 字段保留输入 SHA。L3、Target 全量、
Legacy 全量、Both、ASan、TSan 和 T2 的报告目录依次为 `sim-eigldy7e`、
`sim-jigbobil`、`sim-c7mzuf_k`、`sim-xp135_ct`、`sim-bjtggib6`、
`sim-skbrk7m7`、`sim-gm3bxd1w`。
源码、构建接线和测试清单的工作区哈希清单 SHA-256 为
`fb40578286b9373e565c4d329662f243823b57f02ea1ac4bd95f637a83ed7d19`。
