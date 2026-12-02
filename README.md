# OpenHarmony MultiSIM 工程

本仓用于 `telephony_core_service` 中 SIM 卡管理能力的多卡架构重构。
当前保持两类实现分离：

| 目录 | 当前含义 |
| --- | --- |
| [`telephony_core_service/services/sim/`](telephony_core_service/services/sim/) | 现有生产 SIM 业务代码，当前生产写权和运行入口仍主要在此 |
| [`telephony_core_service/services/multisim/`](telephony_core_service/services/multisim/) | Target 五组业务目录、Host 可执行框架及测试工程；尚未完成产品写权切换 |

`services/multisim/` 的 Host 验证通过，不代表 `services/sim/` 已被生产替换，
也不代表真实 Provider、RIL/HDI、SA/IPC、设备或产品生命周期已经验收。

## 开始开发

进入[SIM 多卡开发入口](telephony_core_service/docs/README.md)，按架构、分工或单任务开发选择阅读路径。
