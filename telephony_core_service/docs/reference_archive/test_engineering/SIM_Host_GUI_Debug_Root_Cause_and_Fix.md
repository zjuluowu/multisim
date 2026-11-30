# SIM Host GUI 断点根因与修复

## 结论

**`GUI_DEBUG_READY`**

输入基线为 `e5b9753b70704fd19071ccbe06de2c7eb079f937`。CLI LLDB 的
函数断点、源码行断点、调用栈、局部变量、生产链路及继续执行均已验证。
工程关闭阶段，架构负责人明确确认约定的 Windows VS Code GUI 人工验收通过。
登记为：

- `GUI_MANUAL_VALIDATION = PASS`
- `GUI_VALIDATION_SOURCE = ARCHITECTURE_OWNER_MANUAL_CONFIRMATION`

该确认适用于
`RealSimPrimary.C0CoreToRealManagerAndController` 的 Testing 面板 Debug
Test：打开真实
`telephony_core_service/services/core/src/core_service_sim.cpp`，源码行断点
命中 `CoreServiceSim::SetPrimarySlotId`，Call Stack/Variables 可观察，可进入
`SimManager::SetPrimarySlotId` 和 `MultiSimController::SetPrimarySlotId`，
并在 Continue 后正常结束。它不是 Copilot GUI 自动化记录，也不扩张为全部
Legacy/Target 用例或产品/设备验收。

## 问题现象与实际根因

仓库存在两个 `CoreServiceSim::SetPrimarySlotId` 源码定义：

| 文件 | ELF |
| --- | --- |
| `telephony_core_service/services/core/src/core_service_sim.cpp` | `sim_primary_slot_real_test`、`sim_upstream_query_test` |
| `test/framework/internal/host/g2a_reference/core_service_sim.cpp` | G2a `sim_g2a_query_test` 参考实现 |

Testing 面板中的
`RealSimPrimary.C0CoreToRealManagerAndController` 使用
`sim_primary_slot_real_test`。若断点放在 G2a reference 文件，CodeLLDB
尝试把该源码位置绑定到 `sim_primary_slot_real_test`，但对应编译单元不在
ELF 中，断点无法命中。当前 IDE 选中文件正是这一历史参考实现。

实际生产 Core 文件不存在符号或源码路径问题：

- ELF 带 `.debug_info`、`.debug_line`、`.debug_line_str` 且未 strip。
- `nm -C` 找到真实
  `OHOS::Telephony::CoreServiceSim::SetPrimarySlotId(int)`。
- LLDB `image lookup -v` 的 CompileUnit 是
  `/mnt/e/github/multisim/telephony_core_service/services/core/src/core_service_sim.cpp`。
- 函数入口、真实源码第 518 行分别命中；`slotId=1`。
- 继续执行后该用例 PASS。

## 实际调用链

```text
RealSimPrimary.C0CoreToRealManagerAndController
  -> SimGuard::SimTest::SelectPrimary
  -> Sim028Host::PrimaryEnvironment::SetPrimarySlotId
  -> services/core/src/CoreServiceSim::SetPrimarySlotId
  -> SimManager::SetPrimarySlotId
  -> MultiSimController::SetPrimarySlotId
  -> RadioProtocolController::GetRadioProtocolModemId
  -> SavePrimaryCardInfo / SendMainCardBroadCast
  -> SetDefaultCellularDataSlotId / NotifySimAccountChanged
```

业务阶段断点链 L01–L10 全部命中；参数均为 `slotId=1`，并观察到原
Primary/Data 参数及通知后正常结束。初始化阶段断点与业务阶段分开：只有
Core 主入口命中后才启用后续断点，避免用初始化阶段调用冒充业务证据。
进一步从 Core 的 return 调用处执行 Step Into，进入
`SimManager::SetPrimarySlotId(slotId=1,isUserSet=true)`；步进到 Manager
调用 Controller 的语句后再次 Step Into，进入可内联但带 DWARF 的
`MultiSimController::SetPrimarySlotId`，随后测试退出 0。

## H01–H12 排查

| 假设 | 结论 |
| --- | --- |
| H01 GUI 选错测试程序 | 不成立。Testing entry 明确指向 `sim_primary_slot_real_test`；CLI/调试运行同一二进制。 |
| H02 GUI 未执行增量构建 | 不成立。`runTask.before` 绑定 `Build sim_primary_slot_real_test`；热构建 Ninja CXX/LINK 均为 0。 |
| H03 GUI 加载历史 ELF | 未发现。Run/Debug pattern 与构建 target 同名，ELF SHA 可核验；Prepare 增加源码 CompileUnit 护栏。 |
| H04 缺少调试符号 | 不成立。ELF 含 DWARF，未 strip，symbol lookup PASS。 |
| H05 DWARF 路径不匹配 | 不成立。CompileUnit 使用当前 `/mnt/e/github/multisim` 绝对路径，line 518 可解析。 |
| H06 优化/LTO 影响 | 次要影响。Legacy 是 O1/full-LTO；部分行由 518 映射到下一条可执行语句 519，但函数和可执行源码行可稳定命中。 |
| H07 TestMate/CodeLLDB 不一致 | 配置本身一致；Debug 使用独立 `configTemplate`，Program/CWD/Env 来自同一 executable entry。 |
| H08 F5 与 Testing 使用不同配置 | 存在模型差异：F5 C0 为双激活，Testing 默认 single-active；二者 ELF 相同，不是当前未命中根因。 |
| H09 初始化失败或未进入业务 | 不成立。真实 Core 调用、参数、广播及后续链路全部执行。 |
| H10 Legacy/Target 不对称 | 确认。Target 有可链接的 O0/no-LTO；Legacy O0/no-LTO 因既有产品符号闭包失败。Legacy 保持 O1/full-LTO DWARF。 |
| H11 缓存迁移不一致 | 当前未发生；构建器保留 ELF 身份锁，`Prepare` 检查实际 CompileUnit。 |
| H12 同名重复实现 | **确认根因**。G2a reference 和真实 production 的同名函数属于不同 ELF。 |

## 修复

1. 构建器从 GN `compile_commands.json` 生成
   `.host-out/clangd/compile_commands.json`，日常 clangd 索引仅保留真实
   production `CoreServiceSim`，排除 `g2a_reference`。
2. 索引生成使用 compile database 及生成器文件身份缓存。热运行只复用
   metadata，实测约 0.01–0.03 秒；不在每次 Run 全量重读或重建索引。
3. VS Code `files.exclude` 和 `search.exclude` 隐藏 G2a 历史参考目录，避免
   Go to Definition / 搜索意外打开重复实现。需要维护 G2a 时仍可直接打开。
4. G2a source 增加只读参考警告，目录 README 指向真实 Legacy 调试源码。
5. `check_editor.py` 在 Prepare 时使用 LLDB `image lookup -v` 验证：
   `sim_primary_slot_real_test` 的 Core Symbol CompileUnit 必须精确等于
   当前仓库的 `services/core/src/core_service_sim.cpp`；Target Symbol 必须
   精确来自当前仓库的 `sim_module_factory.cpp`。源码行断点还必须解析到
   预期 Symbol，不能只命中同文件的其他函数。负控覆盖其他 checkout 路径
   和同文件无关函数。
6. Legacy 仍使用经过验证的 O1/full-LTO Verify ELF。实测 O0/no-LTO 因
   Parcel、TelProfileUtil、OS Account 等既有产品符号无法链接；不加入
   fake production stub。

## 开发者使用

1. 从 Testing 面板运行 **Prepare Testing Panel**。
2. 打开
   `telephony_core_service/services/core/src/core_service_sim.cpp`。
3. 在 `SetPrimarySlotId` 的 `return simManager_->SetPrimarySlotId(...)`
   可执行行设置断点。
4. 在 Testing 面板的 `sim_primary_slot_real_test` 下调试
   `RealSimPrimary.C0CoreToRealManagerAndController`。
5. 确认停在真实 Core CompileUnit，Call Stack 下一帧为
   `PrimaryEnvironment::SetPrimarySlotId`，`slotId=1`。

不要在 `g2a_reference/core_service_sim.cpp` 中调试该用例；该文件只属于
`sim_g2a_query_test` 历史读闭包。

## 性能

5 次热 CLI 采样，单位为秒：

| 场景 | P50 | 最小–最大 |
| --- | ---: | ---: |
| Legacy C0 Run | 5.377 | 2.991–6.838 |
| Target Primary Run | 1.792 | 1.773–1.816 |

Legacy 波动来自 DrvFS Ninja 状态扫描（1.41–3.99 秒，CXX/LINK 均为 0），
新增 clangd cache 复用仅 0.013–0.030 秒。既有 20 轮 Legacy 历史 P50 为
2.999 秒，本轮 5 轮样本受磁盘波动影响；没有新增编译或链接。Target 仍在
原 ext4 Developer 快路径，未出现回退。

## 回归与限制

- CLI LLDB 函数断点：PASS。
- 真实源码行断点：PASS。
- Core → Manager → Controller → Radio → Data/Notify 链：10/10 PASS。
- Step Into Core → Manager → Controller：PASS，`isUserSet=true`。
- 继续运行并退出 0：PASS。
- Legacy `test.py debug`：PASS。
- Target `test.py debug`：PASS。
- Prepare Testing Panel Legacy/Target：PASS。
- Legacy full 152/152 + CI Admission：PASS。
- Target full 281/281：PASS。
- Both 24/24 + Oracle：PASS，differences 0。
- Legacy/Target Prepare symbol/line provenance：PASS。
- 错 ELF (`sim_g2a_query_test`) 使用 Legacy production 断点：FAIL（护栏预期）。
- Legacy O0/no-LTO：BLOCKED（既有 product symbols）。
- GUI 人工验收：PASS，来源为架构负责人明确确认；适用范围仅上述 C0 场景。

原始 `sim_host_gui_debug_20261130` 证据目录仍保留采集当时的 `GUI_NOT_RUN`
事实，不将本轮人工确认反写为 Copilot 采集结果。历史 validation JSON、
截图或日志中缺少的字段不会被补造。

原始证据见
[sim_host_gui_debug_20261130](../../../services/multisim/test/docs/evidence/sim_host_gui_debug_20261130/README.md)。

