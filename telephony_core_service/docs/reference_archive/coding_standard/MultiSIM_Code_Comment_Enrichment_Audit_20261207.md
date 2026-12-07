# MultiSIM 代码注释治理审计（2026-12-07）

## 范围与基线

- 整改开始 SHA：`51b5294122798d22a14a91b3a7f7ac66b551126d`
- 最终实施提交 SHA：`4df7830e26c6cb079afc2bcc68a9ec20170090cf`
- 目标范围：`services/multisim/` 的维护中生产及活动测试 C++。
- 权威规范：`docs/MultiSIM_CPP_Coding_Standard.md` 的第 2.2、4、5、10 节。
- 业务约束：`AGENTS.md`、架构快速指南、开发人员任务指导和测试工程指导。
- 生产代码为 109 个 `.h` / `.cpp` 文件；活动测试为 111 个文件。
- 测试目录另有 90 个明确排除文件：73 个 Host 第三方 Stub、13 个归档源码和
  4 个日期固定、非构建证据源码。

本轮只增加或调整注释，不改函数签名、标识符、控制流、条件、返回值、锁范围、
所有权、Lambda 捕获、断言、Oracle、GN 配置或业务接口。注释移动导致测试流
源码行号变化，因此同步再生成 `Test_Flow_Traceability.md` 和
`test_flow_catalog.json`。

## A. 代码资产盘点

函数数由 Tree-sitter C++ 语法树统计的外层 function declarator
声明/定义节点得到，不把内部类型中的函数型参数重复计数。文件数直接来自
维护范围内的 `.h` / `.cpp` 文件清单。函数契约数统计本轮新增、紧邻函数
声明/定义的 Doxygen 块；保留例外统计其余自解释、简单私有辅助、框架覆写
或测试名称与断言已充分说明的节点。

| 模块 | `.h` | `.cpp` | 文件合计 | 函数节点 | 需注释函数 | 已完成 | 保留例外 |
|---|---:|---:|---:|---:|---:|---:|---:|
| infrastructure | 18 | 10 | 28 | 363 | 278 | 278 | 85 |
| account | 22 | 11 | 33 | 361 | 347 | 347 | 14 |
| role_assignment | 15 | 4 | 19 | 340 | 278 | 278 | 62 |
| card | 15 | 10 | 25 | 216 | 146 | 146 | 70 |
| device | 2 | 2 | 4 | 111 | 60 | 60 | 51 |
| test | 53 | 58 | 111 | 1691 | 3 | 3 | 1688 |
| **合计** | **125** | **95** | **220** | **3082** | **1112** | **1112** | **1970** |

`test` 的绝大多数函数保留为测试宏、Fixture 操作或名称、输入和断言已完整表达
业务意图的合理例外；本轮重点新增测试类型和场景的职责说明，而非机械给每个
GTest 增加重复函数头。

## B. 注释治理结果

以下分类由实际 Diff 中相邻 C++ 语法节点及新增注释块统计，同一注释块可同时
涉及流程与并发/生命周期语义，因此分类可重叠。

| 类别 | 数量 |
| --- | ---: |
| 函数契约新增 | 1112 |
| 类、结构体、枚举、类型别名职责新增 | 439 |
| 重要成员变量/状态说明新增 | 387 |
| 复杂业务流程注释块 | 430 |
| 现代 C++ 业务语义说明块 | 102 |
| 并发、异步、所有权或生命周期说明块 | 574 |
| 测试 Doxygen 块 | 157 |
| 新增注释块总计 | 2160 |

重点说明包括：

- `std::optional` 的有值、布尔三态和缺值业务结果。
- `shared_ptr`、`weak_ptr`、`shared_from_this()` 的强引用期限和失效处理。
- `unique_ptr` 与 `std::move` 的独占责任转移及转移后对象限制。
- `lock_guard` / `unique_lock` 的受保护状态、加锁区间和锁外变化。
- Lambda/回调的捕获对象、触发方、调度域、迟到/重复完成和取消约束。
- Lease 的取得、帧或资源归还、析构自动释放和 Stop/Drain 责任。
- Session、Binding、Request、Epoch/Generation 的隔离与旧回包结清规则。

## C. 重点模块完成情况

| 模块 | 重点治理内容 |
| --- | --- |
| infrastructure | `SimModule` 准入、Call Lease、Primary 独占帧、双重观察 Stop/Drain、兼容入口、请求/完成单元、对象图和回调存活。 |
| account | 稀疏账户身份、发现与重新加载、Current/Historical、Binding 修订、资料 Store 效果、迟到观察、激活和号码 Owner 边界。 |
| role_assignment | Primary CHECK/UPDATE/COMPLETE、Data/Voice/SMS 角色、写集冲突、参数投影回执、失败恢复、状态迁移和锁外调度。 |
| card | Session 代次、PIN/PUK、EF/Records 加载、缓存刷新、命令票据、Unknown 效果隔离、卡应用观察与迟到证据。 |
| device | 资源域键、Barrier、Radio 回执、发送/未发送区分、真实结束证据、隔离/恢复和资源可复用条件。 |
| test | Fixture、共享 Scenario、Legacy/Target 双后端意图、Oracle、Fake/Mock 限制、异步调度和资源清理。 |

## D. 代码行为不变与质量验证

| 验收项 | 结果 |
| --- | --- |
| C++ Token-equivalence | PASS，161/161 个变更 C++ 文件；注释删除后的有效 Token 与基线一致。 |
| Target Host | PASS，287/287；Target 业务构建、执行及技术检查通过。 |
| Legacy Host | PASS，164/164。 |
| Both/Oracle | PASS，451/451；14 个 Scenario，Oracle differences 为 0，Legacy/Target differential 为 PASS。 |
| Migration equivalence | PASS。 |
| Mutation / capability / profile safety | PASS。 |
| ASan/TSan | 不适用：有效 C++ Token 完全一致，本轮未改变运行时逻辑；未重复执行检测器。 |
| 结构、语言、语法检查 | PASS；109 个生产文件，109 个独立语法单元及合并头文件 TU。 |
| GN 检查 | PASS；27 个 target、64 个 Ninja action。 |
| Test integrity | PASS；命名、287 个测试流声明/ID、追溯元数据完整。 |
| `git diff --check` | PASS。 |
| 独立反审 | PASS；首审发现 4 处参数契约问题，均修复，二次复审无剩余必改项。 |
| 迁移架构哈希门禁 | PASS（最终收口后）；新增独立纯注释演进层，验证后恢复固定前驱源码并重放全部冻结检查。 |

首次执行时，完整 `all --backend both` 的 34 个聚合命令中 33 个 PASS；唯一
FAIL 是冻结整文件迁移哈希检查。增加批准演进记录并完成最终收口后，34/34 PASS。
未修改历史冻结 manifest、既有断言或其验收阈值。

## E. 例外与遗留问题

- 73 个 `test/framework/internal/host/stubs/` C++ 文件是外部平台 Stub/第三方参考，
  不属于维护源码，未修改。
- 13 个 `test/docs/archive/` 文件及 4 个固定日期证据源码仅供历史参考，未修改。
- 生产源码中没有 `__LINE__`、`#line` 或源码行号敏感逻辑；Host Stub 中的
  `__LINE__` 与大量续行宏因第三方/排除范围未修改。
- 未对声明用途不明确的生产 Skeleton 补造业务保证；此类注释保留其
  testonly、未接线或 Provider/产品能力待确认状态。
- 首轮 `test_structure.py` / migration source evolution 的冻结 SHA-256 会把合法
  注释变更判为源码漂移。最终收口新增精确纯注释演进记录后，原历史门禁仍执行
  且该项已解决；未更新旧冻结 manifest。
- Host 验证不证明真实 Provider、RIL/HDI、SA/IPC、产品装配、卸载或真机行为。

## F. Git 交付

| 项目 | 值 |
| --- | --- |
| 开始 SHA | `51b5294122798d22a14a91b3a7f7ac66b551126d` |
| 最终实施提交 | `4df7830e26c6cb079afc2bcc68a9ec20170090cf` |
| 本地/远端最终交付 SHA | 见门禁适配与报告更新的最终推送记录 |

首轮状态：`MULTISIM_CODE_COMMENT_ENRICHMENT_PARTIAL`

## G. 2026-12-07 门禁最终收口

### 根本原因

旧门禁按整文件 SHA-256 识别活动源码，只批准
`semantic_naming_r1`、`target_cpp_coding_standard` 和
`multisim_naming_governance_20261204` 三个版本。注释治理提交
`4df7830e26c6cb079afc2bcc68a9ec20170090cf` 的有效 C++ Token 与前驱
`51b5294122798d22a14a91b3a7f7ac66b551126d` 一致，但文件字节哈希必然变化，
因此第一个 R1 文件 `account/activation/activation_progress.cpp` 被拒绝。
这不是业务源码漂移，而是演进证据链缺少“批准的纯注释后继”层。

### 精确源码演进记录

新增
`test/cases/architecture/multisim_comment_enrichment_20261207_source_evolution.json`。
该记录包含：

- 固定基线 `51b5294122798d22a14a91b3a7f7ac66b551126d`。
- 固定后继 `4df7830e26c6cb079afc2bcc68a9ec20170090cf`。
- 161 个变更 C++ 文件的精确前、后 SHA-256。
- 161 个有效 Token 指纹，算法标识为 `cpp-effective-tokens-v1`。
- 本报告路径及纯注释演进类型。

验证器从 Git 提交读取历史 blob，不从当前工作区反推基线；要求提交父 SHA
精确等于基线，且 C++ diff 只能由 161 个 `M` 状态路径组成。任何增加、删除、
重命名、类型变更、哈希篡改、错误基线或未登记文件均拒绝。

### 历史门禁保护

`source_evolution.py` 先验证新层的当前精确哈希及 Git 前后版 Token 等价，
随后用该层基线 blob 恢复到注释前源码，再原样执行
`multisim_naming_governance_20261204 -> target_cpp_coding_standard ->
semantic_naming_r1` 及全部 AF2 M1～M9 冻结重放。旧 manifest、哈希、断言和
Mutation 未修改。目录迁移仍要求 91 个输入、90 个模块目标和 1 个规范文档
保持既有映射。

新增 `comment_evolution.py` 在删除注释前执行 C/C++ 词法检查，保留标识符、
关键字、运算符、数字/字符串/字符/raw string、预处理指令、宏参数与续行、
`##`/`#`、条件编译和 `__LINE__` 使用语义。有效 Token、预处理 Token 及
`__LINE__` 使用行号必须前后完全一致。

### 正向与反向验证

| 验收 | 结果 |
| --- | --- |
| 合法 161 文件注释演进 | PASS |
| 命名治理、编码规范及 R1 前驱重放 | PASS |
| 完整 AF2 M1～M9 历史重放 | PASS |
| 新增原子正反向测试 | 17/17 PASS |
| 原结构 Mutation 测试 | 23/23 PASS |
| 标识符、条件、返回、数字/字符串/字符/raw string | 全部按预期 FAIL |
| 宏、条件编译、续行、`__LINE__`、结构成员 | 全部按预期 FAIL |
| GN 可见性/依赖原门禁 | 全部按预期 FAIL |
| manifest 哈希、Token 证据、错误基线、未登记文件、未批准后续版本 | 全部按预期 FAIL |

### 最终验证

- Token-equivalence 复验：161/161 PASS。
- `all --backend both`：34/34 聚合命令 PASS。
- Legacy：164/164 PASS；Target：287/287 PASS；Both：451/451 PASS。
- 14 个冻结 Oracle Scenario：PASS，differences 为 0。
- Migration-equivalence、Architecture、Integrity、Technical、Mutation：PASS。
- `test_comment_evolution.py` 17/17；`test_structure.py` 23/23；语言规则 7/7。
- 语法：109 个独立生产单元及合并头文件 TU PASS。
- GN：27 个 target、64 个 Ninja action PASS。
- 命名与测试追溯：PASS，287 个 Target flow ID 完整。
- `git diff --check`：PASS。
- ASan/TSan：本轮继承上一轮命名治理证据，不为仅门禁脚本修改重复执行；
  注释提交有效 C++ Token 完全等价，门禁脚本在 Host/Python Mutation 中执行。
- 原生产品构建及真机验证仍保持独立产品验收边界。

### 独立反审

独立反审初次发现 `git diff` 枚举遗漏删除状态的问题。修复后，门禁解析
`--name-status --diff-filter=ACMRTD` 并拒绝所有非 `M` 的 C++ 状态；增加删除
路径故障注入，二次复审无剩余必改问题。

最终状态：`MULTISIM_CODE_COMMENT_ENRICHMENT_COMPLETE`
