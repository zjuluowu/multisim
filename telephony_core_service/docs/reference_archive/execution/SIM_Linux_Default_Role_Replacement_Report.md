# Linux CMI 默认角色替换验证

## A. 结论与基线

执行基线为 `57d1ec7b6cb9302c59c1d199af66a7c1f17d3f99`。Linux eSIM-off 候选覆盖已绑定账户上的默认 Data、Voice、SMS。合法空槽 Data 广播依赖 Legacy 未初始化字段，`MULTISIM_LINUX_DEFAULT_ROLE_REPLACEMENT_READY` 待裁决及完整验收。

## B. Legacy 契约

九个 CMI 方法按原签名委托 `ISimManager`。具体校验、读写、通知和返回值已逐入口审计。 [业务契约矩阵](../architecture/SIM_Linux_Host_Integration_and_Replacement_Design.md#cmi-default-role-contract)

## C. Target 路径

`CoreManagerInner` → Target Manager override → 常驻 `libtel_sim_service_host.so` 中的私有虚操作 → `SimModule` → `SimAssignmentService` → Account/Binding、Assignment Store 和输出端口。实例由 `CreateSimServiceModule` 与 `CreateCoreSimModule` 装配一次。Voice/SMS 共享 Provider 操作机制，独立维护角色偏好和广播去重。Data 继续持有原参数写票。 [私有 SO 契约](../../../services/multisim/infrastructure/assembly/exports/sim_service_module.h)

## D. Adapter 和生产边界

Target Host Manager 仅转发原 slot、返回值及 out 引用。组件生产修改位于 `services/multisim` 的装配、Role Assignment 和 Account Topology。SO 契约为同构建私有接口，增加了内部 Manager 的设置、查槽和查 SIM ID 操作。调用帧复用 Host 测试层的既有发布状态与 Drain。

## E. 和 F. 角色与外部效果

- 已绑定 Data 写原参数键，更新查询槽，再发送 Data 广播和行为上报，随后账户通知。重复选择仍执行完整序列。完成的参数错误和广播失败保留内存槽位。
- Voice 和 SMS 写同一 Provider URI 的不同 `card_type`。重复选择仍写 Provider 和通知账户，按上次广播身份去重。Provider 拒绝保留原状态。广播失败保留已写偏好，重复清除不重发此前失败的广播。
- Voice 清除后槽为 -1 并成功写 out=-1。SMS 清除后选择首个激活账户作为读取回退。无 Manager 时角色槽返回 -1，SIM ID 查询失败且保留 out。
- 角色设置无 Radio/设备命令。场景的 Legacy 卡启动复用原有双卡 Host 流程；测试从 Manager 发布后记录角色业务效果。Target 广播及账户更新证据到 Host 注入的输出端口为止。

## G. L3 与独立 SO

共同场景使用同一 CMI 生产对象和稀疏 SIM ID。通过 `readelf`、动态符号与链接映射确认 Target ELF 的 `DT_NEEDED`、`$ORIGIN` 运行路径、SO SONAME 及唯一带 `SIM_SERVICE_PRIVATE` 版本的 Factory。GDB 命中三个 CMI setter、三个 Target Manager override 和 SO 内 Assignment 写入函数。角色 Store 和业务 Owner 符号位于 SO。 [测试源码](../../../services/multisim/test/cases/target/replacement/default_role_replacement_test.cpp)

两端的已绑定场景各生成 124 条有序观测，逐项相同。Oracle 来自真实 Legacy ELF 的 GTest XML，包含原始 SIM ID、写请求、广播、账户通知、返回值和持久化快照。 [Legacy Oracle](../../../services/multisim/test/cases/data/default_role_replacement_contract.json)

全量 Both/Oracle 通过 16 个场景、32 次执行，未批准差异和 Oracle 差异均为 0。原 IMS Oracle 及 CD-02 的适用条件维持原定义。

## H. 生命周期和门禁

在途 Voice Provider 场景并发读取原 Data 和 Voice 槽。关闭准入后，原调用结束并通知账户，宿主方可撤发和释放。Target 组件场景在 Data 参数效果未明时保留原票，拒绝错误 attempt，原始回执完成后继续 Drain。现有 IMS 场景继续验证两代宿主、旧票、共享资源和启动失败。

两个 L3 场景均已在 Legacy 和 Target 普通 Host 配置执行。Target 已完成本轮八个相关场景的 ASan（启用 LeakSanitizer）和 TSan 运行。测试资产增量为两个两端共用的替换用例及一个 Target 组件用例。架构负控增加一项私有 SO 契约漂移检测。

Legacy CI Admission 175/175，Target Admission 306/306，均通过。Architecture/GN 通过原始布局回放、独立源码检查和 GN 编译。C++ 命名、测试命名、文档引用、Integrity、Technical、现有 Mutation 和负控分别通过。Target 实际发现的用例逐条匹配现行追溯注册。

## I. Legacy 非侵入性

`services/sim`、生产 CMI、Core 和公开接口沿用基线字节。Host fixture 的双卡选择和平台记录位于测试目录。生产写权、产品装配与 RIL 资源所有权沿原台账。

## J. 复用与运行

后续工作沿业务 Owner、私有 SO 操作、Manager 映射和共同 Scenario 增量接入。复用原替换 ELF、Factory、Host 生命周期、Oracle 和 Sanitizer profile。 [构建、运行与断点](../../SIM_Test_Engineering_Developer_Guide.md#linux-default-role-replacement) · [用例追溯](../../../services/multisim/test/docs/Test_Flow_Traceability.md)

## K. 待裁决

Legacy 维护方需明确合法空槽占位行的 Data 广播身份或抑制规则，并为 Voice/SMS 缓存扫描定义占位行角色字段。Target 候选对无当前 Binding 的 Data setter 提前返回失败，该分支的参数写入、槽投影和通知仍有兼容缺口。现有 Account/Binding 输入未区分 Legacy 缓存完全为空与存在占位行。产品 Provider、系统参数、Registry、OpenHarmony 安装和真实设备并发继续按原产品门禁取证。

## L. Git

本地 `main`、`origin/main` 和 GitHub `refs/heads/main` 均为
`57d1ec7b6cb9302c59c1d199af66a7c1f17d3f99`。候选保存在本地工作区。完整准入及所需语义裁决后方可提交和推送。

## 兼容性最终裁决实施

项目授权确定 CD-ROLE-01、CD-ROLE-02、CD-ROLE-03。前述阶段历史证据继续用于原始观测比对。
空槽参数完成后保留逻辑槽，发布仅使用当前实际账户的有效身份。两个独立可选语音和短信偏好
从有覆盖证据的 Current Reload 更新。无账户不写入行，SMS 回退不产生 Provider 角色。
[裁决及证据](../../../services/multisim/test/docs/Default_Role_Compatibility_Decision.md)

原 124 条观测和原 16 个 Scenario 保留。增加全空缓存、其他账户旁空槽和 Provider 重建三个
共同场景。Oracle 登记 CD-ROLE-02 的两个 Legacy 独有事件外层，其他观测逐项比较。
Legacy Controller 和 Target Module 另执行原地 Provider Reload。数据、参数及事件端口
使用 Host 替身，设备环境的消费者触发和连接结果仍须通过产品门禁。

最终 Linux 验收为 `MULTISIM_LINUX_DEFAULT_ROLE_COMPATIBILITY_READY`。
Legacy Admission 179/179，Target Admission 310/310。Both/Oracle 共 19 个场景、38 次执行，
未批准差异为 0。ASan/LSan 与 TSan 各 12/12。Architecture/GN、ELF、Technical、Mutation、
Integrity、Flow Trace 和现有负控均通过。Legacy 生产、Core/CMI/RIL、默认装配和写权保持原状。
