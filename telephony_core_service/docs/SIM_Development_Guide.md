# SIM 多卡重构开发与测试指南

## 1. 代码导航

| 业务能力 | 主要目录 | 主要职责 |
| --- | --- | --- |
| 账户发现、绑定、资料、号码、激活 | `services/multisim/account/` | Account、Topology、Binding、账户 Store 和账户专属 Adapter |
| Primary、Voice、SMS、Data 角色 | `services/multisim/role_assignment/` | 角色写集、准入、转换、Primary 业务步骤与通知 |
| PIN/PUK、EF、Records、安全、卡应用、eSIM 卡侧协议 | `services/multisim/card/` | Card Session、LoadSession、卡文件、协议与卡运行状态 |
| Radio、硬件资源、设备结束与重建资格 | `services/multisim/device/` | ResourceBarrier、Radio 执行端口和设备证据 |
| API 兼容、旧输出、公共请求、装配与导出 | `services/multisim/infrastructure/` | Compatibility、Request、Assembly；不持有业务事实 |
| 统一测试 | `services/multisim/test/` | Legacy/Target Host、shared/target 场景、Oracle、证据和导航 |
| 恢复工具 | `services/multisim/tools/` | 基线与检查点可达性核对，不执行业务测试 |

需要精确到文件或 GN target 时，查
[源码详细设计](reference_archive/architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md)。
需要定位旧入口、SIM-001～062 或 WU-01～09 时，查
[功能迁移设计](reference_archive/migration/SIM_Architecture_Refactor_Design.md)。

## 2. 新增业务功能

1. **定位范围。** 从 SIM 功能、旧 API 和 WU 确认被修改的入口、后台、恢复、
   查询回写和重试路径。
2. **确定 Owner。** 先说明谁拥有账户、Binding、角色、卡 Session、设备资源或
   对应字段；不先设计公共 Store 或公共 Service。
3. **复用机制。** 优先复用 Topology、Assignment、Session、LoadSession、
   ResourceBarrier、Request/Completion 和现有 Oracle 场景。
4. **建立正式入口。** Target 业务从真实 `SimModule`/Owner 入口进入；测试替身
   只提供受控外部事实，不直接修改 Owner 内部状态。
5. **保存原关联。** 异步任务固定 Owner、Binding、Session、epoch/request、
   route、字段资格和必要 Store/设备票。
6. **区分完成阶段。** 分开接纳、设备返回、业务效果、持久化、业务终态、
   回调/通知和资源可复用。
7. **处理失败与生命周期。** 明确 Unknown/部分效果、迟到结果、Stop、Drain、
   销毁和跨实例重建；未证明静止时不安全重试或释放。
8. **补测试。** 可移植语义优先放在 `cases/shared/`；Target 机制或独有入口
   放在 `cases/target/`；已批准差异保留独立契约和 Oracle。

## 3. 修改约束

- 不绕过 Account/Role Assignment/Card/Device 正式边界直接调用底层实现。
- 不在多个模块复制同一状态、重试、Binding、Session 或资源屏障。
- 不让 Store、Adapter、Request、Compatibility 或 Assembly 获得业务写权。
- 不把位置、账户和设备路由合并成一个 ID。
- 不引入总 target、公共聚合或跨层私有 include 来消除表面依赖环。
- 不复制 66250 eSIM 高层任务状态机，不从参数推导设备 READY 或资源静止。
- 不夹带行为修复、API/ABI/schema 改变或产品接入；需要批准时独立说明。
- Legacy/Target、Host/产品、架构 Ready/生产切换分别验证。

异步、Store、Stop/Drain 和跨形态细节见
[架构快速指南](SIM_Architecture_Quick_Guide.md)；已批准 CD-01～CD-04
见[兼容决策归档](reference_archive/architecture/AF2_Compatibility_Decisions_Approved_20261126.md)。

## 4. 测试选择

| 模式 | 用途 | 不能证明 |
| --- | --- | --- |
| Legacy | 对成熟 `services/sim/` 建立兼容基线和缺陷签名 | Target、产品接入或 Target 写权 |
| Target | 验证目标 `services/multisim/` Host 对象图和业务机制 | Provider/RIL/HDI/SA/IPC/真实设备 |
| Both | 对相同 Scenario 运行双后端并比较 Oracle | 两端未覆盖的产品差异 |
| Host | Linux/WSL 组件、构建、单例、LLDB、sanitizer 和契约验证 | OHOS 产品构建、SO/ABI/CFI、生命周期和硬件静止 |

统一入口自动选择后端时只用于精确用例；并行、对比和门禁应显式传入
`--backend legacy|target|both`。

## 5. 常用命令

从仓库根运行：

```sh
TEST=telephony_core_service/services/multisim/test

# 构建、发现、精确运行和调试
python3 -B "$TEST/scripts/test.py" build
python3 -B "$TEST/scripts/test.py" list --filter MySuite.MyCase
python3 -B "$TEST/scripts/test.py" run --backend target --filter MySuite.MyCase
python3 -B "$TEST/scripts/test.py" debug --backend target \
  --debug-build --filter MySuite.MyCase

# 双后端共同场景
python3 -B "$TEST/scripts/test.py" run --backend both \
  --filter SIM028-LEGACY-C0-DUAL-PRIMARY0

# 完整 Legacy/Target 门禁
python3 -B "$TEST/scripts/test.py" all --backend legacy --ci
python3 -B "$TEST/scripts/test.py" all --backend target --ci

# 架构、GN、迁移和完整性
python3 -B "$TEST/scripts/run_architecture.py" \
  --with-gn --migration --output /tmp/multisim-architecture-check
python3 -B "$TEST/scripts/test.py" integrity
```

每次运行读取输出目录中的 `result.json`、单例 XML、日志和退出码；精确单例
可加 `--full-evidence` 固化 ELF 与源码哈希。Target 逐步调试使用
`--debug-build`；依赖、VS Code Testing、断点和 LLDB 见
[Host 使用说明](../services/multisim/test/docs/Host_Usage.md)。

OHOS 原生验证只在具备完整产品树时运行对应 `test.py device --ohos-root`
或 `hb build` 命令；本任务不把 Host 命令当作产品替代。ASan/TSan 只覆盖
实际运行的后端和输入范围；Oracle=0、Host PASS 或一次 GUI 场景都不能扩大到
未测功能或设备。

## 6. 测试设计与调试

- 共同外部语义只写一份 Scenario，Legacy/Target 装配分别注入。
- Mock 只模拟外部 Store、Provider、RIL/设备事实；不得替换被测 Owner。
- 精确失败先查该用例 XML、result.json、GTest ID 和生产源码 CompileUnit。
- 并发用例保存请求/Session/route/字段版本，验证故障、迟到和 Stop。
- VS Code 中执行 Prepare Testing Panel，先 Run 再 Debug；确认断点落在真实
  production CompileUnit，而不是 G2a reference 或旧源码副本。
- 产品缺环境时登记 `BLOCKED`/`NOT_RUN`，不得改为 PASS 或加入伪产品桩。

双后端设计、更多场景和 Host 调试专项保存在
[备查资料](reference_archive/README.md)。

## 7. 开发完成标准

完成一个业务变更时至少确认：

- 架构边界和唯一写权未被破坏，跨层依赖与 GN 仍合法；
- 旧输入/错误/返回/通知/部分效果按批准契约验证；
- 有精确测试、适用的 Legacy/Both/Oracle 差分和 Target 回归；
- 并发、迟到结果、Stop/Drain、Unknown 和资源恢复有覆盖；
- Adapter、Session、Channel、队列、订阅和对象图按生命周期释放；
- 只修改本任务授权范围，没有混入生产切换、Golden 或证据重写；
- `git diff --check`、链接检查和适用门禁通过；
- 在[唯一执行状态](SIM_Refactor_Execution_State.md)只更新本次相关任务，
  不新增长期执行报告。
