# SIM 多卡代码迁移与开发指导

## 基线与证据

- 原分析及本批源码引用基线均为 `7e4b665bea670307cc7f2d709302cc86cc9a7519`。批次 1 实查本地 `main` HEAD、跟踪引用 `origin/main` 和远端广告 `refs/heads/main` 均为 `baf5e8f4cc94e8f5d83a6ac0d48e817089c0adc9`。二者只差这三份成果的新增。历史架构候选为 `c2480eb29b18ec8a214096f9ad120f80e2715a4d`。当前项目阶段是 AF-2 M9 Host Architecture Ready，业务补齐进入 P1～P6。WU-01～WU-09 保持 `LEGACY_ACTIVE`。
- 核心入口由 `docs/README.md` 指向快速指南、开发指导、测试开发指导和执行状态。v2.3 仍是仓内现行 32 包来源，v2.1 已移出当前树。源文件装配以当前 GN 为准。
- 根 `BUILD.gn` 引入 `sim_legacy_sources.gni`。Target 的 `services/multisim/BUILD.gn` 静态检查列出 25 个 source_set（含只读投影）；可参考 `sim_target_sources.gni` 的测试源表。产品编译、链接和启动需独立验证。
- 上游同步以提交记录中的 GitCode `26ab42bff524c23a080609d730ac750e97a47fae` 为准。最终代码 `9a9d4f9e2d9cc22e506b87f3d3899aac5fa03633` 的既有证据包括 Legacy CI Admission 155/155 以及架构/GN/migration；Target 282/282、Both 26/26、13 场景 Oracle 零差异及 Target ASan/TSan 各 10/10 执行在首次候选 `6f19852fdb02c9f172e1e9d2e31dfb77a6c6097f`。后者与最终代码存在已记录的两个 Legacy 测试文件差异。Integrity 历史记录归 `7e545d00e`。
- 原分析在 `7e4b665bea670307cc7f2d709302cc86cc9a7519` 复核了结构、目录迁移（73 原始项、88 布局文件、91 输入）和 23 条结构规则。全历史和远端检查点分支是迁移脚本的实际输入，浅克隆会产生缺对象假失败。G++ 替代重试通过开放/封闭声明及五个负向对照，随后在 `account/account_registry.cpp:500` 遇 GCC `-Werror=extra`。原分析环境无项目默认 Clang、GN，且未具备锁定 GoogleTest 源。该次完整 architecture、integrity 和槽数 Both 未完成。
- 产品环境未验。OHOS 全量编译/链接、Provider、RIL/HDI、SA/IPC、真实设备/HIL、eSIM/vSIM/66250/通信共享及全部 WU 仍须分别取得证据。既有 Host Legacy 完整 sanitizer 图还存在 FFRT 线程和产品链接限制。

32 个父包含 P1～P6 的 63 个叶子任务，另有 P7.1～P7.4 四个产品门禁，共 67 张任务卡。62 项 SIM、9 项 WU 与 M9 最终台账对账。61 项 SIM 有 P1～P6 关联，含业务迁移和横切配合；SIM-062 由 P7.1 核对条件源及启用状态。P7.2～P7.4 对全部 SIM 的引用用于产品验收。任务 JSON 的 `task_kind` 标明 51 个业务叶子、12 个横切叶子（P2.2、P2.7、P6）和 4 个产品门禁。业务与横切分别关联 49 和 24 项 SIM，部分 SIM 同时关联两类。

本批静态检查定义、GN 源表、测试注册和历史报告索引。原分析的 33 条 `SOURCE_CONFIRMED_PARTIAL` 仅覆盖各条列出的行为片段，其余 29 条保留 `INFERRED`。定义定位、调用关系和业务行为分别记录。37 个 Target 实现单元已做文件与 GN 对账，其中 22 个待明确 SIM 文件关联，全部仍依实际改动由 T4 逐方法反查。批次 1 在已有 ELF 中发现 3 个精确用例，执行 0 个。批次 2A 在固定输入的新构建中执行 P1.1-T01 的 10 例 Host 精确用例，证据按实际执行 SHA 登记。详见[变化报告](SIM_Multisim_Migration_Change_Report.md)。

主要依据：[AGENTS.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/AGENTS.md) · [docs/README.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/README.md) · [docs/SIM_Architecture_Quick_Guide.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/SIM_Architecture_Quick_Guide.md) · [docs/SIM_Development_Guide.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/SIM_Development_Guide.md) · [docs/SIM_Test_Engineering_Developer_Guide.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/SIM_Test_Engineering_Developer_Guide.md) · [docs/SIM_Refactor_Execution_State.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/SIM_Refactor_Execution_State.md) · [services/multisim/README.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/README.md) · [services/multisim/test/README.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/README.md) · [docs/reference_archive/architecture/SIM_Target_Architecture_Design_v1.2.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/architecture/SIM_Target_Architecture_Design_v1.2.md) · [docs/reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md) · [docs/reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md) · [docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md) · [docs/reference_archive/migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Global_Code_Migration_and_Test_Plan_v2.3.md) · [services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/task-inventory-final.json](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/docs/evidence/af2_m9_architecture_ready_20261130/task-inventory-final.json) · [services/multisim/test/docs/evidence/upstream_sync_20261202/test_results.md](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/docs/evidence/upstream_sync_20261202/test_results.md)

## 领取和合入

1. 从 [P1.1-T01](#p1.1-t01) 开始，或在独立工作区开始 [P2.1-T01](#p2.1-t01)、[P2.4-T01](#p2.4-t01) 的行为与测试工作。每个工作区使用自己的 `--out` 和报告目录。P1.1-T02 可以先做 Store 行为取证，进入同文件实现前由 Account 维护人安排合入。P1.1-T03 已接续字段读写证据，可开展 Host 的发现原票测试。正式实现仍受硬前置和证据门禁约束。
2. 按硬前置表的任务号进入卡片，依各卡的链接读取 JSON 提示词。T1 交付源码锚点、精确输入及可观察轨迹。T2 用 Legacy 当前实现验证同一业务输入，并建立 Target 回归；没有现成跨后端入口时先登记缺口。T3 在前置和契约证据齐备后开工。T4 由独立审查人执行。
3. 共享文件仅指定维护者注册或合并，业务开发者提交必要的端口或注册项。产品联验可先形成预发布证据，P7.3 先提供候选联验证据，P7.2 获授权后按 WU 试切并记录真实路径、唯一写权和回退，再进入 P7.4。
4. 任务表的测试名分为源码存在和下文的提案。用 `test.py list` 从 ELF 确认可发现的精确名称、用 `run` 和 `debug` 检查真实编译、命中断点和副作用。经批准的兼容分支引用具体 CD，历史 Legacy 回归证据正文保留各自的测试 SHA。分支中存在实现超出许可范围时暂停对应代码部分，将事实和建议提交负责人裁决。
5. 四个批准契约沿用当前文件。CD-01 未知 ICCID 设置标签返回参数错误，且不写 Provider。CD-02 无当前 Binding 的 IMS 保存/查询分别返回 -1 和 (-1, -1)。CD-03 号码任务在执行时固定原目标，独立回写保留字段版本。CD-04 保留合法稀疏 simId 及旧解析，身份以持久化键关联。裁决授权范围是 Historical 丢行修正，资料写入后返回错误的行为仍需单独取证和裁决。


## 并行批次与文件冲突

Wave 0 核实证据、冻结窄接口与共享文件维护者，沿用已关闭的 Architecture Ready。Wave 1 排入部分无新增硬前置的任务。Wave 2 消费已有端口。Wave 3 做多 Owner 集成和组合验证。Wave 4 做产品接入和写权迁移。下表同一层仅表示依赖就绪的并行可能，实际按冲突矩阵串行共享修改。Wave 是排期，依赖层是硬前置最长路径深度，同一 Wave 可以按深度先后交付。硬前置约束进入实现或产品验收。早期只读摸底可独立开展，标有 `T1_T2_AFTER_PREDECESSOR` 的正式取证和测试按卡片前置领取。共享接口冻结及跨 Owner 联验各走下表指定责任，排期与硬前置不随接口登记隐式变更。

```mermaid
flowchart TD
    A["Wave 0 契约与证据"] --> B["Wave 1 独立 Owner"]
    B --> C["Wave 2 消费者"]
    C --> D["Wave 3 跨 Owner 回归"]
    D --> E["Wave 4 产品与写权"]
    B --> D
    A --> D
```

```mermaid
flowchart TD
    T1["P1.1-T01"]
    T2["P1.2-T01"]
    T3["P2.1-T02"]
    T4["P1.2-T02"]
    T5["P3.2-T01"]
    T6["P2.2-T01"]
    T7["P3.4-T01"]
    T8["P3.4-T02"]
    T9["P3.3-T01"]
    T1 --> T2
    T3 --> T2
    T2 --> T4
    T4 --> T5
    T6 --> T7
    T7 --> T8
    T8 --> T9
    T5 --> T9
```

```mermaid
flowchart TD
    T1["P2.4-T01"]
    T2["P2.6-T04"]
    T3["P2.5-T01"]
    T4["P2.6-T02"]
    T5["P1.4-T01"]
    T6["P4.5-T01"]
    T7["P2.5-T02"]
    T8["P4.1-T01"]
    T9["P2.6-T01"]
    T10["P5.1-T02"]
    T11["P4.6-T01"]
    T12["P5.3-T01"]
    T13["P7.1"]
    T14["P7.3"]
    T15["P7.2"]
    T16["P7.4"]
    T1 --> T2
    T3 --> T2
    T3 --> T4
    T4 --> T5
    T2 --> T6
    T7 --> T8
    T9 --> T8
    T10 --> T11
    T10 --> T12
    T13 --> T14
    T14 --> T15
    T15 --> T16
```

图中任务箭头摘自 JSON 的硬前置。硬前置表与 JSON 给出完整 DAG。

| Wave | 可开发或联验任务 |
|---|---|
| 0 | 源码/现有证据复核，确定共享接口维护人 |
| 1 | P1.1-T01、P1.1-T02、P2.1-T01、P2.1-T02、P2.2-T01、P2.2-T02、P2.4-T01、P2.4-T02、P6.3-T01、P6.4-T01、P6.5-T01 |
| 2 | P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P2.3-T01、P2.3-T02、P2.5-T01、P3.4-T01、P4.3-T01、P4.3-T02、P5.1-T01、P6.6-T01 |
| 3 | P1.2-T02、P1.4-T01、P1.4-T02、P2.5-T02、P2.6-T01、P2.6-T02、P2.6-T03、P2.6-T04、P2.7-T01、P3.1-T01、P3.1-T02、P3.2-T01、P3.2-T02、P3.3-T01、P3.3-T02、P3.4-T02、P3.5-T01、P3.5-T02、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.4-T01、P4.4-T02、P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.1-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P5.4-T01、P5.4-T02、P6.4-T02 |
| 4 | P6.1-T01、P6.1-T02、P6.2-T01、P6.3-T02、P7.1、P7.2、P7.3、P7.4 |


| 任务 | 硬前置 | 依赖层 | 状态 |
|---|---|---:|---|
| [P1.1-T01](#p1.1-t01) | Architecture Ready 已有机制 | 0 | T1_T2_READY |
| [P1.1-T02](#p1.1-t02) | Architecture Ready 已有机制 | 0 | T1_T2_READY |
| [P1.1-T03](#p1.1-t03) | P1.1-T02 | 1 | T1_T2_AFTER_PREDECESSOR |
| [P1.2-T01](#p1.2-t01) | P1.1-T01、P2.1-T02 | 1 | PLANNED |
| [P1.2-T02](#p1.2-t02) | P1.1-T01、P2.1-T02、P1.2-T01 | 2 | PLANNED |
| [P1.3-T01](#p1.3-t01) | P1.1-T02 | 1 | PLANNED |
| [P1.3-T02](#p1.3-t02) | P1.1-T02 | 1 | REUSE_HOST_SAMPLE_PRODUCT_OPEN |
| [P1.4-T01](#p1.4-t01) | P2.6-T02 | 3 | PLANNED |
| [P1.4-T02](#p1.4-t02) | P2.6-T02 | 3 | PLANNED |
| [P2.1-T01](#p2.1-t01) | Architecture Ready 已有机制 | 0 | T1_T2_READY |
| [P2.1-T02](#p2.1-t02) | Architecture Ready 已有机制 | 0 | T1_T2_READY |
| [P2.2-T01](#p2.2-t01) | Architecture Ready 已有机制 | 0 | PLANNED |
| [P2.2-T02](#p2.2-t02) | Architecture Ready 已有机制 | 0 | PLANNED |
| [P2.3-T01](#p2.3-t01) | P2.1-T01、P2.2-T01 | 1 | PLANNED |
| [P2.3-T02](#p2.3-t02) | P2.1-T01、P2.2-T01 | 1 | PLANNED |
| [P2.4-T01](#p2.4-t01) | Architecture Ready 已有机制 | 0 | T1_T2_READY |
| [P2.4-T02](#p2.4-t02) | Architecture Ready 已有机制 | 0 | T1_T2_READY |
| [P2.5-T01](#p2.5-t01) | P2.1-T01、P2.2-T01 | 1 | PLANNED |
| [P2.5-T02](#p2.5-t02) | P2.1-T01、P2.2-T01、P2.5-T01 | 2 | PLANNED |
| [P2.6-T01](#p2.6-t01) | P2.5-T01 | 2 | PLANNED |
| [P2.6-T02](#p2.6-t02) | P2.5-T01 | 2 | PLANNED |
| [P2.6-T03](#p2.6-t03) | P2.5-T01、P2.5-T02 | 3 | PLANNED |
| [P2.6-T04](#p2.6-t04) | P2.5-T01、P2.4-T01 | 2 | PLANNED |
| [P2.7-T01](#p2.7-t01) | P1.4-T01、P1.4-T02、P2.3-T01、P2.3-T02、P2.6-T01、P2.6-T02、P2.6-T03、P2.6-T04、P5.1-T01、P5.1-T02、P5.2-T01、P5.2-T02 | 4 | PLANNED |
| [P3.1-T01](#p3.1-t01) | P2.1-T02、P2.2-T02、P3.4-T01 | 2 | PLANNED |
| [P3.1-T02](#p3.1-t02) | P2.1-T02、P2.2-T02、P3.4-T01 | 2 | PLANNED |
| [P3.2-T01](#p3.2-t01) | P1.1-T02、P1.2-T02 | 3 | PLANNED |
| [P3.2-T02](#p3.2-t02) | P1.1-T02、P1.2-T02 | 3 | PLANNED |
| [P3.3-T01](#p3.3-t01) | P2.2-T02、P3.2-T01、P3.2-T02、P3.4-T01、P3.4-T02 | 4 | PLANNED |
| [P3.3-T02](#p3.3-t02) | P2.2-T02、P3.2-T01、P3.2-T02、P3.4-T01、P3.4-T02 | 4 | PLANNED |
| [P3.4-T01](#p3.4-t01) | P2.2-T01 | 1 | PLANNED |
| [P3.4-T02](#p3.4-t02) | P2.2-T01、P3.4-T01 | 2 | PLANNED |
| [P3.5-T01](#p3.5-t01) | P3.2-T01、P3.2-T02 | 4 | PLANNED |
| [P3.5-T02](#p3.5-t02) | P3.2-T01、P3.2-T02 | 4 | PLANNED |
| [P4.1-T01](#p4.1-t01) | P2.3-T01、P2.5-T02、P2.6-T01 | 3 | PLANNED |
| [P4.1-T02](#p4.1-t02) | P2.3-T01、P2.5-T02、P2.6-T01 | 3 | PLANNED |
| [P4.2-T01](#p4.2-t01) | P2.5-T02、P2.6-T01 | 3 | PLANNED |
| [P4.2-T02](#p4.2-t02) | P2.5-T02、P2.6-T01 | 3 | PLANNED |
| [P4.3-T01](#p4.3-t01) | P2.1-T01 | 1 | PLANNED |
| [P4.3-T02](#p4.3-t02) | P2.1-T01 | 1 | PLANNED |
| [P4.4-T01](#p4.4-t01) | P2.6-T01 | 3 | PLANNED |
| [P4.4-T02](#p4.4-t02) | P2.6-T01 | 3 | PLANNED |
| [P4.5-T01](#p4.5-t01) | P2.4-T02、P2.6-T04 | 3 | PLANNED |
| [P4.5-T02](#p4.5-t02) | P2.4-T02、P2.6-T04 | 3 | PLANNED |
| [P4.6-T01](#p4.6-t01) | P2.4-T02、P5.1-T02 | 3 | PLANNED |
| [P4.6-T02](#p4.6-t02) | P2.4-T02、P5.1-T02 | 3 | PLANNED |
| [P5.1-T01](#p5.1-t01) | P2.1-T02、P2.2-T02 | 1 | PLANNED |
| [P5.1-T02](#p5.1-t02) | P2.1-T02、P2.2-T02、P5.1-T01 | 2 | PLANNED |
| [P5.2-T01](#p5.2-t01) | P5.1-T01、P5.1-T02 | 3 | PLANNED |
| [P5.2-T02](#p5.2-t02) | P5.1-T01、P5.1-T02 | 3 | PLANNED |
| [P5.3-T01](#p5.3-t01) | P2.4-T02、P5.1-T01、P5.1-T02 | 3 | PLANNED |
| [P5.3-T02](#p5.3-t02) | P2.4-T02、P5.1-T01、P5.1-T02 | 3 | PLANNED |
| [P5.4-T01](#p5.4-t01) | P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02 | 4 | PLANNED |
| [P5.4-T02](#p5.4-t02) | P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02 | 4 | PLANNED |
| [P6.1-T01](#p6.1-t01) | Architecture Ready 已有机制 | 0 | PRODUCT_GATED |
| [P6.1-T02](#p6.1-t02) | P6.1-T01 | 1 | PRODUCT_GATED |
| [P6.2-T01](#p6.2-t01) | P6.1-T01、P6.1-T02 | 2 | PRODUCT_GATED |
| [P6.3-T01](#p6.3-t01) | Architecture Ready 已有机制 | 0 | REUSE_HOST_SAMPLE_PRODUCT_OPEN |
| [P6.3-T02](#p6.3-t02) | P6.1-T01 | 1 | PRODUCT_GATED |
| [P6.4-T01](#p6.4-t01) | Architecture Ready 已有机制 | 0 | PLANNED |
| [P6.4-T02](#p6.4-t02) | P1.2-T02 | 3 | PLANNED |
| [P6.5-T01](#p6.5-t01) | Architecture Ready 已有机制 | 0 | PLANNED |
| [P6.6-T01](#p6.6-t01) | P1.1-T01 | 1 | PLANNED |
| [P7.1](#p7.1) | Architecture Ready 已有机制 | 0 | PRODUCT_GATED |
| [P7.2](#p7.2) | P7.1、P7.3 | 6 | PRODUCT_GATED |
| [P7.3](#p7.3) | P7.1、P1.1-T01、P1.1-T02、P1.1-T03、P1.2-T01、P1.2-T02、P1.3-T01、P1.3-T02、P1.4-T01、P1.4-T02、P2.1-T01、P2.1-T02、P2.2-T01、P2.2-T02、P2.3-T01、P2.3-T02、P2.4-T01、P2.4-T02、P2.5-T01、P2.5-T02、P2.6-T01、P2.6-T02、P2.6-T03、P2.6-T04、P2.7-T01、P3.1-T01、P3.1-T02、P3.2-T01、P3.2-T02、P3.3-T01、P3.3-T02、P3.4-T01、P3.4-T02、P3.5-T01、P3.5-T02、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.3-T01、P4.3-T02、P4.4-T01、P4.4-T02、P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.1-T01、P5.1-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P5.4-T01、P5.4-T02、P6.1-T01、P6.1-T02、P6.2-T01、P6.3-T01、P6.3-T02、P6.4-T01、P6.4-T02、P6.5-T01、P6.6-T01 | 5 | PRODUCT_GATED |
| [P7.4](#p7.4) | P7.2 | 7 | PRODUCT_GATED |


| 文件或契约 | 指定维护任务或角色 | 并行边界 |
|---|---|---|
| SimModule / sim_module_factory.cpp / HostPorts | P6.1-T01 | P1～P5 提交注入端口和 Host 最小装配需求，集中登记。 |
| CardCommandKind / 卡请求票 | P2.3-T02 | P2.5、P4、P5 提供操作种类、回执和结束条件；避免扩张通用协议。 |
| SessionRegistry | P2.1-T02 | 发现、Records、安全及 eSIM 使用冻结会话接口。 |
| ResourceBarrier / ResourceRadioRuntime | P2.2-T02 | P3.4 改自身 radio 路由，P4.6/P5.1 消费设备资格；由 Device 统一接线。 |
| AssignmentService / 写集 / AccountRoleProtocol | P3.2-T01 | Account、Role、Profile 依协议提交 patch；同一集成人合并共享文件。 |
| EfRecordsRuntime / LoadSession | P2.6-T01 | P2.5 提供 EF IO，P2.6 各叶子定义字段；P4 只消费类型化视图。 |
| 共同 Scenario / backend_capabilities.json / Oracle | P7.3 指定测试维护人 | 测试先证可双跑，批准差异引用对应 CD，维护人统一注册，冻结样本单独审查。 |
| 根 GN / source_set / cases/sources.gni | P6.2-T01 指定构建维护人 | 开发人追加独立测试源，维护人统一注册；根生产 GN 只在批准切换后变更。 |
| 兼容契约文件 | 架构与业务负责人 | 凭旧源码、现有证据和业务裁决提交变更请求。 |

## Legacy 到 Target 的追踪

SIM-021 的历史共用断言 `SIM021-ACCOUNT-RELOAD-FRESH-VIEWS` 通过 Legacy `RealSimPrimary.FreshAccountReloadKeepsViewsIndependent` 和 Target `AF2Reload.FreshAccountReloadKeepsViewsIndependent` 分别进入。两者共享断言源码。CLI Both 使用 `backend_capabilities.json` 注册的独立场景。

当前行号按定义重定位。历史 E 内容仅供检索，所列调用链若缺口必须在 T1 沿实际实现闭合。当前证据空白记录为待查。

### SIM-001 启动、装配与额外槽初始化

- 旧入口与源码位置。SimManager::OnInit/InitBaseManager/InitTelExtraModule；CoreService::Init。[CoreService::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L92) · [SimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L70) · [SimManager::InitBaseManager](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L140) · [SimManager::InitTelExtraModule](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L122) · [CoreManagerInner::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/core_manager_inner.cpp#L40)
- 行为。SOURCE_CONFIRMED（片段） · 现有 Core Init 先建 Hub，启动并发布 RIL，再按 Feature 建 EsimManager；随后调用 SimManager::OnInit 并将其发布给 CoreServiceSim，才启动 IMS、搜网与 CMI。RIL/搜网失败有显式 return false，SimManager::OnInit 返回未在此处检查。部分发布与降级需保留入口可观测性。。 [E02](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L987) · [E04](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L989) · [E61](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1046)
- Target。跨模块装配。历史台账为 `HOST_SLICE`，当前树可定位文件为 [infrastructure/assembly/sim_module_factory.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp)。
- 测试。[AF2Module.FactoryPublishesRealTopologyAndRunsC0 · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L1039)  已存历史标签 `AF2Module.FactoryPublishesRealTopologyAndRunsC0`。批次 1 未执行精确用例。
- 承接。P6.1-T01、P6.1-T02、P6.2-T01、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Full product Core and extra-slot publication。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-002 停止、反注册、任务排空与销毁

- 旧入口与源码位置。CoreService::OnStop；SimStateManager 析构；MultiSimController/Monitor 析构。[CoreService::OnStop](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L144) · [CoreServiceSim::WaitForAcceptedCallsDrained](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L65) · [SimManager::Stop](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1807) · [MultiSimMonitor::Shutdown](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L916) · [SimStateHandle::GetSimCardData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L640) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324)
- 行为。SOURCE_CONFIRMED（片段） · 现有 CoreService::OnStop 先撤服务运行态，再清 IMS、搜网、RIL，按 Feature 清 EXT；此函数体未调用 SimManager::Stop。Legacy SimManager 已有 BeginStop、分组件 Shutdown 和 FinishStop 路径，不能据此推定真实 SA 触发排空。Target 产品接线应验先关闭入口再排空已接纳调用，并明确共享 RIL 的宿主关闭。。 [E03](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L988) · [E07](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L992) · [E30](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1015)
- Target。横切生命周期。历史台账为 `HOST_SLICE`，当前树可定位文件为 [infrastructure/assembly/sim_module_factory.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp)。
- 测试。[AF2Reload.LaterAttemptAndStopPreventAnInFlightReadFromPublishing · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L5850)  已存历史标签 `AF2Reload.LaterAttemptAndStopPreventAnInFlightReadFromPublishing`。批次 1 未执行精确用例。
- 承接。P6.1-T01、P6.1-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Whole-module receipts and cross-instance device/Store obligations。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-003 公开入口权限、受限槽与隐私裁剪

- 旧入口与源码位置。CoreServiceSim；MultiSimsCapabilityMgr；GetSimAccountInfo(denied)。[CoreServiceStub::OnGetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L2003) · [CoreService::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L1175) · [CoreServiceSim::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L1656) · [CoreServiceSim::GetSimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L149) · [MultiSimController::GetSimAccountInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1220)
- 行为。SOURCE_CONFIRMED（片段） · 槽数查询先取默认配置值或 Manager 返回。仅原值等于 3 时检查调用方能力，未授权返回 2。Target ReadForCaller 每次取一次读源，调用方授权逐次投影。现有 Host 比较未覆盖真实 IPC caller 身份。。 [E59](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1044) · [E60](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1045) · [E21](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1006)
- Target。兼容职责。历史台账为 `HOST_SLICE`，当前树可定位文件为 [infrastructure/compatibility/api/legacy_account_entry.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/legacy_account_entry.cpp) · [infrastructure/compatibility/api/real_sim_count_query.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp)。
- 测试。[PrimaryEntry.ThirdSlotVisibilityFollowsCaller · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_entry_test.cpp#L6) · [TargetRealSimCount.ThirdSlotVisibilityFollowsCaller · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/compatibility/real_sim_count_test.cpp#L21) · [AF2Data.AuthorizationPrecedesMissingCardAndMissingBinding · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L4104) 共同 Scenario SIM-GET-REAL-COUNT-CALLER-VISIBILITY。 已存历史标签 `AF2Data.AuthorizationPrecedesMissingCardAndMissingBinding`。批次 1 未执行精确用例。
- 承接。P6.1-T01、P6.1-T02、P6.3-T01、P6.3-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Remaining public API authorization, slot and privacy paths。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-004 槽清单、最大/真实容量、配置合法性

- 旧入口与源码位置。SimManager::IsValidSlotId/GetMaxSimCount/GetRealSimCount。[CoreServiceSim::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L1656) · [SimManager::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1735) · [SimManager::IsValidSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1374) · [SimManager::GetMaxSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1720) · [SimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L70)
- 行为。SOURCE_CONFIRMED（片段） · Manager 缺失时用配置值，存在时沿 Manager/EXT 结果；仅值为 3 时受第三槽能力约束。0、2、非 3 厂商值按原值返回，不能将所有较大值钳制到 2。查询不改变槽配置。。 [E04](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L989) · [E68](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1053) · [E73](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1058)
- Target。T。历史台账为 `REFERENCE_HOST`，当前树可定位文件为 [infrastructure/assembly/slot_catalog.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/slot_catalog.cpp) · [infrastructure/compatibility/api/real_sim_count_query.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp)。
- 测试。[PrimaryEntry.ThirdSlotVisibilityFollowsCaller · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_entry_test.cpp#L6) · [TargetRealSimCount.ThirdSlotVisibilityFollowsCaller · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/compatibility/real_sim_count_test.cpp#L21) 共同 Scenario SIM-GET-REAL-COUNT-CALLER-VISIBILITY。 已存历史标签 `Configurations/G2aReadOnlyQuery`。批次 1 未执行精确用例。
- 承接。P6.1-T01、P6.1-T02、P6.3-T01、P6.6-T01、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Real count reference and full product capacity closure differ。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-005 有卡、公开状态、卡类型、Modem 初始化查询

- 旧入口与源码位置。SimManager::HasSimCard/GetSimState/GetCardType；SimStateHandle。[SimManager::GetSimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L208) · [SimManager::GetSimIccStatus](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L219) · [SimManager::GetCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L230) · [SimManager::HasSimCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L186) · [SimStateHandle::ProcessIccCardState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L404)
- 行为。SOURCE_CONFIRMED（片段） · Manager 先获得 Read lease；不能准入返回 LOCAL_PTR_NULL。HasSimCardInner 为假时 GetSimState 与 GetSimIccStatus 填 NOT_PRESENT/ICC_CARD_ABSENT 且返回成功，GetCardType 返回 NO_SIM_CARD。正常从槽内 StateManager 投影。。 [E05](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L990) · [E06](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L991) · [E69](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1054)
- 批次 2D。raw ABSENT 或 eSIM UNKNOWN 进入 Manager 的无卡投影。物理 UNKNOWN、公开 LOADED 与 Target LockState 分列；完整状态/类型回包续交 P2.1-T01。 [P2.1-T02](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- 批次 2F 第一段。Manager 有卡布尔成功时可能保留哨兵。物理 UNKNOWN 与 eSIM 同 raw UNKNOWN 查询分流、无卡和非法槽均按四入口拆开；配对产品实测仍 BLOCKED。 [P2.1-T01](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。
- Target。R；C 投影。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.1-T01、P2.1-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-006 卡状态响应、缺卡/Unknown、锁态转换与发布

- 旧入口与源码位置。SimStateHandle::GetSimCardData/ProcessIccCardState/HandleSimAbsent。[SimStateHandle::GetSimCardData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L640) · [SimStateHandle::ProcessIccCardState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L404) · [SimStateHandle::HandleSimAbsent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L453) · [IccFile::NotifyRegistrySimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file.cpp#L777)
- 行为。INFERRED · 拆分原始卡状态与已接受绑定事实；保留切换/指定 ICCID 过滤、Registry 重连重发。。 [E06](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L991) · [E07](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L992) · [E15](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1000)
- 批次 2D。真实状态以请求水位、SenseSwitch、指定 ICCID 过滤；软件 ABSENT 与 Radio unavailable 直达。旧 g1 由 Card 和 T 原 Session 校验隔离；重复 Registry 重发和 Target 输出待补。 [P2.1-T02](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- 批次 2F 第一段。raw、公开态、old ICC、Registry reason 更新分步。PIN→PUK 同为 LOCKED 仍按 raw 变化通知，个性化状态的日志表覆盖缺口待确认。 [P2.1-T01](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。
- Target。R→T 观察。历史台账为 `HOST_SLICE`，当前树可定位文件为 [card/runtime/card_observation_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/runtime/card_observation_runtime.cpp)。
- 测试。[AF2Discovery.ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L1481)  已存历史标签 `AF2Discovery.ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding`。批次 1 未执行精确用例。
- 承接。P2.1-T01、P2.1-T02、P2.7-T01、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Original card state and lock observation, invalidation and notifications。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-007 PIN1/PUK1、改 PIN、设置/查询锁

- 旧入口与源码位置。SimStateManager/Handle::UnlockPin/UnlockPuk/AlterPin/SetLockState/GetLockState。[SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199) · [SimStateManager::UnlockPuk](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L239) · [SimStateManager::AlterPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L279) · [SimStateManager::SetLockState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L317) · [SimStateManager::GetLockState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L369) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850)
- 行为。INFERRED · 拆分请求关联与卡协议执行；无需先有有效 simId；错误与剩余次数按旧响应输出。。 [E08](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L993) · [E09](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L994)
- 批次 2F 第一段。交给 P2.3 的证据。Legacy PIN/PUK 成功可先转公开 NOT_READY，原 ICC/Registry reason 暂留；Target Host 只按原 Session 转内部 NotReady。 [P2.1-T01](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。
- Target。应用短请求 + R。历史台账为 `HOST_SLICE`，当前树可定位文件为 [card/security/pin_requests.h](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/security/pin_requests.h)。
- 测试。[AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L3307) · [AF2UnlockPuk.WrongThenSuccessfulUsesOriginalApiContract · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L3334)  已存历史标签 `AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract; AF2UnlockPuk.WrongThenSuccessfulUsesOriginalApiContract`。批次 1 未执行精确用例。
- 承接。P2.3-T01、P2.3-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 PIN1/PUK1 sample and original ticket/resource contract verified on formal Target Host; remaining PIN2/PUK2, lock and authentication APIs stay in P2.3。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-008 PIN2/PUK2、改 PIN2

- 旧入口与源码位置。SimStateManager/Handle::UnlockPin2/UnlockPuk2/AlterPin2。[SimStateManager::UnlockPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L408) · [SimStateHandle::UnlockPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L262) · [SimStateManager::UnlockPuk2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L440) · [SimStateManager::AlterPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L473) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850) · [SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199)
- 行为。SOURCE_CONFIRMED（片段） · UnlockPin2 缺 Handle 返回 LOCAL_PTR_NULL；FFRT 锁下发请求并等 responseReady_，没完成返回 CORE_ERR_SIM_CARD_UPDATE_FAILED；明文错误映射 UNLOCK_INCORRECT 且外层成功，其他非成功变为 UNLOCK_FAIL/RIL_CMD_FAIL，携带 remain。PUK2 和 AlterPin2 仍需单独核对。。 [E08](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L993) · [E09](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L994)
- Target。应用短请求 + R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.3-T01、P2.3-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-009 网络个性化锁/解锁

- 旧入口与源码位置。SimStateManager/Handle::UnlockSimLock；PersoLockInfo。[SimStateManager::UnlockSimLock](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L525) · [SimStateHandle::UnlockSimLock](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L344) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850) · [SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199)
- 行为。SOURCE_CONFIRMED（片段） · 个性化解锁缺 Handle 先返回 LOCAL_PTR_NULL，等待超时返回 UPDATE_FAILED。回包先读 remain，再将密码错误填 UNLOCK_INCORRECT，非零其他错误填 UNLOCK_FAIL，否则 UNLOCK_OK；外层仅对 UNLOCK_FAIL 返回 RIL_CMD_FAIL。。 [E08](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L993) · [E09](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L994)
- Target。应用短请求 + R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.3-T01、P2.3-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-010 SIM/USIM/ISIM 认证

- 旧入口与源码位置。SimStateManager::SimAuthentication；Handle 选 AID。[SimStateManager::SimAuthentication](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L561) · [SimStateHandle::SimAuthentication](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L576)
- 行为。SOURCE_CONFIRMED（片段） · 缺 Handle 返回 SIM_AUTH_FAIL；否则以 FFRT 锁等待响应，等待退出后填 sw1、sw2、response，方法返回先前的 Handle 提交返回值。响应和提交返回都要做独立断言。AID 分支由 T1 逐种卡型验证。。 [E10](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L995)
- Target。应用短请求 + R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.3-T01、P2.3-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-011 普通 SIM IO 与状态字

- 旧入口与源码位置。SimStateManager::GetSimIO；SimStateHandle；TelRilSim。[SimStateManager::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L607) · [SimStateHandle::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L1172) · [TelRilSim::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_sim.cpp#L320) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47)
- 行为。SOURCE_CONFIRMED（片段） · Manager 缺 Handle 返回 SIM_AUTH_FAIL，正常包装记录 Handle 提交返回并等待，随后填 sw1、sw2 和响应载荷。等待超时仅退出等待循环，现有外层返回的是提交值，需分开核对载荷默认与迟到结果和其他 IPC 校验。。 [E11](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L996) · [E62](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1047)
- Target。应用短请求 + R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.3-T01、P2.3-T02、P2.5-T01、P2.5-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-012 卡类型/应用选择、GSM/USIM/RUIM/CSIM/ISIM 路径

- 旧入口与源码位置。SimFileManager::InitSimFile/InitIccFileController/ChangeSimFileByCardType。[SimFileManager::InitSimFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L113) · [SimFileManager::InitIccFileController](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L154) · [SimFileManager::ChangeSimFileByCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L927) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L338) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L358)
- 行为。INFERRED · 保留各卡型生产实现与默认路径；增卡形态仅扩展选择/能力适配，不复制账户规则。。 [E12](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L997) · [E17](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1002)
- 批次 2D。卡型变化和 raw 状态变化各有出口；Target 同槽可存多个应用 Session，已绑定来源不被另一应用的失效撤销。其余卡型业务留 P2.4-T01/P2.5。 [P2.1-T02](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- 批次 2F 第一段。CardTypeEscape 先更新外部类型，FileManager 独立订阅并按类型选实际对象。SIM/USIM 共用文件、分开控制器，RUIM/ISIM 与默认路由分列。 [P2.1-T01](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.1-T01、P2.1-T02、P2.5-T01、P2.5-T02、P2.7-T01、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-013 EF 请求集合、首次加载、锁定加载与完成

- 旧入口与源码位置。SimFile/IsimFile/RuimFile；IccFileController。[SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391) · [SimFile::ProcessIccReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L283) · [SimFile::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L176) · [TelRilSim::GetSimIOResponse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_sim.cpp#L78) · [SimFile::OnAllFilesFetched](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L259) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L338) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L358)
- 行为。SOURCE_CONFIRMED（片段） · READY 在重载路径清旧卡数据和运营商缓存。I/O 回包串号在 RIL 侧赋值，经 FileController 传到 Records；正串号不大于界线且落在代码定义的差值区间时，在业务分发前丢弃，保留无正串号和回绕路径。Target 复用 Session/LoadToken 和完成收据，需验证原生桥。。 [E13](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L998) · [E14](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L999) · [E17](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1002)
- Target。R。历史台账为 `HOST_SLICE`，当前树可定位文件为 [card/records/load_session.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/records/load_session.cpp)。
- 测试。[RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L57) · [AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L1543)  已存历史标签 `AF2EfRecords.*; AF2Iccid.* formal module entry points`。批次 1 未执行精确用例。
- 承接。P2.5-T01、P2.5-T02、P2.6-T01、P2.6-T02、P2.7-T01、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 ICCID/GID1 LoadSession, request, Records and device evidence verified; remaining EF/card-type breadth stays in P2.5-P2.7。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-014 字符/号码/PLMN/TLV/ASN.1 解码与校验

- 旧入口与源码位置。SimFileParse、SimCharDecode、SimNumberDecode、SIMUtils、TagService、ASN.1。[SIMUtils::Cphs7bitDecodeChar](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L212) · [SIMUtils::Cphs7bitConvertToString](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) · [SimFile::ProcessGetSpnCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1591) · [SimFile::ProcessGetSpnShortCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1610) · [SimFileParse::ParseSpn](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_parse.cpp#L30) · [EsimFile::ProcessAuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L3036) · [EsimFile::ProcessLoadBoundProfilePackage](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2114)
- 行为。SOURCE_CONFIRMED（片段） · CPHS 七位解码遇首个 FF 停止，现有用例覆盖首字节填充、转义和未配对半字节。Card Records 消费同一算法。共享 ASN.1 的本次差异为错误分支诊断值，不能从日志值派生业务返回。。 [E18](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1003) · [E47](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1032) · [E48](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1033)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。[SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L103)  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.4-T01、P2.4-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-015 Refresh、同卡重载、清缓存和失效

- 旧入口与源码位置。SimFile::ProcessIccRefresh；SimFileManager::HandleIccRefresh；IccFile。[SimFileManager::HandleIccRefresh](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L809) · [SimFile::ProcessIccRefresh](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L212) · [SimFile::ProcessIccReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L283) · [SimFile::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L176) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60)
- 行为。SOURCE_CONFIRMED（片段） · SimFile 的 Refresh 对列举的 MBDN、CPHS 邮箱/CSP 和 MSISDN 更新加载计数，FDN、CFIS/CFF 分支无整轮 Reload。默认分支执行 ClearData→DeleteOperatorCache→LoadSimFiles。上游串号挡板和 Target 分字段 LoadScope 要联验。。 [E12](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L997) · [E16](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1001)
- Target。R。历史台账为 `HOST_SLICE`，当前树可定位文件为 [card/records/load_session.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/records/load_session.cpp)。
- 测试。[AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L1543)  已存历史标签 `AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight`。批次 1 未执行精确用例。
- 承接。P2.6-T01、P2.7-T01、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Field-scoped Refresh and same-card/neighbour isolation verified; remaining file/card matrices stay in P2.6-P2.7。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-016 ICCID/IMSI/GID/本机号码/IST 等读视图

- 旧入口与源码位置。SimManager→SimFileManager→IccFile/具体 File。[SimFile::ProcessObtainIMSIDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1044) · [SimFile::ProcessReloadImsi](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1031) · [SimManager::GetSimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L208) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391)
- 行为。SOURCE_CONFIRMED（片段） · Legacy RIL IMSI 读取空结果进入延迟重取，有效值更新相关记录、国家码和通知路径。Target EF IMSI 样板不能替代 RIL 重取和产品输出。。 [E05](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L990) · [E12](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L997) · [E13](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L998)
- Target。R；T 消费观察。历史台账为 `HOST_SLICE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。[AF2Imsi.ImsiRecordsValueContract · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/card/imsi_records_test.cpp#L64)  已存历史标签 `AF2Iccid.*; AF2Imsi.ImsiRecordsValueContract`。批次 1 未执行精确用例。
- 承接。P2.5-T01、P2.5-T02、P2.6-T02、P2.7-T01、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Formal ICCID and IMSI records paths verified; other read views and product decode/notification breadth stay in P2.5-P2.7。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-017 语音信箱配置、标识、号码与未读计数

- 旧入口与源码位置。IccFile/SimFile、VoiceMailConstants；SimManager 入口。[SimFileVoiceMail::GetVoiceMailNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L43) · [SimFileVoiceMail::UpdateVoiceMail](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L67) · [SimFileVoiceMail::GetCphsMailBox](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L253) · [SimFileVoiceMail::SetVoiceMailCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L120) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391)
- 行为。SOURCE_CONFIRMED（片段） · 2026-12-02 Legacy 将邮箱及计数转入 SimFileVoiceMail，仍由 SimFile 委托，底层 EF 与缓存沿原链路。区分 MBDN、CPHS 邮箱、MWI 与 CPHS MWI。分段写响应仍需逐项取证。。 [E12](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L997) · [E13](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L998)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.5-T01、P2.5-T02、P2.6-T03、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-018 卡内呼叫转移标志与号码

- 旧入口与源码位置。SimManager::SetVoiceCallForwarding；IccFile/SimFile/Ruim/Isim。[SimManager::SetVoiceCallForwarding](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1149) · [SimFile::SetVoiceCallForwarding](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1919) · [SimFileVoiceMail::SetVoiceCallForwarding](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L156) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391)
- 行为。SOURCE_CONFIRMED（片段） · Legacy SimFile 委托 SimFileVoiceMail 处理 CFIS/CFF，迁移只承接卡内状态和号码；网络补充业务保留原模块。需要逐分支锁定失败及部分写效果。。 [E12](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L997) · [E13](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L998)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.5-T01、P2.5-T02、P2.6-T03、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-019 SPN/EONS/国家/运营商名称及显示规则

- 旧入口与源码位置。IccFile、PlmnFile、MccPool；SimManager::GetSimEons/ObtainSpnCondition。[SimFile::ProcessGetSpnCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1591) · [SimFile::ProcessGetSpnShortCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1610) · [SIMUtils::Cphs7bitConvertToString](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) · [SimManager::GetSimEons](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L915) · [SimManager::ObtainSpnCondition](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1166) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFileParse::ParseSpn](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_parse.cpp#L30)
- 行为。SOURCE_CONFIRMED（片段） · 短/长 CPHS 名称走当前 CPHS 解码，首 FF 终止。解码用例未验证 EONS 与搜网最终显示顺序。。 [E12](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L997) · [E18](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1003)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。[SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L103)  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.5-T01、P2.5-T02、P2.6-T04、P4.5-T01、P4.5-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-020 发现卡身份、账户建立及初始化后续

- 旧入口与源码位置。MultiSimController::InitIccId/InsertData/InitData/InitActive；Monitor::InitData。[MultiSimController::InitIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L425) · [MultiSimController::InsertData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L526) · [MultiSimController::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L235) · [MultiSimController::InitActive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L282) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::UpdateDataByIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L474)
- 行为。INFERRED · 身份匹配入 T；初始化中的 force 激活与主卡后续分别委托原用例；建行角色字段由 A 提供，不把全部 InitData 搬入 T。ID 分配保持。 [逐键写点与退出](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。APPROVED_CONTRACT · CD-04。 [E19](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1004) · [E30](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1015) · [E55](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1040) · [E83](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1068) · [E84](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1069)
- 批次 2C。原发现写按 epoch/admission 认领。原资格有效才更新 Current/Binding，已失效成功证据只结历史责任。AF2Discovery 实测正反向 Binding；同 ICCID 新代次缺口待复现。 [P1.1-T03](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。
- Target。T账户/激活主编排；A初始角色/主卡；R执行。历史台账为 `HOST_SLICE`，当前树可定位文件为 [account/topology_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_service.cpp)。
- 测试。[AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L1976)  已存历史标签 `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding`。批次 1 未执行精确用例。
- 承接。P1.1-T03、P1.2-T01、P1.2-T02、P7.2、P7.3、P7.4。对应写权 WU-01、WU-02、WU-03、WU-04、WU-05。待核实 Product observation and original activation follow-up。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-021 当前/历史账户缓存、列表、缺卡失效

- 旧入口与源码位置。MultiSimController::GetListFromDataBase/GetAllListFromDataBase/SortCache/ForgetAllData。[MultiSimController::GetListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L742) · [MultiSimController::GetAllListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L768) · [MultiSimController::SortCache](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L795) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L136) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L151) · [MultiSimController::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L235) · [MultiSimController::GetSimAccountInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1220) · [MultiSimMonitor::RefreshData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L388)
- 行为。SOURCE_CONFIRMED（片段） · Current 按有效槽从 Provider 独立读取，Historical 全读且 Legacy SortAllCache 按行数、simId-1 排列。GET_ALL 读取缓存、无 active 筛选，独占锁下重建 DTO、按 denied 清号码/ICCID；Core 第三槽过滤、Stub 业务非零到 Proxy IPC 错误的映射需独立验收。失败读保留旧缓存，成功空图像清空。CD-04 仅批准纠正 Historical 稀疏丢行。 APPROVED_CONTRACT · CD-04。 [E19](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1004) · [E21](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1006) · [E31](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1016)
- 批次 2A。源码和固定输入 Host 测试的对应关系、返回矩阵及待证分支见[取证记录](SIM_Multisim_Migration_Change_Report.md#batch-2a-p1-1-t01)。原分析测试记录仍使用各自的执行 SHA。
- 批次 2C。发现 pending 在 Reload 屏蔽成员变化及角色交付机会，已知待决的槽位/active/标签按列保护；Reload 不能为原发现票提供归因。待联合试验。 [P1.1-T03](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。
- 批次 2D。跨任务证据。ABSENT 复位 loaded 后 Monitor 另行清卡文件、按槽 ForgetAllData 后重读两视图；Target 源撤销只撤 Binding，历史仍可读。不改 P1.1 归属。 [P2.1-T02](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- Target。T。历史台账为 `HOST_SLICE`，当前树可定位文件为 [account/account_registry.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/account_registry.cpp) · [account/topology_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_service.cpp)。
- 测试。[RealSimPrimary.SparseAccountReloadPreservesLegacyObservation · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L619) · [AF2Reload.SparseAccountReloadKeepsPersistedIdentity · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L5603) · [AF2Reload.LiveAccountsAndRolesSurviveStaleReload · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L5673) 共同 Scenario SIM021-ACCOUNT-RELOAD-FRESH-VIEWS。 已存历史标签 `AF2Reload.LiveAccountsAndRolesSurviveStaleReload; SIM021-ACCOUNT-RELOAD-FRESH-VIEWS`。批次 1 未执行精确用例。
- 承接。P1.1-T01、P1.1-T03、P1.2-T01、P1.2-T02、P7.2、P7.3、P7.4。对应写权 WU-01。待核实 Provider causal coverage, product list compatibility and observed historical loss for sparse IDs in Legacy SortAllCache。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-022 simId↔slot 查询与目标解析

- 旧入口与源码位置。MultiSimController::GetSlotId/GetSimId/GetTargetSimId。[CoreServiceStub::OnGetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L820) · [CoreServiceSim::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L347) · [SimManager::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L691) · [MultiSimController::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L897) · [MultiSimController::GetSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L915) · [MultiSimController::GetTargetSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1270) · [MultiSimController::GetSimAccountInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1220)
- 行为。SOURCE_CONFIRMED（片段） · GetSlotId 在 EXT 回退时从 Current 缓存按顺序取首个 active 且 ID 匹配的 slotIndex。公开 GetSimId 的 Manager 回退调用 GetSimAccountInfo(slotId,false,...)；Controller 独立同名方法传 true，已加载 inactive 仍取 ID。私有 GetTargetSimId 先置 out=0，再照无符号槽边界检验，只读缓存 ID；纯占位的 simId 无确定值。 APPROVED_CONTRACT · CD-04。 [E20](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1005) · [E21](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1006)
- 批次 2A。源码和固定输入 Host 测试的对应关系、返回矩阵及待证分支见[取证记录](SIM_Multisim_Migration_Change_Report.md#batch-2a-p1-1-t01)。原分析测试记录仍使用各自的执行 SHA。
- Target。T。历史台账为 `HOST_SLICE`，当前树可定位文件为 [account/binding_index.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/binding_index.cpp)。
- 测试。[RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L626) · [AF2Reload.SparseAccountsRebindToTheObservedApplications · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L5608) · [AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L1976)  已存历史标签 `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding`。批次 1 未执行精确用例。
- 承接。P1.1-T01、P1.2-T01、P1.2-T02、P6.3-T02、P6.6-T01、P7.2、P7.3、P7.4。对应写权 WU-01。待核实 All original lookup/ambiguity semantics。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-023 显示名称、MSISDN 写卡与号码资料同步

- 旧入口与源码位置。MultiSimController::SetShowName/SetShowNumber/SetShowNumberToDB/GetShowNumber；SimFile::UpdateMsisdnNumber。[MultiSimController::GetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1731) · [MultiSimController::SetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1768) · [MultiSimController::SetShowNumberToDB](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1785) · [MultiSimController::SetShowName](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1836) · [MultiSimController::GetSimTelephoneNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1872) · [SimFile::UpdateMsisdnNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L149) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97)
- 行为。SOURCE_CONFIRMED（片段） · 旧读取先取卡号，若与缓存不同则异步 DB 回写；无卡号时用账户缓存，仍空走 IMS 电话号回退。设置号码先写卡再写库，失败后保留已有部分效果。SetShowName/SetShowNumberToDB 先更新 Provider 和槽缓存，随后按 curSimId-1 查历史缓存，可能再返回 ARRAY_OUT_OF_BOUNDS。需独立刻画写入后错误与 CD-04 适用范围；CD-03 批准 Target 原目标固定。。APPROVED_CONTRACT · CD-03。 [E22](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1007) · [E55](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1040) · [E78](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1063) · [E80](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1065)
- 批次 2B。名称按 simId 单列写。写后 Current 变而 Historical 下标越界可回 ARRAY_OUT_OF_BOUNDS，无 Manager 通知；实际公开回包及产品可达性待证。号码同型但边界码不同，P1.4 接续。 [P1.1-T02 取证](SIM_Multisim_Migration_Change_Report.md#batch-2b-p1-1-t02)。
- Target。T 资料及号码用例；R 写卡。历史台账为 `HOST_SLICE`，当前树可定位文件为 [account/number/set_show_number_use_case.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/number/set_show_number_use_case.cpp) · [account/topology_metadata.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_metadata.cpp)。
- 测试。[RealSimPrimary.AccountMetadataUsesLegacyPredicatesAndFieldCaches · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L340) · [AF2AccountMetadata.LegacyFieldContract · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L4608) 共同 Scenario SIM023-LEGACY-ACCOUNT-METADATA-DUAL。 已存历史标签 `SIM023-LEGACY-ACCOUNT-METADATA-DUAL; SIM023-LEGACY-SHOW-NUMBER-AFTER-CARD-FAILURE`。批次 1 未执行精确用例。
- 承接。P1.1-T02、P1.3-T01、P1.3-T02、P1.4-T01、P1.4-T02、P7.2、P7.3、P7.4。对应写权 WU-05。待核实 Product number card bridge, original storage and callers。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-024 卡激活/停用、卫星激活与进度

- 旧入口与源码位置。MultiSimController::SetActiveSim/SetActiveSimSatellite/SetActiveCommonSim。[MultiSimController::SetActiveSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1037) · [MultiSimController::SetActiveSimSatellite](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1056) · [MultiSimController::SetActiveCommonSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L991) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32)
- 行为。INFERRED · 拆分资格(T/A)、步骤(T用例)、设备(R)、已接受账户状态(T)；保留参数/缓存/通知既有时序。 [逐键写点与退出](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。 [E23](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1008) · [E28](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1013)
- Target。T 激活主编排及事实；A 准入。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P3.1-T01、P3.1-T02、P3.4-T01、P3.4-T02、P7.2、P7.3、P7.4。对应写权 WU-02、WU-04、WU-07。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-025 默认 Voice 选择、simId 与回退

- 旧入口与源码位置。MultiSimController::Get/SetDefaultVoiceSlotId/GetDefaultVoiceSimId。[MultiSimController::GetTargetDefaultSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1393) · [MultiSimController::SetDefaultVoiceSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1291) · [SimRdbHelper::SetDefaultVoiceCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L290) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97)
- 行为。SOURCE_CONFIRMED（片段） · 旧 setter 先按移除/有效/激活条件解析目标，随后检查 helper、写 Provider、更新缓存；后置空缓存仍可能返回 NO_SIM_CARD。simId 不变抑制广播，广播不成功时已有存储和缓存效果。。 [E24](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1009) · [E55](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1040)
- Target。A。历史台账为 `HOST_SLICE`，当前树可定位文件为 [role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)。
- 测试。[RealSimPrimary.DefaultVoiceProviderAndNotificationContract · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L330) · [AF2VoiceSms.DefaultVoiceProviderAndNotificationContract · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L4383) 共同 Scenario SIM025-LEGACY-DEFAULT-VOICE-DUAL。 已存历史标签 `SIM025-LEGACY-DEFAULT-VOICE-DUAL`。批次 1 未执行精确用例。
- 承接。P3.2-T01、P3.2-T02、P3.5-T01、P3.5-T02、P7.2、P7.3、P7.4。对应写权 WU-03。待核实 Product Provider, initialization and legacy notification closure。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-026 默认 SMS 选择、simId 与回退

- 旧入口与源码位置。MultiSimController::Get/SetDefaultSmsSlotId/GetDefaultSmsSimId。[MultiSimController::GetTargetDefaultSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1393) · [MultiSimController::SetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1350) · [MultiSimController::GetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1334) · [SimRdbHelper::SetDefaultMessageCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L310) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97)
- 行为。SOURCE_CONFIRMED（片段） · SMS setter 依次验证目标、Provider 更新、缓存和通知，不变目标不发通知。查询先找已激活的 MAIN_CARD，否则回退第一个 active slot；广播失败在已写入后返回 PUBLISH_BROADCAST_FAIL。。 [E25](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1010) · [E55](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1040)
- Target。A。历史台账为 `HOST_SLICE`，当前树可定位文件为 [role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)。
- 测试。[RealSimPrimary.DefaultSmsProviderAndNotificationContract · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L335) · [AF2VoiceSms.DefaultSmsProviderAndNotificationContract · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L4388) 共同 Scenario SIM026-LEGACY-DEFAULT-SMS-DUAL。 已存历史标签 `SIM026-LEGACY-DEFAULT-SMS-DUAL`。批次 1 未执行精确用例。
- 承接。P3.2-T01、P3.2-T02、P3.5-T01、P3.5-T02、P7.2、P7.3、P7.4。对应写权 WU-03。待核实 Product Provider, initialization and legacy notification closure。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-027 默认 Data、参数缓存与广播

- 旧入口与源码位置。MultiSimController::SetDefaultCellularDataSlotId/SaveDefaultCellularDataSlotIdInfo。[MultiSimController::SetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1417) · [MultiSimController::GetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1412) · [MultiSimController::SaveDefaultCellularDataSlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1712)
- 行为。SOURCE_CONFIRMED（片段） · Controller 入口调用 SaveDefaultCellularDataSlotIdInfo 后写行为事件，外层显式成功；查询读 lastCellularDataSlotId_。Core 的前置权限与状态检查以及参数更新/通知的不同解耦分支需逐场景核对。。 [E26](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1011)
- Target。A。历史台账为 `HOST_SLICE`，当前树可定位文件为 [role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)。
- 测试。[RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L187) · [AF2Data.LiveDualSimSetDefaultDataThroughLegacyEntry · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L4011) 共同 Scenario SIM027-LEGACY-DATA-INDEPENDENT-DUAL-PRIMARY0。 已存历史标签 `SIM027-LEGACY-DATA-INDEPENDENT-DUAL-PRIMARY0`。批次 1 未执行精确用例。
- 承接。P3.2-T01、P3.2-T02、P3.5-T01、P3.5-T02、P7.2、P7.3、P7.4。对应写权 WU-03、WU-04。待核实 Original shared parameter producers and cutover。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-028 主卡意图、策略、保存/回滚与重试

- 旧入口与源码位置。MultiSimController::SetPrimarySlotId/SavePrimarySlotIdInfo/CheckIfNeedSwitchMainSlotId。[MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [MultiSimController::SavePrimarySlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1705) · [MultiSimController::CheckIfNeedSwitchMainSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1118) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251)
- 行为。INFERRED · 拆分策略、持久投影与执行；保留主卡成功/保存路径的默认 Data 联动与 EXT 分支。 [逐键写点与退出](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。 [E27](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1012) · [E29](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1014)
- Target。A 决策及主编排。历史台账为 `HOST_SLICE`，当前树可定位文件为 [role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)。
- 测试。[RealSimPrimary.C0CoreToRealManagerAndController · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/primary_test.cpp#L5) · [TargetPrimary.C0AssignmentServiceAlreadyPrimary · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_assignment_service_test.cpp#L196) 共同 Scenario SIM028-LEGACY-C0-DUAL-PRIMARY0。 已存历史标签 `SIM028-LEGACY-C0-DUAL-PRIMARY0`。批次 1 未执行精确用例。
- 承接。P3.2-T01、P3.2-T02、P3.3-T01、P3.3-T02、P7.2、P7.3、P7.4。对应写权 WU-03、WU-04、WU-07。待核实 Formal B/C1 graph, true member route and product modem。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-029 RadioProtocol/Modem 观察、三阶段切换

- 旧入口与源码位置。RadioProtocolController::Get/SetRadioProtocol/Process*Communication。[RadioProtocolController::SetRadioProtocol](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L104) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47)
- 行为。INFERRED · 拆分期望分配与设备观察；保留已有 session 检查，绝不由角色设置推断驻网或数据成功。。 [E28](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1013) · [E29](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1014) · [E62](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1047)
- Target。A 主编排；R 执行。历史台账为 `HOST_COMPONENT`，当前树可定位文件为 [device/resource/resource_radio_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/device/resource/resource_radio_runtime.cpp)。
- 测试。[TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/b_async_primary_test.cpp#L1087)  已存历史标签 `TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound`。批次 1 未执行精确用例。
- 承接。P2.2-T01、P2.2-T02、P3.2-T01、P3.2-T02、P3.3-T01、P3.3-T02、P3.4-T01、P3.4-T02、P7.2、P7.3、P7.4。对应写权 WU-04、WU-07。待核实 Formal B/C1 graph, original member and transport evidence。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-030 DSDS、M0/M2 互换、特殊槽路由

- 旧入口与源码位置。MultiSimController/MultiSimHelper；SimManager::SetDsdsMode/SwapM0M2SimCards。[SimManager::SetDsdsMode](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L637) · [SimManager::SwapM0M2SimCards](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1742) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608)
- 行为。INFERRED · 保留产品 EXT/VSIM 门禁；特殊槽含义只在边界解释，不固化为通用硬件模型。。 [E28](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1013) · [E77](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1062)
- Target。T/A 各自事实用例。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P3.2-T01、P3.2-T02、P3.3-T01、P3.3-T02、P3.4-T01、P3.4-T02、P7.2、P7.3、P7.4。对应写权 WU-04、WU-07。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-031 SIM 标签、Profile/在位展示资料及映射开始的状态处理

- 旧入口与源码位置。MultiSimController::SetSimLabelIndex/InsertEsimData/UpdateSimPresent/IsEsim；SimManager/StateManager::NotifySimSlotsMapping。[MultiSimController::SetSimLabelIndex](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L598) · [MultiSimController::InsertEsimData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L550) · [MultiSimController::UpdateSimPresent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L2191) · [MultiSimController::IsEsim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L2181) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608) · [MultiSimController::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L235) · [MultiSimController::GetSimAccountInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1220) · [SimStateManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L632) · [SimStateHandle::SetIccCardState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L1206)
- 行为。INFERRED · 拆为 SIM-031.a～c（5.1.1）；映射开始需人工缺失处理及旧清理条件，不能当成已完成重映射或物理拔卡证明。 [逐键写点与退出](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。APPROVED_CONTRACT · CD-01。 [E19](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1004) · [E21](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1006) · [E77](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1062) · [E81](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1066) · [E82](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1067)
- 批次 2B。仅标签 Store 交界已核。ICCID 单列 Update 的旧接受条件为 0，按 ICCID 更新两视图；旧未知 ICCID 可成功，Target CD-01 拒绝。探测/在位可写标签，映射及卡态行为仍待证。 [P1.1-T02 取证](SIM_Multisim_Migration_Change_Report.md#batch-2b-p1-1-t02)。
- 批次 2D。映射开始先置每槽标志并派生软件 ABSENT；后续清理按原槽、参数与卡型门控，失败无跨层回滚。旧状态回复未被软件路径推进水位，联合用例待实测。 [P2.1-T02](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- 批次 2F 第一段。eSIM 有卡查询、Handle 自用 eSIM 判断及资料/映射各属不同路径。真实软件映射、晚回及清理继续由 P2.1-T02 持有。 [P2.1-T01](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。
- Target。T 资料/标志与主编排；R 状态；C 输出。历史台账为 `HOST_SLICE`，当前树可定位文件为 [account/topology_metadata.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_metadata.cpp)。
- 测试。[AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L4666)  已存历史标签 `AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding`。批次 1 未执行精确用例。
- 承接。P1.1-T02、P1.2-T01、P1.2-T02、P1.3-T01、P1.3-T02、P2.1-T01、P2.1-T02、P7.2、P7.3、P7.4。对应写权 WU-02、WU-05、WU-06。待核实 eSIM presence/display and remapping state。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-032 卡状态/Records/账户等内部订阅和注销

- 旧入口与源码位置。SimManager::RegisterCoreNotify；File/Handle/Monitor Observer。[SimManager::RegisterCoreNotify](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1306) · [SimStateHandle::ProcessIccCardState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L404) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [CoreManagerInner::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/core_manager_inner.cpp#L40)
- 行为。INFERRED · 保留 RadioEvent 编号、订阅条件和既有首帧；领域事件另行建目录，不替换旧机制。。 [E06](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L991) · [E12](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L997) · [E30](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1015) · [E61](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1046)
- 批次 2D。跨任务证据。Card Observer/Registry、Monitor 账户回调与文件 LOADED 各有节点与重发门；真实兼容接线归 P6.3-T02/P6.4-T01。 [P2.1-T02](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- 批次 2F 第一段。跨任务证据。Registry 元组、状态/类型 Observer 与 sticky CommonEvent 分列；同态锁因和重连重发仍需逐次计数。 [P2.1-T01](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。
- Target。R/T/A及发起用例各自消费。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P6.3-T02、P6.4-T01、P7.2、P7.3、P7.4。对应写权 WU-06、WU-09。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-033 账户回调、token、死亡清理与 Registry 更新

- 旧入口与源码位置。MultiSimMonitor::Register/UnregisterSimAccountCallback/NotifySimAccountChanged；DeathRecipient。[MultiSimMonitor::RegisterSimAccountCallback](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L725) · [MultiSimMonitor::UnregisterSimAccountCallback](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L764) · [MultiSimMonitor::NotifySimAccountChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L800)
- 行为。SOURCE_CONFIRMED（片段） · 注册空指针报 ARGUMENT_NULL；按 Binder 对象去重，重复注册成功。分配 DeathRecipient 失败提前返回，AddDeathRecipient 失败仅记日志然后仍登记。反注册缺项返回 TELEPHONY_ERROR，通知先取副本并逐个回调，再 UpdateIccAccount；后续另查死亡入口实际清理。。 [E32](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1017)
- Target。C。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P6.4-T01、P7.2、P7.3、P7.4。对应写权 WU-09。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-034 DataShare/CES/Registry 就绪、服务重连与重查

- 旧入口与源码位置。MultiSimMonitor::InitListener/SubscribeDataShareReady/OnDataShareReady；SimStateTracker。[MultiSimMonitor::InitListener](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L483) · [MultiSimMonitor::SubscribeDataShareReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L548) · [MultiSimMonitor::OnDataShareReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L573) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [SimStateTracker::ProcessSimRecordLoad](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_tracker.cpp#L53) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L53) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L63)
- 行为。INFERRED · 拆分服务可用性与业务事实；重试读取不等同卡重新插入。。 [E30](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1015) · [E37](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1022) · [E56](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1041)
- Target。横切恢复。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P6.1-T01、P6.1-T02、P6.4-T02、P7.2、P7.3、P7.4。对应写权 WU-01、WU-09。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-035 用户切换、OpKey/配置重载

- 旧入口与源码位置。MultiSimMonitor::OnUserSwitched/UpdateAllSimData；Tracker。[MultiSimMonitor::OnDataShareReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L573) · [MultiSimMonitor::OnUserSwitched](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L645) · [MultiSimMonitor::UpdateAllSimData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L635) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L53) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L63) · [SimStateTracker::ProcessSimRecordLoad](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_tracker.cpp#L53)
- 行为。SOURCE_CONFIRMED（片段） · Monitor 的 ready / 切用户受理分支改以 -1 判无效用户，后续 UpdateAllSimData 仍保留自己的条件及记录。SIM 和 OPKEY 创建 URI 固定指定 user=100，业务 URI 与创建 URI 区分。外部系统用户及 Provider 重连尚待产品实测。。 [E33](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1018) · [E37](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1022)
- Target。T 用户分区；R 配置。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P6.4-T02、P7.2、P7.3、P7.4。对应写权 WU-01、WU-09。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-036 SIM 短信存储增删改读

- 旧入口与源码位置。SimSmsManager/SimSmsController。[SimSmsManager::AddSmsToIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L65) · [SimSmsManager::UpdateSmsIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L77) · [SimSmsManager::DelSmsIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L89) · [SimSmsManager::ObtainAllSmsOfIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L101) · [SimSmsController::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_controller.cpp#L30) · [SimSmsController::AddSmsToIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_controller.cpp#L197)
- 行为。SOURCE_CONFIRMED（片段） · Manager 对增/改/删在无 Controller 时返回 LOCAL_PTR_NULL，对读返回空列表；有 Controller 按原方法委托。测试需区分空卡和无 Controller 对外能否观察到差异。索引、卡型与状态写回由 Controller 逐支路补证。。 [E40](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1025)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.2-T01、P4.2-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-037 ADN/FDN 电话簿 CRUD 和安全前提

- 旧入口与源码位置。IccDiallingNumbersManager/Cache/Handler。[IccDiallingNumbersManager::QueryIccDiallingNumbers](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_dialling_numbers_manager.cpp#L301)
- 行为。INFERRED · 保留类型、PIN2/FDN、索引、超时及更新语义；不接管联系人数据库。。 [E41](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1026)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.1-T01、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-038 USIM PBR/ANR/IAP 多文件电话簿合并

- 旧入口与源码位置。UsimDiallingNumbersService。[UsimDiallingNumbersService::StartLoadByPbrFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/usim_dialling_numbers_service.cpp#L130)
- 行为。INFERRED · 保留多阶段关联与合并顺序；新加载代次同时覆盖辅助请求。。 [E42](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1027)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.1-T02、P7.2、P7.3、P7.4。对应写权 WU-06。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-039 STK Envelope/Terminal Response/Call Setup

- 旧入口与源码位置。StkManager/StkController。[StkManager::SendEnvelopeCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L52) · [StkManager::SendTerminalResponseCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L63) · [StkManager::SendCallSetupRequestResult](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L84)
- 行为。SOURCE_CONFIRMED（片段） · 三条 Manager 命令缺 Controller 均返回 LOCAL_PTR_NULL。Terminal Response 用户确认前缀通过可选 EXT 回调，之后直接返回 SUCCESS；其余进入原 Controller。保留 EXT 空、返回 false 和真实转发场景。。 [E43](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1028)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.3-T01、P4.3-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-040 STK 主动命令、会话结束、卡变化事件

- 旧入口与源码位置。StkController::ProcessEvent/OnSendRilSessionEnd/OnIccStateChanged。[StkController::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L276) · [StkController::OnSendRilSessionEnd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L373) · [StkController::OnIccStateChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L344)
- 行为。INFERRED · 转为专用输出适配；保留 action、权限、卡状态载荷和首帧/重复语义。。 [E44](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1029)
- Target。R；C 输出。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.3-T01、P4.3-T02、P6.4-T01、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-041 运营商配置读取/更新/缓存及 IMS 能力输入

- 旧入口与源码位置。SimAccountManager；OperatorConfigCache。[SimAccountManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_account_manager.cpp#L42) · [OperatorConfigCache::LoadOperatorConfig](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L199) · [OperatorConfigCache::AnnounceOperatorConfigChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L423)
- 行为。INFERRED · 按真实职责迁移；不因 AccountManager 名称归到 T 账户领域。 [逐键写点与退出](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。 [E34](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1019) · [E35](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1020) · [E72](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1057)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.4-T01、P4.4-T02、P7.2、P7.3、P7.4。对应写权 WU-05。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-042 OpKey 匹配、规则加载、海外运营商识别

- 旧入口与源码位置。SimStateTracker、OperatorConfigLoader、OperatorMatchingRule、OperatorFileParser。[OperatorConfigLoader::LoadOpKeyOnMccMnc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_loader.cpp#L67) · [OperatorConfigLoader::InsertOpkeyToSimDb](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_loader.cpp#L102) · [SimStateTracker::ProcessSimRecordLoad](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_tracker.cpp#L53)
- 行为。SOURCE_CONFIRMED（片段） · LoadOpKeyOnMccMnc 先读卡态，在非 READY/LOADED 或缺 FileManager 时返回默认值。匹配读取前可由 roaming broker 改 MCCMNC，DataShare 以该键查询；查询成功与失败均有 Release 路径。真实 OpKey 写列和用户事件由 P4.5/P6.4 再追。。 [E36](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1021) · [E37](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1022)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.5-T01、P4.5-T02、P7.2、P7.3、P7.4。对应写权 WU-05。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-043 运营商权限、卡内规则与证书判断

- 旧入口与源码位置。IccOperatorPrivilegeController/Rule。[IccOperatorPrivilegeController::HasOperatorPrivileges](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_operator_privilege_controller.cpp#L198) · [IccOperatorPrivilegeController::HasOperatorPrivileges](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_operator_privilege_controller.cpp#L205)
- 行为。INFERRED · 保留调用者权限判断位置和安全上下文；规则读取共用会话通道而非复制。。 [E38](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1023)
- Target。R；C 权限桥。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.6-T01、P4.6-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-044 APN 配置初始化通知与失败重试

- 旧入口与源码位置。OperatorConfigCache::notifyInitApnConfigs；PdpProfileRdbHelper。[OperatorConfigCache::notifyInitApnConfigs](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L390) · [PdpProfileRdbHelper::notifyInitApnConfigs](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/pdp_profile_rdb_helper.cpp#L42) · [OperatorConfigCache::AnnounceOperatorConfigChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L423)
- 行为。INFERRED · 转为适配；既有 URI/BatchInsert 语义保留，数据连接与 APN 提供方留外部。。 [E39](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1024) · [E72](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1057)
- Target。R 发起协作。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P4.4-T01、P4.4-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-045 IMS 开关持久化、芯片能力输入

- 旧入口与源码位置。MultiSimController::SaveImsSwitch/QueryImsSwitch；SimAccountManager::UpdateImsCapFromChip。[MultiSimController::SaveImsSwitch](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1956) · [MultiSimController::QueryImsSwitch](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1970) · [SimAccountManager::UpdateImsCapFromChip](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_account_manager.cpp#L134) · [SimAccountManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_account_manager.cpp#L42) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97)
- 行为。SOURCE_CONFIRMED（片段） · Legacy Save/Query 先取 ICCID，再检查 helper。保存写单列 IMS_SWITCH 并传出 Provider 返回。查询先以 UNKNOWN 初始化缓存结构，再读 Provider 并映射输出，查询代码不传出 QueryDataByIccId 返回。Target 无当前 Binding 走 CD-02；芯片能力独立归 Card。。APPROVED_CONTRACT · CD-02。 [E34](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1019) · [E55](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1040)
- Target。T 属性；R 配置。历史台账为 `HOST_SLICE`，当前树可定位文件为 [account/topology_metadata.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_metadata.cpp)。
- 测试。[RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/primary_initialization_test.cpp#L429) · [AF2ImsPreference.LegacyProviderContract · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L4859) 共同 Scenario SIM024-LEGACY-IMS-PREFERENCE-BOUND。 已存历史标签 `SIM024-LEGACY-IMS-PREFERENCE-BOUND`。批次 1 未执行精确用例。
- 承接。P1.3-T01、P1.3-T02、P4.4-T01、P4.4-T02、P7.2、P7.3、P7.4。对应写权 WU-05。待核实 Chip IMS observation and product Provider。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-046 eSIM 下载/OSU 等既有服务任务入口

- 旧入口与源码位置。NAPI/ANI→EsimServiceClient→IEsimService listener。[EsimServiceClient::GetProxy](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L65) · [EsimServiceClientCallback::OnLoadSystemAbilitySuccess](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L33) · [EsimServiceClientCallback::OnLoadSystemAbilityFail](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L42)
- 行为。SOURCE_CONFIRMED（片段） · 原客户端加载 eSIM SA，等待远端对象或失败回调。对象缺失、DeathRecipient 分配或登记失败、类型转换失败均可返回空。高层任务步骤要从外仓定位，当前仓可确认客户端等待和死亡接收边界。。 [E53](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1038) · [E54](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1039)
- Target。外围既有 eSIM 服务。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P5.3-T01、P5.3-T02、P6.3-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-047 eUICC EID/库存/能力/Port/合约查询

- 旧入口与源码位置。EsimManager→EsimFile；GetEuiccInfo2/GetEsimPortIndex/GetContractInfo。[EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450)
- 行为。INFERRED · 保留普通/低优先级执行对象；不将缓存 PortIndex 直接推导持久账户绑定。。 [E45](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1030) · [E71](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1056)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P5.2-T01、P5.2-T02、P5.4-T01、P5.4-T02、P7.2、P7.3、P7.4。对应写权 WU-08。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-048 eUICC 通道、APDU 分片、关闭和同 AID 复用

- 旧入口与源码位置。EsimFile::ObtainChannelSuccessExclusive/SendApduData/SyncCloseChannel。[EsimFile::ObtainChannelSuccessExclusive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [EsimFile::ObtainChannelSuccessAllowSameAidReuse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L107) · [EsimFile::ProcessEsimOpenChannelDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L391) · [EsimFile::SyncCloseChannel](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L134) · [EsimFile::SendApduData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L1608) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47)
- 行为。SOURCE_CONFIRMED（片段） · 开通道等待以完成标志结清，失败回包亦可唤醒；通道 ID 是否可用独立判断。超时后到达的成功走原路径清理，不能据等待结束释放真实资源或直接重试。需覆盖同 AID 与普通/低优先级共享。。 [E46](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1031) · [E62](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1047)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P2.2-T01、P2.2-T02、P5.1-T01、P5.1-T02、P5.4-T01、P5.4-T02、P7.2、P7.3、P7.4。对应写权 WU-08。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-049 eUICC 卡侧认证与下载准备

- 旧入口与源码位置。EsimManager/EsimFile::AuthenticateServer/PrepareDownload。[EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L344) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L595) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L234) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L537) · [EsimFile::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2967) · [EsimFile::ProcessAuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L3036)
- 行为。INFERRED · 保留编码、错误与设备能力输入；SM-DP+ 网络与远端任务不迁入。。 [E47](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1032)
- Target。R；O 本地步骤。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P5.3-T01、P5.3-T02、P5.4-T01、P5.4-T02、P7.2、P7.3、P7.4。对应写权 WU-08。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-050 BPP 解码、分片装载与安装结果

- 旧入口与源码位置。EsimFile::ProcessLoadBoundProfilePackage/RealProcessLoadBoundProfilePackageDone。[EsimFile::ProcessLoadBoundProfilePackage](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2114) · [EsimFile::RealProcessLoadBoundProfilePackageDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2181)
- 行为。INFERRED · 保留卡安装原语；传输成功、卡返回、Profile 可用分开。。 [E48](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1033)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P5.3-T01、P5.3-T02、P5.4-T01、P5.4-T02、P7.2、P7.3、P7.4。对应写权 WU-08。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-051 卡侧 Profile 禁用/删除/切换/改名

- 旧入口与源码位置。EsimManager/EsimFile::DisableProfile/DeleteProfile/SwitchToProfile/SetProfileNickname。[EsimManager::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L108) · [EsimManager::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L476) · [EsimManager::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L301) · [EsimManager::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L573) · [EsimManager::SwitchToProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L311) · [EsimManager::SwitchToProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L578) · [EsimManager::SetProfileNickname](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L323) · [EsimManager::SetProfileNickname](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L584) · [EsimFile::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L832) · [EsimFile::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2706) · [EsimFile::SwitchToProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2734) · [EsimFile::SetProfileNickname](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2763)
- 行为。INFERRED · 拆分本地步骤与事实接纳；保留外层 int 与 enumResult 双结果、偏好参数和既有服务回调。 [逐键写点与退出](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。 [E49](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1034) · [E50](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1035)
- Target。具名本地短请求；R 执行；T 接受绑定。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P5.2-T01、P5.2-T02、P5.4-T01、P5.4-T02、P7.2、P7.3、P7.4。对应写权 WU-04、WU-05、WU-08。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-052 eUICC 通知清单/读取/取回/移除

- 旧入口与源码位置。EsimManager 低优先级组→EsimFile::*Notifications。[EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450) · [EsimFile::ProcessListNotifications](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2276)
- 行为。INFERRED · 保留卡通知序号和错误；不混作内部领域事件或普通 CES。。 [E45](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1030) · [E51](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1036)
- Target。R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P5.1-T01、P5.1-T02、P5.2-T01、P5.2-T02、P5.4-T01、P5.4-T02、P7.2、P7.3、P7.4。对应写权 WU-08。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-053 SM-DP/SM-DS 地址、会话取消、卡内 ResetMemory

- 旧入口与源码位置。EsimManager/EsimFile；CancelSession/ResetMemory/SetDefaultSmdpAddress。[EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450) · [EsimFile::ObtainChannelSuccessExclusive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77)
- 行为。INFERRED · 保留业务命令；CancelSession 原语与取消本地等待严格区分；不联动 Core FactoryReset。。 [E45](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1030) · [E46](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1031) · [E54](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1039)
- Target。具名本地短请求；R。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P5.2-T01、P5.2-T02、P5.4-T01、P5.4-T02、P7.2、P7.3、P7.4。对应写权 WU-08。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-054 CA 验证、Profile 数量与 Profile 事件

- 旧入口与源码位置。EsimController；EsimManager::PublishEsimProfileChange；TelProfileUtil；StartOsuResultCallback。[EsimManager::PublishEsimProfileChange](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L419) · [EsimManager::PublishEsimProfileChange](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L634) · [EsimController::ProcessCommandMessage](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_controller.cpp#L68)
- 行为。INFERRED · 保留 CA 结果/偏好与事件；空 OnStartOsu 回调不充当 OSU 编排完成证据。。 [E52](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1037) · [E76](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1061)
- Target。R；C 输出。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P5.4-T01、P5.4-T02、P6.4-T01、P7.2、P7.3、P7.4。对应写权 WU-08。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-055 账户 DataShare CRUD、连接/游标关闭、错误

- 旧入口与源码位置。SimRdbHelper/TelephonyDataHelper；Insert/Query/Update/Delete。[SimRdbHelper::InsertData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L350) · [SimRdbHelper::QueryDataByIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L430) · [SimRdbHelper::UpdateDataBySimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L526) · [SimRdbHelper::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L557) · [SimRdbHelper::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L600) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L53) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L63)
- 行为。SOURCE_CONFIRMED（片段） · Legacy DataShare 按具体方法选择 ICCID、simId 或槽谓词及原值桶，单列回写与查询全表是不同契约。Target Adapter 现有读、身份匹配和效果收据，完整 CRUD 的 Provider 因果、权限及连接关闭需逐支路核实。。 [E55](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1040) · [E56](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1041)
- 批次 2B。DataShare 单列写按 simId 或 ICCID；Provider 原始行数/状态及真实效果分离。Insert 返回原值，id& 无赋值，真实身份重载读回。ForgetAllData 为更新；ClearData 批删只找到测试消费者。 [P1.1-T02 取证](SIM_Multisim_Migration_Change_Report.md#batch-2b-p1-1-t02)。
- 批次 2C。原 Store 返回和匹配读回必须与原票逐列证据分开。受控 Legacy Rdb Adapter 未提供逐列收据，产品接线前须验证正式 Module 的绑定与排空。 [P1.1-T03](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。
- Target。T/A 规划；I 执行。历史台账为 `HOST_SLICE`，当前树可定位文件为 [account/account_store_adapter.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/account_store_adapter.cpp)。
- 测试。[AccountProviderHost.AdapterFailedWriteWithMatchingReadBackStaysUnknown · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/shutdown_test.cpp#L136) · [AccountProviderHost.AdapterDoesNotTurnUnknownReadBackIntoSuccess · TEST_CONFIRMED 9a9d4f9e2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/internal/shutdown_test.cpp#L158) · [AF2Reload.IndependentViewsValidateCompleteMembershipAndExactRoleIdentity · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/c0_topology_integration_test.cpp#L5776)  已存历史标签 `AF2Reload.IndependentViewsValidateCompleteMembershipAndExactRoleIdentity`。批次 1 未执行精确用例。
- 承接。P1.1-T02、P1.1-T03、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Product Provider causality and all original CRUD。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-056 卡文件探测结果存取与账户缓存刷新

- 旧入口与源码位置。CardFileDetectManager::SaveCardFileDetectData/GetAllSimCardInfo。[CardFileDetectManager::SaveCardFileDetectData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/card_file_detect_manager.cpp#L127) · [CardFileDetectManager::GetAllSimCardInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/card_file_detect_manager.cpp#L148) · [SimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L70)
- 行为。INFERRED · 拆分探测事实与存取；现有装配 weak_ptr 时点风险 R-05 另测，不在本次悄然修复。 [逐键写点与退出](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。 [E57](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1042) · [E04](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L989)
- Target。T 接受资料；R 产出。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P1.2-T01、P1.2-T02、P4.5-T01、P4.5-T02、P7.2、P7.3、P7.4。对应写权 WU-01、WU-05。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-057 EXT/VSIM/分布式/卫星策略与执行钩子

- 旧入口与源码位置。TelephonyExtWrapper；MultiSimHelper；各 Manager Hook。[MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [StkManager::SendTerminalResponseCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L63) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608)
- 行为。INFERRED · 转为私有端口适配现有函数指针；不改厂商ABI，不吞默认/失败分支。SIM-OC-003/004/012～016按当前符号与Feature核对；PIN记忆随R安全/状态，拓扑结果分别归T/A/R，旁路准入另证。。 [E27](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1012) · [E43](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1028) · [E67](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1052) · [E77](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1062)
- Target。所属业务上下文。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P3.1-T01、P3.1-T02、P3.4-T01、P3.4-T02、P5.4-T01、P5.4-T02、P6.3-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-058 serial/事件/同步等待/超时/进度关联

- 旧入口与源码位置。TelRilBase requestMap；SimStateHandle/Manager；RadioProtocolController。[SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850) · [SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47)
- 行为。INFERRED · 合并业务完成门控，保留 RIL serial 与协议 session；不以全局 revision 拒绝合法新会话。。 [E08](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L993) · [E09](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L994) · [E29](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1014) · [E62](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1047)
- Target。用例请求机制；R 传输关联。历史台账为 `HOST_SLICE`，当前树可定位文件为 [infrastructure/request/runtime_operation_store.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/request/runtime_operation_store.cpp)。
- 测试。[TargetRadioReceipt.EarlyDeliveryCannotOverwriteOriginalSubmitResult · TEST_CONFIRMED 6f19852fd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/test/cases/target/primary/radio_receipt_test.cpp#L286)  已存历史标签 `TargetRadioReceipt.EarlyDeliveryCannotOverwriteOriginalSubmitResult`。批次 1 未执行精确用例。
- 承接。P2.2-T01、P2.2-T02、P2.7-T01、P6.5-T01、P7.2、P7.3、P7.4。对应写权 WU-06、WU-07。待核实 PIN/EF association and whole-graph shutdown/rebuild。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-059 共宿主 Hub、直接调用及源代码反向依赖

- 旧入口与源码位置。CoreManagerInner；SIM 对门面反查；CoreServiceCommonEventHub。[CoreService::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L92) · [CoreManagerInner::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/core_manager_inner.cpp#L40)
- 行为。INFERRED · 保留外部签名与调用语义；消除SIM→Core具体实现链接，将非SIM端口由宿主实现并注入。SIM-OC-002/005/006/010/011保持原CMI/API定义、注入对象和控制块，注册/注销实际效果单独验收。。 [E02](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L987) · [E61](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1046)
- Target。H；C 委托。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P6.1-T01、P6.1-T02、P6.2-T01、P6.3-T02、P7.2、P7.3、P7.4。对应写权 WU-09。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-060 dump、计时/匹配轨迹、故障事件与统计

- 旧入口与源码位置。CoreServiceDumpHelper、OperatorConfigHisysevent、CoreServiceHiSysEvent。[CoreServiceDumpHelper::Dump](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_dump_helper.cpp#L26) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850)
- 行为。INFERRED · 保留既有 dump 输出兼容与脱敏；统计超时不得当新业务成功，改行为先做定向兼容裁决。。 [E74](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1059) · [E08](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L993)
- Target。横切诊断。历史台账为 `NO_VERIFIED_TARGET_CASE`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `—`。批次 1 未执行精确用例。
- 承接。P6.4-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Execute the mapped Legacy obligation and prove the matching Target path。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-061 Core FactoryReset 与网络恢复设置

- 旧入口与源码位置。CoreService::FactoryReset→NetworkSearchManager::FactoryReset。[CoreService::FactoryReset](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L1017) · [NetworkSearchManager::FactoryReset](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/network_search/src/network_search_manager.cpp#L1149)
- 行为。SOURCE_CONFIRMED（片段） · 迁移边界仍在搜网侧。验收工厂恢复后首选网络及通知，SIM 无新增删 Profile、擦卡入口。。 [E63](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1048) · [E64](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1049)
- Target。范围外搜网。历史台账为 `RETAIN_EXTERNAL`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `E63/E64`。批次 1 未执行精确用例。
- 承接。P6.3-T02、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Continue executing original FactoryReset responsibilities。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


### SIM-062 未装配的用户切换缓存同步源文件

- 旧入口与源码位置。SimCacheSyncManager；未见默认 BUILD/调用入口。[SimCacheSyncManager::SyncCacheOnUserSwitch](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_cache_sync_manager.cpp#L45)
- 行为。SOURCE_CONFIRMED（片段） · SimCacheSyncManager 源文件存在。当前根 GN 与 sim_legacy_sources.gni 未列该源；当前不作为已装配业务迁移。P7.1 核查全部受支持条件配置及外仓入口后，交负责人裁决。。 [E58](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L1043) · [E01](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L986)
- Target。T 候选。历史台账为 `NOT_BUILT`，当前树可定位文件为 待确定或由关联任务承接。
- 测试。本轮未找到与历史证据标签相同的精确用例，按任务从真实入口复核。  已存历史标签 `E58/E01`。批次 1 未执行精确用例。
- 承接。P7.1、P7.2、P7.3、P7.4。对应写权 此编号未被 WU 表直接列为写点，接线前核实下游写域。待核实 Keep unassembled until consumers and approved disposition are known。未逐分支确认完整 Core/IPC/调用者及错误校验顺序；持久化/缓存、回调偏序和所有产品 Feature 按入口核证；超时/重试/销毁及邻卡影响按实际路径标注适用性。


## Target 反向覆盖审计

下表列出当前生产目录形态的全部 C++ 实现单元及所在 source_set。源文件级命中是候选追踪；同文件内的各公开业务方法、边界工具和外部调用者仍应由 T4 逐个核对。


| 当前文件 | GN source_set | 明确 SIM 文件关联 | 候选包 |
|---|---|---|---|
| [account/account_registry.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/account_registry.cpp) | [topology_domain](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L537) | SIM-021 | P1.1, P1.3 |
| [account/account_store_adapter.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/account_store_adapter.cpp) | [topology_adapters](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L443) | SIM-055 | P1.1, P1.3 |
| [account/activation/activate_sim_use_case.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/activation/activate_sim_use_case.cpp) | [topology_cases](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L463) | 逐符号待审 | P1.1, P1.3, P3.1 |
| [account/activation/activation_progress.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/activation/activation_progress.cpp) | [topology_protocols](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L561) | 逐符号待审 | P1.1, P1.3, P3.1 |
| [account/binding_index.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/binding_index.cpp) | [topology_domain](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L539) | SIM-022 | P1.1, P1.3 |
| [account/discovery/discovery_observation_ledger.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/discovery/discovery_observation_ledger.cpp) | [topology_protocols](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L563) | 逐符号待审 | P1.1, P1.2, P1.3 |
| [account/number/set_show_number_use_case.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/number/set_show_number_use_case.cpp) | [topology_cases](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L465) | SIM-023 | P1.1, P1.3, P1.4 |
| [account/number/show_number_plan.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/number/show_number_plan.cpp) | [topology_protocols](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L565) | 逐符号待审 | P1.1, P1.3, P1.4 |
| [account/number/show_number_query.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/number/show_number_query.cpp) | [topology_cases](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L467) | 逐符号待审 | P1.1, P1.3, P1.4 |
| [account/topology_metadata.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_metadata.cpp) | [topology_cases](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L469) | SIM-023, SIM-031, SIM-045 | P1.1, P1.3 |
| [account/topology_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_service.cpp) | [topology_cases](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L470) | SIM-020, SIM-021 | P1.1, P1.3 |
| [card/esim/local_card_requests.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/esim/local_card_requests.cpp) | [runtime_cases](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L307) | 逐符号待审 | P5.4 |
| [card/records/ef_records_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/records/ef_records_runtime.cpp) | [runtime_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L347) | 逐符号待审 | P2.6 |
| [card/records/iccid_records_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/records/iccid_records_runtime.cpp) | [runtime_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L349) | 逐符号待审 | P2.6 |
| [card/records/load_session.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/records/load_session.cpp) | [runtime_mechanisms](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L392) | SIM-013, SIM-015 | P2.6 |
| [card/runtime/card_command_transport.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/runtime/card_command_transport.cpp) | [runtime_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L353) | 逐符号待审 | P2.7 |
| [card/runtime/card_observation_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/runtime/card_observation_runtime.cpp) | [runtime_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L355) | SIM-006 | P2.7 |
| [card/runtime/card_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/runtime/card_runtime.cpp) | [runtime_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L357) | 逐符号待审 | P2.7 |
| [card/runtime/msisdn_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/runtime/msisdn_runtime.cpp) | [runtime_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L359) | 逐符号待审 | P2.7 |
| [card/security/pin_unlock_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/security/pin_unlock_runtime.cpp) | [runtime_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L350) | 逐符号待审 | P2.3 |
| [card/state/session_registry.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/state/session_registry.cpp) | [runtime_mechanisms](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L398) | 逐符号待审 | P2.1 |
| [device/resource/resource_barrier.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/device/resource/resource_barrier.cpp) | [runtime_mechanisms](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L394) | 逐符号待审 | P2.2 |
| [device/resource/resource_radio_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/device/resource/resource_radio_runtime.cpp) | [runtime_mechanisms](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L396) | SIM-029 | P2.2 |
| [infrastructure/assembly/primary_host_lifecycle.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/primary_host_lifecycle.cpp) | [assembly_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L41) | 逐符号待审 | P6.1, P6.6 |
| [infrastructure/assembly/sim_module_factory.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp) | [assembly_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L44) | SIM-001, SIM-002 | P6.1, P6.6 |
| [infrastructure/assembly/slot_catalog.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/slot_catalog.cpp) | [sim_values](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L424) | SIM-004 | P6.1, P6.6 |
| [infrastructure/compatibility/api/legacy_account_entry.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/legacy_account_entry.cpp) | [compatibility_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L223) | SIM-003 | P6.3, P6.6 |
| [infrastructure/compatibility/api/legacy_primary_entry.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/legacy_primary_entry.cpp) | [compatibility_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L224) | 逐符号待审 | P6.3, P6.6 |
| [infrastructure/compatibility/api/legacy_sim_facade.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/legacy_sim_facade.cpp) | [compatibility_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L225) | 逐符号待审 | P6.3, P6.6 |
| [infrastructure/compatibility/api/real_sim_count_query.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp) | [readonly_query](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L598) | SIM-003, SIM-004 | P6.3, P6.6 |
| [infrastructure/compatibility/events/legacy_completion.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/events/legacy_completion.cpp) | [compatibility_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L228) | 逐符号待审 | P6.4, P6.6 |
| [infrastructure/compatibility/events/legacy_output_adapter.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/events/legacy_output_adapter.cpp) | [compatibility_core](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L230) | 逐符号待审 | P6.4, P6.6 |
| [infrastructure/request/runtime_operation_store.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/request/runtime_operation_store.cpp) | [request_mechanism](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L279) | SIM-058 | P6.5, P6.6 |
| [role_assignment/assignment_aggregate.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_aggregate.cpp) | [assignment_domain](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L142) | 逐符号待审 | P3.2, P3.5 |
| [role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp) | [assignment_cases](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L89) | SIM-025, SIM-026, SIM-027, SIM-028 | P3.2, P3.5 |
| [role_assignment/assignment_store_adapter.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_store_adapter.cpp) | [assignment_adapters](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L70) | 逐符号待审 | P3.2, P3.5 |
| [role_assignment/primary/primary_switch_plan.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/primary/primary_switch_plan.cpp) | [assignment_protocols](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/BUILD.gn#L166) | 逐符号待审 | P3.2, P3.3, P3.5 |

## 任务卡与 T1～T4 提示词

将本指导、任务 JSON 和仓库同时提供给 AI。任务卡的短指令可直接复制。[任务 JSON](SIM_Multisim_Migration_Tasks.json) 的 `tasks["任务编号"].prompts["T1"～"T4"]` 保存完整提示词。在本目录传入任务号和阶段即可读取原文。

```sh
python3 -B -c 'import json, sys; from pathlib import Path; print(json.loads(Path("SIM_Multisim_Migration_Tasks.json").read_text(encoding="utf-8"))["tasks"][sys.argv[1]]["prompts"][sys.argv[2]])' P1.1-T01 T1
```

各阶段按以下模板执行。

| 模板 | 执行要求 | 产出 |
|---|---|---|
| T1 Legacy 与测试设计 | 只读。沿外部入口、Legacy、Provider/RIL、回包和关闭追踪；对照全部参数、校验顺序、错误、状态、持久化、通知偏序、并发与产品配置。 | 路径和行号、确认/推断/裁决标签、给定输入与可观察断言。 |
| T2 测试开发和调试 | 定位真实 ELF 与正式 Owner。复用现有 Fixture、Scenario、Mock。精确运行 Legacy 和 Target，使用 Both/Oracle 支持的场景和批准差异。 | 精确用例名、调试符号、JSON/XML、SHA、命令、后端、未覆盖场景。 |
| T3 Target 开发 | 先有可复现的 T1/T2，复用 Owner、原票、会话、Barrier。按候选修改白名单，并处理迟到、Stop、异常和并发。 | 最小 Diff、Legacy Admission、Target、适用 Both/Oracle、架构、GN、并发 sanitizer 和产品缺项。 |
| T4 集成反审 | 独立核实每个修改方法的业务来源，验证真入口、唯一写/执行/重试、依赖、共享文件、关闭与证据。 | 按范围给出 PASS、BLOCKED 或 NEEDS_DECISION，列出路径、行号和完整报告。 |


<a id="p1.1-t01"></a>

### P1.1-T01 GetSlotId/GetSimId/GetTargetSimId 与历史查询

- Owner 与任务边界。Account，`services/multisim/account`。SIM-022, SIM-021。`account/`：AccountRegistry、BindingIndex、TopologyService、AccountStoreAdapter
- 旧代码。[CoreServiceStub::OnGetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L820) · [CoreServiceSim::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L347) · [SimManager::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L691) · [MultiSimController::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L897) · [MultiSimController::GetSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L915) · [MultiSimController::GetTargetSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1270) · [MultiSimController::GetSimAccountInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1220) · [MultiSimController::GetListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L742) · [MultiSimController::GetAllListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L768) · [MultiSimController::SortCache](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L795) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L136) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L151)
- 补充源码。[MultiSimController::SortAllCache](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L826)。
- 优先核对文件。[services/multisim/account/account_registry.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/account_registry.cpp)、[services/multisim/account/binding_index.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/binding_index.cpp)、[services/multisim/account/topology_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_service.cpp)、[services/multisim/account/legacy_entry.h](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/legacy_entry.h)
- 领取范围。`services/multisim/account/account_registry.cpp`、`services/multisim/account/binding_index.cpp`、`services/multisim/account/topology_service.cpp`、`services/multisim/account/legacy_entry.h`、`services/multisim/test/cases/target/migration/p1_1_t01_test.cpp`。按[批次 2A 取证记录](SIM_Multisim_Migration_Change_Report.md#batch-2a-p1-1-t01)与下表领取确定性 Host T2。Account 维护人协调与 P1.1-T02 的重叠文件；装配交 P6.1-T01，源表交 P6.2-T01 指定维护人，共同 Scenario 交 P7.3 指定维护人。
- 验收断言。用 7/101 验证活动槽、首命中、历史无绑定、Reload 前后及原槽被占时的持久身份；比较 GetSimId 的卡/槽/ICCID 顺序、GetTargetSimId 的 ARGUMENT_INVALID/out=0、列表业务与传输返回、读路径副作用及 CD-04 批准差分。产品线索 真实 Provider 读写归因、EXT、Caller 权限与 SA/IPC，异常重复记录及占位值的产品可达性。
- 测试。固定输入重新构建，Legacy 4/4、Target 6/6。实际用例、覆盖边界、环境和执行 SHA 见[批次 2A 取证记录](SIM_Multisim_Migration_Change_Report.md#batch-2a-p1-1-t01)。现有精确入口见 JSON 的 `commands`，本切片的 Reload 共用断言分别执行。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P1.2-T01、P1.2-T02、P6.6-T01、P7.3。同 Wave 同层其他 Owner 候选 P2.1-T01、P2.1-T02、P2.2-T01、P2.2-T02、P2.4-T01、P2.4-T02、P6.3-T01、P6.4-T01、P6.5-T01。
- 验收状态。`T1_T2_READY`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。
- 批次 2A 状态。T1 `BASELINE_CAPTURED_WITH_GAPS`。T2 `READY_FOR_DETERMINISTIC_HOST_BRANCHES`。待证项为 Legacy 空槽/未加载/inactive 编码、内部 out、历史列表/失败读、Target 兼容入口、真实 IPC/EXT 和歧义状态可达性。T3 仍待断言和契约证据。

| T2 新增用例提案 | Fixture 与关键顺序 | 首个断点 |
|---|---|---|
| `RealSimPrimary.MigrationP11T01IdentitySlotQueries` | `PrimaryEnvironment::StartLockedCard`、CoreServiceSim/Manager 及真实 Controller Reload。测无 Manager，并用 single-active 和 dual-active-primary0 分别构造无卡槽及 7@0、101@1 对照查槽与查 ID，比较空、inactive、有卡但未加载、负槽和 DTO 权限。 | `SimManager::GetSimId` |
| `RealSimPrimary.MigrationP11T01InternalTargetResolution` | Controller + Provider fixture 经 `SetShowName(force=true)` 进入私有解析。越界检查 out=0；已加载 7/101 分别用 active/inactive，核对持久 ID 谓词并在仿真 Provider 拒绝写入。 | `MultiSimController::GetTargetSimId` |
| `RealSimPrimary.MigrationP11T01HistoricalReload` | `CheckAccountReload` 的真实 Controller/Provider。7 从槽 0 到无绑定、101 占原槽，分别查未刷/Current 刷新/Historical 刷新，再测失败和成功空集。另用 1/2 验证正常历史视图。 | `MultiSimController::SortAllCache` |
| `MigrationP11T01.PreservesCharacterizedBehavior` | `LiveDiscoveryFixture` 与 `ReloadImage`。先加载、再观察、失效与换位，核对持久身份、投影及无额外写。公开错误/权限仍按正式入口取证。 | `TopologyService::FindBinding` |

四项均为 `PROPOSAL_NOT_RUN`。实现并注册后，使用 JSON `t2_proposals[].commands_after_registration` 的独立发现、运行及断点命令。批次 2A 已复跑现有用例并设计新增断言。

<a id="p1.1-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.1-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.1-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.1-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p1.1-t02"></a>

### P1.1-T02 单字段 Store CRUD

- Owner 与任务边界。Account，`services/multisim/account`。SIM-055, SIM-023, SIM-031。`account/`：AccountRegistry、BindingIndex、TopologyService、AccountStoreAdapter
- 旧代码。[SimRdbHelper::InsertData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L350) · [SimRdbHelper::QueryDataByIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L430) · [SimRdbHelper::UpdateDataBySimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L526) · [SimRdbHelper::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L557) · [SimRdbHelper::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L600) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L53) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L63) · [MultiSimController::GetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1731) · [MultiSimController::SetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1768) · [MultiSimController::SetShowNumberToDB](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1785) · [MultiSimController::SetShowName](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1836)
- 优先核对文件。[services/multisim/account/account_store_adapter.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/account_store_adapter.cpp)、[services/multisim/account/account_store_adapter.h](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/account_store_adapter.h)、[services/multisim/account/account_store.h](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/account_store.h)、[services/multisim/account/topology_metadata.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_metadata.cpp)
- 验收断言。分别观察 Provider 调用与实际提交、Current/Historical、业务回调和通知；验证前置零写、原始 -1/0/1、101@1 且 Historical 长度 2 的写后错误及重试、读/建行的 identity 和 Close/Release、不覆盖角色列；兼容差异等裁决。产品线索 产品 Provider 行数/状态及因果、稀疏形态与真实权限/IPC/JS，写后错误和通知 DECISION_REQUIRED。
- 测试。固定归档重用可追溯的两套 ELF，Legacy 7/7、Target 6/6，登记场景 Both 2/2 且 Oracle 零差异。13 个不同后端用例，15 例次。详见[批次 2B 结果](SIM_Multisim_Migration_Change_Report.md#batch-2b-p1-1-t02)。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P1.1-T03、P1.3-T01、P1.3-T02、P3.2-T01、P3.2-T02、P7.3。同 Wave 同层其他 Owner 候选 P2.1-T01、P2.1-T02、P2.2-T01、P2.2-T02、P2.4-T01、P2.4-T02、P6.3-T01、P6.4-T01、P6.5-T01。
- 验收状态。`T1_T2_READY`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。
- 阶段。T1 `BASELINE_CAPTURED_WITH_GAPS`，T2 `READY_FOR_HOST_CHARACTERIZATION`。稀疏组合尚未运行，产品回包、通知和提交因果待核，写后返回差异保留 `DECISION_REQUIRED`。

下表 Legacy/Target 源码均为 `7e4b665bea670307cc7f2d709302cc86cc9a7519`。文件全路径、调用链和行号见[取证报告](SIM_Multisim_Migration_Change_Report.md#batch-2b-p1-1-t02)。Controller、Manager、Monitor、Rdb 均为 Legacy SIM 实现。

| 入口与前置 | 输入 | Provider 谓词及调用数 | Current/Historical | 返回及通知 | Target 对照 | 证据 |
|---|---|---|---|---|---|---|
| M1 公开权限/受理或 Manager/Controller 前置失败 | 非法槽或名称长、无权限/回调/Manager、停止、无卡/无目标 | 调用 0 次 | 两视图无本次写 | Proxy 槽/参数错；CoreSim 系统/权限/指针/槽错误；Manager 停止或槽/Controller 缺失 LOCAL_PTR_NULL；Controller 无卡 NO_SIM_CARD、解析失败 ARGUMENT_INVALID；无 Manager 通知 | Host 兼容入口已有权限、卡、Binding 拒绝；产品 IPC 门禁待验 | SOURCE_CONFIRMED；Target 部分 TEST_CONFIRMED，Legacy 专项 NOT_RUN。Proxy:1380；Stub:1270；CoreSim:633；Manager:501；Controller:854/1270/1836 |
| M2 有卡且普通键，101 组合之外的对照 | ID 1@槽1、两视图都有 1；名称变更，Provider 返回 -1/0/1 | 一次 EqualTo(SIM_ID,"1") 和 SHOW_NAME；-1 仅提供失败返回，0/1 进入缓存；提交由仿真行与读回断言 | -1 无缓存写；0/1 复查通过后先 Current 再 Historical[0] | -1 为 DATABASE_WRITE_FAIL 无通知；成功为 0，Manager/Monitor 门禁满足才通知。重复名称再发一次 | 须准确的原票 ConfirmedApplied；源代码使用已接纳身份而非数组下标 | SOURCE_CONFIRMED；TEST_CONFIRMED 普通 fixture 的 -1/0、Current 和通知；正数及真实提交 NOT_RUN。Rdb:120/526；Controller:1836；Manager:501；Monitor:800 |
| M3 稀疏 Current 已加载，Historical 长度 2 | 101@槽1、7@-1；槽1有卡，Provider 明确改动一行 | 一次 EqualTo(SIM_ID,"101")、单列 SHOW_NAME，Release；独立重复请求再写一次 | 先改 Current 槽1 名称，100 越界；Historical 不更新 | Controller/Manager 为 ARRAY_OUT_OF_BOUNDS，零 Manager 通知；CoreSim 已受理为 0，回调正常才由 native 见同一值；JS 源码映射 8300999 | 若 101 两视图均存在则可成功/通知；缺 Historical 时 Current 可接纳后返回 HistoricalMissing | SOURCE_CONFIRMED 分支；INFERRED 组合，NOT_RUN；DECISION_REQUIRED 写后错误/通知。Controller:742/768/795/826；Rdb:465/492；primary_initialization_test.cpp:514/619；Controller:1854–1869；CoreSim:652；Client:765；Target topology_metadata.cpp:247 |
| M4 原请求已经提交，槽在复锁前失效/换人 | 101 的 Update 返回后 Current 长度缩水或同槽变更 | 一次写原 101，无重新对 Provider 写或补偿 | 槽越界则两视图无本次写；同槽换身份仍只查边界，可能改到后继槽缓存 | 越界 ARGUMENT_INVALID、无本次 Manager 通知；同槽换人按原 101 历史下标继续判定 | 原 Binding 或 identity 不符时 Conflict/FAIL，现有相邻测试覆盖后继账号隔离 | SOURCE_CONFIRMED；Legacy 并发形态 INFERRED / NOT_RUN；Target TEST_CONFIRMED。Controller:1843/1854/1859；Target topology_metadata.cpp:247；AF2AccountMetadata.ReplacementDoesNotReceiveTheOriginalSlotWrite |
| M5 force、不在位、inactive、仅历史 | force=true 的内部直调；或正常入口的有卡 inactive / 历史无槽 | force 跳卡门但仍验目标与 helper；仅历史不以 simId 直达；有效在位 inactive 按缓存键一次写 | 有卡但无有效账户的占位值不可假设；历史-only 不能通过 slot 选择 | 正常无卡 NO_SIM_CARD 且零调用；force 只核到内部形参；正常入口成功条件同 M2/M3 | 需要已验证卡和 Binding，标签的 ICCID 历史路径独立 | SOURCE_CONFIRMED；实际 fixture 的该组合 NOT_RUN。Manager:501；Controller:854/1270/1836；multi_sim_controller.h:67；Target topology_metadata.cpp:145 |
| M6 生产建行与 ICCID 匹配 | 有卡 ICCID，建连失败、空结果、命中或重复 | 一次 Query(EqualTo ICC_ID)；命中一次 Update 槽和条件列，无身份一次 Insert 含初始片段。Close 非空结果、Release 已建 helper | 两视图通过后续 Reload 读取；重复匹配保留最后读行，Insert 的 &id 未赋值 | Query 建连失败 -1，null/空结果保留空身份、SUCCESS；Insert 原始行索引/结果，普通仅拒绝 -1，eSIM/占位需 >0 | Host Adapter 一次写后查询原 ICCID，>0 且原计划匹配才确证，0/无归因读回保留 Unknown | SOURCE_CONFIRMED；Adapter Mock TEST_CONFIRMED；产品唯一性和读因果待证。Controller:235/425/474/526/550/569/2191；Rdb:350/430/541；legacy_account_store_provider.cpp:58/66 |
| M7 解绑与 Delete 边界 | 启动/缺卡的槽与可选标签、active；ClearData 仅测试消费者 | ForgetAllData 更新槽和条件列；ClearData 的批删谓词 SIM_ID > -1，Release 并原样回传 | 生产解绑保留行，按 Reload 重查；无本切片生产单账户 Delete 入口 | ForgetAllData 按各调用者原返回处理；批删无生产通知验收 | WriteRemoval 未实现；不引入单账户删除能力 | SOURCE_CONFIRMED；产品删除语义 NOT_RUN。Monitor:388/813；Controller:136/151；Rdb:557/600/700；account_store_adapter.cpp:70 |
| M8 标签与号码交界 | Known/unknown ICCID 标签；或 NAME 类比的 PHONE_NUMBER 回写 | 标签 ICC_ID = 原 ICCID，原始 0 才接纳；号码 SIM_ID = 原解析，单列，仅 -1 失败 | 标签按 ICCID 两视图扫描；号码 Current 后查旧 Historical，下标越界部分效果同型 | 标签旧未知 0 可成功、Target CD-01 零写拒绝；号码前置槽越界 0，写后 Current 越界 NO_SIM_CARD | 标签已知历史可写，号码按 CD-03 固定原目标，卡侧交 WU-06/P1.4 | SOURCE_CONFIRMED / TEST_CONFIRMED 标签分支；号码部分效果 NOT_RUN；CD-01/03 APPROVED_CONTRACT。Controller:616/1785；Rdb:526/541；Manager:1589；Target topology_metadata.cpp:34/223 |

| T2 提案 | Fixture 与核心断言 | 首个断点 |
|---|---|---|
| `RealSimPrimary.MigrationP11T02SparseNameReportsPartialWrite` | PrimaryEnvironment 的真实 Manager 与两行 Provider。先观察 101@1、7@-1 和历史长度 2；Update 返回 1 并读回，断言 Current 已改、Historical 越界、回包与零通知。 | `OHOS::Telephony::MultiSimController::SetShowName` |
| `RealSimPrimary.MigrationP11T02NamePreflightAndZeroRows` | 单卡 PrimaryEnvironment 与独立 Controller 仿真。前置失败零写，-1/0/1 分别观察提交、两视图和通知。 | `OHOS::Telephony::SimManager::SetShowName` |
| `RealSimPrimary.MigrationP11T02ProviderIdentityResources` | 真实 Rdb/Controller 与严格 Provider fixture。记录按 ICCID 读与建行、持久 ID 读回、游标关闭和 helper Release。 | `OHOS::Telephony::SimRdbHelper::QueryDataByIccId` |
| `MigrationP11T02.PreservesCharacterizedBehavior` | PrimaryFixture/MetadataProvider。101 有/无历史投影、已确认/拒绝/Unknown 收据、换位后保持原身份，兼容期望待裁决。 | `OHOS::Telephony::MultiSim::TopologyService::UpdateMetadata` |

四项均为 `PROPOSAL_NOT_RUN`，实现并注册后使用任务 JSON 的 `t2_proposals[].commands_after_registration`。

<a id="p1.1-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.1-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.1-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.1-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p1.1-t03"></a>

### P1.1-T03 身份未知的原票恢复

- Owner 与任务边界。Account，`services/multisim/account`。SIM-020, SIM-021, SIM-055。`account/`：AccountRegistry、BindingIndex、TopologyService、AccountStoreAdapter
- 旧代码。[MultiSimController::InitIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L425) · [MultiSimController::InsertData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L526) · [MultiSimController::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L235) · [MultiSimController::InitActive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L282) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::UpdateDataByIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L474) · [MultiSimController::GetListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L742) · [MultiSimController::GetAllListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L768) · [MultiSimController::SortCache](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L795) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L136) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L151)
- 优先核对文件。[services/multisim/account/topology_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_service.cpp)、[services/multisim/account/topology_service.h](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_service.h)、[services/multisim/account/discovery/discovery_observation_ledger.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/discovery/discovery_observation_ledger.cpp)、[services/multisim/account/discovery/discovery_observation_ledger.h](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/discovery/discovery_observation_ledger.h)
- 验收断言。验证 Unknown 重复观察写数 1 且可查原票、正确证明后仍有效的原 Session 恰好发布一次 Binding、失效只结原票不覆盖新身份、读/汇合不伪造归因，以及 A 预留、CloseReceipt 和实际 Drain 状态。产品线索 Provider 读写归因与权限，核实真实原调用、逐列效果与实际返回、稀疏持久身份、关闭事实及矛盾或混合证据处置。
- 测试。用已验证归档 ELF 复跑 Target 12/12、Legacy 3/3。正向恢复和替换原票均有真实 FindBinding 断言。原票恢复与 Reload 共用断言各用登记的精确入口。 [批次 2C 结果](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。
- 依赖。硬前置 P1.1-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.3-T01、P2.3-T02、P2.5-T01、P3.4-T01、P4.3-T01、P4.3-T02、P5.1-T01、P6.6-T01。
- 验收状态。`T1_T2_AFTER_PREDECESSOR`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。
- 阶段。T1 `BASELINE_CAPTURED_WITH_GAPS`，T2 `READY_FOR_HOST_CHARACTERIZATION`。T3 仍需前置、缺口复现及产品因果。2B 的名称裁决继续保留。 [行为基线](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。

| 场景 | 精确断言 | 锚点（原分析 SHA） | 证据 |
|---|---|---|---|
| D1 同 ICCID 同代次 Unknown 后重复观察 | 第一观察 Session 有效，重复入口拒绝；单写、票与 roleToken 保留、FindBinding 空 | Card:37/45，Ledger:103/109，Topology:233/421 | SOURCE_CONFIRMED；原票/空绑定和已成功重复各有 TEST_CONFIRMED，Unknown 重复组合 NOT_RUN |
| D2 原卡仍有效并补全原证明 | 可归因的全列+assigned+实际返回；A 核对后 T 同域提交 Account 和 Binding，首次 revision=1；重复 false、写数仍 1。A 精确交还后清票 | Topology:273/282/309/316/328/351，BindingIndex:84，role protocol:68/93 | TEST_CONFIRMED；Store 模拟边界，产品发布次数待证 |
| D3 原观察失效或同槽换卡 | 原票可 true 结清而无旧 Binding，Historical/角色见证 historicalOnly；新 ICCID 独立票，双顺序保持新 41 | Card:13/144，Topology:291/307/318/447 | TEST_CONFIRMED 不同 ICCID；孤立失效/同 ICCID g2 续行 NOT_RUN |
| D4 回读不足、在飞、Reload 或 Stop | 同值/错 call/缺列或身份保留票；冲突为 ambiguous，混合完整也挂账；ReadCloseReceipt 定位。帧在飞为 CallbacksStillInFlight、返回仍未结为 BusinessEffectsUnresolved，原责任结清后才 Drained | Topology:233/351/429/579，Registry:486/503/579，Module:620/665/706 | TEST_CONFIRMED 部分/错 epoch/角色丢收据与 Stop，发现写 pending+Reload 联验及持久冲突处置 NOT_RUN / DECISION_REQUIRED |

| T2 提案 | Fixture 和主要变量 | 首个断点 |
|---|---|---|
| `MigrationP11T03.PreservesCharacterizedBehavior` | LiveDiscovery 同 g1 重报；同值/错票/部分证据后补全。必须有 41 的 Binding，版本只推进一次。 | `OHOS::Telephony::MultiSim::TopologyService::ReconcileDiscovery` |
| `MigrationP11T03.ExpiredOriginalNeverBinds` | 显式失效与后继两种结束顺序。旧票无误绑，分别观察无后继与新身份已在位。 | `OHOS::Telephony::MultiSim::TopologyService::AcceptCardSessionInvalidation` |
| `MigrationP11T03.SameIccidNewGenerationResumesAfterOldReceipt` | 直接 verified 入口同 ICCID g2 等待旧 g1 结清。记录新代次无票空 Binding 反例及恢复条件。 | `OHOS::Telephony::MultiSim::CardObservationRuntime::ObserveVerifiedCard` |
| `MigrationP11T03.ReloadAndStopRetainOriginalProofDuty` | ReloadImage 和有界 promise。分在飞/Unknown/待 A 确认，核 CloseReceipt 与终态。 | `OHOS::Telephony::MultiSim::TopologyService::AcceptAccountReload` |
| `MigrationP11T03.RequireCausalStoreEvidenceForDiscoveryAdapter` | 无归因可见结果适配正式模块。对照原 call 的完整列证据，区分可绑和仍挂账。 | `OHOS::Telephony::MultiSim::TopologyService::ContinueDiscovery` |

五项均为 `PROPOSAL_NOT_RUN`，在实现并注册后使用任务 JSON 的 `t2_proposals[].commands_after_registration`。同 ICCID g2 缺口和 Store 归因接口断点按报告单独验收。

<a id="p1.1-t03-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T03"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.1-t03-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T03"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.1-t03-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T03"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.1-t03-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.1-T03"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p1.2-t01"></a>

### P1.2-T01 探测与缺卡投影

- Owner 与任务边界。Account，`services/multisim/account/discovery`。SIM-020, SIM-021, SIM-022, SIM-031, SIM-056。`account/discovery/`，复用根部 Registry/Store 与 DiscoveryObservationLedger
- 旧代码。[MultiSimController::InitIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L425) · [MultiSimController::InsertData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L526) · [MultiSimController::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L235) · [MultiSimController::InitActive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L282) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::UpdateDataByIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L474) · [MultiSimController::GetListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L742) · [MultiSimController::GetAllListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L768) · [MultiSimController::SortCache](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L795) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L136) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L151)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。有行/无行/可信 ABSENT，区分占位展示与已接纳绑定。产品线索 DataShare 查询因果、探测调用者。
- 测试。已核对名称 AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding、RealSimPrimary.SparseAccountReloadPreservesLegacyObservation、AF2Reload.SparseAccountReloadKeepsPersistedIdentity、AF2Reload.LiveAccountsAndRolesSurviveStaleReload、RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind、AF2Reload.SparseAccountsRebindToTheObservedApplications、AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding。以下提案实现并注册后可运行，建议名称 `MigrationP12T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p1_2_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。 历史共用断言用两侧精确名称分别执行，命令见 JSON。
- 依赖。硬前置 P1.1-T01、P2.1-T02。接口 P4.5 的运营商观察格式；Account 接纳与 Card 产出分别开发。 后继 P1.2-T02、P7.3。同 Wave 同层其他 Owner 候选 P2.3-T01、P2.3-T02、P2.5-T01、P3.4-T01、P4.3-T01、P4.3-T02、P5.1-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p1.2-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.2-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.2-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.2-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.2-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.2-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.2-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.2-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p1.2-t02"></a>

### P1.2-T02 当前/历史 Reload 原子接纳

- Owner 与任务边界。Account，`services/multisim/account/discovery`。SIM-020, SIM-021, SIM-022, SIM-031, SIM-056。`account/discovery/`，复用根部 Registry/Store 与 DiscoveryObservationLedger
- 旧代码。[MultiSimController::InitIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L425) · [MultiSimController::InsertData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L526) · [MultiSimController::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L235) · [MultiSimController::InitActive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L282) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::UpdateDataByIccId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L474) · [MultiSimController::GetListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L742) · [MultiSimController::GetAllListFromDataBase](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L768) · [MultiSimController::SortCache](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L795) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L136) · [MultiSimController::ForgetAllData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L151)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。乱序读、源用户切换、探测写与快照竞争，保留合法新字段/角色。产品线索 DataShare 查询因果、探测调用者。
- 测试。已核对名称 AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding、RealSimPrimary.SparseAccountReloadPreservesLegacyObservation、AF2Reload.SparseAccountReloadKeepsPersistedIdentity、AF2Reload.LiveAccountsAndRolesSurviveStaleReload、RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind、AF2Reload.SparseAccountsRebindToTheObservedApplications、AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding。以下提案实现并注册后可运行，建议名称 `MigrationP12T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p1_2_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。 历史共用断言用两侧精确名称分别执行，命令见 JSON。
- 依赖。硬前置 P1.1-T01、P2.1-T02、P1.2-T01。接口 P4.5 的运营商观察格式；Account 接纳与 Card 产出分别开发。 后继 P3.2-T01、P3.2-T02、P6.4-T02、P7.3。同 Wave 同层其他 Owner 候选 P2.5-T02、P2.6-T01、P2.6-T02、P2.6-T04、P3.4-T02、P5.1-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p1.2-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.2-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.2-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.2-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.2-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.2-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.2-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.2-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p1.3-t01"></a>

### P1.3-T01 在位、历史标签和 eSIM 资料

- Owner 与任务边界。Account，`services/multisim/account`。SIM-023, SIM-031, SIM-045。`account/profile/`（按实际职责从现有根部实现迁出，根部预算为净值）
- 旧代码。[MultiSimController::GetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1731) · [MultiSimController::SetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1768) · [MultiSimController::SetShowNumberToDB](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1785) · [MultiSimController::SetShowName](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1836) · [MultiSimController::GetSimTelephoneNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1872) · [SimFile::UpdateMsisdnNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L149) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::SetSimLabelIndex](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L598) · [MultiSimController::InsertEsimData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L550) · [MultiSimController::UpdateSimPresent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L2191) · [MultiSimController::IsEsim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L2181) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608)
- 优先核对文件。[services/multisim/account/number/set_show_number_use_case.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/number/set_show_number_use_case.cpp)、[services/multisim/account/topology_metadata.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_metadata.cpp)
- 验收断言。已知历史 ICCID 无 Binding 可写标签；未知 ICCID 遵守 CD-01；资料字段不覆盖角色。产品线索 Provider、P5.2 原标签键。
- 测试。已核对名称 RealSimPrimary.AccountMetadataUsesLegacyPredicatesAndFieldCaches、AF2AccountMetadata.LegacyFieldContract、AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding、RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource、AF2ImsPreference.LegacyProviderContract。以下提案实现并注册后可运行，建议名称 `MigrationP13T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p1_3_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P1.1-T02。接口 P5.2 的 ICCID/Port 与历史资料键；Profile 卡事实交 Card。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.3-T01、P2.3-T02、P2.5-T01、P3.4-T01、P4.3-T01、P4.3-T02、P5.1-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。历史标签与 CD-01 的 Host 证据已复跑。占位 Provider、eSIM/Profile 与 P5.2 标签键交界待核，正式推进保留 P1.1-T02。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p1.3-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.3-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.3-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.3-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.3-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.3-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.3-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.3-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p1.3-t02"></a>

### P1.3-T02 IMS 偏好接口回归

- Owner 与任务边界。Account，`services/multisim/account`。SIM-023, SIM-031, SIM-045。`account/profile/`（按实际职责从现有根部实现迁出，根部预算为净值）
- 旧代码。[MultiSimController::GetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1731) · [MultiSimController::SetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1768) · [MultiSimController::SetShowNumberToDB](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1785) · [MultiSimController::SetShowName](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1836) · [MultiSimController::GetSimTelephoneNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1872) · [SimFile::UpdateMsisdnNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L149) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::SetSimLabelIndex](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L598) · [MultiSimController::InsertEsimData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L550) · [MultiSimController::UpdateSimPresent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L2191) · [MultiSimController::IsEsim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L2181) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608)
- 优先核对文件。[services/multisim/account/number/set_show_number_use_case.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/number/set_show_number_use_case.cpp)、[services/multisim/account/topology_metadata.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/topology_metadata.cpp)
- 验收断言。无 Binding 返回 CD-02 双值且零 Provider；绑定切换后旧写只归原字段。产品线索 Provider、P5.2 原标签键。
- 测试。已核对名称 RealSimPrimary.AccountMetadataUsesLegacyPredicatesAndFieldCaches、AF2AccountMetadata.LegacyFieldContract、AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding、RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource、AF2ImsPreference.LegacyProviderContract。以下提案实现并注册后可运行，建议名称 `复用原用例或按产品补证`。建议文件 `—`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P1.1-T02。接口 P5.2 的 ICCID/Port 与历史资料键；Profile 卡事实交 Card。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.3-T01、P2.3-T02、P2.5-T01、P3.4-T01、P4.3-T01、P4.3-T02、P5.1-T01、P6.6-T01。
- 验收状态。`REUSE_HOST_SAMPLE_PRODUCT_OPEN`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。CD-02、原 ICCID/Binding 的资料投影与 Unknown 收据已有 Host 证据。产品 Provider 仍待核，正式推进保留 P1.1-T02。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p1.3-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.3-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.3-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.3-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.3-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.3-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.3-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.3-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p1.4-t01"></a>

### P1.4-T01 初始化号码与顺序回退

- Owner 与任务边界。Account，`services/multisim/account/number`。SIM-023。`account/number/`：已有 ShowNumber 用例、查询和 RuntimePort；卡侧写入归 P2
- 旧代码。[MultiSimController::GetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1731) · [MultiSimController::SetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1768) · [MultiSimController::SetShowNumberToDB](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1785) · [MultiSimController::SetShowName](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1836) · [MultiSimController::GetSimTelephoneNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1872) · [SimFile::UpdateMsisdnNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L149) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97)
- 优先核对文件。[services/multisim/account/number/set_show_number_use_case.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/number/set_show_number_use_case.cpp)
- 验收断言。EF/MSISDN/IMPU/库值用不同值，断言被读分支、优先级和空串行为。产品线索 EF/RIL/IMPU/Provider。
- 测试。已核对名称 RealSimPrimary.AccountMetadataUsesLegacyPredicatesAndFieldCaches、AF2AccountMetadata.LegacyFieldContract。以下提案实现并注册后可运行，建议名称 `MigrationP14T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p1_4_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.6-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.7-T01、P7.3。同 Wave 同层其他 Owner 候选 P2.6-T03、P3.2-T01、P3.2-T02、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.4-T01、P4.4-T02、P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p1.4-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.4-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.4-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.4-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.4-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.4-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.4-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.4-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p1.4-t02"></a>

### P1.4-T02 后台号码回写

- Owner 与任务边界。Account，`services/multisim/account/number`。SIM-023。`account/number/`：已有 ShowNumber 用例、查询和 RuntimePort；卡侧写入归 P2
- 旧代码。[MultiSimController::GetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1731) · [MultiSimController::SetShowNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1768) · [MultiSimController::SetShowNumberToDB](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1785) · [MultiSimController::SetShowName](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1836) · [MultiSimController::GetSimTelephoneNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1872) · [SimFile::UpdateMsisdnNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L149) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97)
- 优先核对文件。[services/multisim/account/number/set_show_number_use_case.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/account/number/set_show_number_use_case.cpp)
- 验收断言。任务实际执行时冻结目标，卡写失败和原独立回写分别观察；按 CD-03 拒绝污染新 Binding。产品线索 EF/RIL/IMPU/Provider。
- 测试。已核对名称 RealSimPrimary.AccountMetadataUsesLegacyPredicatesAndFieldCaches、AF2AccountMetadata.LegacyFieldContract。以下提案实现并注册后可运行，建议名称 `MigrationP14T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p1_4_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.6-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.7-T01、P7.3。同 Wave 同层其他 Owner 候选 P2.6-T03、P3.2-T01、P3.2-T02、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.4-T01、P4.4-T02、P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p1.4-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.4-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p1.4-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.4-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p1.4-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.4-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p1.4-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P1.4-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.1-t01"></a>

### P2.1-T01 卡状态、锁因与卡型查询

- Owner 与任务边界。Card。SIM-005、SIM-006、SIM-012、SIM-031。Legacy 查询与通知，Target 的原 Session 内部锁态。
- 旧代码。[SimManager::GetSimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L208) · [SimManager::GetSimIccStatus](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L219) · [SimManager::GetCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L230) · [SimManager::HasSimCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L186) · [SimStateHandle::ProcessIccCardState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L404) · [SimStateHandle::GetSimCardData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L640) · [SimStateHandle::HandleSimAbsent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L453) · [IccFile::NotifyRegistrySimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file.cpp#L777) · [SimFileManager::InitSimFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L113) · [SimFileManager::InitIccFileController](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L154) · [SimFileManager::ChangeSimFileByCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L927) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60)
- 优先核对文件。`SimManager`、`SimStateManager`、`SimStateHandle`、`CoreServiceSim/Stub`，对照 `CardObservationRuntime/SessionRegistry`。
- 验收断言。按源码矩阵验证物理卡/eSIM UNKNOWN、无卡/非法槽/未初始化的四项返回及 out、PIN/PUK/个性化锁因、同 raw 类型与换卡。分开断言真实 Registry/Observer、重复观察及邻槽。 产品线索 真实 eSIM 能力、ATR、RIL 回包版本、公开 Parcel 和 Registry/Observer；个性化 raw 进入日志表的行为与适配裁决。
- 测试。复跑 Legacy 8/8、Target 3/3，均固定归档。现有状态用例不含原 ICC、eSIM 和 IPC/Registry 全链对照。 [批次 2F 第一段](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有 Card Session 与兼容边界。公开查询/Parcel 由 P6.3-T02、Registry/Observer 由 P6.4-T01 接续，原来源和映射失效由 P2.1-T02 核对。 后继 P2.3-T01、P2.3-T02、P2.5-T01、P2.5-T02、P4.3-T01、P4.3-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.2-T01、P2.2-T02、P6.3-T01、P6.4-T01、P6.5-T01。
- 验收状态。`T1_T2_READY`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

T1 `BASELINE_CAPTURED_WITH_GAPS`。T2 `READY_FOR_HOST_CHARACTERIZATION`。T3 需补真实 eSIM 形态、原生 Parcel、个性化状态接纳和通知次数证据。Legacy PIN/PUK 的 NOT_READY 窗口与 Target 原 Session 的锁态用于 P2.3 取证。映射晚回和 Binding 继续由 P2.1-T02 跟踪。

| 矩阵 | 固定源码结论 | 复跑与缺口 |
|---|---|---|
| Q1–Q2 同 raw UNKNOWN | 物理有卡、查询 UNKNOWN/ICC_UNKNOWN；eSIM 经有卡门槛为无卡，Registry 仍用底层 UNKNOWN | 物理受控测试可开工，eSIM 配对 BLOCKED |
| Q3–Q4 缺失或初始化失败 | Manager bool、状态、ICC 和类型各有保留或赋值路径。分开看外层入队与回调、非法槽和 lease | Core 入队和正/反回调已验，四入口哨兵与真实 Parcel 待补 |
| Q5–Q6 锁因与重复 | PIN→PUK 同为 LOCKED 仍有不同 reason。个性化等 raw 在日志映射前置存在缺口 | PIN/PUK Registry 有存在性证据，计数和个性化产品输入待补 |
| Q7 类型与卡应用变化 | raw/type/public/ICC 分步更新；FileManager 独立收 type 事件 | 换卡和邻卡快照部分已验，同 raw 和对象切换待补 |
| Q8 解锁到 READY | Legacy 可先 NOT_READY 并保留原 ICC/reason，Target 是原 Session 内部状态 | Host Target 成功与旧会话隔离已验，Legacy 中间截面待补 |

- `RealSimPrimary.RawUnknownWithPhysicalCard` 核物理卡 UNKNOWN 和 Registry。
- `SimTest.RawUnknownAcrossVerifiedPhysicalAndEsim` 核相同 raw 输入的真实 eSIM 配对，产品夹具 BLOCKED。
- `ShutdownExtra.StateQueriesPreserveCallerOutputOnUnavailableSlot` 核四种输出哨兵与 Core 回调。
- `SimAdvancedTest.RawLockChangesAndRepeatedObservations` 核 PIN→PUK 与正常/重发通知。
- `SimAdvancedTest.RawCardTypeSwitchKeepsIndependentStateSnapshot` 核同态类型更新、换卡及邻槽。
- `MigrationP21T01.PreservesCharacterizedBehavior` 核 Target 会话和内部锁态。

上述为 2F 第一段提案。已注册名称和实测命令以本轮证据为准。

- 最终收口。Host 的物理 UNKNOWN、输出哨兵、锁因/类型与 Target 原会话测试按实际结果可重跑。eSIM 配对、原生 Parcel 与个性化锁接纳仍待产品或裁决。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。
- 本轮新执行入口。`ShutdownExtra.StateQueriesPreserveCallerOutputOnUnavailableSlot`、`RealStateQueries.RawUnknownWithPhysicalCard`、`SimAdvancedTest.RawLockChangesAndRepeatedObservations`、`SimAdvancedTest.RawCardTypeSwitchKeepsIndependentStateSnapshot`。按任务 JSON 的 `batch_2d_final_evidence.exact_commands` 复跑。

<a id="p2.1-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.1-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.1-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.1-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.1-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.1-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.1-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.1-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.1-t02"></a>

### P2.1-T02 可信拔卡与映射代次

- Owner 与任务边界。Card。SIM-005、SIM-006、SIM-012、SIM-031。CardObservationRuntime 接纳观察；SessionRegistry 持应用会话；Account 独立撤 Binding。
- 旧代码。[SimManager::GetSimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L208) · [SimManager::GetSimIccStatus](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L219) · [SimManager::GetCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L230) · [SimManager::HasSimCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L186) · [SimStateHandle::ProcessIccCardState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L404) · [SimStateHandle::GetSimCardData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L640) · [SimStateHandle::HandleSimAbsent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L453) · [IccFile::NotifyRegistrySimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file.cpp#L777) · [SimFileManager::InitSimFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L113) · [SimFileManager::InitIccFileController](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L154) · [SimFileManager::ChangeSimFileByCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L927) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60)
- 优先核对文件。`card/runtime/card_observation_runtime.cpp`、`card/state/session_registry.cpp`、`account/topology_service.cpp` 与 `account/binding_index.cpp`。Legacy 映射/清理入口补见报告。
- 验收断言。用两槽 g1/g2 验证晚到旧 Session 保留 g2 完整 BindingRef 和邻槽、可信当前失效只撤对应 Binding。分别确认映射人工 ABSENT、过期设备回复、标志部分失败、UNKNOWN、过滤与重复状态的可观察副作用及通知偏序。 产品线索 真实卡态/映射协议的来源、发起关联与重查；实际公开状态、Registry/Observer、后置失败、产品卡型及参数。
- 测试。复跑 Target 6/6、Legacy 4/4。已有实际 FindBinding 与 Legacy 设备旧回复隔离断言，软件映射的联合用例仍待实测。 [批次 2D 结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用 CardObservationSink。来源连续性或 MappingTransition 涉及 Card、Account 共同维护，P6.3-T02 接生产桥，P6.4-T01 接真实对外输出；现有写权不变。 后继 P1.2-T01、P1.2-T02、P3.1-T01、P3.1-T02、P5.1-T01、P5.1-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.2-T01、P2.2-T02、P6.3-T01、P6.4-T01、P6.5-T01。
- 验收状态。`T1_T2_READY`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

T1 `BASELINE_CAPTURED_WITH_GAPS`。T2 `READY_FOR_HOST_CHARACTERIZATION`。T3 等候两槽反向断言、软件 ABSENT 晚回实测和真实来源/输出契约。卡态枚举与查询矩阵交 P2.1-T01；P1.1-T03 的同 ICCID 发现续行仍独立。

| 场景 | 已确认 | 待补 |
|---|---|---|
| R1 g2 在位、g1 晚失效 | Target 真实 FindBinding 仍指原 77；Legacy 更高设备序号先到时保留新 LOCKED | 两槽完整 BindingRef／Session 与逐次通知 |
| R2 可信失效当前 g2 | 同提交域按原来源撤 Binding；现有单槽试验证明历史仍可读，同槽其他应用不会误清来源 | g2 正向失效、二次输入、邻槽与账户视图合验 |
| R3 软件 ABSENT 后设备旧响应 | 先置标志再转 ABSENT。该路径不推进设备序号；后置失败可保留前缀 | 挂住 k 后先映射再释放的组合、产品来源与映射输出 |
| R4 UNKNOWN／过滤／重复与换卡 | 原状态、公开状态、独立卡型、loaded、Registry 重发分别有写点 | 过滤和重复的零副作用、只重发 Registry、UNKNOWN 三类清理 |

以下是初轮 T2 验证项。本轮注册名称和命令见任务 JSON 的批次证据。Legacy fixture 由现有测试维护人接续。

- `MigrationP21T02.PreservesCharacterizedBehavior` 捕获两槽 g2 原引用及旧失效拒绝。
- `MigrationP21T02.TrustedCurrentInvalidationClearsOnlyItsBinding` 捕获可信当前失效、空位置和邻槽。
- `SimAdvancedTest.MappingAbsentDoesNotAdvanceDeviceStatusWatermark` 捕获人工 ABSENT 的请求水位窗口。
- `RealSimPrimary.MappingFlagAndCleanupExposePartialEffects` 捕获全图映射标志与后续失败。
- `SimAdvancedTest.UnknownFilteredAndRepeatedAbsentKeepSeparateEffects` 捕获UNKNOWN、过滤和重复通知的差异。

- 最终收口。两槽原票与 Binding 验收按 D1–D5 分列。软件映射/真实路由、Monitor/Provider 及输出剩余证据见变化报告。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。
- 本轮新执行入口。`MigrationP21T02.PreservesCharacterizedBehavior`、`MigrationP21T02.TrustedCurrentInvalidationClearsOnlyItsBinding`、`SimAdvancedTest.MappingAbsentDoesNotAdvanceDeviceStatusWatermark`、`SimAdvancedTest.UnknownFilteredAndRepeatedAbsentKeepSeparateEffects`、`RealSimPrimary.MappingFlagAndCleanupExposePartialEffects`。按任务 JSON 的 `batch_2d_final_evidence.exact_commands` 复跑。

<a id="p2.1-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.1-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.1-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.1-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.1-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.1-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.1-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.1-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.2-t01"></a>

### P2.2-T01 硬件资源键与组申请

- Owner 与任务边界。Device，`services/multisim/device/resource`。SIM-029, SIM-048, SIM-058。`device/resource/`：ResourceBarrier、ResourceRadioRuntime 现有机制
- 旧代码。[RadioProtocolController::SetRadioProtocol](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L104) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [EsimFile::ObtainChannelSuccessExclusive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [EsimFile::ObtainChannelSuccessAllowSameAidReuse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L107) · [EsimFile::ProcessEsimOpenChannelDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L391) · [EsimFile::SyncCloseChannel](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L134) · [EsimFile::SendApduData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L1608) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850) · [SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199)
- 优先核对文件。[services/multisim/device/resource/resource_radio_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/device/resource/resource_radio_runtime.cpp)
- 验收断言。四端点双栈、共物理资源和不同路由；无证据拒绝伪造独占。产品线索 RIL/HDI 真实共享资源。
- 测试。已核对名称 TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound、TargetRadioReceipt.EarlyDeliveryCannotOverwriteOriginalSubmitResult。以下提案实现并注册后可运行，建议名称 `MigrationP22T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_2_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.3-T01、P2.3-T02、P2.5-T01、P2.5-T02、P3.4-T01、P3.4-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.1-T01、P2.1-T02、P2.4-T01、P2.4-T02、P6.3-T01、P6.4-T01、P6.5-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。已启动 Legacy 协议组与 Target 共享物理域定向审计。四端点/双栈的产品路由和资源同域证据待核。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p2.2-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.2-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.2-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.2-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.2-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.2-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.2-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.2-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.2-t02"></a>

### P2.2-T02 结束、隔离及资源复用

- Owner 与任务边界。Device，`services/multisim/device/resource`。SIM-029, SIM-048, SIM-058。`device/resource/`：ResourceBarrier、ResourceRadioRuntime 现有机制
- 旧代码。[RadioProtocolController::SetRadioProtocol](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L104) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [EsimFile::ObtainChannelSuccessExclusive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [EsimFile::ObtainChannelSuccessAllowSameAidReuse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L107) · [EsimFile::ProcessEsimOpenChannelDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L391) · [EsimFile::SyncCloseChannel](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L134) · [EsimFile::SendApduData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L1608) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850) · [SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199)
- 优先核对文件。[services/multisim/device/resource/resource_radio_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/device/resource/resource_radio_runtime.cpp)
- 验收断言。等待超时、设备迟到结束、重复回包、Stop；在实际结束前拒绝复用。产品线索 RIL/HDI 真实共享资源。
- 测试。已核对名称 TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound、TargetRadioReceipt.EarlyDeliveryCannotOverwriteOriginalSubmitResult。以下提案实现并注册后可运行，建议名称 `MigrationP22T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_2_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P3.1-T01、P3.1-T02、P3.3-T01、P3.3-T02、P5.1-T01、P5.1-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.1-T01、P2.1-T02、P2.4-T01、P2.4-T02、P6.3-T01、P6.4-T01、P6.5-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。已启动等待、隔离与复用取证。最终产品资源结论继承 P2.2-T01 的物理域证据，图不改。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p2.2-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.2-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.2-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.2-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.2-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.2-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.2-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.2-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.3-t01"></a>

### P2.3-T01 PIN2/PUK2 与改 PIN/锁状态

- Owner 与任务边界。Card，`services/multisim/card/security`。SIM-007, SIM-008, SIM-009, SIM-010, SIM-011。`card/security/`，复用卡会话、原请求及设备资源
- 旧代码。[SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199) · [SimStateManager::UnlockPuk](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L239) · [SimStateManager::AlterPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L279) · [SimStateManager::SetLockState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L317) · [SimStateManager::GetLockState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L369) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850) · [SimStateManager::UnlockPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L408) · [SimStateHandle::UnlockPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L262) · [SimStateManager::UnlockPuk2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L440) · [SimStateManager::AlterPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L473) · [SimStateManager::UnlockSimLock](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L525) · [SimStateHandle::UnlockSimLock](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L344)
- 优先核对文件。[services/multisim/card/security/pin_requests.h](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/security/pin_requests.h)
- 验收断言。独立于 PIN1，校验剩余次数、错误顺序、乱序回包及无 simId。产品线索 真实卡安全结果、状态通知。
- 测试。已核对名称 AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract、AF2UnlockPuk.WrongThenSuccessfulUsesOriginalApiContract。以下提案实现并注册后可运行，建议名称 `MigrationP23T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_3_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T01、P2.2-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.7-T01、P4.1-T01、P4.1-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P3.4-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.3-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.3-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.3-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.3-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.3-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.3-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.3-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.3-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.3-t02"></a>

### P2.3-T02 个性化锁、认证及 SIM IO

- Owner 与任务边界。Card，`services/multisim/card/security`。SIM-007, SIM-008, SIM-009, SIM-010, SIM-011。`card/security/`，复用卡会话、原请求及设备资源
- 旧代码。[SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199) · [SimStateManager::UnlockPuk](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L239) · [SimStateManager::AlterPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L279) · [SimStateManager::SetLockState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L317) · [SimStateManager::GetLockState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L369) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850) · [SimStateManager::UnlockPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L408) · [SimStateHandle::UnlockPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L262) · [SimStateManager::UnlockPuk2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L440) · [SimStateManager::AlterPin2](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L473) · [SimStateManager::UnlockSimLock](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L525) · [SimStateHandle::UnlockSimLock](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L344)
- 优先核对文件。[services/multisim/card/security/pin_requests.h](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/security/pin_requests.h)
- 验收断言。锁类型与 AID，保留 sw1/sw2 和包装返回，禁止诊断持久化认证数据。产品线索 真实卡安全结果、状态通知。
- 测试。已核对名称 AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract、AF2UnlockPuk.WrongThenSuccessfulUsesOriginalApiContract。以下提案实现并注册后可运行，建议名称 `MigrationP23T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_3_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T01、P2.2-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.7-T01、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P3.4-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.3-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.3-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.3-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.3-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.3-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.3-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.3-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.3-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.4-t01"></a>

### P2.4-T01 GSM/CPHS/号码纯解码

- Owner 与任务边界。Card，`services/multisim/card/records/codec`。SIM-014。`card/records/codec/`
- 旧代码。[SIMUtils::Cphs7bitDecodeChar](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L212) · [SIMUtils::Cphs7bitConvertToString](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) · [SimFile::ProcessGetSpnCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1591) · [SimFile::ProcessGetSpnShortCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1610) · [SimFileParse::ParseSpn](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_parse.cpp#L30) · [EsimFile::ProcessAuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L3036) · [EsimFile::ProcessLoadBoundProfilePackage](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2114)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 领取范围。`services/multisim/card/records/codec/`、`services/multisim/test/cases/target/migration/p2_4_t01_test.cpp`。本切片限 GSM/CPHS/号码纯解码。SimFile 两处 CPHS 调用是消费者入口，Records 联验交 P2.6-T04。关联 SIM-014 的 eSIM/ASN.1 线索不扩大修改范围。测试源表由 P6.2-T01 指定维护人处理；共同 Scenario 由 P7.3 指定维护人处理。
- 验收断言。首 FF、扩展 ESC、连续 ESC、奇数半字节；保留字节级 Oracle。产品线索 原生编译/平台差异（如适用）。
- 测试。已核对名称 SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte。以下提案实现并注册后可运行，建议名称 `MigrationP24T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_4_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.6-T04、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.2-T01、P2.2-T02、P6.3-T01、P6.4-T01、P6.5-T01。
- 验收状态。`T1_T2_READY`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。CPHS 五个确定向量以 Legacy 实测固定。GSM7/UCS 与号码坏码前缀尚缺字节级样本及 Target 消费实现。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p2.4-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.4-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.4-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.4-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.4-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.4-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.4-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.4-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.4-t02"></a>

### P2.4-T02 PLMN/TLV/ASN.1 纯解析

- Owner 与任务边界。Card，`services/multisim/card/records/codec`。SIM-014。`card/records/codec/`
- 旧代码。[SIMUtils::Cphs7bitDecodeChar](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L212) · [SIMUtils::Cphs7bitConvertToString](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) · [SimFile::ProcessGetSpnCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1591) · [SimFile::ProcessGetSpnShortCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1610) · [SimFileParse::ParseSpn](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_parse.cpp#L30) · [EsimFile::ProcessAuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L3036) · [EsimFile::ProcessLoadBoundProfilePackage](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2114)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。截断、填充、长度边界与未知 tag；公共 utils 维持原链接归属。产品线索 原生编译/平台差异（如适用）。
- 测试。PLMN/TLV/ASN.1 尚未在统一 Host 路径执行，原生解析用例及缺口见报告。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.3-T01、P5.3-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.2-T01、P2.2-T02、P6.3-T01、P6.4-T01、P6.5-T01。
- 验收状态。`T1_T2_READY`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。PLMN/TLV/ASN.1 已启动源码取证，移除误指 CPHS 的可执行入口；先固定截断和部分接纳 Oracle，保留公共 utils 归属。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p2.4-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.4-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.4-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.4-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.4-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.4-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.4-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.4-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.5-t01"></a>

### P2.5-T01 卡型/AID 与透明 EF

- Owner 与任务边界。Card，`services/multisim/card/records/files`。SIM-011, SIM-012, SIM-013, SIM-016, SIM-017, SIM-018, SIM-019。`card/records/files/`
- 旧代码。[SimStateManager::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L607) · [SimStateHandle::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L1172) · [TelRilSim::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_sim.cpp#L320) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [SimFileManager::InitSimFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L113) · [SimFileManager::InitIccFileController](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L154) · [SimFileManager::ChangeSimFileByCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L927) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L338) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L358) · [SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391) · [SimFile::ProcessIccReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L283)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。相同 EF 不同文件路径，保留状态字和长度请求顺序。产品线索 EF/AID/状态字/设备回包。
- 测试。已核对名称 RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses、AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight、AF2Imsi.ImsiRecordsValueContract、SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte。以下提案实现并注册后可运行，建议名称 `MigrationP25T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_5_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T01、P2.2-T01。接口 P2.4 的业务 codec 端口先冻结，已有 codec 样板保持。 后继 P2.5-T02、P2.6-T01、P2.6-T02、P2.6-T03、P2.6-T04、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P3.4-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.5-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.5-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.5-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.5-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.5-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.5-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.5-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.5-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.5-t02"></a>

### P2.5-T02 线性 EF 读写

- Owner 与任务边界。Card，`services/multisim/card/records/files`。SIM-011, SIM-012, SIM-013, SIM-016, SIM-017, SIM-018, SIM-019。`card/records/files/`
- 旧代码。[SimStateManager::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L607) · [SimStateHandle::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L1172) · [TelRilSim::GetSimIO](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_sim.cpp#L320) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [SimFileManager::InitSimFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L113) · [SimFileManager::InitIccFileController](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L154) · [SimFileManager::ChangeSimFileByCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L927) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L338) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L358) · [SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391) · [SimFile::ProcessIccReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L283)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。首尾记录、超界、分阶段失败、Stop 尚未结束；只给对应操作发送结果。产品线索 EF/AID/状态字/设备回包。
- 测试。已核对名称 RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses、AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight、AF2Imsi.ImsiRecordsValueContract、SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte。以下提案实现并注册后可运行，建议名称 `MigrationP25T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_5_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T01、P2.2-T01、P2.5-T01。接口 P2.4 的业务 codec 端口先冻结，已有 codec 样板保持。 后继 P2.6-T03、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.2-T02、P3.1-T01、P3.1-T02、P3.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.5-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.5-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.5-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.5-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.5-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.5-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.5-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.5-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.6-t01"></a>

### P2.6-T01 READY、锁定加载和 Refresh

- Owner 与任务边界。Card，`services/multisim/card/records`。SIM-013, SIM-015。`card/records/` 根部：LoadSession、记录视图和原观察输出
- 旧代码。[SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391) · [SimFile::ProcessIccReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L283) · [SimFile::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L176) · [TelRilSim::GetSimIOResponse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_sim.cpp#L78) · [SimFile::OnAllFilesFetched](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L259) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L338) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L358) · [SimFileManager::HandleIccRefresh](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L809) · [SimFile::ProcessIccRefresh](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L212) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60)
- 优先核对文件。[services/multisim/card/records/load_session.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/records/load_session.cpp)
- 验收断言。整轮/局部加载、serial等于边界/回绕/无 serial、同卡字段和邻槽隔离。产品线索 卡型 Records、原通知/EF 写入。
- 测试。已核对名称 RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses、AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight。以下提案实现并注册后可运行，建议名称 `MigrationP26T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_6_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.5-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.7-T01、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.4-T01、P4.4-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.2-T02、P3.1-T01、P3.1-T02、P3.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.6-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.6-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.6-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.6-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.6-t02"></a>

### P2.6-T02 RIL IMSI 重取与记录输出

- Owner 与任务边界。Card，`services/multisim/card/records`。SIM-016, SIM-013。`card/records/` 根部：LoadSession、记录视图和原观察输出
- 旧代码。[SimFile::ProcessObtainIMSIDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1044) · [SimFile::ProcessReloadImsi](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1031) · [SimManager::GetSimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L208) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391) · [SimFile::ProcessIccReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L283) · [SimFile::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L176) · [TelRilSim::GetSimIOResponse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_sim.cpp#L78) · [SimFile::OnAllFilesFetched](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L259) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L338) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L358)
- 优先核对文件。[services/multisim/card/records/load_session.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/records/load_session.cpp)
- 验收断言。空 IMSI 延时重取、有值才按旧序通知，区分 EF IMSI 样板及 MSISDN 桥。产品线索 卡型 Records、原通知/EF 写入。
- 测试。已核对名称 AF2Imsi.ImsiRecordsValueContract、RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses、AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight。以下提案实现并注册后可运行，建议名称 `MigrationP26T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_6_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.5-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P1.4-T01、P1.4-T02、P2.7-T01、P7.3。同 Wave 同层其他 Owner 候选 P1.2-T02、P3.1-T01、P3.1-T02、P3.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.6-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.6-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.6-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.6-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.6-t03"></a>

### P2.6-T03 卡侧语音邮箱、计数和呼转

- Owner 与任务边界。Card，`services/multisim/card/records`。SIM-017, SIM-018。`card/records/` 根部：LoadSession、记录视图和原观察输出
- 旧代码。[SimFileVoiceMail::GetVoiceMailNumber](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L43) · [SimFileVoiceMail::UpdateVoiceMail](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L67) · [SimFileVoiceMail::GetCphsMailBox](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L253) · [SimFileVoiceMail::SetVoiceMailCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L120) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391) · [SimManager::SetVoiceCallForwarding](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1149) · [SimFile::SetVoiceCallForwarding](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1919) · [SimFileVoiceMail::SetVoiceCallForwarding](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_voicemail.cpp#L156)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。MBDN/CPHS 回退、MWI/CPHS MWI、CFIS/CFF 失败与部分写，分别断言 EF 和读缓存。产品线索 卡型 Records、原通知/EF 写入。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP26T03.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_6_t03_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.5-T01、P2.5-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.7-T01、P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.6-t03-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T03"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.6-t03-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T03"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.6-t03-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T03"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.6-t03-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T03"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.6-t04"></a>

### P2.6-T04 CPHS/SPN/EONS 视图

- Owner 与任务边界。Card，`services/multisim/card/records`。SIM-019。`card/records/` 根部：LoadSession、记录视图和原观察输出
- 旧代码。[SimFile::ProcessGetSpnCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1591) · [SimFile::ProcessGetSpnShortCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1610) · [SIMUtils::Cphs7bitConvertToString](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) · [SimManager::GetSimEons](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L915) · [SimManager::ObtainSpnCondition](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1166) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFileParse::ParseSpn](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_parse.cpp#L30)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。短名、长名和 OPL/PNN 顺序，复用 codec，搜网保留最终显示决策。产品线索 卡型 Records、原通知/EF 写入。
- 测试。已核对名称 SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte。以下提案实现并注册后可运行，建议名称 `MigrationP26T04.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_6_t04_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.5-T01、P2.4-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P2.7-T01、P4.5-T01、P4.5-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.2-T02、P3.1-T01、P3.1-T02、P3.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.6-t04-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T04"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.6-t04-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T04"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.6-t04-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T04"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.6-t04-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.6-T04"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p2.7-t01"></a>

### P2.7-T01 逐消费者移除废弃接缝

- Owner 与任务边界。Card，`services/multisim/card/runtime`。SIM-006, SIM-012, SIM-013, SIM-015, SIM-016, SIM-058。将真实责任归入 state/records/security/esim，必要窄接缝保留并重新分配预算
- 旧代码。[SimStateHandle::GetSimCardData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L640) · [SimStateHandle::ProcessIccCardState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L404) · [SimStateHandle::HandleSimAbsent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L453) · [IccFile::NotifyRegistrySimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file.cpp#L777) · [SimFileManager::InitSimFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L113) · [SimFileManager::InitIccFileController](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L154) · [SimFileManager::ChangeSimFileByCardType](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L927) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L338) · [IccFileController::ObtainBinaryFile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_file_controller.cpp#L358) · [SimFile::LoadSimFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L391) · [SimFile::ProcessIccReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L283)
- 优先核对文件。[services/multisim/card/runtime/card_observation_runtime.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/card/runtime/card_observation_runtime.cpp)
- 验收断言。按引用、GN、产物和运行验证依赖为零再删；保留仍承担消费的窄端口。产品线索 所有实际消费者及构建。
- 测试。已核对名称 AF2Discovery.ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding、RealSimPrimary.ReopenedRecordsRejectPriorGid1Responses、AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight、AF2Imsi.ImsiRecordsValueContract、TargetRadioReceipt.EarlyDeliveryCannotOverwriteOriginalSubmitResult。以下提案实现并注册后可运行，建议名称 `MigrationP27T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p2_7_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P1.4-T01、P1.4-T02、P2.3-T01、P2.3-T02、P2.6-T01、P2.6-T02、P2.6-T03、P2.6-T04、P5.1-T01、P5.1-T02、P5.2-T01、P5.2-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P3.3-T01、P3.3-T02、P3.5-T01、P3.5-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p2.7-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.7-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p2.7-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.7-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p2.7-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.7-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p2.7-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P2.7-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.1-t01"></a>

### P3.1-T01 普通激活与 force

- Owner 与任务边界。Account，`services/multisim/account/activation`。SIM-024, SIM-057。`account/activation/`：ActivateSimUseCase、ActivationProgress、Runtime/Hook 契约
- 旧代码。[MultiSimController::SetActiveSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1037) · [MultiSimController::SetActiveSimSatellite](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1056) · [MultiSimController::SetActiveCommonSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L991) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [StkManager::SendTerminalResponseCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L63) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。原返回、设备执行和 active 持久化分开；force 不增加写入。产品线索 真设备激活/卫星/厂商。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP31T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_1_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T02、P2.2-T02、P3.4-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.5-T02、P2.6-T01、P2.6-T02、P2.6-T04、P3.4-T02、P5.1-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.1-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.1-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.1-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.1-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.1-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.1-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.1-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.1-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.1-t02"></a>

### P3.1-T02 卫星/厂商与失败恢复

- Owner 与任务边界。Account，`services/multisim/account/activation`。SIM-024, SIM-057。`account/activation/`：ActivateSimUseCase、ActivationProgress、Runtime/Hook 契约
- 旧代码。[MultiSimController::SetActiveSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1037) · [MultiSimController::SetActiveSimSatellite](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1056) · [MultiSimController::SetActiveCommonSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L991) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [StkManager::SendTerminalResponseCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L63) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。检查真实 Hook、设备未完、旧恢复入口只执行一次。产品线索 真设备激活/卫星/厂商。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP31T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_1_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T02、P2.2-T02、P3.4-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.5-T02、P2.6-T01、P2.6-T02、P2.6-T04、P3.4-T02、P5.1-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.1-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.1-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.1-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.1-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.1-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.1-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.1-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.1-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.2-t01"></a>

### P3.2-T01 逐键写域与初始化角色字段

- Owner 与任务边界。Role Assignment，`services/multisim/role_assignment`。SIM-025, SIM-026, SIM-027, SIM-028, SIM-029, SIM-030。`role_assignment/`：AssignmentService、AssignmentAggregate、StoreAdapter、AccountRoleProtocol
- 旧代码。[MultiSimController::GetTargetDefaultSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1393) · [MultiSimController::SetDefaultVoiceSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1291) · [SimRdbHelper::SetDefaultVoiceCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L290) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::SetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1350) · [MultiSimController::GetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1334) · [SimRdbHelper::SetDefaultMessageCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L310) · [MultiSimController::SetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1417) · [MultiSimController::GetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1412) · [MultiSimController::SaveDefaultCellularDataSlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1712) · [MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [MultiSimController::SavePrimarySlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1705)
- 优先核对文件。[services/multisim/role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)
- 验收断言。建行、Reload 及独立 Voice/SMS/Data 并发，冲突拒绝顺序和 Provider 列。产品线索 Provider 写域、Core/eSIM 键。
- 测试。已核对名称 RealSimPrimary.DefaultVoiceProviderAndNotificationContract、AF2VoiceSms.DefaultVoiceProviderAndNotificationContract、RealSimPrimary.DefaultSmsProviderAndNotificationContract、AF2VoiceSms.DefaultSmsProviderAndNotificationContract、RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract、AF2Data.LiveDualSimSetDefaultDataThroughLegacyEntry、RealSimPrimary.C0CoreToRealManagerAndController、TargetPrimary.C0AssignmentServiceAlreadyPrimary、TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound。以下提案实现并注册后可运行，建议名称 `MigrationP32T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_2_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P1.1-T02、P1.2-T02。接口 P5.2 偏好键，建行用 AccountRoleProtocol，不从 eSIM 库存直接选主卡。 后继 P3.3-T01、P3.3-T02、P3.5-T01、P3.5-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P2.6-T03、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.4-T01、P4.4-T02、P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.2-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.2-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.2-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.2-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.2-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.2-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.2-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.2-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.2-t02"></a>

### P3.2-T02 Core/eSIM 同偏好冲突

- Owner 与任务边界。Role Assignment，`services/multisim/role_assignment`。SIM-025, SIM-026, SIM-027, SIM-028, SIM-029, SIM-030。`role_assignment/`：AssignmentService、AssignmentAggregate、StoreAdapter、AccountRoleProtocol
- 旧代码。[MultiSimController::GetTargetDefaultSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1393) · [MultiSimController::SetDefaultVoiceSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1291) · [SimRdbHelper::SetDefaultVoiceCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L290) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::SetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1350) · [MultiSimController::GetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1334) · [SimRdbHelper::SetDefaultMessageCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L310) · [MultiSimController::SetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1417) · [MultiSimController::GetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1412) · [MultiSimController::SaveDefaultCellularDataSlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1712) · [MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [MultiSimController::SavePrimarySlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1705)
- 优先核对文件。[services/multisim/role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)
- 验收断言。原写票、迟到收据、角色投影在通知前可见。产品线索 Provider 写域、Core/eSIM 键。
- 测试。已核对名称 RealSimPrimary.DefaultVoiceProviderAndNotificationContract、AF2VoiceSms.DefaultVoiceProviderAndNotificationContract、RealSimPrimary.DefaultSmsProviderAndNotificationContract、AF2VoiceSms.DefaultSmsProviderAndNotificationContract、RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract、AF2Data.LiveDualSimSetDefaultDataThroughLegacyEntry、RealSimPrimary.C0CoreToRealManagerAndController、TargetPrimary.C0AssignmentServiceAlreadyPrimary、TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound。以下提案实现并注册后可运行，建议名称 `MigrationP32T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_2_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P1.1-T02、P1.2-T02。接口 P5.2 偏好键，建行用 AccountRoleProtocol，不从 eSIM 库存直接选主卡。 后继 P3.3-T01、P3.3-T02、P3.5-T01、P3.5-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P2.6-T03、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.4-T01、P4.4-T02、P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.2-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.2-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.2-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.2-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.2-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.2-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.2-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.2-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.3-t01"></a>

### P3.3-T01 B/C1 阶段成功与恢复

- Owner 与任务边界。Role Assignment，`services/multisim/role_assignment/primary`。SIM-028, SIM-029, SIM-030。`role_assignment/primary/`，复用现有计划和执行契约
- 旧代码。[MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [MultiSimController::SavePrimarySlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1705) · [MultiSimController::CheckIfNeedSwitchMainSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1118) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [RadioProtocolController::SetRadioProtocol](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L104) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [SimManager::SetDsdsMode](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L637) · [SimManager::SwapM0M2SimCards](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1742) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。原返回和 CHECK/UPDATE/COMPLETE 偏序，旧相应结果不得完成新轮。产品线索 实际成员、设备效果、COMPLETE 门禁。
- 测试。已核对名称 RealSimPrimary.C0CoreToRealManagerAndController、TargetPrimary.C0AssignmentServiceAlreadyPrimary、TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound。以下提案实现并注册后可运行，建议名称 `MigrationP33T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_3_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.2-T02、P3.2-T01、P3.2-T02、P3.4-T01、P3.4-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.7-T01、P5.4-T01、P5.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.3-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.3-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.3-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.3-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.3-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.3-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.3-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.3-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.3-t02"></a>

### P3.3-T02 DSDS/M0/M2 与厂商换槽

- Owner 与任务边界。Role Assignment，`services/multisim/role_assignment/primary`。SIM-028, SIM-029, SIM-030。`role_assignment/primary/`，复用现有计划和执行契约
- 旧代码。[MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [MultiSimController::SavePrimarySlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1705) · [MultiSimController::CheckIfNeedSwitchMainSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1118) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [RadioProtocolController::SetRadioProtocol](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L104) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [SimManager::SetDsdsMode](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L637) · [SimManager::SwapM0M2SimCards](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1742) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。区分产品拓扑、旧通知/参数恢复和真实设备稳定；沿旧策略验证是否重试。产品线索 实际成员、设备效果、COMPLETE 门禁。
- 测试。已核对名称 RealSimPrimary.C0CoreToRealManagerAndController、TargetPrimary.C0AssignmentServiceAlreadyPrimary、TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound。以下提案实现并注册后可运行，建议名称 `MigrationP33T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_3_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.2-T02、P3.2-T01、P3.2-T02、P3.4-T01、P3.4-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.7-T01、P5.4-T01、P5.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.3-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.3-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.3-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.3-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.3-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.3-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.3-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.3-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.4-t01"></a>

### P3.4-T01 原生成员和路由冻结

- Owner 与任务边界。Device，`services/multisim/device/radio`。SIM-024, SIM-029, SIM-030, SIM-057。`device/radio/`，复用 `device/resource/`
- 旧代码。[MultiSimController::SetActiveSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1037) · [MultiSimController::SetActiveSimSatellite](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1056) · [MultiSimController::SetActiveCommonSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L991) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [RadioProtocolController::SetRadioProtocol](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L104) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [SimManager::SetDsdsMode](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L637) · [SimManager::SwapM0M2SimCards](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1742) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608) · [MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [StkManager::SendTerminalResponseCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L63)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。逐成员记录请求、路由及会话，匹配协议成员数。产品线索 RIL/HDI 真实路由和复用。
- 测试。已核对名称 TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound。以下提案实现并注册后可运行，建议名称 `MigrationP34T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_4_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.2-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P3.1-T01、P3.1-T02、P3.3-T01、P3.3-T02、P3.4-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P2.3-T01、P2.3-T02、P2.5-T01、P4.3-T01、P4.3-T02、P5.1-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.4-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.4-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.4-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.4-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.4-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.4-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.4-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.4-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.4-t02"></a>

### P3.4-T02 Radio 交接与真设备结束

- Owner 与任务边界。Device，`services/multisim/device/radio`。SIM-024, SIM-029, SIM-030, SIM-057。`device/radio/`，复用 `device/resource/`
- 旧代码。[MultiSimController::SetActiveSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1037) · [MultiSimController::SetActiveSimSatellite](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1056) · [MultiSimController::SetActiveCommonSim](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L991) · [RadioProtocolController::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L32) · [RadioProtocolController::SetRadioProtocol](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L104) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [SimManager::SetDsdsMode](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L637) · [SimManager::SwapM0M2SimCards](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1742) · [SimManager::NotifySimSlotsMapping](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1608) · [MultiSimController::SetPrimarySlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1494) · [StkManager::SendTerminalResponseCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L63)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。锁外接交、早回/晚回、部分提交或终止，拒绝重复执行。产品线索 RIL/HDI 真实路由和复用。
- 测试。已核对名称 TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound。以下提案实现并注册后可运行，建议名称 `MigrationP34T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_4_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.2-T01、P3.4-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P3.3-T01、P3.3-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.2-T02、P2.5-T02、P2.6-T01、P2.6-T02、P2.6-T04、P3.1-T01、P3.1-T02、P5.1-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.4-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.4-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.4-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.4-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.4-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.4-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.4-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.4-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.5-t01"></a>

### P3.5-T01 Voice/SMS 清除及回退

- Owner 与任务边界。Role Assignment，`services/multisim/role_assignment`。SIM-025, SIM-026, SIM-027。`role_assignment/default_roles/`（按实际变化原因组织，复用 AssignmentService）
- 旧代码。[MultiSimController::GetTargetDefaultSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1393) · [MultiSimController::SetDefaultVoiceSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1291) · [SimRdbHelper::SetDefaultVoiceCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L290) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::SetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1350) · [MultiSimController::GetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1334) · [SimRdbHelper::SetDefaultMessageCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L310) · [MultiSimController::SetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1417) · [MultiSimController::GetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1412) · [MultiSimController::SaveDefaultCellularDataSlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1712)
- 优先核对文件。[services/multisim/role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)
- 验收断言。无选卡、条件变更、Provider 失败；断言清除值与查询结果。产品线索 Provider/系统参数/Registry。
- 测试。已核对名称 RealSimPrimary.DefaultVoiceProviderAndNotificationContract、AF2VoiceSms.DefaultVoiceProviderAndNotificationContract、RealSimPrimary.DefaultSmsProviderAndNotificationContract、AF2VoiceSms.DefaultSmsProviderAndNotificationContract、RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract、AF2Data.LiveDualSimSetDefaultDataThroughLegacyEntry。以下提案实现并注册后可运行，建议名称 `MigrationP35T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_5_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P3.2-T01、P3.2-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.7-T01、P5.4-T01、P5.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.5-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.5-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.5-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.5-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.5-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.5-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.5-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.5-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p3.5-t02"></a>

### P3.5-T02 Data 初始化恢复与通知

- Owner 与任务边界。Role Assignment，`services/multisim/role_assignment`。SIM-025, SIM-026, SIM-027。`role_assignment/default_roles/`（按实际变化原因组织，复用 AssignmentService）
- 旧代码。[MultiSimController::GetTargetDefaultSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1393) · [MultiSimController::SetDefaultVoiceSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1291) · [SimRdbHelper::SetDefaultVoiceCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L290) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97) · [MultiSimController::SetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1350) · [MultiSimController::GetDefaultSmsSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1334) · [SimRdbHelper::SetDefaultMessageCard](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L310) · [MultiSimController::SetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1417) · [MultiSimController::GetDefaultCellularDataSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1412) · [MultiSimController::SaveDefaultCellularDataSlotIdInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1712)
- 优先核对文件。[services/multisim/role_assignment/assignment_service.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/role_assignment/assignment_service.cpp)
- 验收断言。原系统参数、有效角色、恢复顺序和最终 Registry 广播。产品线索 Provider/系统参数/Registry。
- 测试。已核对名称 RealSimPrimary.DefaultVoiceProviderAndNotificationContract、AF2VoiceSms.DefaultVoiceProviderAndNotificationContract、RealSimPrimary.DefaultSmsProviderAndNotificationContract、AF2VoiceSms.DefaultSmsProviderAndNotificationContract、RealSimPrimary.IndependentDefaultDataUsesOriginalManagerContract、AF2Data.LiveDualSimSetDefaultDataThroughLegacyEntry。以下提案实现并注册后可运行，建议名称 `MigrationP35T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p3_5_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P3.2-T01、P3.2-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P2.7-T01、P5.4-T01、P5.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p3.5-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.5-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p3.5-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.5-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p3.5-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.5-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p3.5-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P3.5-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.1-t01"></a>

### P4.1-T01 ADN/FDN 读取与写入

- Owner 与任务边界。Card，`services/multisim/card/phonebook`。SIM-037。`card/phonebook/`
- 旧代码。[IccDiallingNumbersManager::QueryIccDiallingNumbers](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_dialling_numbers_manager.cpp#L301)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。记录号边界、PIN2 错误、容量、原返回编码。产品线索 卡电话簿及真实 EF。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP41T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_1_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.3-T01、P2.5-T02、P2.6-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.1-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.1-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.1-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.1-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.1-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.1-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.1-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.1-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.1-t02"></a>

### P4.1-T02 PBR/ANR/IAP 多 EF 部分写

- Owner 与任务边界。Card，`services/multisim/card/phonebook`。SIM-038。`card/phonebook/`
- 旧代码。[UsimDiallingNumbersService::StartLoadByPbrFiles](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/usim_dialling_numbers_service.cpp#L130)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。逐步错误、已写字段可见性、重复调用；不补造回滚。产品线索 卡电话簿及真实 EF。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP41T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_1_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.3-T01、P2.5-T02、P2.6-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.1-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.1-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.1-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.1-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.1-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.1-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.1-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.1-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.2-t01"></a>

### P4.2-T01 短信读取与容量

- Owner 与任务边界。Card，`services/multisim/card/sms_storage`。SIM-036。`card/sms_storage/`
- 旧代码。[SimSmsManager::AddSmsToIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L65) · [SimSmsManager::UpdateSmsIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L77) · [SimSmsManager::DelSmsIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L89) · [SimSmsManager::ObtainAllSmsOfIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L101) · [SimSmsController::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_controller.cpp#L30) · [SimSmsController::AddSmsToIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_controller.cpp#L197)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。卡型、空记录、错误索引与实际可用容量。产品线索 真卡短信 EF。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP42T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_2_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.5-T02、P2.6-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.2-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.2-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.2-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.2-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.2-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.2-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.2-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.2-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.2-t02"></a>

### P4.2-T02 短信增删改与满卡

- Owner 与任务边界。Card，`services/multisim/card/sms_storage`。SIM-036。`card/sms_storage/`
- 旧代码。[SimSmsManager::AddSmsToIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L65) · [SimSmsManager::UpdateSmsIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L77) · [SimSmsManager::DelSmsIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L89) · [SimSmsManager::ObtainAllSmsOfIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_manager.cpp#L101) · [SimSmsController::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_controller.cpp#L30) · [SimSmsController::AddSmsToIcc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_sms_controller.cpp#L197)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。满容量、记录变更、异步失败与读回。产品线索 真卡短信 EF。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP42T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_2_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.5-T02、P2.6-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.2-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.2-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.2-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.2-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.2-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.2-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.2-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.2-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.3-t01"></a>

### P4.3-T01 Envelope、Terminal Response、Call Setup

- Owner 与任务边界。Card，`services/multisim/card/stk`。SIM-039, SIM-040。`card/stk/`
- 旧代码。[StkManager::SendEnvelopeCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L52) · [StkManager::SendTerminalResponseCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L63) · [StkManager::SendCallSetupRequestResult](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L84) · [StkController::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L276) · [StkController::OnSendRilSessionEnd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L373) · [StkController::OnIccStateChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L344)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。槽位、卡态、失败返回与 RIL 顺序。产品线索 STK/EXT、原通知。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP43T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_3_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T01。接口 P6.4 事件端口先冻结；真实 STK 通知在产品集成共同验证。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P3.4-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.3-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.3-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.3-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.3-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.3-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.3-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.3-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.3-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.3-t02"></a>

### P4.3-T02 主动事件和 SessionEnd

- Owner 与任务边界。Card，`services/multisim/card/stk`。SIM-039, SIM-040。`card/stk/`
- 旧代码。[StkManager::SendEnvelopeCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L52) · [StkManager::SendTerminalResponseCmd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L63) · [StkManager::SendCallSetupRequestResult](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_manager.cpp#L84) · [StkController::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L276) · [StkController::OnSendRilSessionEnd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L373) · [StkController::OnIccStateChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L344)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。订阅/注销、换卡和迟到事件，验证 STK/EXT 输出。产品线索 STK/EXT、原通知。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP43T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_3_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T01。接口 P6.4 事件端口先冻结；真实 STK 通知在产品集成共同验证。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P3.4-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.3-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.3-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.3-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.3-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.3-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.3-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.3-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.3-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.4-t01"></a>

### P4.4-T01 配置加载、APN 重试与重连

- Owner 与任务边界。Card，`services/multisim/card/carrier/config`。SIM-041, SIM-044, SIM-045。`card/carrier/config/`
- 旧代码。[SimAccountManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_account_manager.cpp#L42) · [OperatorConfigCache::LoadOperatorConfig](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L199) · [OperatorConfigCache::AnnounceOperatorConfigChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L423) · [OperatorConfigCache::notifyInitApnConfigs](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L390) · [PdpProfileRdbHelper::notifyInitApnConfigs](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/pdp_profile_rdb_helper.cpp#L42) · [MultiSimController::SaveImsSwitch](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1956) · [MultiSimController::QueryImsSwitch](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1970) · [SimAccountManager::UpdateImsCapFromChip](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_account_manager.cpp#L134) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。当前用户、缓存缺失、Provider 断连/重连到真实重试责任。产品线索 原配置/APN/芯片能力。
- 测试。已核对名称 RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource、AF2ImsPreference.LegacyProviderContract。以下提案实现并注册后可运行，建议名称 `MigrationP44T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_4_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.6-T01。接口 P6.4 用户/重连事件；P4.5 匹配观察。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.4-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.4-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.4-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.4-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.4-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.4-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.4-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.4-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.4-t02"></a>

### P4.4-T02 IMS 芯片能力观察

- Owner 与任务边界。Card，`services/multisim/card/carrier/config`。SIM-041, SIM-044, SIM-045。`card/carrier/config/`
- 旧代码。[SimAccountManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_account_manager.cpp#L42) · [OperatorConfigCache::LoadOperatorConfig](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L199) · [OperatorConfigCache::AnnounceOperatorConfigChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L423) · [OperatorConfigCache::notifyInitApnConfigs](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_cache.cpp#L390) · [PdpProfileRdbHelper::notifyInitApnConfigs](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/pdp_profile_rdb_helper.cpp#L42) · [MultiSimController::SaveImsSwitch](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1956) · [MultiSimController::QueryImsSwitch](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1970) · [SimAccountManager::UpdateImsCapFromChip](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_account_manager.cpp#L134) · [SimRdbHelper::Insert](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_rdb_helper.cpp#L97)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。区分芯片能力、用户偏好和账户写权，验证重启与重复触发。产品线索 原配置/APN/芯片能力。
- 测试。已核对名称 RealSimPrimary.ImsPreferencePreservesProviderReturnAndReadSource、AF2ImsPreference.LegacyProviderContract。以下提案实现并注册后可运行，建议名称 `MigrationP44T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_4_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.6-T01。接口 P6.4 用户/重连事件；P4.5 匹配观察。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.4-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.4-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.4-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.4-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.4-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.4-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.4-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.4-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.5-t01"></a>

### P4.5-T01 规则解析与 OpKey 匹配

- Owner 与任务边界。Card，`services/multisim/card/carrier/matching`。SIM-019, SIM-042, SIM-056。`card/carrier/matching/`
- 旧代码。[SimFile::ProcessGetSpnCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1591) · [SimFile::ProcessGetSpnShortCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1610) · [SIMUtils::Cphs7bitConvertToString](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) · [SimManager::GetSimEons](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L915) · [SimManager::ObtainSpnCondition](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1166) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFileParse::ParseSpn](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_parse.cpp#L30) · [OperatorConfigLoader::LoadOpKeyOnMccMnc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_loader.cpp#L67) · [OperatorConfigLoader::InsertOpkeyToSimDb](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_loader.cpp#L102) · [SimStateTracker::ProcessSimRecordLoad](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_tracker.cpp#L53) · [CardFileDetectManager::SaveCardFileDetectData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/card_file_detect_manager.cpp#L127) · [CardFileDetectManager::GetAllSimCardInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/card_file_detect_manager.cpp#L148)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。缺字段、规则优先级、MCC/MNC/IMSI/SPN 组合和不匹配。产品线索 真实配置/Provider、用户切换。
- 测试。已核对名称 SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte。以下提案实现并注册后可运行，建议名称 `MigrationP45T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_5_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.4-T02、P2.6-T04。接口 P1.2 只消费观察；P4.5 无权直接写账户 Provider。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.5-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.5-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.5-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.5-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.5-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.5-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.5-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.5-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.5-t02"></a>

### P4.5-T02 卡参数与账户观察

- Owner 与任务边界。Card，`services/multisim/card/carrier/matching`。SIM-019, SIM-042, SIM-056。`card/carrier/matching/`
- 旧代码。[SimFile::ProcessGetSpnCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1591) · [SimFile::ProcessGetSpnShortCphsDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file.cpp#L1610) · [SIMUtils::Cphs7bitConvertToString](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_utils.cpp#L234) · [SimManager::GetSimEons](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L915) · [SimManager::ObtainSpnCondition](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1166) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [SimFileParse::ParseSpn](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_parse.cpp#L30) · [OperatorConfigLoader::LoadOpKeyOnMccMnc](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_loader.cpp#L67) · [OperatorConfigLoader::InsertOpkeyToSimDb](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/operator_config_loader.cpp#L102) · [SimStateTracker::ProcessSimRecordLoad](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_tracker.cpp#L53) · [CardFileDetectManager::SaveCardFileDetectData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/card_file_detect_manager.cpp#L127) · [CardFileDetectManager::GetAllSimCardInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/card_file_detect_manager.cpp#L148)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。观察带来源/代次；仅 Account 接纳落库，验证用户切换与旧观察。产品线索 真实配置/Provider、用户切换。
- 测试。已核对名称 SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte。以下提案实现并注册后可运行，建议名称 `MigrationP45T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_5_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.4-T02、P2.6-T04。接口 P1.2 只消费观察；P4.5 无权直接写账户 Provider。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.5-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.5-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.5-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.5-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.5-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.5-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.5-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.5-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.6-t01"></a>

### P4.6-T01 ARA-M 规则与证书匹配

- Owner 与任务边界。Card，`services/multisim/card/carrier/privilege`。SIM-043。`card/carrier/privilege/`
- 旧代码。[IccOperatorPrivilegeController::HasOperatorPrivileges](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_operator_privilege_controller.cpp#L198) · [IccOperatorPrivilegeController::HasOperatorPrivileges](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_operator_privilege_controller.cpp#L205)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。空/坏 TLV、规则顺序、身份和权限输出。产品线索 真通道与权限/证书。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP46T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_6_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.4-T02、P5.1-T02。接口 与 P5.1 先冻结通道契约和资源键；消费任务合入依赖 P5.1-T02。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.6-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.6-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.6-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.6-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.6-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.6-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.6-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.6-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p4.6-t02"></a>

### P4.6-T02 ARA-M 通道与退订

- Owner 与任务边界。Card，`services/multisim/card/carrier/privilege`。SIM-043。`card/carrier/privilege/`
- 旧代码。[IccOperatorPrivilegeController::HasOperatorPrivileges](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_operator_privilege_controller.cpp#L198) · [IccOperatorPrivilegeController::HasOperatorPrivileges](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/icc_operator_privilege_controller.cpp#L205)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。资源共享、失败关闭、重入与换卡，设备结束后复用。产品线索 真通道与权限/证书。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP46T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p4_6_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.4-T02、P5.1-T02。接口 与 P5.1 先冻结通道契约和资源键；消费任务合入依赖 P5.1-T02。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p4.6-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.6-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p4.6-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.6-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p4.6-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.6-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p4.6-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P4.6-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p5.1-t01"></a>

### P5.1-T01 开通道与同 AID 复用

- Owner 与任务边界。Card，`services/multisim/card/esim/channel`。SIM-048, SIM-052。`card/esim/channel/`
- 旧代码。[EsimFile::ObtainChannelSuccessExclusive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [EsimFile::ObtainChannelSuccessAllowSameAidReuse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L107) · [EsimFile::ProcessEsimOpenChannelDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L391) · [EsimFile::SyncCloseChannel](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L134) · [EsimFile::SendApduData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L1608) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450) · [EsimFile::ProcessListNotifications](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2276)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。失败也结清等待；迟到成功走原清理，通道合法性另验。产品线索 eUICC/ARA-M 真实资源关系。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP51T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p5_1_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T02、P2.2-T02。接口 与 P4.6 先冻结同一通道契约，通道层无需等待 ARA-M 业务。 后继 P2.7-T01、P5.1-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P3.4-T01、P6.6-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p5.1-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.1-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p5.1-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.1-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p5.1-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.1-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p5.1-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.1-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p5.1-t02"></a>

### P5.1-T02 APDU 与关闭

- Owner 与任务边界。Card，`services/multisim/card/esim/channel`。SIM-048, SIM-052。`card/esim/channel/`
- 旧代码。[EsimFile::ObtainChannelSuccessExclusive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [EsimFile::ObtainChannelSuccessAllowSameAidReuse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L107) · [EsimFile::ProcessEsimOpenChannelDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L391) · [EsimFile::SyncCloseChannel](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L134) · [EsimFile::SendApduData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L1608) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450) · [EsimFile::ProcessListNotifications](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2276)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。真实资源共享、分片、失败 Close、晚 Close、重复 Stop。产品线索 eUICC/ARA-M 真实资源关系。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP51T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p5_1_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.1-T02、P2.2-T02、P5.1-T01。接口 与 P4.6 先冻结同一通道契约，通道层无需等待 ARA-M 业务。 后继 P2.7-T01、P4.6-T01、P4.6-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.2-T02、P3.1-T01、P3.1-T02、P3.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p5.1-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.1-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p5.1-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.1-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p5.1-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.1-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p5.1-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.1-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p5.2-t01"></a>

### P5.2-T01 EID、库存、Port 及通知

- Owner 与任务边界。Card，`services/multisim/card/esim/profile`。SIM-047, SIM-051, SIM-052, SIM-053, SIM-054。`card/esim/profile/`
- 旧代码。[EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450) · [EsimManager::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L108) · [EsimManager::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L476) · [EsimManager::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L301) · [EsimManager::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L573) · [EsimManager::SwitchToProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L311) · [EsimManager::SwitchToProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L578) · [EsimManager::SetProfileNickname](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L323) · [EsimManager::SetProfileNickname](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L584) · [EsimFile::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L832) · [EsimFile::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2706)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。正常与低优先级对象、空库存、换端口和回读一致。产品线索 真 eUICC、标签/偏好协议。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP52T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p5_2_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P5.1-T01、P5.1-T02。接口 P1.3 资料键及 P3.2/P3.3 角色/偏好契约；产品联验在 P7。 后继 P2.7-T01、P5.4-T01、P5.4-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p5.2-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.2-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p5.2-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.2-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p5.2-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.2-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p5.2-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.2-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p5.2-t02"></a>

### P5.2-T02 Profile 变更及恢复键

- Owner 与任务边界。Card，`services/multisim/card/esim/profile`。SIM-047, SIM-051, SIM-052, SIM-053, SIM-054。`card/esim/profile/`
- 旧代码。[EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450) · [EsimManager::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L108) · [EsimManager::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L476) · [EsimManager::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L301) · [EsimManager::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L573) · [EsimManager::SwitchToProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L311) · [EsimManager::SwitchToProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L578) · [EsimManager::SetProfileNickname](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L323) · [EsimManager::SetProfileNickname](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L584) · [EsimFile::DisableProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L832) · [EsimFile::DeleteProfile](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2706)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。Switch/Disable/Delete/Nickname、两槽恢复键、取消/地址/Reset；原 66250 事实留外仓。产品线索 真 eUICC、标签/偏好协议。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP52T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p5_2_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P5.1-T01、P5.1-T02。接口 P1.3 资料键及 P3.2/P3.3 角色/偏好契约；产品联验在 P7。 后继 P2.7-T01、P5.4-T01、P5.4-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p5.2-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.2-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p5.2-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.2-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p5.2-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.2-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p5.2-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.2-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p5.3-t01"></a>

### P5.3-T01 认证与 Prepare

- Owner 与任务边界。Card，`services/multisim/card/esim/provisioning`。SIM-046, SIM-049, SIM-050, SIM-054。`card/esim/provisioning/`
- 旧代码。[EsimServiceClient::GetProxy](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L65) · [EsimServiceClientCallback::OnLoadSystemAbilitySuccess](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L33) · [EsimServiceClientCallback::OnLoadSystemAbilityFail](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L42) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L344) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L595) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L234) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L537) · [EsimFile::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2967) · [EsimFile::ProcessAuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L3036) · [EsimFile::ProcessLoadBoundProfilePackage](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2114) · [EsimFile::RealProcessLoadBoundProfilePackageDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2181) · [EsimManager::PublishEsimProfileChange](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L419)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。错误映射、结果关联、请求源；敏感载荷不落诊断。产品线索 66250 唯一主编排和原生安装证据。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP53T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p5_3_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.4-T02、P5.1-T01、P5.1-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P5.4-T01、P5.4-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p5.3-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.3-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p5.3-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.3-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p5.3-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.3-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p5.3-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.3-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p5.3-t02"></a>

### P5.3-T02 BPP 解析及分片安装

- Owner 与任务边界。Card，`services/multisim/card/esim/provisioning`。SIM-046, SIM-049, SIM-050, SIM-054。`card/esim/provisioning/`
- 旧代码。[EsimServiceClient::GetProxy](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L65) · [EsimServiceClientCallback::OnLoadSystemAbilitySuccess](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L33) · [EsimServiceClientCallback::OnLoadSystemAbilityFail](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/esim_service_client.cpp#L42) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L344) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L595) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L234) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L537) · [EsimFile::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2967) · [EsimFile::ProcessAuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L3036) · [EsimFile::ProcessLoadBoundProfilePackage](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2114) · [EsimFile::RealProcessLoadBoundProfilePackageDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L2181) · [EsimManager::PublishEsimProfileChange](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L419)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。中途失败、旧结果、完成回执；外部任务由现有任务 Owner 驱动。产品线索 66250 唯一主编排和原生安装证据。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP53T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p5_3_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P2.4-T02、P5.1-T01、P5.1-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P5.4-T01、P5.4-T02、P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P3.2-T01、P3.2-T02、P6.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p5.3-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.3-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p5.3-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.3-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p5.3-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.3-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p5.3-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.3-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p5.4-t01"></a>

### P5.4-T01 本地双返回及 Profile 事件

- Owner 与任务边界。Card，`services/multisim/card/esim`。SIM-047, SIM-048, SIM-049, SIM-050, SIM-051, SIM-052, SIM-053, SIM-054, SIM-057。`card/esim/` 根部，复用现有 LocalCardRequests/ProfileRequests/LegacyProfileResult；其他 Owner 修改归对应目录预算
- 旧代码。[EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450) · [EsimFile::ObtainChannelSuccessExclusive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [EsimFile::ObtainChannelSuccessAllowSameAidReuse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L107) · [EsimFile::ProcessEsimOpenChannelDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L391) · [EsimFile::SyncCloseChannel](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L134) · [EsimFile::SendApduData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L1608) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L344) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L595) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L234) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L537)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。区分上层成功与卡侧效果，关闭回调和迟到通知。产品线索 eSIM/vSIM/通信共享/EXT 外部调用者。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP54T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p5_4_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P3.3-T01、P3.3-T02、P3.5-T01、P3.5-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p5.4-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.4-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p5.4-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.4-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p5.4-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.4-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p5.4-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.4-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p5.4-t02"></a>

### P5.4-T02 外仓协作

- Owner 与任务边界。Card，`services/multisim/card/esim`。SIM-047, SIM-048, SIM-049, SIM-050, SIM-051, SIM-052, SIM-053, SIM-054, SIM-057。`card/esim/` 根部，复用现有 LocalCardRequests/ProfileRequests/LegacyProfileResult；其他 Owner 修改归对应目录预算
- 旧代码。[EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L35) · [EsimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L450) · [EsimFile::ObtainChannelSuccessExclusive](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L77) · [EsimFile::ObtainChannelSuccessAllowSameAidReuse](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L107) · [EsimFile::ProcessEsimOpenChannelDone](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L391) · [EsimFile::SyncCloseChannel](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L134) · [EsimFile::SendApduData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_file.cpp#L1608) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L344) · [EsimManager::AuthenticateServer](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L595) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L234) · [EsimManager::PrepareDownload](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L537)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。66250/vSIM/厂商 Hook 及通信共享触发时验证真实权属和外部回包。产品线索 eSIM/vSIM/通信共享/EXT 外部调用者。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP54T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p5_4_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P3.3-T01、P3.3-T02、P3.5-T01、P3.5-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p5.4-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.4-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p5.4-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.4-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p5.4-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.4-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p5.4-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P5.4-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.1-t01"></a>

### P6.1-T01 启动发布、部分就绪与额外槽

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure/assembly`。SIM-001, SIM-002, SIM-003, SIM-004, SIM-034, SIM-059。`infrastructure/assembly/`：SimModuleFactory、PrimaryHostLifecycle、HostPorts、SlotCatalog
- 旧代码。[CoreService::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L92) · [SimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L70) · [SimManager::InitBaseManager](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L140) · [SimManager::InitTelExtraModule](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L122) · [CoreManagerInner::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/core_manager_inner.cpp#L40) · [CoreService::OnStop](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L144) · [CoreServiceSim::WaitForAcceptedCallsDrained](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L65) · [SimManager::Stop](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1807) · [MultiSimMonitor::Shutdown](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L916) · [SimStateHandle::GetSimCardData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L640) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [CoreServiceStub::OnGetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L2003)
- 优先核对文件。[services/multisim/infrastructure/assembly/sim_module_factory.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp)、[services/multisim/infrastructure/assembly/slot_catalog.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/slot_catalog.cpp)
- 验收断言。Core→RIL→SIM→搜网的依赖，初始化中断和调用可见性。产品线索 Core/SA/共享 RIL/实际销毁。
- 测试。已核对名称 AF2Module.FactoryPublishesRealTopologyAndRunsC0、AF2Reload.LaterAttemptAndStopPreventAnInFlightReadFromPublishing、PrimaryEntry.ThirdSlotVisibilityFollowsCaller、TargetRealSimCount.ThirdSlotVisibilityFollowsCaller、AF2Data.AuthorizationPrecedesMissingCardAndMissingBinding。以下提案实现并注册后可运行，建议名称 `MigrationP61T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p6_1_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P6.1-T02、P6.2-T01、P6.3-T02、P7.3。同 Wave 同层其他 Owner 候选 —。
- 验收状态。`PRODUCT_GATED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p6.1-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.1-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.1-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.1-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.1-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.1-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.1-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.1-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.1-t02"></a>

### P6.1-T02 生产 Stop/Drain/重建

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure/assembly`。SIM-001, SIM-002, SIM-003, SIM-004, SIM-034, SIM-059。`infrastructure/assembly/`：SimModuleFactory、PrimaryHostLifecycle、HostPorts、SlotCatalog
- 旧代码。[CoreService::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L92) · [SimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L70) · [SimManager::InitBaseManager](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L140) · [SimManager::InitTelExtraModule](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L122) · [CoreManagerInner::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/core_manager_inner.cpp#L40) · [CoreService::OnStop](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L144) · [CoreServiceSim::WaitForAcceptedCallsDrained](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L65) · [SimManager::Stop](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1807) · [MultiSimMonitor::Shutdown](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L916) · [SimStateHandle::GetSimCardData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L640) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [CoreServiceStub::OnGetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L2003)
- 优先核对文件。[services/multisim/infrastructure/assembly/sim_module_factory.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/sim_module_factory.cpp)、[services/multisim/infrastructure/assembly/slot_catalog.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/slot_catalog.cpp)
- 验收断言。关闭新准入、已接纳工作与共享宿主资源，验证同进程重建及无旧回调写入。产品线索 Core/SA/共享 RIL/实际销毁。
- 测试。已核对名称 AF2Module.FactoryPublishesRealTopologyAndRunsC0、AF2Reload.LaterAttemptAndStopPreventAnInFlightReadFromPublishing、PrimaryEntry.ThirdSlotVisibilityFollowsCaller、TargetRealSimCount.ThirdSlotVisibilityFollowsCaller、AF2Data.AuthorizationPrecedesMissingCardAndMissingBinding。以下提案实现并注册后可运行，建议名称 `MigrationP61T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p6_1_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P6.1-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P6.2-T01、P7.3。同 Wave 同层其他 Owner 候选 —。
- 验收状态。`PRODUCT_GATED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p6.1-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.1-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.1-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.1-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.1-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.1-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.1-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.1-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.2-t01"></a>

### P6.2-T01 条件源和库导出

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure/assembly/exports`。SIM-001, SIM-059。`infrastructure/assembly/exports/`
- 旧代码。[CoreService::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L92) · [SimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L70) · [SimManager::InitBaseManager](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L140) · [SimManager::InitTelExtraModule](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L122) · [CoreManagerInner::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/core_manager_inner.cpp#L40)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。开闭 eSIM/vSIM、原构造/销毁 ABI、符号、CFI 及实际链接输入。产品线索 原生工具链/批准 G2b SO。
- 测试。已核对名称 AF2Module.FactoryPublishesRealTopologyAndRunsC0。以下提案实现并注册后可运行，建议名称 `MigrationP62T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p6_2_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P6.1-T01、P6.1-T02。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 —。
- 验收状态。`PRODUCT_GATED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p6.2-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.2-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.2-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.2-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.2-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.2-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.2-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.2-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.3-t01"></a>

### P6.3-T01 调用方可见槽数及权限

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure/compatibility/api`。SIM-003, SIM-004。`infrastructure/compatibility/api/`：LegacySimFacade、各旧入口
- 旧代码。[CoreServiceStub::OnGetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L2003) · [CoreService::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L1175) · [CoreServiceSim::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L1656) · [CoreServiceSim::GetSimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L149) · [MultiSimController::GetSimAccountInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1220) · [SimManager::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1735) · [SimManager::IsValidSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1374) · [SimManager::GetMaxSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1720) · [SimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L70)
- 优先核对文件。[services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp)
- 验收断言。0/2/3/厂商原值、无 Manager、三槽授权交替；复用 ReadForCaller。产品线索 原 IPC、Provider/平台、Feature。
- 测试。已核对名称 PrimaryEntry.ThirdSlotVisibilityFollowsCaller、TargetRealSimCount.ThirdSlotVisibilityFollowsCaller、AF2Data.AuthorizationPrecedesMissingCardAndMissingBinding。以下提案实现并注册后可运行，建议名称 `复用原用例或按产品补证`。建议文件 `—`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 已完成的 Architecture Ready。接口 由每个 Owner 冻结接口行为；实际接线按已完结能力逐入口联验。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.1-T01、P2.1-T02、P2.2-T01、P2.2-T02、P2.4-T01、P2.4-T02。
- 验收状态。`REUSE_HOST_SAMPLE_PRODUCT_OPEN`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。可见槽范围的 Both 已按实际 Caller 对照，真实无 Manager、EXT 与 IPC 权限证据仍开放。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p6.3-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.3-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.3-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.3-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.3-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.3-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.3-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.3-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.3-t02"></a>

### P6.3-T02 真实 SA/IPC/ANI/EXT 兼容桥

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure/compatibility/api`。SIM-003, SIM-022, SIM-032, SIM-046, SIM-057, SIM-059, SIM-061。`infrastructure/compatibility/api/`：LegacySimFacade、各旧入口
- 旧代码。[CoreServiceStub::OnGetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L2003) · [CoreService::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service.cpp#L1175) · [CoreServiceSim::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L1656) · [CoreServiceSim::GetSimState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L149) · [MultiSimController::GetSimAccountInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1220) · [CoreServiceStub::OnGetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L820) · [CoreServiceSim::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L347) · [SimManager::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L691) · [MultiSimController::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L897) · [MultiSimController::GetSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L915) · [MultiSimController::GetTargetSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1270) · [SimManager::RegisterCoreNotify](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1306)
- 优先核对文件。[services/multisim/infrastructure/compatibility/api/legacy_account_entry.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/legacy_account_entry.cpp)、[services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp)
- 验收断言。检查 Stub/Proxy、App UID、ArkTS isSupported、错误映射与工厂重置仍在搜网。产品线索 原 IPC、Provider/平台、Feature。
- 测试。已核对名称 PrimaryEntry.ThirdSlotVisibilityFollowsCaller、TargetRealSimCount.ThirdSlotVisibilityFollowsCaller、AF2Data.AuthorizationPrecedesMissingCardAndMissingBinding、RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind、AF2Reload.SparseAccountsRebindToTheObservedApplications、AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding。以下提案实现并注册后可运行，建议名称 `MigrationP63T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p6_3_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P6.1-T01。接口 由每个 Owner 冻结接口行为；实际接线按已完结能力逐入口联验。 后继 P7.3。同 Wave 同层其他 Owner 候选 —。
- 验收状态。`PRODUCT_GATED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p6.3-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.3-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.3-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.3-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.3-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.3-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.3-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.3-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.4-t01"></a>

### P6.4-T01 通知与回调死亡

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure/compatibility/events`。SIM-032, SIM-033, SIM-040, SIM-054。`infrastructure/compatibility/events/`
- 旧代码。[SimManager::RegisterCoreNotify](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1306) · [SimStateHandle::ProcessIccCardState](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L404) · [SimFileManager::Init](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_file_manager.cpp#L60) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [CoreManagerInner::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/frameworks/native/src/core_manager_inner.cpp#L40) · [MultiSimMonitor::RegisterSimAccountCallback](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L725) · [MultiSimMonitor::UnregisterSimAccountCallback](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L764) · [MultiSimMonitor::NotifySimAccountChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L800) · [StkController::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L276) · [StkController::OnSendRilSessionEnd](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L373) · [StkController::OnIccStateChanged](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/stk_controller.cpp#L344) · [EsimManager::PublishEsimProfileChange](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/esim_manager.cpp#L419)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。原注册/反注册、重复通知、静默死亡、排队事件及原六类输出。产品线索 Registry/CES/Hub/SA。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP64T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p6_4_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 已完成的 Architecture Ready。接口 STK、Account、eSIM 等 Owner 固定事件形状与偏序；平台桥归 Infrastructure。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.1-T01、P2.1-T02、P2.2-T01、P2.2-T02、P2.4-T01、P2.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。Observer、watcher 与登记快照定向核对。真实 Binder 死亡、Registry 重连和六类输出偏序待补。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p6.4-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.4-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.4-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.4-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.4-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.4-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.4-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.4-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.4-t02"></a>

### P6.4-T02 用户切换、重连和诊断

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure/compatibility/events`。SIM-034, SIM-035, SIM-060。`infrastructure/compatibility/events/`
- 旧代码。[MultiSimMonitor::InitListener](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L483) · [MultiSimMonitor::SubscribeDataShareReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L548) · [MultiSimMonitor::OnDataShareReady](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L573) · [MultiSimMonitor::InitData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L324) · [SimStateTracker::ProcessSimRecordLoad](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_tracker.cpp#L53) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L53) · [TelephonyDataHelper::CreateSimHelper](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/telephony_data_helper.cpp#L63) · [MultiSimMonitor::OnUserSwitched](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L645) · [MultiSimMonitor::UpdateAllSimData](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_monitor.cpp#L635) · [CoreServiceDumpHelper::Dump](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_dump_helper.cpp#L26) · [SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850)
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。验证 DataShare ready、常用/非主用户、SIM/OPKEY URI、重连恢复及匿名化。产品线索 Registry/CES/Hub/SA。
- 测试。已核对名称 待核对。以下提案实现并注册后可运行，建议名称 `MigrationP64T02.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p6_4_t02_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P1.2-T02。接口 STK、Account、eSIM 等 Owner 固定事件形状与偏序；平台桥归 Infrastructure。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.4-T01、P1.4-T02、P2.6-T03、P3.2-T01、P3.2-T02、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.4-T01、P4.4-T02、P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p6.4-t02-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.4-T02"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.4-t02-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.4-T02"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.4-t02-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.4-T02"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.4-t02-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.4-T02"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.5-t01"></a>

### P6.5-T01 FFRT/Binder 原等待和效果收据

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure/request`。SIM-058。`infrastructure/request/`：RuntimeOperationStore、RequestContext/Ref
- 旧代码。[SimStateHandle::ProcessEvent](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_handle.cpp#L850) · [SimStateManager::UnlockPin](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_state_manager.cpp#L199) · [RadioProtocolController::ProcessSetRadioProtocolTimeout](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/radio_protocol_controller.cpp#L251) · [TelRilBase::CreateTelRilRequest](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/tel_ril/src/tel_ril_base.cpp#L47)
- 优先核对文件。[services/multisim/infrastructure/request/runtime_operation_store.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/request/runtime_operation_store.cpp)
- 验收断言。投递拒绝、超时、早回、晚回、重复回包、Stop，区分客户端结束与设备完成。产品线索 FFRT/Binder/真实回调。
- 测试。已核对名称 TargetRadioReceipt.EarlyDeliveryCannotOverwriteOriginalSubmitResult。以下提案实现并注册后可运行，建议名称 `MigrationP65T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p6_5_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 已完成的 Architecture Ready。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.1-T01、P1.1-T02、P2.1-T01、P2.1-T02、P2.2-T01、P2.2-T02、P2.4-T01、P2.4-T02。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。

- 最终收口。队列拒绝、接纳帧与原票收据已获部分 Host 证据。等待实际单位、Binder 及设备退出须独立验收。 [实际结果](SIM_Multisim_Migration_Change_Report.md#batch-2d-final-closure)。

<a id="p6.5-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.5-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.5-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.5-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.5-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.5-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.5-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.5-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p6.6-t01"></a>

### P6.6-T01 纯身份类型及 ABI 消费者

- Owner 与任务边界。Infrastructure，`services/multisim/infrastructure`。SIM-004, SIM-022。`infrastructure/` 根部：sim_identity.h 等必要纯类型
- 旧代码。[CoreServiceSim::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L1656) · [SimManager::GetRealSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1735) · [SimManager::IsValidSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1374) · [SimManager::GetMaxSimCount](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L1720) · [SimManager::OnInit](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L70) · [CoreServiceStub::OnGetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_stub.cpp#L820) · [CoreServiceSim::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/core/src/core_service_sim.cpp#L347) · [SimManager::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/sim_manager.cpp#L691) · [MultiSimController::GetSlotId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L897) · [MultiSimController::GetSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L915) · [MultiSimController::GetTargetSimId](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1270) · [MultiSimController::GetSimAccountInfo](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/sim/src/multi_sim_controller.cpp#L1220)
- 优先核对文件。[services/multisim/infrastructure/assembly/slot_catalog.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/assembly/slot_catalog.cpp)、[services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp)
- 验收断言。稀疏 ID、负槽、内部身份不穿越兼容边界，验证 ABI 和包含方向。产品线索 兼容 ABI 与原调用者。
- 测试。已核对名称 PrimaryEntry.ThirdSlotVisibilityFollowsCaller、TargetRealSimCount.ThirdSlotVisibilityFollowsCaller、RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind、AF2Reload.SparseAccountsRebindToTheObservedApplications、AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding。以下提案实现并注册后可运行，建议名称 `MigrationP66T01.PreservesCharacterizedBehavior`。建议文件 `services/multisim/test/cases/target/migration/p6_6_t01_test.cpp`。新增测试文件登记交构建维护人，必要共享用例交双后端维护人。
- 依赖。硬前置 P1.1-T01。接口 复用现有契约，新增共享接口先由相应维护者冻结。 后继 P7.3。同 Wave 同层其他 Owner 候选 P1.1-T03、P1.2-T01、P1.3-T01、P1.3-T02、P2.3-T01、P2.3-T02、P2.5-T01、P3.4-T01、P4.3-T01、P4.3-T02、P5.1-T01。
- 验收状态。`PLANNED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p6.6-t01-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.6-T01"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p6.6-t01-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.6-T01"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p6.6-t01-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.6-T01"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p6.6-t01-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P6.6-T01"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p7.1"></a>

### P7.1 核对全配置能力和未装配源

- Owner 与任务边界。Infrastructure，`services/multisim/`。SIM-062。现有 GN/产品接入与各业务 Owner
- 旧代码。见关联 SIM 记录的历史锚点，当前方法需人工补定位。
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。逐项双向签定来源；SIM-062 的支持态需负责人裁决。。产品线索 逐项双向签定来源；SIM-062 的支持态需负责人裁决。。
- 测试。复用适用的已注册回归，并按产品配置补证。先核对条件源、能力矩阵和 SIM-062，记录全配置启用证据及负责人裁决。
- 依赖。硬前置 已完成的 Architecture Ready。接口 各 WU 唯一维护者及产品接口 后继 P7.2、P7.3。同 Wave 同层其他 Owner 候选 —。
- 验收状态。`PRODUCT_GATED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p7.1-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.1"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p7.1-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.1"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p7.1-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.1"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p7.1-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.1"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p7.2"></a>

### P7.2 分 WU 验收、写权切换与旧入口退出

- Owner 与任务边界。跨 Owner，`services/multisim/`。SIM-001, SIM-002, SIM-003, SIM-004, SIM-005, SIM-006, SIM-007, SIM-008, SIM-009, SIM-010, SIM-011, SIM-012, SIM-013, SIM-014, SIM-015, SIM-016, SIM-017, SIM-018, SIM-019, SIM-020, SIM-021, SIM-022, SIM-023, SIM-024, SIM-025, SIM-026, SIM-027, SIM-028, SIM-029, SIM-030, SIM-031, SIM-032, SIM-033, SIM-034, SIM-035, SIM-036, SIM-037, SIM-038, SIM-039, SIM-040, SIM-041, SIM-042, SIM-043, SIM-044, SIM-045, SIM-046, SIM-047, SIM-048, SIM-049, SIM-050, SIM-051, SIM-052, SIM-053, SIM-054, SIM-055, SIM-056, SIM-057, SIM-058, SIM-059, SIM-060, SIM-061, SIM-062。现有 GN/产品接入与各业务 Owner
- 旧代码。见关联 SIM 记录的历史锚点，当前方法需人工补定位。
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。按批准切换顺序关旧写、执行、后台、恢复与重试；证明启动、常态、失败、重启及回退期间始终单写。。产品线索 按批准切换顺序关旧写、执行、后台、恢复与重试；证明启动、常态、失败、重启及回退期间始终单写。。
- 测试。复用适用的已注册回归，并按产品配置补证。接收 P7.3 候选证据。批准后按 WU 试切并记录真实写权、唯一执行、异常、重启与回退，完成后交 P7.4。
- 依赖。硬前置 P7.1、P7.3。接口 各 WU 唯一维护者及产品接口 后继 P7.4。同 Wave 同层其他 Owner 候选 —。
- 验收状态。`PRODUCT_GATED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p7.2-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.2"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p7.2-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.2"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p7.2-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.2"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p7.2-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.2"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p7.3"></a>

### P7.3 真实产品组合回归

- Owner 与任务边界。跨 Owner，`services/multisim/`。SIM-001, SIM-002, SIM-003, SIM-004, SIM-005, SIM-006, SIM-007, SIM-008, SIM-009, SIM-010, SIM-011, SIM-012, SIM-013, SIM-014, SIM-015, SIM-016, SIM-017, SIM-018, SIM-019, SIM-020, SIM-021, SIM-022, SIM-023, SIM-024, SIM-025, SIM-026, SIM-027, SIM-028, SIM-029, SIM-030, SIM-031, SIM-032, SIM-033, SIM-034, SIM-035, SIM-036, SIM-037, SIM-038, SIM-039, SIM-040, SIM-041, SIM-042, SIM-043, SIM-044, SIM-045, SIM-046, SIM-047, SIM-048, SIM-049, SIM-050, SIM-051, SIM-052, SIM-053, SIM-054, SIM-055, SIM-056, SIM-057, SIM-058, SIM-059, SIM-060, SIM-061, SIM-062。现有 GN/产品接入与各业务 Owner
- 旧代码。见关联 SIM 记录的历史锚点，当前方法需人工补定位。
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。通过 OHOS/ABI/CFI、Provider、RIL/HDI、SA/IPC、HIL、外仓联验；提供配置和逐 WU 证据。。产品线索 通过 OHOS/ABI/CFI、Provider、RIL/HDI、SA/IPC、HIL、外仓联验；提供配置和逐 WU 证据。。
- 测试。复用适用的已注册回归，并按产品配置补证。切换前先完成原生影子或候选联验并签出逐 WU 证据供 P7.2。试切后的真实路径、写权与回退记录进入 P7.2 退出证据。
- 依赖。硬前置 P7.1、P1.1-T01、P1.1-T02、P1.1-T03、P1.2-T01、P1.2-T02、P1.3-T01、P1.3-T02、P1.4-T01、P1.4-T02、P2.1-T01、P2.1-T02、P2.2-T01、P2.2-T02、P2.3-T01、P2.3-T02、P2.4-T01、P2.4-T02、P2.5-T01、P2.5-T02、P2.6-T01、P2.6-T02、P2.6-T03、P2.6-T04、P2.7-T01、P3.1-T01、P3.1-T02、P3.2-T01、P3.2-T02、P3.3-T01、P3.3-T02、P3.4-T01、P3.4-T02、P3.5-T01、P3.5-T02、P4.1-T01、P4.1-T02、P4.2-T01、P4.2-T02、P4.3-T01、P4.3-T02、P4.4-T01、P4.4-T02、P4.5-T01、P4.5-T02、P4.6-T01、P4.6-T02、P5.1-T01、P5.1-T02、P5.2-T01、P5.2-T02、P5.3-T01、P5.3-T02、P5.4-T01、P5.4-T02、P6.1-T01、P6.1-T02、P6.2-T01、P6.3-T01、P6.3-T02、P6.4-T01、P6.4-T02、P6.5-T01、P6.6-T01。接口 各 WU 唯一维护者及产品接口 后继 P7.2。同 Wave 同层其他 Owner 候选 —。
- 验收状态。`PRODUCT_GATED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p7.3-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.3"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p7.3-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.3"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p7.3-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.3"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p7.3-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.3"].prompts["T4"]`。按该阶段范围和前置执行。

<a id="p7.4"></a>

### P7.4 整个替代闭环后的构建和文档清理

- Owner 与任务边界。Infrastructure，`services/multisim/`。SIM-001, SIM-002, SIM-003, SIM-004, SIM-005, SIM-006, SIM-007, SIM-008, SIM-009, SIM-010, SIM-011, SIM-012, SIM-013, SIM-014, SIM-015, SIM-016, SIM-017, SIM-018, SIM-019, SIM-020, SIM-021, SIM-022, SIM-023, SIM-024, SIM-025, SIM-026, SIM-027, SIM-028, SIM-029, SIM-030, SIM-031, SIM-032, SIM-033, SIM-034, SIM-035, SIM-036, SIM-037, SIM-038, SIM-039, SIM-040, SIM-041, SIM-042, SIM-043, SIM-044, SIM-045, SIM-046, SIM-047, SIM-048, SIM-049, SIM-050, SIM-051, SIM-052, SIM-053, SIM-054, SIM-055, SIM-056, SIM-057, SIM-058, SIM-059, SIM-060, SIM-061, SIM-062。现有 GN/产品接入与各业务 Owner
- 旧代码。见关联 SIM 记录的历史锚点，当前方法需人工补定位。
- 优先核对文件。该切片的生产实现待取证，预期目录见上。
- 验收断言。重扫各配置与消费者，排除 Legacy 业务仍在生产链接，验证发布及升级回退。。产品线索 重扫各配置与消费者，排除 Legacy 业务仍在生产链接，验证发布及升级回退。。
- 测试。复用适用的已注册回归，并按产品配置补证。以 P7.2 完整退出及对应产品回归为输入，核对清理和独立离线差分的固定 Legacy 基线。
- 依赖。硬前置 P7.2。接口 各 WU 唯一维护者及产品接口 后继 见 P7 组合验收。同 Wave 同层其他 Owner 候选 —。
- 验收状态。`PRODUCT_GATED`。具体允许、禁止范围和命令见对应提示词。拟新增文件及接口需先经过 T1 核实行为。


<a id="p7.4-t1"></a>

- **T1** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.4"].prompts["T1"]`。按该阶段范围和前置执行。

<a id="p7.4-t2"></a>

- **T2** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.4"].prompts["T2"]`。按该阶段范围和前置执行。

<a id="p7.4-t3"></a>

- **T3** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.4"].prompts["T3"]`。按该阶段范围和前置执行。

<a id="p7.4-t4"></a>

- **T4** [任务 JSON](SIM_Multisim_Migration_Tasks.json) 中读取 `tasks["P7.4"].prompts["T4"]`。按该阶段范围和前置执行。

## 生产与产品闭环

| 证据 | 最低内容 |
|---|---|
| Host | 精确/全量用例与二进制来源；Both 比较两个独立后端；Oracle 固定输入和具体获批分支。 |
| OHOS 原生与 SO/ABI/CFI | 匹配官方树、各 Feature 构建、符号、加载与销毁，检查根图无双实现。 |
| Provider | 真实 DataShare、权限、SIM/OPKEY URI、用户切换、提交/读回因果、故障和连接关闭。 |
| RIL/HDI | 实际成员、路由、串号、会话、终止证据以及可安全复用资源的判据。 |
| SA/IPC | 真实 Proxy/Stub、调用者 UID/能力、注册/死亡和权限判定顺序。 |
| 真实设备/HIL | 覆盖拓扑、换卡、重启、超时晚回、eSIM Profile 通信共享与完整旧执行者退出。 |
| 写权切换 | 按 WU-01～09 逐键表及授权，把旧入口、后台、初始化、恢复、执行和重试纳入同一批准序列。 |

### WU-01 当前/历史账户、Reload 与账户容器

- 状态 `LEGACY_ACTIVE`。适用 SIM-020～022、034～035、056。[WU-01](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L511)
- 旧写点与退出。当前/全量账户容器；GetListFromDataBase/GetAllListFromDataBase、SortCache/SortAllCache；初始化、Monitor RefreshData/UpdateAllSimData、Controller 重查事件、卡探测触发这些入口 [E85](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#e85)。全量重载不再直接赋值旧容器；排序/空槽缺省仍按旧规则；旧调用者统一委托后删除旧缓存写权
- Target 写权。T::AcceptAccountSnapshot；A::AcceptRoleSnapshot 接收同一读取中角色片段；应用生成旧布局只读投影。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。
- P1.1-T03。发现原观察、Current/Historical 接纳与 Binding 在同一 T 域；Reload 不能替代原票归因。 [批次 2C](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。
- P2.1-T02。Monitor 完整清理后分别重读 Current/Historical；Target 撤对应 Binding 保留账户。既有 Account 归属继续。 [批次 2D](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。

### WU-02 active 账户字段与激活写入

- 状态 `LEGACY_ACTIVE`。适用 SIM-020、024、031。[WU-02](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L512)
- 旧写点与退出。isActive 账户字段；SimDataBuilder/InitActive、UpdataCacheSetActiveState、SetActiveCommonSim、SetActiveSimSatellite、UpdateDBActiveByIccId、ForgetAllData 的 DB 分支及重载 [E83](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#e83)、[E86](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#e86)、[E55](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#e55)。G3a 必须接管仍留在 G3c 的激活写入口；force 分支不新增 DB/缓存写；设备/缓存/存储三者不合为一个 active
- Target 写权。T::ApplyLegacyActiveStep 分别接受“缓存可见”“持久化结果”；原激活/R执行路径先保留，所有缓存/DB 写请求委托 T。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。
- P1.1-T02。仅建行、ForgetAllData 与条件 active 同桶的交界，单列名称/标签不得夹带 active。 [批次 2B](SIM_Multisim_Migration_Change_Report.md#batch-2b-p1-1-t02)。
- P1.1-T03。只核账户发现 plan 的 active 字段和原列证明；旧会话失效后只结历史。 [批次 2C](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。
- P2.1-T02。按旧槽清理在全局映射或 vSIM 条件下省略 active 列，否则写 ACTIVE，解绑与停用语义独立。 [批次 2D](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。

### WU-03 Voice/SMS 等角色列及初始建行角色

- 状态 `LEGACY_ACTIVE`。适用 SIM-020、025～028。[WU-03](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L513)
- 旧写点与退出。Voice/SMS 角色字段、default*SimId；SetDefaultVoiceSlotId/SetDefaultSmsSlotId、SimDataBuilder/UpdateDataByIccId 的初始角色字段，以及数据库重载 [E24](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#e24)、[E25](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#e25)、[E84](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#e84)。建行不能绕过 A 规则；旧默认设置、重载都改委托；投影在原通知节点前可见后，删旧字段赋值与第二份默认规则
- Target 写权。A::ApplyLegacyRoleStep/BuildInitialRoleFields；T 只接收 A 发出的版本化角色投影；I 执行既有字段写。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。
- P1.1-T03。A 的原票角色预留及精确收据，未知保留 token，已失效用 historicalOnly。 [批次 2C](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。

### WU-04 Primary/Data 参数及偏好、恢复

- 状态 `LEGACY_ACTIVE`。适用 SIM-020、024、027～030、051。[WU-04](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L514)
- 旧写点与退出。CoreServiceSim 的 SetPrimarySlotId、SetActiveSim 和 EsimManager::SwitchToProfile 同写偏好。入站与原节点见[键台账](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。另含 Primary/Data 参数与 last 缓存、primarySimId_/defaultCellularSimId_；InitMainCardSlotId、SavePrimaryCardInfo/ResumePrimaryCardInfo、SavePrimarySlotIdInfo、SaveDefaultCellularDataSlotIdInfo、SendMainCardBroadCast/SendDefaultCellularDataBroadCast。G3a 接管建行/重载中的角色列片段，G3c 接管参数保存、偏好、恢复、初始化投影和通知去重；保留失败路径 lastPrimary 恢复及 Primary→Data 偏序，不把参数成功当硬件成功
- Target 写权。A 管旧可见角色投影和已核实资源观察的分离字段；I 参数适配；A用例使用O机制关联并接纳原步骤结果。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。
- P1.1-T03。发现只通过原建行角色片段涉及 Primary/Data 存储列；实际角色选择及设备执行留对应任务。 [批次 2C](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。

### WU-05 账户名称、号码、标签、IMS、探测/运营商资料

- 状态 `LEGACY_ACTIVE`。适用 SIM-020、023、031、041～042、045、051、056。[WU-05](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L515)
- 旧写点与退出。EsimFile/EsimManager::DisableProfile 的两个槽位恢复键、一个无后缀兼容输出及其读者见[键台账](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#sc03-ledger)。 名称/号码/标签/运营商资料/IMS/探测资料；SetShowName、SetShowNumberToDB（含 GetShowNumber/GetSimTelephoneNumber 异步及 InitShowNumber）、SetSimLabelIndexByIccId、InsertEsimData、UpdateSimPresent/ClearSimLabel/UpdateEsimOpName、SaveImsSwitch、CardFileDetectManager、OperatorConfigLoader::InsertOpkeyToSimDb（OPKEY/MCC/MNC/IMSI）及重载。资料补丁不可覆盖角色；异步任务固定原目标，旧 task 返回不重解析为新卡；切换后旧容器不再被这些调用直接修改
- Target 写权。T 对应属性入口；R 的 MSISDN 与配置观察另有写权；旧调用者只提交属性补丁及固定目标。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。
- P1.1-T02。SetShowName 的 simId 单列与 SetSimLabelIndexByIccId 的 ICCID 单列、资料投影接纳及通知门控。旧写后报错 DECISION_REQUIRED。号码卡侧及 SIM-056 探测另验。 [批次 2B](SIM_Multisim_Migration_Change_Report.md#batch-2b-p1-1-t02)。
- P1.1-T03。发现中的可选标签仅按原计划和身份接纳，2B 的名称写后返回裁决独立保留。 [批次 2C](SIM_Multisim_Migration_Change_Report.md#batch-2c-p1-1-t03)。
- P2.1-T02。标签清理查每槽过程标志、全局映射参数、卡型/MEP；TSTS 的槽 2 另有覆盖。名称的 2B 裁决独立。 [批次 2D](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。

### WU-06 卡态、会话、EF、Records、电话簿等卡侧写入

- 状态 `LEGACY_ACTIVE`。适用 SIM-005～019、031.c、032、037～038、058。[WU-06](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L516)
- 旧写点与退出。卡状态/ICCID/锁因/loaded、应用/EF/电话簿；Handle 设备及 SetIccCardState 输入、Manager/文件回写、Refresh/ClearData/解析完成。G3b 一次接管该状态的设备/软件/文件写入口；验收局部刷新及重复 ABSENT 后再删除直接回写
- Target 写权。R::AcceptCardInput/AcceptFileResult；T 只持引用来源的绑定；MappingTransition 为显式软件原因。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。
- P1.1-T02。号码设备执行和映射卡态属于交界，名称与 DataShare 单字段不转移卡侧写权。 [批次 2B](SIM_Multisim_Migration_Change_Report.md#batch-2b-p1-1-t02)。
- P2.1-T02。设备与软件状态输入、公开状态与文件 loaded 的写点已追；Card Session 和 T Binding 的提交域分立，真实设备/软件来源接纳待核实。 [批次 2D](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- P2.1-T01。raw、old ICC、公开状态、类型、reason 与 Session 是不同事实。确认各写点与读取口径，Queue/旧状态失效沿 P2.1-T02。 [批次 2F 第一段](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。

### WU-07 业务进度、重试、等待及原步骤执行

- 状态 `LEGACY_ACTIVE`。适用 SIM-024、028～030、058。[WU-07](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L517)
- 旧写点与退出。操作进度、重试、同步等待与协议 session。新操作启用前关闭同用例旧重试发命令分支；只允许一个执行方，等待结束不清资源屏障
- Target 写权。T/A对应应用用例拥有业务步骤、进行中事实和唯一业务重试；O仅提供请求机制；R保留底层serial/session及真实资源，旧Controller恢复事件委托对应Owner。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。

### WU-08 eUICC 通道、Profile 缓存和资源

- 状态 `LEGACY_ACTIVE`。适用 SIM-047～054。[WU-08](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L518)
- 旧写点与退出。eUICC 通道、Profile 缓存、普通/低优先级对象及关闭结果。G3d 同时接入两组对象及已有清理路径；必须完成资源判据与 Q-03/Q-05，再删除对象各自“设备独占”的假设
- Target 写权。R卡能力持eUICC协议/缓存，Device持真实资源资格；具名卡请求用O机制关联本地步骤，T接纳绑定，A接纳偏好，不以库存代替绑定。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。

### WU-09 回调、订阅、死亡清理、加载与重试标志

- 状态 `LEGACY_ACTIVE`。适用 SIM-032～035、059。[WU-09](https://github.com/zjuluowu/multisim/blob/7e4b665bea670307cc7f2d709302cc86cc9a7519/telephony_core_service/docs/reference_archive/migration/SIM_Architecture_Refactor_Design.md#L519)
- 旧写点与退出。对外账户回调登记/死亡清理、平台订阅、loaded 标志与重试计数。注销、排队事件及重连恢复均有唯一维护者；旧 Monitor 未迁编排通过入口消费，不持第二份可写标志
- Target 写权。C 回调生命周期；I 平台 token；T 账户加载状态；R 卡状态。先验底层效果、回调、后台、恢复与重试责任，再验同批启动、失败回退、设备结束。
- P2.1-T02。跨任务证据。Monitor 同步复位账户 loaded/预算，异步刷新后账户回调。Registry 重发需单独计数，生产兼容输出按 P6.4-T01 取证。 [批次 2D](SIM_Multisim_Migration_Change_Report.md#batch-2d-p2-1-t02)。
- P2.1-T01。跨任务证据。公开 Registry/Observer 需保留旧通知与补发条件；Core 状态回调入队与业务码分离，真实输出交 P6.3-T02/P6.4-T01。 [批次 2F 第一段](SIM_Multisim_Migration_Change_Report.md#batch-2f1-p2-1-t01)。

最终准入以双向覆盖、真实源码/配置、完整 WU 和原始产品证据为准。逐项核实所有外在行为、无未批准差异、无双写或双重试、无循环依赖、共享文件已归口、旧路径及条件源均退出。
