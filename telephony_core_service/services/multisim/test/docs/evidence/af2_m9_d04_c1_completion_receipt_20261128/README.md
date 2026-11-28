# C1 已结束设备与迟到的 Owner 接纳

输入 main 为 `dd8ce9d1ec8e05fc683f480c22560beb600b6b59`。基线在 R 收齐失败 COMPLETE、释放整轮物理
租约后暂停 Owner。此时业务期限先到，旧实现把已结束设备列为未结，并拒绝随后提供的同一原轮证明。
[基线原始失败](../af2_m9_d04_close_receipts_20261128/complete-before-owner-baseline.log)

R 以原 CHECK、协议会话和冻结成员保留已结束设备的原描述，直至 A 正常接纳完成，或按原轮进行核对。
原资源可复用与原轮核对分别入据。原租约已经结束时，后到证明以原轮关联接纳，无需再次操作已归还的租约。
A 识别真正由 R 确认的原设备结束，把剩余事项列为业务核对。原结果已按超时交付，原轮未应用证明只结清原 Store
预写和角色责任。正常成功和失败的 COMPLETE 接纳会明确交还该描述。

Target 全量 266/266，Primary、卡组合及 Radio 收据专项 ASan/TSan 各 133/133，独立复验 5/5。
原冻结契约双端 24/24，Oracle 与后端差分均为零。静态架构、独立语法、逻辑 GN/Ninja 和冻结资产检查通过。
[Target](target.json.gz) [ASan](asan.json.gz) [TSan](tsan.json.gz) [Both](both.json.gz) [差分](differential.json)
[独立复验](independent.log) [架构](architecture.log) [资产](integrity.log)

| 最小变异 | 实际失败断言 | 原始输出 |
| --- | --- | --- |
| 资源结束即丢弃原轮描述 | 迟到核对无原上下文，合法整轮证据被拒 | [变异](drop_original_when_physical_ends-mutated.log) [恢复](drop_original_when_physical_ends-restored.log) |
| 迟到证明重复操作已经归还的租约 | 原整轮效果无法核对，原业务无法完成 | [变异](use_old_lease_after_device_ended-mutated.log) [恢复](use_old_lease_after_device_ended-restored.log) |
| A 忽略已结束的设备状态 | 只剩原业务责任时仍报告设备未结束 | [变异](keep_device_unresolved_after_accepted_complete-mutated.log) [恢复](keep_device_unresolved_after_accepted_complete-restored.log) |
| 正常 A 接纳遗漏原描述交还 | 正常 C1 完成后仍因原描述留存而不能排空 | [变异](forget_normal_owner_claim-mutated.log) [恢复](forget_normal_owner_claim-restored.log) |

正式受控 Host 验证保留无整轮证据时的隔离，以及对原未应用效果的核对。RIL/HDI 提供整轮终止证明及
真实产品处置仍按独立产品门禁验收。
