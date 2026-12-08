# MultiSIM 源码设计注释与文档引用治理验收

执行基线为 `a05c2fee4381333798fe9f4502839393b372b0fe`。源码注释提交为 `104bc696e2f792302044789895a7dc83c8be14da`，文档与门禁提交为 `8beb83dc8bbad5aa80d5fee4211fbabcce9476bb`。本专项只维护设计注释、引用、断点位置与验证工具。生产代码语义和生产写权保持原状。

## 盘点与处置

| 项目 | 基线 | 治理提交 |
| --- | ---: | ---: |
| Git 跟踪文件 | 3,639 | 3,642 |
| 纳入引用扫描的文本文件 | 2,745 | 2,748 |
| 专项命中文件 | 353 | 277 |
| 专项引用出现次数 | 8,957 | 8,916 |
| R1 源码失效引用 | 78 | 0 |
| R2 文档失效引用 | 7 | 0 |
| R3 现行有效引用 | 3,835 | 3,868 |
| R4 源码归档设计引用 | 0 | 0 |
| R5 历史引用 | 2,847 | 2,848 |
| R6 历史证据引用 | 2,178 | 2,178 |
| R7 文本候选 | 12 | 22 |

R1 的 78 次分布在 78 个文件，一处是 Host 测试头，其余是指向旧主设计的生产注释。五组生产源码整改文件数分别为 Account 32、Role Assignment 18、Card 12、Device 1、Infrastructure 18。过期阶段标记由 184 个注释行降为 0，实际未实现或明确拒绝的接口仍在就近契约中说明。四个设计入口（主设计、快速指南、源码详细设计和 AF-2 正式兼容裁决）的现行有效引用由 113 次增至 116 次。

治理后的 R7 均已定向核实。9 项为门禁测试数据，1 项为测试中的归档路径拼接，12 项为检查器的历史分类常量和精确旧路径记录。R5 增加一处已在本地 Git 核实的 systemtest 固定基线引用。冻结证据、补丁、原裁决和哈希清单的差异为零。

## 验证范围

- 81 个生产 C++ 文件和 1 个 Host 测试头的有效 Token、预处理指令与行敏感检查均通过。Clang 使用基线文件覆盖重放，81 个独立源或头及 97 个 Host 编译单元的 `-E -P` 输出逐字节一致。
- 引用门禁已接入完整性、技术和聚合入口。24 项自动化正反例及独立 Agent 的 9 项额外负例通过。门禁核对本地固定 Git 对象，拒绝冻结文件的修改和删除。2,016 个冻结基线文件的实际差异为空。
- 架构源迁移回放沿用已有源码哈希。仅在实时文件与已验证的注释提交精确匹配时，才回放该文件的前一版。现行测试索引依源码重新生成，288 个登记用例的断点只更新行号。
- 独立反审发现的换行链接、多行注释、配置文档值、伪 SHA、越界行锚点和历史资产篡改负例已纳入门禁。反审复验通过。

- Git 全树文本搜索另命中 5 份 `.diff` 与 3 份 `SHA256SUMS`。这 8 份均为冻结原件，属 R6，单独核对字节，未加进上表文本解析次数。

| 门禁 | 结果 | 覆盖 |
| --- | --- | --- |
| Target Host | PASS | 288/288 |
| Legacy Host | PASS | 聚合入口的 164/164 次执行 |
| Both / Oracle | PASS | 14 个场景各执行两端，共 28/28，Oracle 差异 0 |
| Target ASan / TSan | PASS | 各 288/288 |
| 结构与语言规范 | PASS | 25 个 GN target、193 条 include、109 个 C++ 文件 |
| 架构与迁移 | PASS | 23 个边界测试、17 个 Token 测试、7 个语言规则测试、4 个 C++ 规则程序和 5 个编译器负例。原迁移与目录映射均通过 |
| GN 与独立语法 | PASS | GN 依赖检查与 Host 编译。109 个独立编译单元及 1 个组合头验证 |
| 测试工程 | PASS | 161 个工程自测、5 个源表测试、288 条 Target 追溯、317 个原始归档与 8 个冻结运行契约 |
| 历史迁移等价检查 | PASS | 82 项匹配、22 项既有批准修复、1 项等价的跨槽异步顺序、3 项新增或历史未执行 |
| 文档引用 | PASS | 24 个正反例，现行失效源引用及文档引用均为 0 |
| Legacy CI 聚合 | PASS | 26 个阶段通过。两个变异均被捕获，恢复用例通过，恢复前后 ELF 摘要一致 |
| OpenHarmony 产品编译、生产 SO、真机 | NOT_APPLICABLE | 本专项涉及注释、文档和 Host 工程门禁。产品与写权状态继续由执行状态维护 |

Legacy 的 ASan/TSan 本轮未执行，检测器覆盖此次修改的 Target 生产源码。

验证原始日志保留在本地输出中。两侧工作区的逐条引用扫描分别保存在 `references-before.json` 和 `references-after.json`，运行入口保存各后端和 Oracle 的 `result.json`。从工作仓根可复跑：

```sh
python3 -B telephony_core_service/services/multisim/test/scripts/test.py all --backend legacy --ci
python3 -B telephony_core_service/services/multisim/test/scripts/test.py run --backend target
python3 -B telephony_core_service/services/multisim/test/scripts/test.py run --backend both --compare-with-oracle
```
