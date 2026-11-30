# AF-2 M9 历史分支收敛报告

## 1. 范围与结论

本报告只盘点、核实并记录历史 Git 成果，不实施 WP-02～WP-08 的新业务功能。
审查输入为 `origin/main`、全部本地历史分支、全部 `origin` 历史分支、已注册
Worktree、持久 D05 恢复目录及 Git Bundle。

| 入口项 | 实际结果 |
| --- | --- |
| 收敛前 main / origin/main | `996300e3b27a634f1a22e4e695181d22bd41c770`，两者相同，ahead/behind 为 0/0 |
| 集成入口 | `integration/af2-m9-branch-convergence`，从 `origin/main` 创建 |
| 当前生产合入 | 0 个生产 cherry-pick；未发现已完成、已验证且仍缺失的独立生产提交 |
| D05 UnlockPuk | `C/D`：原实现保留于独立分支；存在缺卡、无回包兼容缺口，等待 WP-02 |
| D05 IMSI | `C/D`：原实现保留于独立分支；Target 4/4、Legacy 1/1，但等待 WP-03 的缓存、刷新、双端与组合收敛 |
| 历史 G2a 只读检查点 | `E`：保留旧生产接入快照；当前 main 使用 Host 参考副本，生产接入已撤回 |
| 其余 fork 历史分支 | `A`：TIP 均已由 main 包含 |

本轮没有找到不可恢复的有价值分支提交。恢复工具返回 `CHECKPOINT_VERIFIED`，
两个 D05 TIP 同时由本地 ref、活跃 Worktree 和 bundle 提供；G2a 独有提交由本地及
远端 checkpoint ref 提供。两项 D05 尚未通过 WP-02～WP-05，因而本报告不宣告
D05 完成，也不宣告 `AF2_M9_ARCHITECTURE_READY`。

## 2. 当前 main 的源码闭包

main 的最后两个 M9 提交为：

| 提交 | 类别 | 实际范围 |
| --- | --- | --- |
| `1dabd6f1eb2346021cf489ff27b57f03ca411938` | D00/CD-04 | `primary_initialization_test.cpp`、`account_reload_scenario.h`、`c0_topology_integration_test.cpp`、契约配置和双端结果；Legacy/Target 各 1/1，选择器 21/21，共用边界 7/7 |
| `996300e3b27a634f1a22e4e695181d22bd41c770` | M9 核心 | `topology_service.cpp`、`resource_radio_runtime.cpp`、`primary_host_lifecycle.cpp/.h`、`radio_execution_port.h`、专项用例、执行审计及原始证据 |

源码核查结果如下，均由 `996300e3` 的实际差异确认：

1. **Owner 投递未知结果。** `ResourceRadioRuntime::DeliverOwnerResults` 捕获
   `PostRadioOwnerTask` 抛错，保留原回执和后续未投递批次；未取得平台静止证明前
   不重放已入队任务。
2. **Stop 封口重试。** `PrimaryHostLifecycle::ObserveClose` 记录运行中
   Owner seal；封口抛错时重置可重投状态，确认完成后不再重复实际取消。
3. **Store 原始证据。** `TopologyService::ReconcileDiscovery` 仅在列全部应用
   且已证分配身份时将写入视为完整；已有可复用证据时通过 `nullopt`
   继续，不解引用空 `optional`。
4. **D00/CD-04。** `1dabd6f1e` 以真实 Legacy 控制器和 Target 正式入口复核
   双卡槽位交换、Provider 逆序读取、Current/原 simId/未知 ID，已保存双端日志。

证据位于
`services/multisim/test/docs/evidence/af2_m9_d00_sparse_rebind_20261128/` 和
`services/multisim/test/docs/evidence/af2_m9_ir_20261129/`。正式 Target 定点
24/24，历史冻结双端 24/24、Oracle 差分 0 及独立负控按原报告范围记录。
这些结果不代表 D05、产品 Provider、RIL/HDI、GUI 或设备验收已完成。

## 3. A–F 分类与分支清单

| 分类 | 含义 | 本轮处理 |
| --- | --- | --- |
| A | 已完整进入 main | 以 ref ancestor、提交和文件闭包为准，无需合并 |
| B | 已完成、已验证、main 缺失 | 未发现 |
| C | 已完成但需适配新主线 | D05 原实现属于此类候选 |
| D | 未完成或测试不充分 | 两个 D05 分支继续独立保留 |
| E | 已被新实现或政策取代 | G2a 旧生产 checkpoint 保留历史，不回合 |
| F | 仅文档、证据或工程脚本 | `origin/docs/multisim-source-directory-review` 及本轮报告；按已包含关系处理 |

### 3.1 本地分支

| 分支 | TIP | 分类与判定 |
| --- | --- | --- |
| `main` | `996300e3b27a634f1a22e4e695181d22bd41c770` | A；与 `origin/main` 一致 |
| `integration/sim-review-fixes-20261029` | `5eed2181628e9e74f618231007d927ebd5cb92cd` | A；TIP 是 main 祖先 |
| `docs/sim-refactor-recovery-20261030` | `9f72e7ff94a924caafff291444414bf4e7bd0037` | A；恢复协议与证据已纳入 main |
| `docs/sim-target-arch-v1.2-independent-review` | `1afffa4e0e48874b91edbc96430b722a267650eb` | A；独立评审已通过 PR 合入 main |
| `docs/sim-target-v1.2-audit-round3` | `c70894f83ab6c283d45e9f15eaa5af4b74ddd0fa` | A；审查成果已是 main 祖先 |
| `work/g2a-real-query-20261030` | `5eed2181628e9e74f618231007d927ebd5cb92cd` | A；仅保留历史 TIP，与 review-fixes 同一提交 |
| `work/g2a-bplus-integration` | `2feaf12777e1dea062ab00711b9910396fd517fd` | A；B+ Host 结果、后续回退和参考闭包已进 main |
| `work/g2a-bplus-revalidation-20261104` | `d5f0527c576d68fb639146d1a26d668728b7445a` | A；分支 TIP 是 main 祖先 |
| `work/sim-guard-contract-20261104` | `01db5ce64fc5fdb8d80c585bf35d4c260c817b86` | A；第一轮契约护栏已进 main |
| `work/sim-guard-round2` | `5e209a76152a7e97411c41420ebd8d0e5ec67966` | A；第二轮护栏已进 main |
| `work/af2-m9-d05-puk-20261128` | `dbc15f72087ffbc3d9a84d09a4d7319215f8ae68` | A；仅为共同父 checkpoint，main 已包含 |
| `work/af2-m9-d05-imsi-20261128` | `dbc15f72087ffbc3d9a84d09a4d7319215f8ae68` | A；仅为共同父 checkpoint，main 已包含 |
| `work/af2-m9-d05-puk-recovery-20261128` | `c1914548c654588498628edef19a4c2667430ab3` | C/D；2 个独有提交，不在 main，继续 WP-02 |
| `work/af2-m9-d05-imsi-recovery-20261128` | `8a4af0e7be8de20544da3a2afafe47b4b702d8d7` | C/D；3 个独有提交，不在 main，继续 WP-03 |
| `work/g2a-readonly-checkpoint-20261030` | `728ad77ed4c723efbb5cb1baf7b3f10bb9830240` | E；3 个 main 外提交，旧生产接入与当前五组目录/生产撤回政策冲突 |

所有分类为 A 的本地 TIP 都通过
`git merge-base --is-ancestor <tip> 996300e3`；D05 与 G2a checkpoint 则未通过。
没有仅因“落后 main”而将其中独有修改判为无价值。

### 3.2 origin 分支

`origin` 共 5 个非 main 的历史分支：

| ref | TIP | 分类 |
| --- | --- | --- |
| `origin/docs/multisim-source-directory-review` | `23b9be98e6cb5218903a0c9178ef8bbce2a9a03f` | A/F；577 行独立目录评审已是 main 祖先 |
| `origin/work/g2a-bplus-integration` | `2feaf12777e1dea062ab00711b9910396fd517fd` | A |
| `origin/work/g2a-bplus-revalidation-20261104` | `d5f0527c576d68fb639146d1a26d668728b7445a` | A |
| `origin/work/g2a-readonly-checkpoint-20261030` | `728ad77ed4c723efbb5cb1baf7b3f10bb9830240` | E |
| `origin/work/sim-guard-contract-20261104` | `01db5ce64fc5fdb8d80c585bf35d4c260c817b86` | A |

D05 没有对应 origin ref；其可恢复性由本地分支、Worktree 与 bundle 共同保证，
不能假设可从 origin 恢复。

`upstream` 是 OpenHarmony 上游 release/weekly/master 同步命名空间，共 328 个
remote-tracking refs。它们不是 fork 的 M9 开发分支，也不承担本轮业务成果闭包；
不将其缺失于或超前于 `origin/main` 误判为 M9 修改。现行上游同步选择及生产基线仍以
唯一执行状态 `upstream-sync-20261116` 记录的精确提交为准。

## 4. D05 未合入成果

### 4.1 UnlockPuk

独有提交链：

1. `875c9be7a40f3fd38325c6fd683765117417b57e`：
   `Extend the formal SIM card security path with UnlockPuk`。
2. `c1914548c654588498628edef19a4c2667430ab3`：
   `Preserve independent PUK results and exact compatibility differences`。

生产文件为 `card/runtime/card_command_transport.h`、
`card/security/pin_unlock_runtime.cpp/.h`、`infrastructure/assembly/sim_module.h`
和 `sim_module_factory.cpp`。另外包含共享 PUK 场景、shutdown/lifecycle 测试、
source evolution 清单和 4 份证据文件。相对共同父点为 15 个文件、
401 增行、15 删行。

证据：Legacy 4/4、Target 3/3。已记录缺卡与无回包的精确错误码差异，以及
新 PIN/PUK 参数顺序、原票、资源竞争和 Stop 收尾。兼容差异尚需 WP-02
按计划区分确认缺卡与超时输入，并补齐正式双端与组合用例，因此不在本轮合入。

### 4.2 IMSI

独有提交链：

1. `c2d3ab9897e53346b77e7667f556c361503961dc`：
   `Load IMSI from the transparent EF in Target Records`。
2. `b4cec01b1e384fc3de1dbc716d121ca0ad8da3e8`：
   `Exercise IMSI Records on independent Host backends`。
3. `8a4af0e7be8de20544da3a2afafe47b4b702d8d7`：
   `Install the Legacy IMSI identity fixture and preserve branch evidence`。

生产文件为 `card/records/ef_records_runtime.cpp/.h`、
`card/runtime/card_command_transport.h`、`infrastructure/assembly/sim_module.h`
和 `sim_module_factory.cpp`。另外包含 EF fixture、Target IMSI 用例、共享场景、
Legacy fixture 修复、source evolution 及证据。相对共同父点为 17 个文件、
520 增行、77 删行。

证据：Target 4/4；首次 Legacy 缺 Host identity 环境，安装既有
`PrimaryEnvironment` 后 1/1。实现覆盖 EF `6F07`、9 字节 BCD、Records、
Refresh、缓存保留、换卡及会话隔离；但 ICCID/IMSI 组合、产品查询、Legacy
通知、WP-04 共用样板、最终 ASan/TSan 和 WP-05 合图均未完成，因此不在本轮合入。

## 5. 已取代的 G2a 历史生产接入

`work/g2a-readonly-checkpoint-20261030` 包含独有提交
`cc787945792527eeb94bc20a5e955315d6269e83`，并有两个后续 merge 提交
`f5b2aa9c2e4f76f667994cc1fa17f2f0c198bce6` 和
`728ad77ed4c723efbb5cb1baf7b3f10bb9830240`。

该 checkpoint 修改 25 个文件，增加旧 `services/core` Binding、生产
`BUILD.gn` 接线、`RealSimCountQuery` 和旧 systemtest 探针。当前 main 中
`services/core/include/legacy_sim_query_binding.h`、
`services/core/src/legacy_sim_query_binding.cpp` 和旧
`multisim/application/query/real_sim_count_query.cpp` 均不存在。
其必要源码已在 `877162ff1b`、`6ccf0a7b4` 中转为
`test/framework/internal/host/g2a_reference/` 的只读 Host 参考实现，生产
接入按已批准记录撤回。因此该分支为 E，不能作为当前生产 cherry-pick。

## 6. 恢复与保护记录

### 6.1 D05 Bundle

| 项 | 值 |
| --- | --- |
| 路径 | `/mnt/e/sim-m9-recovery-20261128/d05-independent-20261129.bundle` |
| SHA-256 | `d04cecfd25111d9e320ec713e10e85239061199b4a143fc32028a7b36bc12bde` |
| 大小 | 34517 bytes |
| refs | PUK `c1914548c654588498628edef19a4c2667430ab3`；IMSI `8a4af0e7be8de20544da3a2afafe47b4b702d8d7` |
| prerequisite | `dbc15f72087ffbc3d9a84d09a4d7319215f8ae68` |
| 验证 | `git bundle verify` 为 `okay` |

### 6.2 Worktree

活跃且干净的关键恢复 Worktree：

| 路径 | ref / TIP |
| --- | --- |
| `/mnt/e/sim-m9-recovery-20261128/puk` | `work/af2-m9-d05-puk-recovery-20261128` @ `c1914548c654588498628edef19a4c2667430ab3` |
| `/mnt/e/sim-m9-recovery-20261128/imsi` | `work/af2-m9-d05-imsi-recovery-20261128` @ `8a4af0e7be8de20544da3a2afafe47b4b702d8d7` |
| `/home/luowu/sim-d06-counterexamples-20261128` | detached @ `dbc15f72087ffbc3d9a84d09a4d7319215f8ae68` |
| `/mnt/e/g2a-bplus-m1-20261104` | `work/g2a-bplus-revalidation-20261104` @ `d5f0527c576d68fb639146d1a26d668728b7445a` |
| `/mnt/e/g2a-bplus-m1-history-20261104` | detached @ `728ad77ed4c723efbb5cb1baf7b3f10bb9830240` |
| `/mnt/e/multisim-main-integration-20261105` | detached @ `541bb0e80ff64cdb1dd552e363fad400b4117879` |
| `/mnt/e/sim-guard-round2-artifacts/baseline-source` | detached @ `e99caba343e73d6f72d9bbb6969dc90095125e85` |

另有 11 个 `/tmp` Worktree 注册项标记为 prunable，均因目录不在而无法恢复其原
磁盘工作区，但其 branch/TIP 全部仍可由现有 ref 或 main 祖先恢复。其中涉及的
三个 detached TIP `7264a3940`、`d3443a3da`、`f4838d325` 均是 main 祖先；其余
均指向已记录的历史 ref。不得把这些失效目录误报为代码丢失，也不为本轮恢复执行
`worktree prune`。

主工作区在盘点前仅有未跟踪 `default.profraw` 和 `opencode.json`；
暂存区为空。本轮不修改、暂存或提交这两个用户文件。

## 7. 本轮验证与发布边界

由于没有实际合入生产代码，本轮不重新运行 D05 或 M9 业务 Host 测试，也不复制或
修改冻结 Oracle。收敛判断使用已提交的定点日志、源码 diff、ancestor 包含关系、
bundle verify 和 Worktree/head 状态。文档交付执行链接/完整性和空白检查；
结果必须写入工程状态而不把文档检查扩张为业务测试 PASS。

集成分支预发布检查：`git diff --check`、两份文档的本地 Markdown 链接检查以及
`check_test_integrity.py` 通过，冻结资产为 317 份、299 项处置、8 项受控合同/
参考。`test_navigation.py` 的链接、负控、Build/Launch 和 runner 用例 5/5 通过。
完整 6 项入口保留一个既有 FAIL：源码树当前可计为 111 个模块文件/109 个 C++
单元，扣除测试既定 5 项增量后为 106/104，而详细设计仍登记 91 个模块文件；
该项由未修改的既有源码与设计计数触发，本轮不改权威设计掩盖失败。

需要保留的未解决项：

- WP-02 PUK 缺卡/无回包错误码及厂商凭据缓存。
- WP-03 IMSI Refresh、Legacy 通知、MCC/MNC、缓存与产品调用。
- WP-04 正式 B/C1/ICCID 共用样板。
- WP-05 两项 D05 适配最新 main 后按顺序合入及组合。
- WP-06～08 最终静态、负控、全量、sanitizer 与独立反审。
- 产品、SO/生命周期、SA/IPC/HDI、GUI 与设备门禁保持各自状态。

## 8. 下一阶段 Copilot 执行入口

1. 从经过推送核实的最新 `origin/main` 创建后续工作分支，不从 D05 checkout 后
   直接合并或变基。
2. UnlockPuk 从
   `/mnt/e/sim-m9-recovery-20261128/puk` 和 tip `c1914548c` 继续 WP-02，
   先重放缺卡与真正超时输入，不覆盖 M9 收据修复。
3. IMSI 从
   `/mnt/e/sim-m9-recovery-20261128/imsi` 和 tip `8a4af0e7b` 继续 WP-03，
   按当前 EF/Records、Refresh 和会话隔离契约适配。
4. WP-04 从最新 main 独立创建 B/C1/ICCID 共用样板。
5. 只有 WP-02、WP-03、WP-04 各自证据齐备后才进入 WP-05；不得提前将 D05
   未完成扩展写入 main。

上述七项停止问题的答案均已记录：所有仍有价值的未合入修改已定位；可恢复项
没有丢失；已完成历史成果均在 main 或明确标记为被替代；D05 保留独立；
临时集成基线可作为 WP-02～WP-04 的起点，但不构成 M9 Architecture Ready。
