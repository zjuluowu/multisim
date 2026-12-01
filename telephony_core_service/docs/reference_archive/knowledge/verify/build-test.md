# 验证：OHOS 部件构建与测试

产品构建在完整 OHOS 源码树中执行，部件路径为 `base/telephony/core_service`。
Rust ANI 随部件由 GN 构建，Cargo workspace 可用于本地编辑器导航。
产品条件源与可选宏查 `telephony_core_service.gni` 和产品部件配置。

| 范围 | 入口 |
| --- | --- |
| Core 主 SA 动态库 | `hb build -T //base/telephony/core_service:tel_core_service` |
| 部件单测 | `hb build -T //base/telephony/core_service/test:unittest` |
| Fuzz 目标 | `hb build -T //base/telephony/core_service/test/fuzztest:fuzztest` |

修改虚接口时，检查 `test/mock/` 中的签名和 `core_service_gtest`。编解码变更按实际消费路径选择
`test/fuzztest/` 中的目标，例如 SIM 文件、vCard、ASN.1 或 Parcel 解析。

独立 Host 的构建、精确运行和设备入口见[测试工程入口](../../../../services/multisim/test/README.md)。
当前 Host、产品和设备验证状态见[执行状态](../../../SIM_Refactor_Execution_State.md#current-status)。
