# SetPrimarySlotId Legacy 入口代码修改必要性审查报告

> 历史专项审查。修复已通过 `412bd6faad0d83072c2fb7613b71b9c6b7668a08` 落地。
> 下文保留当时的审查、修复与验收要求。后续用例设计见 [SetPrimarySlotId 系统测试设计](../../test_engineering/SetPrimarySlotId_系统测试用例设计说明书_v6.0.md)，该轮结果见[专项证据](../../../../services/multisim/test/docs/evidence/set_primary_special_20261130/README.md)。

## 1. 审查结论

**结论：不必要修改 Legacy 生产代码。**

审查对象：

| 提交 | 修改 |
|---|---|
| `6172c7adb1806823cfb62e92a9519c8b1477a435` | 抽取 `CoreServiceProxy::SetPrimarySlotId` 分发 |
| `d6b895cb1390ad2b55583c49391fba6705c1c8bd` | 抽取 `CoreServiceStub::OnSetPrimarySlotId` 分发 |

两项修改均未修复真实生产缺陷、兼容缺陷或必要接口问题，也未改变公开业务契约。
其直接动机是让 `primary_entry_test.cpp` 调用新模板 helper。现有测试设施已经
能够验证真实 Proxy；Stub 也可在既有 `core_service_test_base` 的真实源码闭包中
通过 `OnRemoteRequest` 验证，不需要向 Legacy 生产源码添加测试辅助层。

因此本轮建议并实施：

1. 将 `core_service_proxy.cpp` 和 `core_service_stub.cpp` 恢复到两项提交前的字节；
2. 删除两个仅用于测试的 production helper 头文件；
3. 删除只调用 helper/lambda、未进入真实生产入口的 Host 用例；
4. 在现有 OHOS 原生测试目标中增加真实 Proxy/Stub/Parcel/handler 断言；
5. 仍将真实 Binder IPC、Parcel 写失败等产品环境项保留为独立门禁。

## 2. 逐项修改分析

### 2.1 `d6b895cb1`：Stub 抽取

| 变更 | 分析 |
|---|---|
| 新增 `services/core/include/core_service_primary_stub_dispatch.h` | 新增 `DispatchPrimarySlotId` 模板，输入 read/set/write 三个 lambda；又定义 `kPrimaryStubDispatchSuccess = 0` 替代生产代码已有 `NO_ERROR`。该类型仅被一个生产方法和测试使用，不承载业务职责。 |
| `core_service_stub.cpp` 新增 include | 使生产编译单元依赖纯测试驱动抽象。 |
| `OnSetPrimarySlotId` 改为调用模板 | 读取、业务委托、回复失败处理和返回码被拆成三个 lambda。控制流在当前输入下与原实现形式相近，但修改没有由真实 Stub/Parcel 测试证明必要性。 |
| `primary_entry_test.cpp` 新增 4 个 `DirectStubDispatch*` 用例 | `DispatchPrimaryToCore` 在测试进程内读取测试 lambda 提供的 `slotId`，直接调用 `CoreServiceSim`，再把返回值写入测试变量。没有构造 `MessageParcel`，没有调用 `CoreServiceStub::OnRemoteRequest` 或 `OnSetPrimarySlotId`，也没有执行真实 reply `WriteInt32`。 |

### 2.2 `6172c7adb`：Proxy 抽取

| 变更 | 分析 |
|---|---|
| 新增 `interfaces/innerkits/include/core_service_primary_proxy_dispatch.h` | 将一个很小的“校验后发送”序列放入 InnerKits include。它既不是公共 IPC DTO，也不是可复用 InnerKits 能力。 |
| `core_service_proxy.cpp` 新增 include | 生产 Proxy 依赖该测试驱动模板。 |
| `SetPrimarySlotId` 改为模板调用 | `IsValidSlotId` 和全部原 IPC body 被分成两个 lambda；写 token、取 Remote、SendRequest、读 reply 的顺序整体未改，但引入了不必要的 Lambda/模板边界。 |
| `primary_entry_test.cpp` 新增 3 个 `ProxyDispatch*` 用例 | 测试的 `validSlot` 是 `slot >= 0 && slot < 2` 的测试 lambda，`sendRequest` 也是测试 lambda。测试没有实例化 `CoreServiceProxy`，没有调用 `IsValidSlotId`，没有执行 `MessageParcel` 或 `IRemoteObject::SendRequest`。 |

## 3. 修改必要性

### 3.1 原 CoreServiceProxy 是否无法测试

**不能成立。**

仓库已有
`test/unittest/core_service_gtest/core_service_native_branch_test.cpp`：

- `TestIRemoteObject` 是真正实现 `IRemoteObject::SendRequest` 的 Fake；
- 测试直接构造 `CoreServiceProxy`;
- `core_service_native_branch_test` 使用真实 `tel_core_service_api`；
- `Telephony_CoreServiceProxy_002` 已实际调用
  `coreServiceProxy.SetPrimarySlotId(INVALID_SLOTID)`。

因此原 Proxy 不需要生产模板即可测试。需要改进的是测试 Fake 对请求码、
Parcel 内容和次数的记录，而不是生产实现。

### 3.2 原 CoreServiceStub 是否无法测试

**Host 多 SIM 测试现有 compile-only stubs 无法完整运行，但仓库原生测试设施可以。**

`test/core_service_test.gni` 的 `core_service_base_src` 包含真实
`services/core/src/core_service_stub.cpp`。`tel_core_service_native_branch_gtest`
依赖 `core_service_test_base`，可使用真实 `MessageParcel` 和 `CoreService`。
测试代码可从 `OnRemoteRequest` 进入 handler map，最终调用真实
`OnSetPrimarySlotId`，并由子类覆盖 `CoreService::SetPrimarySlotId` 捕获
业务委托；不需要修改 `CoreServiceStub`。

Host 当前的 `compile_declarations.h` 只声明 compile-only Parcel/IPC 类型，
没有真实 Binder、token/缓存或 `SendRequest` 运行模型。这说明该项不能在
`sim_primary_slot_entry_test` 中由一对 helper 补齐，而应归入真实产品/原生
单测或明确 `PRODUCT_GATE`。

### 3.3 是否存在替代方案

| 方案 | 结论 |
|---|---|
| Fake `IRemoteObject` + real `CoreServiceProxy` | 可行，仓库已有；无需生产修改。 |
| Stateful Fake remote 记录 code/Parcel/次数 | 可行，仍完全位于测试代码。 |
| real `MessageParcel` + real `CoreServiceStub::OnRemoteRequest` | 可行于 `core_service_test_base` 原生闭包；无需生产修改。 |
| `CoreService` 子类覆盖 public virtual `SetPrimarySlotId` | 可行，可隔离业务层并真实验证 handler 委托与 reply。 |
| Binder IPC 端到端 | 需要真实 Binder/SA/系统环境，不能由 Host lambda 或 compile-only 类证明。 |

## 4. 测试真实性评估

### 4.1 两个提交新增的 Host 用例

| 问题 | 实际结论 |
|---|---|
| 是否调用 `CoreServiceProxy::SetPrimarySlotId` | 否 |
| 是否使用真实 `CoreServiceProxy::IsValidSlotId` | 否；使用测试 lambda |
| 是否执行 `MessageParcel` | 否 |
| 是否执行 `Remote()->SendRequest` | 否；使用测试计数 lambda |
| 是否进入 `CoreServiceStub::OnRemoteRequest` | 否 |
| 是否执行 `CoreServiceStub::OnSetPrimarySlotId` | 否 |
| 是否读取真实 MessageParcel slot | 否 |
| 是否执行真实 MessageParcel reply write | 否 |
| 测试层级 | **辅助函数单元测试** |
| 是否可称为 Proxy Handler 测试 | 否 |
| 是否可称为真实 IPC 分发测试 | 否 |
| 是否可称为 Binder IPC 端到端测试 | 否 |

`DirectStubDispatchReportsReplyWriteFailureAfterServiceResult` 只让
`writeResult` lambda 返回 false，不能证明真实 `MessageParcel::WriteInt32`
的失败路径。

### 4.2 修正后的真实生产入口测试

`test/unittest/core_service_gtest/core_service_native_branch_test.cpp` 增加：

- real `CoreServiceProxy` + fake `IRemoteObject` + real `MessageParcel`；
- 无效槽位：至少发生一次真实 SIM 数量查询，但
  **不发生 `SET_PRIMARY_SLOTID` SendRequest**；
- 有效槽位：真实 `SET_PRIMARY_SLOTID` 一次，核对接口 token 和槽位 Parcel；
- real `CoreServiceStub::OnRemoteRequest` + handler map + real
  `OnSetPrimarySlotId`，核对原槽位委托和真实 reply。

这里的 Proxy 级测试不是 Binder IPC 端到端，因为 `IRemoteObject` 是进程内
Fake；Stub 测试也不是 Binder IPC 端到端，但它们分别是生产 Proxy/Handler
真实执行测试。

## 5. 行为等价性分析

### 5.1 Proxy 修改前后

| 项目 | 修改前 | 抽取后 | 审查结论 |
|---|---|---|---|
| 日志 | 入口 log 相同 | 相同 | 未观察到差异 |
| 参数校验 | `IsValidSlotId` 先执行 | helper 调用 lambda 内的 `IsValidSlotId` | 顺序形式相同 |
| SIM 数量查询 | `IsValidSlotId` 间接调用 | 相同 | 新 Host helper 测试未覆盖这个真实副作用 |
| Invalid 返回 | `SLOTID_INVALID` | 相同 | 形式相同 |
| token 写入 | `WriteInterfaceToken` | lambda 内相同调用 | 形式相同 |
| token 失败 | `WRITE_DESCRIPTOR_TOKEN_FAIL` | 相同 | 未被真实代码测试验证 |
| slot 写入 | 一次 `WriteInt32(slotId)` | 一次相同调用 | 形式相同 |
| Remote 空 | `IPC_CONNECT_STUB_FAIL` | 相同 | 未被新 Host 用例覆盖 |
| SendRequest | 一次，原 code/Parcel/reply/option | 一次相同 | 实际执行由原生 Fake remote 验证 |
| SendRequest 失败 | `IPC_CONNECT_STUB_FAIL` | 相同 | 需原生 test 分支验证 |
| reply | `ReadInt32` | 相同 | 实际执行由原生 Fake remote 验证 |

### 5.2 Stub 修改前后

| 项目 | 修改前 | 抽取后 | 审查结论 |
|---|---|---|---|
| Parcel 读取 | `data.ReadInt32()` | read lambda 调用 | 形式相同 |
| 业务委托 | `SetPrimarySlotId(slotId)` | lambda 调用 | 形式相同 |
| reply | `reply.WriteInt32(result)` | write lambda 调用 | 新 Host helper 未执行 MessageParcel |
| reply 失败 | `WRITE_REPLY_FAIL` | helper false 后相同 | 新 Host helper 只模拟 false |
| 成功返回 | `NO_ERROR` | `kPrimaryStubDispatchSuccess=0` | 当前值相同，但用裸 0 复制平台语义 |
| handler 日志 | 失败日志在原 handler | 改入 lambda，仍同一位置 | 形式相同 |

**未单独验证的行为不能仅凭相似源码宣称等价。** 当前修复通过将生产源码
精确恢复到提交前字节，消除了是否等价的问题；原始公共行为由未修改的源码
自身保留。

## 6. 关键附带发现：Proxy 的“零 IPC”结论错误

`CoreServiceProxy::SetPrimarySlotId` 调用 `IsValidSlotId`，而
`IsValidSlotId` 调用 `GetCurMaxSimCount`。后者通过 `GetMaxSimCount` /
`GetRealSimCount` 使用 `IRemoteObject::SendRequest` 查询数量。

因此，对 `-1` 或 `100` 的真实 Proxy 调用并不是“零 IPC”：

- 会先发送 SIM 数量查询；
- 随后不发送 `SET_PRIMARY_SLOTID`。

被删除的 Proxy helper 用测试 lambda 直接判断范围，所以只证明 helper 内部
没有调用 send lambda，错误地越过了真实 `IsValidSlotId` 的查询副作用。

## 7. 架构风险

1. **测试驱动生产抽象：** 两个 template 只因测试难以运行真实入口而存在。
2. **InnerKits 公共面污染：** Proxy helper 位于 InnerKits include，尽管未改变
   ABI/IDL，仍让内部测试实现进入公共头文件搜索面。
3. **错误测试口径：** “Direct Stub Dispatch”“Proxy zero IPC” 的属性将 helper
   测试描述成真实 Handler/IPC 测试。
4. **Legacy 基准污染：** 业务行为未改，但 Legacy 字节不再是历史实现，增加了
   未来测试/同步审查噪声。
5. **重复平台语义：** `kPrimaryStubDispatchSuccess = 0` 复制 `NO_ERROR`。
6. **没有 Target 影响：** 未修改 `services/multisim` 生产源码、
   `AssignmentService`、`SimModule`、Account/Role/Device Owner 或生产写权；
   Legacy/Target Scenario、Golden、Oracle 也未改变。

## 8. 最小化修复

1. 恢复：
   - `frameworks/native/src/core_service_proxy.cpp`
   - `services/core/src/core_service_stub.cpp`
2. 删除：
   - `interfaces/innerkits/include/core_service_primary_proxy_dispatch.h`
   - `services/core/include/core_service_primary_stub_dispatch.h`
3. 删除 `primary_entry_test.cpp` 中 7 个 helper/lambda 用例；保留原有真实
   `CoreServiceSim`、权限、能力、Manager、生命周期及业务测试。
4. 使用现有 `core_service_native_branch_test.cpp`：
   - 增强 Fake remote 对 request code、slot Parcel、interface token 和 reply 的记录；
   - 调用真实 `CoreServiceProxy::SetPrimarySlotId`；
   - 用实际 `CoreService` 子类调用真实 `OnRemoteRequest`、handler map 和
     `OnSetPrimarySlotId`。
5. Binder/SA/Parcel 写失败仍记录为产品/系统测试门禁，不用 lambda 冒充。

## 9. 撤销建议

**建议撤销两个提交中对 Legacy 生产代码和公共/服务 helper 头的修改。**

“撤销”采用后继修复提交恢复源码，不重写已发布历史。测试工程优化保留在
原生真实生产入口测试中；Legacy 业务实现保持不变。

## 10. 验收

必须重新执行：

```sh
TEST=telephony_core_service/services/multisim/test
python3 -B "$TEST/scripts/test.py" all --backend legacy --ci
python3 -B "$TEST/scripts/test.py" all --backend target
python3 -B "$TEST/scripts/test.py" run --backend both
python3 -B "$TEST/scripts/run_architecture.py" --with-gn --migration \
  --output /tmp/multisim-architecture-check
python3 -B "$TEST/scripts/test.py" integrity
git diff --check
```

Host 验证只证明恢复后的 Legacy Core/Manager/Controller、Target、Oracle 和
架构护栏。`tel_core_service_native_branch_gtest` 属于真实 OHOS 原生目标；
若当前环境缺少完整产品树、`hb` 或依赖，必须登记 `NOT_RUN/PRODUCT_GATE`，
不能用 Host helper 测试替代。

恢复后的重点源码验收条件：

- Proxy/Stub 生产文件与 `d6b895cb1^` / `6172c7adb^` 分别字节一致；
- 没有保留生产 helper 头或 InnerKits 新测试 API；
- Host `PrimaryEntry` 仍执行真实 `CoreServiceSim`；
- 新增原生测试源码直接实例化 Proxy 或经过 `OnRemoteRequest`；
- Golden、Oracle、Target Owner、WU 写权均无变化。
