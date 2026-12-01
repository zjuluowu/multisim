# 待完成事项

| 事项 | 当前状态 | 后续验收 |
| --- | --- | --- |
| P1 / P6 多用户 Provider 接线 | Target Host 已有 AccountStore 端口与 Reload，真实 SIM、OPKEY ability 与系统用户切换尚无接线。 | 核对固定用户 URI、无效用户、跨用户切换、权限和实际 Provider 事务。 |
| P2 / P4 全卡 Records、RIL IMSI、运营商和语音邮箱 | 已有 Target EF ICCID/GID1/IMSI 使用 Session 和原请求资格。CPHS、CFIS/CFF、MWI、上层 RIL IMSI 重取和 READY 全量顺序尚待接入。 | 验证卡型、重启/换卡、RIL serial 桥、通知、边界失败及旧回包。 |
| P3 厂商多调制解调器换槽 | 已导入基线含厂商换槽分支。既有 Target Primary Host 样板不覆盖所有厂商拓扑。 | 结合 P3 产品策略与 Device 真实资源结束验证。 |
| P5 eSIM 开通道及 ANI | 上游 Legacy 已同步。Target 保持当前 eSIM 脚手架范围。 | 验证失败通知、通道复用、超时、迟到清理、RIL/HDI 真实资源结束以及 ANI 错误返回。 |
| P6 Core/SA/IPC 与平台接口 | Target 槽数投影已在独立 Host 测试接入。正式生产入口仍走 Legacy；State Registry NAPI、应用 UID 和 eSIM ANI 需要产品运行。 | 核对 IPC 调用方身份、能力来源、第三槽回退、API/ABI、平台权限和测试链接。 |
| OHOS 原生构建、原生用例、Fuzzer、真机 | 环境缺少匹配产品树、hb 和 HDC。 | 用匹配产品树编译全部变更目标，验证 RIL/HDI、Provider、SA/IPC、eSIM/vSIM、Sense 和硬件关闭。 |
| 完整 Legacy 图 ASan/TSan | 当前 Host 完整图 ASan 已在同步前复现 FFRT 重复 join。候选的 Core 槽数入口与 Target 隔离用例已通过两个 sanitizer。 | 完整图需可用的 Host 线程运行时与原生闭包。 |
| 生产写权切换 | WU-01～WU-09 处于 `LEGACY_ACTIVE`。 | 按现有 P7 产品准入逐项执行。 |

本轮没有发现需要改写 CD-01～CD-04 的净变化。原生行为和设备验收仍按既有门禁登记。
