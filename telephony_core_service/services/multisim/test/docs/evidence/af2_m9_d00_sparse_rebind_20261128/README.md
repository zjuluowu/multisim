# CD-04 稀疏账户换绑回归

输入为 `dbc15f72087ffbc3d9a84d09a4d7319215f8ae68` 和本批测试。Legacy 使用双激活 Host 对象图和真实 `MultiSimController`；Target 通过正式 `CreateCoreSimModule` 观察两个真实应用会话，并通过 Reload 读独立视图。Provider 和卡观察输入由 Host 控制。

两端以同一组持久记录（simId 41、49）验证交换槽位、反转记录顺序、重复刷新和未知 ID 42。当前账户名称及槽位关联正确，Target 保留 Historical 资料和原持久 ID，无新增行。Legacy Historical 复现已记录的遗漏。原冻结 Oracle 和 Legacy 生产源码保持原状。

| 验证 | 实测 | 原始结果 |
| --- | --- | --- |
| `RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind` | 1/1 | [Legacy](legacy.json.gz) |
| `AF2Reload.SparseAccountsRebindToTheObservedApplications` | 1/1 | [Target](target.json.gz) |
| 双端选择器和共用源码边界 | 21/21、7/7 | [选择器](backend-selector.log) · [边界](public-api.log) |
| 历史和冻结资产 | 317 份原件、299 个处置项、8 项冻结资产 | [完整性](integrity.log) |

[参与编译的测试输入摘要](test-inputs.sha256)。这是 CD-04 定点证据，最终候选仍须重跑全部批准契约。
