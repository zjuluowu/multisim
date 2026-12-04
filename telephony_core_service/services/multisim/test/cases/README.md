普通业务从 sim_card_test.cpp、primary_test.cpp 或 query_test.cpp 复制 TEST_F，只用 sim_test.h。卡的物理绑定由框架处理，新增源文件由构建自动发现。

精确Primary时序参考 primary_protocol_test.cpp，状态竞态和异步生命周期参考 lifecycle_test.cpp、response_test.cpp，额外使用 sim_protocol_test.h。internal 中保留接口/ABI边界、对象图和平台替身专项，不属于普通开发接口。architecture 保留既有testonly GN可见性标签。运行、调试及结果说明见[开发入口](../README.md)。

## 按职责定位 Target 用例

| 路径 | 适用范围 |
| --- | --- |
| [target/account/discovery](target/account/discovery) | 直接 SimTopologyService、Binding 和可信观察组件 |
| [target/role_assignment/primary](target/role_assignment/primary) | 计划函数、SimAssignmentService、参数适配、B/C1 协议 |
| [target/card/records](target/card/records) | IMSI Records 与共用 EF I/O 替身 |
| [target/card/runtime](target/card/runtime) | SimSessionRegistry 的物理卡状态投影及同 raw 换代 |
| [target/device](target/device) | Radio 设备与 Owner 交付回执 |
| [target/infrastructure/sim_module_integration_test.cpp](target/infrastructure/sim_module_integration_test.cpp) | 工厂装配后共享宿主端口和生命周期的跨业务测试 |

先按 [GoogleTest ID 追溯索引](../docs/Test_Flow_Traceability.md) 对照入口、替身
和覆盖边界。独立于装配的 Topology 用例已单独归组，双方复用一份测试端口定义。
仍使用同一 SimModule 装配、共享命令命名空间或交叉业务时序的用例保留在一处。
基线证据中的原路径按原提交解析。
