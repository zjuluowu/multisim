# SIM 测试命名规范

Target 测试辅助类型置于 `OHOS::Telephony::MultiSim::Test`，仅当前翻译单元使用的
类型还可放在匿名命名空间。生产类型沿用源码名称，如 `SimTopologyService` 和
`SimAssignmentService`。对照声明和构造参数即可看出测试在哪个端口注入替身。

| 类型 | 命名 | 使用方式 |
| --- | --- | --- |
| Fixture | `XxxTestFixture` | 管理测试装配和状态，例如 `TopologyDiscoveryTestFixture` |
| Fake | `FakeXxx` | 提供可操作的简化实现，例如 `FakeDiscoveryAccountStore` 的内存行、匹配和可控回执 |
| Mock | `MockXxx` | 通过框架或显式期望验证交互 |
| Stub | `StubXxx` | 返回固定或预设值，例如 `StubRejectingAccountStore` |
| Spy | `SpyXxx` | 观察并委托给现有实现 |
| 记录型替身 | `RecordingXxx` | 保留调用供测试体断言，例如 `RecordingLegacyIntCompletionPort` |
| 故障注入 | `FaultInjectingXxx` | 委托给生产实现并控制回执，如 `FaultInjectingAccountRolePlanningPort` |
| 驱动器 | `XxxTestDriver` | 执行测试操作序列 |
| 场景 | `XxxTestScenario` | 描述可复用的测试输入和流程 |
| 测试数据构造器 | `XxxTestDataBuilder` | 构造一组有意义的业务输入 |
| 端口集合 | `XxxTestPorts` | 持有装配使用的端口，如 `MetadataStoreTestPorts` |

`MetadataStoreTestPorts` 中的 `SimAccountStoreAdapter` 仍是真实生产类。其前后分别
连接生产 Topology 和测试端口，`FakeDiscoveryAccountStore` 与
`FakeAccountMetadataProviderPort` 模拟各自的数据边界。
`RecordingAssignmentOutputPort` 捕获通知请求，事件来自生产决策，接收方为测试记录器。

GoogleTest suite 名是外部选择接口。现有 `TEST_F(AF2Imsi, ...)` 通过
`using AF2Imsi = ImsiRecordsTestFixture;` 保持全部注册 ID。新 fixture 可直接
用规范名称注册。Legacy 公开入口和平台 shim 保留既有名称，避免破坏生产 include、
测试脚本、Golden 和已有开发操作。新 Legacy 辅助类型采用同一角色命名。

在仓库根执行 `python3 -B telephony_core_service/services/multisim/test/scripts/check_test_naming.py`。
门禁扫描 Target 用例 CPP 和头文件的类型定义。非继承的嵌套值记录由外层类型提供语境。
