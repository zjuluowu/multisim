# P6.2-T01-A 独立 SIM SO 验收

本轮从 `6c808c14cc2572cf01a0b1fbd5ac949665e70788` 开始，本地 main、origin/main
与 GitHub main 完全一致，工作区干净。此记录按同一 Host 工具链及当前用例清单取证。
构建与测试入口见[跨 SO 开发指导](../../../../../../docs/SIM_Test_Engineering_Developer_Guide.md#shared-host)。

启动时普通 Host 的 Legacy 业务用例 164 个、源码级 Target 288 个均通过。
独立固定 SHA 工作树复验了架构/GN 与 Technical，Both 14 个 Scenario 的 28 次
后端执行与 Oracle 匹配。基线聚合进程的部分后置检查在实施工作树变化后才读取源码，
所以基线使用独立工作树的门禁证据与原业务执行记录。

## 专项范围

P6.2-T01 维护责任覆盖共用生产源表和 Host 测试源表。P6.1-T01 的装配文件只拆出原
启动端口声明，并新增私有 SO 工厂委托原对象图。原参数端口虚表和默认语义保持，
默认实现内联后宿主可建立其派生对象。P7.3 的共同 Oracle 和注册由原维护入口管理。
本轮从 Target 双卡样板提取 Host 端口替身和输入。P6.2-T01 保留 P6.1-T01、P6.1-T02
硬前置、G2b 产品门禁及 P7.3 后继。

候选有 32 个共用生产 CPP，架构 GN 的 25 个 testonly source_set 为 38 个 CPP 保留逻辑归属。
六个逻辑专用文件与准入条件见生成器。源表与源码由完整性门禁核对。产品独立目标
由 GN 显式选取，默认 Legacy 的根 GN、Feature、打包、CoreService、SA、IPC、
公开契约与各 WU 写权记录均可直接与起始提交逐字节对照。

## Host 产物与调用链

Verify 用 Clang 18.1.3、GN 1000、Ninja 1.11.1、GNU Binutils 2.42，在
Linux/glibc x86-64 生成 12,189,008 字节的 ET_DYN，SONAME 为
`libtel_sim_service_host.so`。依赖为 `libstdc++.so.6`、`libm.so.6`、
`libgcc_s.so.1`、`libc.so.6`，传递闭包包含 glibc loader。85 个动态引用以
对应符号版本匹配闭包提供者或归为可选弱 CRT 标记。Host 的唯一业务导出为
`CreateSimServiceModule@@SIM_SERVICE_PRIVATE`，`SIM_SERVICE_PRIVATE` 是 ELF
版本节点。产品工具链可另提供 CFI 辅助符号。32 个实编译对象与链接输入一一对应，
LTO 裁剪按输入而非按最终符号判断。测试 ELF 通过 DT_NEEDED 和 `$ORIGIN` 解析该库，
实例化外部替身的代码在测试 ELF。
[ELF 与链接输入证据](host-elf.json)

跨 SO 用例从私有工厂进入 `CreateCoreSimModule`。生产 Card Runtime 经 EF transport
读取双 USIM、解码 ICCID、交 Topology 和 Account 发布 Binding。Primary 经
`SimLegacyFacade`、Assignment 和 Resource Radio 提交原票，受控 Radio 结果解开
原等待。独立 Data/Voice/SMS 走真实 Assignment Store adapter，IMS 输出走原
Account 查询。测试观测 Provider 更新及通知顺序、原票拒绝、排空、未知 Data 参数效果
核对、晚到 EF 跨代隔离、部分初始化失败和匹配释放。双卡业务输入及外部替身复用一个
源级 Scenario，原有测试保留其内部状态断言。闭环只触及注入的端口层。
[实际测试入口](../../../cases/target/shared/sim_service_shared_test.cpp)

五次 Verify 执行的覆盖数据经 `llvm-profdata merge` 合并，以共享库作为
`llvm-cov report` 的覆盖映像。私有边界文件的行覆盖为 55/72，原对象图工厂文件
为 279/698。所有用例中的确切生产入口另由断点和运行跟踪确认。

LLDB 在 Debug 库内命中私有工厂、对象图工厂、主卡设置共三个断点，并验证原用例退出
状态。CLI 已实测，VS Code GUI 为 NOT_RUN。
[断点与映像证据](debug-breakpoints.json)

## 独立反审与工程边界

独立审查复查了依赖闭包与产品 GN 可达性、CFI 可选符号、同一工件链接证明、所有权和
排空路径。修复覆盖原请求核对、默认参数端口虚表链接、真实 Voice/SMS 枚举校验、
sanitizer RUNPATH 与运行库门禁、两个工件的构建身份、产品 GN 替代依赖和嵌套旗标
负向控制。独立最小探针将 TSan 启动崩溃定位到 ELF preinit 早于共享 runtime 初始化。
仅 Host 的原始环境预处理函数停用插桩，两侧生产和测试路径仍按对应 profile 插桩。
批准的历史业务、Oracle 和源演进校验按固定原文回放。最终可见性负控同时验证修改
现行 GN 会被专项摘要拒绝，注入被污染的回放输入会被原 WP-05 冻结关卡拒绝。
两组原启动端口结构及内联前后参数默认函数体的有效内容对照一致。
[固定源码演进记录](../../../cases/architecture/p6_2_t01_a_source_evolution.json)

普通 Host、ASan 和 TSan 各运行全部 5 个跨 SO 用例，全部通过。Both/Oracle 与
已有 Target 精确用例在仅含源码级测试 ELF 的输出目录内复验。Profiler 启动修复
由实际跨 SO TSan 复验确认。两个 sanitizer ELF 均经门禁检查实际运行时依赖和生产对象输入。
当前工作机提供 Host 工具链。检查目录未发现完整 OpenHarmony 树、已生成产品配置、
目标 sysroot 和外部组件闭包。原生构建、实际产品 ABI/CFI、安装/装载、
Feature 与默认镜像差分均需该环境。P6.1 的正式 Factory/HostPorts 装配、Manager 适配、
后续业务迁移、设备生命周期与最终写权继续沿原任务前置执行。


## 最终验收

源码与门禁候选为 `cc075480ea0371426440c5eb5144544b685f5c6b`。记录了
`MULTISIM_HOST_SHARED_LIBRARY_READY` 和 `MULTISIM_PRODUCT_SHARED_LIBRARY_PENDING`。
本轮 Git 最终提交另外包含权威说明与证据。产物身份和复验结果分别保存在本目录。
[最终聚合结果](acceptance.json)

| 验收项 | 实际执行数量 | 状态 | 证据 |
| --- | ---: | --- | --- |
| Production GN Target | 1 | PASS | 非 testonly 的独立声明，共用 GNI，当前安装禁用 |
| Host SO Build | 1 | PASS | Verify ET_DYN 和 32 个真实编译输入 |
| Host SO Link | 5 | PASS | DT_NEEDED、版本化工厂、实际装载路径 |
| Source Integrity | 32 + 6 | PASS | 32 个准入 CPP、六个逻辑专用；38 个均归属架构 GN |
| Dependency Boundary | 4 | PASS | 四个直接系统运行库及 loader 闭包，核对实际对象、归档成员、局部符号 |
| Symbol Boundary | 1 + 85 | PASS | 一个业务导出和 85 个已解析或分类引用 |
| Cross-SO Integration | 5 | PASS | 双卡发现、IMS、Primary 与默认角色，复用一个源级场景 |
| Cross-SO Lifetime | 4 | PASS | 创建失败、EF 排空与代次隔离、回调保活、未知参数效果核对 |
| Cross-SO ASan | 5 | PASS | Clang 18 共享 sanitizer，另有源码级 288 个 |
| Cross-SO TSan | 5 | PASS | Clang 18 共享 sanitizer，另有源码级 288 个 |
| Debug Evidence | 3 | PASS | LLDB 命中同一 Debug SO，VS Code GUI 为 NOT_RUN |
| Legacy Non-Intrusion | 164 | PASS | Admission、默认生产接线与公开契约零 Diff、写权台账等价 |
| Existing Guardrails | 2 | PASS | Legacy 与 Target 聚合入口，含 175 项 Technical 检查和 12 步原有 Mutation |
| Negative Verification | 7 + 源表与历史负控 | PASS | 技术套件加物理源码发现、编译图、GN 回放负控 |
| Product SO Build | 0 | BLOCKED | 缺完整产品树、生成配置、目标工具链和 sysroot |
| Product ABI/CFI | 0 | NOT_RUN | 待原生目标及匹配产品镜像 |
| Source Comment Compliance | 112 | PASS | 独立语法检查、语言/命名门禁与接口注释反审 |
| Document References | 1 | PASS | 根目录引用扫描及人工复核，既有豁免保持 |
| Documentation | 1 | PASS | 本轮阶段证据、开发指导、任务及执行状态 |
| Final Review | 1 | PASS | 独立反审与复审，原范围内问题已修复 |

源码级 Target 288/288。Both 在仅含原有 ELF 的输出目录执行 14 个场景，28 个后端
执行结果通过，Oracle 差异为零。最终 Verify 与两个 sanitizer profile 均执行
`test.py all`。普通 Host 配置的第二次 Ninja 编译没有工作项。原生产品、真实 Provider、
RIL/HDI、SA/IPC、设备验证及安装镜像差分各自待执行。
