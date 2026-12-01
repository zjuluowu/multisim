# 同步前后测试记录

## 输入和环境

- 工作仓起点 `8fa96905403412d1a764382c9b9148a9ebd201a3`。
- 同步与适配候选 `9a9d4f9e2d9cc22e506b87f3d3899aac5fa03633`。
- 首次候选 `6f19852fdb02c9f172e1e9d2e31dfb77a6c6097f`。它与最终代码提交相差两个 Legacy 测试文件，涉及 Records 证据采集和双卡重建用例的请求顺序。
- Linux x86_64 WSL2 6.18.58.1，Clang/LLVM 18.1.3，GN 1000，Ninja 1.11.1，Python 3.12.3。Host 使用仓库锁定的 GoogleTest、OpenSSL 头和运行库。
- 原始 JSON、XML、阶段日志、构建记录和完整差异保存于 `/tmp/multisim-upstream-20261201.Kf1y7P/`。本目录的 `test_summary.json` 保留每项执行 SHA、用例结果、原始报告路径和 SHA-256。

## 输入基线

| 类别 | 结果 | 原始报告组 |
| --- | --- | --- |
| Legacy | 152/152，迁移等价与 mutation 通过。全量命令因已删除的文档路径报错。 | `baseline-legacy` |
| Legacy CI Admission | 152/152，Integrity、架构和 GN 通过，技术命令复现同一文档错误。为避免重复 mutation 占用构建，终止该次命令的 mutation 阶段。Admission 未结论。 | `baseline-ci-direct` |
| Target | 281/281。全量命令因同一文档路径报错。 | `baseline-target-direct` |
| Both / Oracle | 24/24，12 个场景，后端与 Oracle 零差异。 | `baseline-oracle` |
| 架构 / GN / migration / integrity | 通过。 | `baseline-architecture.log`、`baseline-integrity` |
| Target ASan / TSan | 各 9/9。TSan 从 `git archive` 固定源码输入另行构建，归档不含 Git 工作树和分支。 | `asan-baseline-target`、`tsan-baseline-target` |
| Legacy ASan | 完整 Legacy 图的两个选定用例均遇 Host FFRT 线程重复 join，ASan 中止。 | `asan-baseline-legacy` |
| 原生构建与设备 | BLOCKED，无匹配 OHOS 树、hb、原生执行程序和 HDC。 | `baseline-native` |

基线来源检查旧清单缺少主线后续已保留的根 GN 差异，先在 `BUILD.gn` 停止。本轮刷新来源基线和项目差异清单，保留已登记的历史输入。

## 同步候选

| 类别 | 执行 SHA | 数量 | 结果 | 原始报告组 |
| --- | --- | ---: | --- | --- |
| Legacy | `6f19852fd` | 155/155 | PASS，首次候选独立 Legacy 全量 | `final-legacy` |
| Legacy CI Admission | `9a9d4f9e2` | 155/155 | PASS | `qualified/final-admission` |
| Target | `6f19852fd` | 282/282 | PASS | `final-target` |
| Both / Oracle | `6f19852fd` | 26/26，13 个场景 | PASS，后端及 Oracle 零差异 | `final-both` |
| 架构 / GN / migration | `9a9d4f9e2` | 23 个规则用例，109 个独立 C++ 单元，25 个 Target GN 目标 | PASS | `qualified/final-admission` 的 architecture |
| Integrity | `7e545d00e` | — | PASS | `resume/final-integrity` |
| 上游代码来源 | `7e545d00e` | 1,031 个原字节文件及 43 个本仓差异 | PASS | `resume/upstream-check.json` |
| Target ASan / TSan | `6f19852fd` | 各 10/10 | PASS | `candidate-asan-target`、`candidate-tsan-target` |
| Legacy ASan / TSan | `6f19852fd` | 各 1/1 | Core 槽数入口 PASS，完整 Legacy 图 sanitizer 门禁 BLOCKED | `candidate-asan-legacy-entry`、`candidate-tsan-legacy-entry` |
| 原生构建及设备 | `6f19852fd` | 0 | BLOCKED，产品树、hb、HDC 缺失 | `final-native` |

首次候选的 155 个业务用例和各阶段均通过。CI Admission 另外拒绝两个用例的组件证据。最终候选为 GID1 用例记录实际初始化、业务断言、RIL 预期验证和销毁结果，CPHS 解码用例使用独立 codec suite。中间候选 `7e545d00e368294e61a36d65886bf83d3c72c681` 业务 155/155，迁移等价门禁捕获到 `RECREATE_001_DualCardReenumeration` 两个槽的异步查询顺序反转。最终候选在测试夹具中确认首个查询已发出后再通知第二个槽，保持历史外部调用序列和回包阶段。最终候选独立复跑该重建用例 32 次，每次请求顺序均为槽 1、槽 0，结束时待处理回包为 0。中间候选的 mutation 阶段因已有门禁失败而终止。Target 和 sanitizer 的编译输入一致。Both 的 13 个场景、业务代码和断言一致，Legacy 全量由最终候选的 Admission 重跑。保留报告继续使用各自的实际执行 SHA。在独立索引中用反向补丁重建并核对首次候选树 `6d3db01a2ae755706e298eb78c4b73b519cd4744`。 [首次候选反向补丁](first_candidate_source_delta.diff)

Legacy 和 Target 通过独立程序比较槽数返回，Oracle 样本来源为上游
`68bf19507`。Records 回归覆盖等于 serial 边界、当前响应及旧响应；
CPHS 回归覆盖首个 FF、扩展转义、双 ESC 及半字节输入。两项隔离复跑的报告组为 `resume/final-records-focus`。
上游源码 CRLF 格式保留。按 CRLF 口径执行 diff 空白检查时，
唯一差异为上游 `napi_sense.cpp:43` 的空白行，已核对该文件的 blob 与上游完全一致。

## 可复现命令

从工作仓根目录执行。输出位置用于保留独立报告。

```sh
TEST=telephony_core_service/services/multisim/test
OUT=/tmp/multisim-upstream-recheck
mkdir -p "$OUT"
git fetch --no-tags https://gitcode.com/openharmony/telephony_core_service.git 26ab42bff524c23a080609d730ac750e97a47fae
python3 -B "$TEST/scripts/check_upstream_sync.py" --output "$OUT/upstream.json"
python3 -B "$TEST/scripts/test.py" integrity --output "$OUT/integrity"
python3 -B "$TEST/scripts/run_architecture.py" --with-gn --migration --output "$OUT/architecture"
python3 -B "$TEST/scripts/test.py" all --backend legacy --jobs 5 --output "$OUT/legacy"
python3 -B "$TEST/scripts/test.py" all --backend target --jobs 5 --output "$OUT/target"
python3 -B "$TEST/scripts/test.py" all --backend legacy --ci --jobs 5 --output "$OUT/admission"
python3 -B "$TEST/scripts/test.py" run --backend both --compare-with-oracle --jobs 5 --output "$OUT/both"
python3 -B "$TEST/scripts/test.py" run --backend both --filter SIM-GET-REAL-COUNT-CALLER-VISIBILITY --compare-with-oracle --output "$OUT/slot-count"
python3 -B "$TEST/scripts/test.py" device --backend legacy --ohos-root /mnt/e/OpenHarmony --output "$OUT/native"
```

Sanitizer 使用既有 Host GN 工程。复制已验证 Host `.host-out/build/args.gn`
到独立输出目录，分别启用 `host_asan = true` 或 `host_tsan = true`。
Target 另设 `host_step_debug = true`，Legacy Core 入口使用默认 LTO。
用 `gn gen <输出> --root="$PWD/$TEST/framework/internal/host"` 和
`ninja -C <输出> sim_test_target_host` 或 `sim_primary_slot_entry_test` 构建，
再用 `scripts/run_gtest.py --binary <程序> --output <报告> --filter <用例>`
逐进程运行。Target 过滤为
`TargetRealSimCount.*:AF2Imsi.*:AF2EfRecords.*:AF2Iccid.Refresh*`，
Legacy 为 `PrimaryEntry.ThirdSlotVisibilityFollowsCaller`。
Legacy Core 的无 LTO sanitizer 尝试遇产品 EventRunner/EventHandler 链接缺口；
相同入口使用默认 LTO 后实测通过。
