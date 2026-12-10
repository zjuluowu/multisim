# SIM 多卡迁移本轮变化报告

2026-12-09，新增 Linux 双配置的生产宿主集成设计和固定输入验证记录。
两种配置共用真实消费源码。Target 通过宿主侧 Manager 兼容层进入既有共享库，
首个待实施闭环为 CMI 的 IMS 查询。记录 Primary 前置查询和默认角色语义差异、
统一装配与关闭顺序、平台证据边界、八个工作包及 G01～G14 交接门禁。
本轮增量仅为文档与架构证据。
[设计](../architecture/SIM_Linux_Host_Integration_and_Replacement_Design.md) ·
[探针与独立反审](SIM_Linux_Host_Replacement_Probe_Evidence.md)

P6.2-T01-A 共享库验收和对应差异见
[上一轮固定变化报告](https://github.com/zjuluowu/multisim/blob/1aa7b981967313c2ed0cd0d5cafdcc491c754322/telephony_core_service/docs/reference_archive/execution/SIM_Migration_Change_Report.md)。


Linux IMS 读取专项增加同一现行 CMI 消费者的双 ELF、Target SO Adapter 及共同差分，
并接收 P6.1-T01 T2 测试。原 IMS Oracle、Legacy 产品装配和生产写权沿用原口径。
[实际证据与状态](../../../services/multisim/test/docs/evidence/linux_first_real_replacement/README.md)

Linux Host 生命周期专项在同一替换 ELF 中提取共享发布/封口/撤发事务，保留
Legacy 原图和 Target 单一 Factory/SO 图。新增两代同进程重建、CMI 已接纳调用、
Target EF Drain 重试、旧代 token/ticket 隔离、共享端口存活和并发 Stop 防护。
状态为 `MULTISIM_LINUX_HOST_LIFECYCLE_READY`；正式 P6.1 产品门禁和 WU
写权仍不变。
