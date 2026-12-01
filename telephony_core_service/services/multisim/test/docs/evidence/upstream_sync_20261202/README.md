# OpenHarmony 上游同步与 MultiSIM 适配

同步输入为 OpenHarmony GitCode `master` 的
`26ab42bff524c23a080609d730ac750e97a47fae`，前次生产快照为
`43ac8ae7df5b9c17c4efb3433415693d925b98c7`。本轮合并 51 个净变更文件，
工作仓经同步与适配的执行 SHA 为
`9a9d4f9e2d9cc22e506b87f3d3899aac5fa03633`。

- Legacy 导入多用户 Provider 创建规则、按调用方投影可见槽数、Records 回包过滤与清理、语音邮箱拆分、eSIM 等待及其他平台变更。本仓已登记的生命周期和构建接线有逐文件来源指纹。 [上游清单](upstream_changes.md)
- Target 的兼容层按调用方投影第三槽可见性。独立 Legacy Core 与 Target 用同一场景对比结果。已有 EF Records 的 Session、LoadToken 和设备结束凭据覆盖相应迟到结果。 [适配矩阵](adaptation_matrix.md)
- Host、技术和源图验收见实跑记录。产品树、原生测试、真实 Provider、RIL/HDI 和 SA/IPC 属当前环境阻塞项。 [测试结果](test_results.md)
- 其余能力进入现有 P1～P6 范围。WU-01～WU-09 继续登记 `LEGACY_ACTIVE`。 [待完成事项](unresolved_items.md)

本页与测试摘要由证据提交发布。同步候选的Legacy Admission 在上述代码提交上重跑。其他保留报告的执行 SHA 见测试结果。
