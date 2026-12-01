# OpenHarmony MultiSIM 工程

本仓用于 `telephony_core_service` 中 SIM 卡管理能力的多卡架构重构。
当前保持两类实现分离：

| 目录 | 当前含义 |
| --- | --- |
| [`telephony_core_service/services/sim/`](telephony_core_service/services/sim/) | 现有生产 SIM 业务代码，当前生产写权和运行入口仍主要在此 |
| [`telephony_core_service/services/multisim/`](telephony_core_service/services/multisim/) | Target 五组业务目录、Host 可执行框架及测试工程；尚未完成产品写权切换 |

`services/multisim/` 的 Host 验证通过，不代表 `services/sim/` 已被生产替换，
也不代表真实 Provider、RIL/HDI、SA/IPC、设备或产品生命周期已经验收。

## 五分钟入口

1. 先读[开发文档入口](telephony_core_service/docs/README.md)，按“必须阅读 / 按需查阅 / 历史备查”选择资料。
2. 读[架构快速指南](telephony_core_service/docs/SIM_Architecture_Quick_Guide.md)，了解五组目录、Owner 和边界。
3. 从[开发指导](telephony_core_service/docs/SIM_Development_Guide.md)定位源码、公共机制和新增测试位置。
4. 在[测试工程入口](telephony_core_service/services/multisim/test/README.md)中构建、查找和运行单个用例。
5. 开工前核对[当前执行状态](telephony_core_service/docs/SIM_Refactor_Execution_State.md#current-status)；历史 PASS
   只证明其记录 SHA 的输入，不自动证明当前 HEAD 或产品环境。

代码协作约束以
[`telephony_core_service/AGENTS.md`](telephony_core_service/AGENTS.md)
为准。根目录没有额外 `AGENTS.md`。

## 开始后续业务开发

新功能先确定所属业务 Owner，再复用现有 Account、Assignment、Session、
ResourceBarrier、Request 和生命周期机制。不要为 Target 测试便利修改 Legacy，
不要由 Host 测试结果推定生产迁移已完成。

测试统一入口：

```sh
TEST=telephony_core_service/services/multisim/test
python3 -B "$TEST/scripts/test.py" --help
python3 -B "$TEST/scripts/test.py" list --backend target
```

依赖、单例运行、Legacy/Target 全量和调试方式见
[`services/multisim/test/README.md`](telephony_core_service/services/multisim/test/README.md)。
