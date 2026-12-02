# SIM 多卡迁移本轮变化报告

2026-12-02，主线核实为 [`7e4b665bea670307cc7f2d709302cc86cc9a7519`](https://github.com/zjuluowu/multisim/commit/7e4b665bea670307cc7f2d709302cc86cc9a7519)。

这是该交付物首次建立，当前没有可用于逐项比较的上轮分析清单。代码和文档变化参照已知开发者上手核验点 [`f00732ac8c1aa1d737a3d690430217eefd9b2bfb` 到当前 main](https://github.com/zjuluowu/multisim/compare/f00732ac8c1aa1d737a3d690430217eefd9b2bfb...7e4b665bea670307cc7f2d709302cc86cc9a7519)。Git 比对为 141 个文件、7,835 行新增、8,611 行删除，包含归档清理和原生测试新增。同期业务状态仍为 AF-2 M9 Host Architecture Ready，各 WU 仍为 `LEGACY_ACTIVE`。

## 应纳入现有任务的变化

| 域 | 当前代码和开发要求 | 任务影响 |
|---|---|---|
| 账户与 Provider | 创建 SIM/OPKEY DataShare 使用固定 `?user=100`。Monitor ready 和切用户的入口以 `-1` 区分无效用户，后续仍按原条件更新。核对真实 URI、原业务谓词和用户切换期间的读写归属。 | P1.1-T02、P1.2-T02、P6.4-T02 保留各自责任；联验加入多用户和重连。 [Monitor](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L573) · [Provider helper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L20) |
| Core 槽数权限 | 原值为 3 时按调用方能力决定返回 2 或 3。无 Manager 用配置值；其他值沿原投影。Target 已实现 Host 读投影和共同用例。 | P6.3-T01 标为复用 Host 样板，T3 仅在实际发现语义差异时需要；P6.3-T02 验原生 caller、SA/IPC、App UID、ANI/JS 边界。 [Legacy](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L1656) · [Target](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp#L24) |
| Records/语音邮箱 | Legacy 新增 READY 清理与 RIL serial 界线。语音邮箱及 CFIS/CFF 处理移至 `SimFileVoiceMail`。Target 已有 EF/会话保护样板，尚待补齐的行为包括全卡加载、RIL IMSI 重取、语音邮箱和呼转。 | P2.6-T01～T03 细分为加载/Refresh、RIL IMSI/输出、邮箱/呼转。P2.5 串号桥和 P6 产品接入联合验证。 [Records](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L176) · [Voicemail](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L67) |
| CPHS 名称 | 七位解码遇首个 FF 停止，保留转义和半字节行为；Target Records 完整 CPHS/SPN/EONS 映射仍待开发。 | P2.4-T01 复用纯算法及字节断言，P2.6-T04 消费解码输出；P4.5 只接收对应观察。 [CPHS codec](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) |
| eSIM 与厂商 | eSIM 开通道失败也可结清等待，迟到仍处理原清理。能力检查和设备资源结束各自验证。厂商多调制解调器换槽仍需产品拓扑。 | P5.1-T01/T02、P6.3-T02、P3.3-T02 保留原编号。用真实设备通道、RIL/HDI 和厂商路径完成验收。 [EsimFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [上游适配矩阵](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/docs/evidence/upstream_sync_20261202/adaptation_matrix.md) |

## 文档与任务变化

- `20c2438` 删除 v2.1 与部分被替代设计，v2.3 维持为当前导航指向的任务计划。v2.1 以 M9 前后计划、分段预留和条件预算为主，v2.3 归拢 32 个开发包、现有样板和当前产品边界。SetPrimarySlotId 的证据与设计入口随后整理。 [归档清理](https://github.com/zjuluowu/multisim/commit/20c243883b1c516eda9601519c05d3a68ad41a4f) · [文档索引](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/README.md)
- 本轮提出 63 个叶子任务并保留全部 32 个父编号，P7.1～P7.4 仍负责产品闭环。P1.1 按查询、CRUD、原票恢复拆分。P1.3 的 IMS 分支使用既有回归，P6.3 的槽数投影使用既有 Host 样板。无证据证明整个父包完成，未宣告废弃任何现有父包，也未重开 M1～M9。
- 依赖区分实现硬前置与接口冻结。具体体现为 Card 的 OpKey 观察与 Account 资料接纳可先冻结接口，避免 P1.2 与 P4.5 互等；ARA-M 的业务接入消费 P5.1 通道，P5.1 不等待 ARA-M 业务实现；产品写权变更前先执行 P7.3 的原生影子或候选验证，不同时启用双 writer。P7.2 在试切前已有候选证据，试切后再记录真实写权与回退证据。
- 本轮发现的是既有包中的场景缺口，主要为全卡 Records 串号、RIL IMSI 空响应重取、CFIS/CFF 及 MWI、第三槽真实调用方权限、eSIM 开通道失败/晚回和多用户 Provider。这些差异没有引出重新批准 CD-01～CD-04 的证据。
- 新发现一处需要补证的兼容风险。Legacy `SetShowName` 和 `SetShowNumberToDB` 在 Provider 与槽缓存写后，才以 `curSimId - 1` 检查历史缓存界线。稀疏键在特定缓存形态下可能出现已写入仍返回越界。P1.1-T02、P1.3-T01、P1.4-T02 先冻结调用者可观测的返回和持久化轨迹，再确认 CD-04 是否覆盖这类资料写返回。该发现来自源码分支，尚无本轮运行复现。 [名称写路径](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1836) · [号码写路径](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1785)
- 保留待裁决项。SIM-062 先证明全配置启用状态；原生设备协议如何证明可安全复用与终止，由 RIL/HDI 负责人核证；当候选实现与已批准契约或受支持产品上的历史行为冲突时先取得定向业务裁决。真实产品样本和环境仍是缺项。

## 本轮验证与历史结果

| 检查 | 实际结论 |
|---|---|
| 当前 HEAD 结构、迁移映射和结构规则 | 结构 109 个文件、193 条 include、25 个目标，迁移检查和 23 条结构规则通过。补取仓库检查点分支后消除了浅克隆和缺对象错误。 |
| 当前 HEAD 完整 architecture | 默认编译器 Clang 缺失。用 G++ 复核开放/封闭声明及 5 个编译负向对照通过，后续 topology 构建在 `account/account_registry.cpp:500` 因 `-Werror=extra` 中止。GN 全量未执行。 |
| 当前 HEAD integrity | 执行进入原生测试 GN 格式检查时缺少 `gn`，未完成。 |
| 当前 HEAD 槽数 Both | 命令已实际调用，因缺少仓库锁定的 GoogleTest 源而未构建、未执行用例。全量 Host、产品和设备均未重新执行。 |
| 既有同步候选 | `9a9d4f9e2` Legacy CI Admission 155/155。Target 282/282、Both 26/26、13 个 Oracle 零差异及 Target ASan/TSan 各 10/10 属于 `6f19852fd`。公开证据按实际输入标注，不能替代当前 HEAD 重跑。 [同步执行记录](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/docs/evidence/upstream_sync_20261202/test_results.md) |

本轮引用了 62 项功能映射，为全部项重定位至少一个当前源码入口，并对其中 33 项核对了代表性分支。剩余 29 项维持历史契约线索与 T1 审计。反查覆盖 37 个 Target C++ 实现单元和各自的 GN source_set，其中 22 个未实现逐方法业务溯源所需的明确 SIM 文件关联。完整逐分支审计、跨仓检验和逐方法 Target 反查仍未完成。开发者可从任务卡领取取证和测试设计，只有前置与契约明确后才进入实现。本轮未修改仓库、提交、推送或切换写权。
