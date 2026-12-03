# MultiSIM Target C++ 编码规范统一整改汇总

## 1. 最终结论

`TARGET_CPP_CODING_STANDARD_REMEDIATION_COMPLETE`

本轮从 R1 基线 `d63be51a34e5d8ef776eda680c860683d341e350` 出发，完成已确认的
MSA-03～MSA-11、MSA-13～MSA-15、MSA-17～MSA-20。MSA-01、MSA-02、MSA-16 保持 R1
完成状态。MSA-12 已形成 GN 与消费者证据，仍保留
`NEEDS_ARCHITECT_DECISION`，未修改构建配置。

## 2. 问题状态

| 问题 | 原始状态 | 最终状态 | 修改范围 | 主要提交 |
| --- | --- | --- | --- | --- |
| MSA-01 | EXISTS | R1_FIXED | SimModule 私有准入策略 | `d63be51a34e5d8ef776eda680c860683d341e350` |
| MSA-02 | EXISTS | R1_FIXED | `SessionRef::sessionGeneration` 及消费者 | `d63be51a34e5d8ef776eda680c860683d341e350` |
| MSA-03 | EXISTS | FIXED | TopologyService reload 入口与测试 | `249e754ce1f2351e76d19b6c5abae3e2eab05b12` |
| MSA-04 | EXISTS | FIXED | AccountRegistry reload 事实/策略与调用 | `249e754ce1f2351e76d19b6c5abae3e2eab05b12` |
| MSA-05 | EXISTS | FIXED | ShowNumber 查询、回写装配及追溯 | `249e754ce1f2351e76d19b6c5abae3e2eab05b12` |
| MSA-06 | EXISTS | FIXED | CardCommandDelivery、EF/PIN/MSISDN 消费者 | `a34f309621676b11b1172f5a25ec237530965a71` |
| MSA-07 | EXISTS | FIXED | EfIo 请求字节单位与测试断言 | `a34f309621676b11b1172f5a25ec237530965a71` |
| MSA-08 | EXISTS | FIXED | Radio 封口/排空观察入口 | `ca7480721a50520e7e8b17a8048443e813d49d05` |
| MSA-09 | EXISTS | FIXED | Primary 超时来源强类型 | `2acda31ef5bd4e0f79e193943e2b09357b3d5553` |
| MSA-10 | EXISTS | FIXED | Primary 相位通知强类型 | `2acda31ef5bd4e0f79e193943e2b09357b3d5553` |
| MSA-11 | EXISTS | FIXED | AssignmentService 两个长入口拆分为 21 个职责帮助函数 | `5a551e1fa38f29cf92d51bc4ebd95e1f1898fe81` |
| MSA-12 | NEEDS_REVIEW | NEEDS_ARCHITECT_DECISION | `runtime_cases` 分析；GN 未改 | B7 证据提交 |
| MSA-13 | EXISTS | FIXED | Radio receipt 场景与 trace | `1d7b5d647deb3a228435f5e431f681ab7cec95eb` |
| MSA-14 | EXISTS | FIXED | 六个活动测试头的命名空间导入 | `1d7b5d647deb3a228435f5e431f681ab7cec95eb` |
| MSA-15 | EXISTS | FIXED | 两个公开测试头的 include guard | `1d7b5d647deb3a228435f5e431f681ab7cec95eb` |
| MSA-16 | EXISTS | R1_FIXED | ReconcilePrimaryParameter 返回契约注释 | `d63be51a34e5d8ef776eda680c860683d341e350` |
| MSA-17 | EXISTS | FIXED | AccountStore 多态基类特殊成员 | `249e754ce1f2351e76d19b6c5abae3e2eab05b12` |
| MSA-18 | EXISTS | FIXED | 各批触及文件的控制块布局 | B1～B6 相关提交 |
| MSA-19 | EXISTS | FIXED | 原生测试框架三个控制块 | `1d7b5d647deb3a228435f5e431f681ab7cec95eb` |
| MSA-20 | EXISTS | FIXED | Default Role 测试辅助职责拆分 | `1d7b5d647deb3a228435f5e431f681ab7cec95eb` |

E01～E05 均保持 `ACCEPTED_EXCEPTION`，未为追求风格一致性修改：既有
`DefaultRole` 枚举值、窄模板、`ModuleCall` 只移构造语义、`AF2Imsi` 注册 ID、
Legacy/Target 对外拼法及兼容负载。

## 3. 代码规模

| 指标 | 结果 |
| --- | ---: |
| 整改前活动 Target 生产 C++ 文件 | 109 |
| 整改后活动 Target 生产 C++ 文件 | 109 |
| 整改前活动测试 C++ 文件 | 184 |
| 整改后活动测试 C++ 文件 | 184 |
| 修改生产 C++ 文件 | 22 |
| 修改测试 C++ 文件 | 19 |
| 生产 C++ 新增行 | 691 |
| 生产 C++ 删除行 | 433 |
| 测试 C++ 新增行 | 257 |
| 测试 C++ 删除行 | 107 |
| 新增测试 | 0 |
| 删除测试 | 0 |
| GoogleTest 注册变化 | 0；始终为 287 项 Target ID |

## 4. 分模块结果

### Infrastructure

R1 准入策略、Session generation 与注释保持完成。本轮只同步了 ShowNumber
查询名称、Primary lifecycle 调用、R1 后源码摘要门禁和测试流程追溯。

### Account

Registry 成为 reload attempt 的唯一出票者；快照、pending discovery 与移除认证
策略分开表达；ShowNumber 明示条件性异步回写；AccountStore 删除未使用的
多态拷贝和移动能力。

### Card

命令交付使用具名效果、首次业务交付和 transport 结清字段；EF IO 请求长度明确为
`requestedBytes`。APDU、EF/Records、未发送路径与重复证据顺序不变。

### Device

`StopAcceptingAndObserveDrained` 同时明示封口副作用和当前排空观察返回值。
Stop、回调交付、设备效果及资源释放顺序不变。

### Role Assignment

超时来源、Primary phase 通知均由强类型表达。`StartPrimarySwitch` 与
`AcceptRadioStep` 分阶段提取为 21 个职责清晰的私有帮助函数；原有 C0/C1、
重试、超时、回调、Store、Radio 和完成顺序由现有与完整 Host 回归验证。

### Test Engineering

保留全部测试 ID、Scenario、Backend 和 Oracle。Radio 场景改用具名操作；六个
活动头移除 blanket `using namespace`；两个公开测试入口改为唯一 macro guard；
Default Role 测试辅助函数分离装配、通知和观察职责。

## 5. 质量验证

| 项目 | 状态 | 证据 |
| --- | --- | --- |
| Target 编译和 287 项 Host 回归 | PASS | `.host-out/b6-target-rerun/sim-svjzkncd/result.json` |
| Legacy 编译和 164 项 Host 回归 | PASS | `.host-out/b8-legacy-final/sim-8in3zvcj/result.json` |
| Both 双后端 | PASS | `.host-out/b8-both-final/sim-kvo51lg9/result.json`，14 场景、28 端用例 |
| Oracle | PASS | `differential.json`，`oracle_differences=[]`、`differences=[]` |
| 架构/结构/迁移/GN | PASS | Target 与 Legacy 完整入口均通过；109 个独立 C++ 单元、64 个 GN action |
| 测试命名 | PASS | 287 个 Target 测试及活动类型命名检查 |
| 测试追溯 | PASS | `integrity: PASS`，287 个 flow block、注册 ID 与二进制列表一致 |
| Technical / profile safety / mutation | PASS | Target `technical`、Legacy `profile-safety` 与 `mutation` |
| 独立 Diff 复核 | PASS | 未发现高置信度行为回归 |
| 原生产品构建与真机 | NOT_RUN | 当前环境仅提供 Host、独立语法/GN 骨架证据 |
| 独立防御性内存/并发/溢出审查 | NOT_RUN | 不属于本轮普通编码规范整改授权范围 |

Target/Legacy 均未新增、删除或跳过 GoogleTest 用例；Both 的 14 个共同 Scenario
覆盖 28 个实际双端用例，Oracle 差异为 0。

## 6. MSA-12 与遗留事项

GN 复核确认：

- `runtime_cases` 是 `testonly source_set`。
- 唯一源码为 `card/esim/local_card_requests.cpp`，`public=[]`。
- `:skeleton` 是唯一直接反向消费者。
- 编译命令实际使用 `services/multisim` include 根。
- 架构 GN、`gn check` 等价结构检查和全部骨架对象编译通过。

现有公开传播可能来自统一 source_set 模板，也可能为未来公开消费者预留，当前
源码不足以证明必须收窄或必须保留。状态为
`NEEDS_ARCHITECT_DECISION`，未修改 `BUILD.gn`。

独立防御性审查、原生产品构建和真机验证仍分别标记 `NOT_RUN`。

## 7. Git 交付

| 项目 | 值 |
| --- | --- |
| R1 基线 | `d63be51a34e5d8ef776eda680c860683d341e350` |
| 本轮起始 SHA | `d63be51a34e5d8ef776eda680c860683d341e350` |
| Account code | `249e754ce1f2351e76d19b6c5abae3e2eab05b12` |
| Account ledger | `555b40966ab7bc7eb90cd59219755898bac0dc7a` |
| Card code | `a34f309621676b11b1172f5a25ec237530965a71` |
| Card ledger | `592546614d7e513cd364f196286be416ee7e7b12` |
| Device code | `ca7480721a50520e7e8b17a8048443e813d49d05` |
| Device ledger | `677b9245fd3c0c4a20b597ed6426bc84c1fb2fc3` |
| Role code | `2acda31ef5bd4e0f79e193943e2b09357b3d5553` |
| Role ledger | `dfe0c93bfaeca52341bf84ad92107697d341bb85` |
| Test engineering code | `1d7b5d647deb3a228435f5e431f681ab7cec95eb` |
| Test engineering ledger | `db2a59413ef3b6e9b0da61252850fc1fef1b353f` |
| Complexity code | `5a551e1fa38f29cf92d51bc4ebd95e1f1898fe81` |
| Complexity ledger | `3c73a829364b6d8b6b32aee890d8fef00d8dc53e` |
| Final review ledger | `65c2128fcb4ef40e5b6fdc0493ccd7682ba271c0` |

所有整改代码、测试设施和文档提交均直接进入 `main`，未使用 force push。原有未跟踪
`telephony_core_service/docs/SIM-coding-standard.md` 未修改、未暂存、未提交。

## 8. 最终评估

Target 生产代码的身份、代次、请求、结果、阶段和计量单位现在能从名称区分。
内部接口的策略布尔减少为强类型来源、阶段、交付和移除策略，调用点不再依赖
裸 `true/false` 推断业务含义。

长函数拆分保留了最小私有边界，没有引入公共抽象或第二写者。Account、Card、
Device、Role Assignment 和测试工程分别沿 Owner、生命周期及测试角色表达职责，
后续开发者可以从单个阶段定位改动范围。

编码规范门禁已可持续执行：Host 构建、Target/Legacy/Both、Oracle、迁移结构、
GN、命名、完整性和 flow traceability 均有现有入口。其覆盖边界仍明确区分 Host
与产品/真机。
