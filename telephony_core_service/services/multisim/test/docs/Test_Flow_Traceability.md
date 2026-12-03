# Target 测试流程追溯

此页由 scripts/test_flow_catalog.py 从测试源码生成。修改用例旁的流程块后重新生成。箭头标记主要生产路径。后续输入/回执另起一段。分支由各用例的输入决定。

| 测试层级 | 用例 |
| --- | ---: |
| `component_integration` | 43 |
| `object_graph_integration` | 127 |
| `production_function_unit` | 1 |
| `service_integration` | 116 |

结构化字段与断点映射见 [test_flow_catalog.json](test_flow_catalog.json)。

### `AF2AccountMetadata.FieldAndRowIsolationWhileOriginalWriteIsInFlight`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5480) · [`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420) · object_graph_integration · sim_test_target_host

- 业务与输入　账户显示名称及标签 / Field And Row Isolation While Original Write Is In Flight。受控账户和资料 Provider 反馈
- 生产路径　SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(module->ReadAccount({41})->displayName, u"independent account") | EXPECT_EQ(module->ReadAccount({40})->legacyLabel, 8) | EXPECT_EQ(provider->Writes().size(), independent ? 3u : 2u)
- 边界　真实产品数据库、权限和通知交付
- 断点　[`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420)

### `AF2AccountMetadata.LegacyFieldContract`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5351) · [`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420) · object_graph_integration · sim_test_target_host

- 业务与输入　账户显示名称及标签 / Legacy Field Contract。受控账户和资料 Provider 反馈
- 生产路径　SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(*account->legacyLabel, 3) | EXPECT_EQ(f.host->accountsChanged, 5u) | EXPECT_EQ(provider->Writes().size(), 7u)
- 边界　真实产品数据库、权限和通知交付
- 断点　[`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420)

### `AF2AccountMetadata.LiveDualSimMetadataAndFourRoles`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5264) · [`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420) · object_graph_integration · sim_test_target_host

- 业务与输入　账户显示名称及标签 / Live Dual Sim Metadata And Four Roles。受控账户和资料 Provider 反馈
- 生产路径　SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(historical->legacyLabel, account.legacyLabel) | EXPECT_EQ(f.host->accountsChanged, 8u) | EXPECT_EQ(f.live.input.radio->commands, 0u)
- 边界　真实产品数据库、权限和通知交付
- 断点　[`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420)

### `AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5424) · [`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420) · object_graph_integration · sim_test_target_host

- 业务与输入　账户显示名称及标签 / Permission And Historical Identity Without Binding。受控账户和资料 Provider 反馈
- 生产路径　SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　ASSERT_EQ(provider->Writes().size(), 1u) | EXPECT_EQ(provider->Writes()[0].operation.subscription.legacySimId, 41) | EXPECT_EQ(f.host->accountsChanged, 1u)
- 边界　真实产品数据库、权限和通知交付
- 断点　[`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420)

### `AF2AccountMetadata.ReplacementDoesNotReceiveTheOriginalSlotWrite`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5582) · [`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420) · object_graph_integration · sim_test_target_host

- 业务与输入　账户显示名称及标签 / Replacement Does Not Receive The Original Slot Write。受控账户和资料 Provider 反馈
- 生产路径　SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_TRUE(module->ReadAccount({41}, AccountReadView::Historical)->displayName.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u) | EXPECT_EQ(provider->Writes().size(), 1u)
- 边界　真实产品数据库、权限和通知交付
- 断点　[`SimModule::SetShowName`](../../infrastructure/assembly/sim_module_factory.cpp#L420)

### `AF2AccountMetadata.UnknownRequiresExactOriginalEvidenceAfterStop`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5534) · [`SimModule::SetSimLabelIndexByIccId`](../../infrastructure/assembly/sim_module_factory.cpp#L440) · object_graph_integration · sim_test_target_host

- 业务与输入　账户显示名称及标签 / Unknown Requires Exact Original Evidence After Stop。受控账户和资料 Provider 反馈
- 生产路径　SimModule::SetSimLabelIndexByIccId → LegacySimFacade::SetSimLabelIndexByIccId → TopologyService::SetSimLabel → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::ReconcileAccountMetadata → SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(module->ReadAccount({41})->displayName, u"independent") | EXPECT_EQ(f.host->accountsChanged, 1u) | EXPECT_EQ(provider->Writes().size(), 2u)
- 边界　真实产品数据库、权限和通知交付
- 断点　[`SimModule::SetSimLabelIndexByIccId`](../../infrastructure/assembly/sim_module_factory.cpp#L440)

### `AF2CardComposition.MixedGraphDrainsOriginalOwnersBeforeConflictingRebuild`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L7154) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　卡侧跨操作资源与装配生命周期 / Mixed Graph Drains Original Owners Before Conflicting Rebuild。受控 Card/Radio/Store 边界的未结请求
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::ReloadAccounts → SimModule::StartPrimarySwitch → SimModule::AcceptIccidIoEvidence → SimModule::RefreshIccid
- 替身　FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　ASSERT_TRUE(newRecords) | EXPECT_EQ(newRecords->decimal, kRaw0) | EXPECT_EQ(current->ReadAssignment().lastPrimary, SlotId {0})
- 边界　真实共享硬件、Provider 与重建上层接线
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2CardComposition.OriginalPinCompletionDuringCloseInvalidatesFirstReceipt`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3725) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　卡侧跨操作资源与装配生命周期 / Original Pin Completion During Close Invalidates First Receipt。受控 Card/Radio/Store 边界的未结请求
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　ASSERT_EQ(fixture.host->results.size(), 1u) | EXPECT_EQ(fixture.host->results.front().callback, 31u) | EXPECT_EQ(fixture.host->results.size(), 1u)
- 边界　真实共享硬件、Provider 与重建上层接线
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2CardComposition.PinAndEfUseSharedResourceAndOriginalRequestNamespace`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3628) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　卡侧跨操作资源与装配生命周期 / Pin And Ef Use Shared Resource And Original Request Namespace。受控 Card/Radio/Store 边界的未结请求
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptIccidIoEvidence → SimModule::AcceptPinIoEvidence → SimModule::RefreshIccid → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->ReadLockState(*locked), CardLockState::NotReady) | ASSERT_EQ(iccid->commands.size(), 2u) | EXPECT_TRUE(module->FindBinding({1}))
- 边界　真实共享硬件、Provider 与重建上层接线
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2CardComposition.RebuildRequiresPredecessorProofAndRejectsItsOldEfEvidence`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3782) · [`CreateCoreSimModule`](../../infrastructure/assembly/sim_module_factory.cpp#L810) · object_graph_integration · sim_test_target_host

- 业务与输入　卡侧跨操作资源与装配生命周期 / Rebuild Requires Predecessor Proof And Rejects Its Old Ef Evidence。受控 Card/Radio/Store 边界的未结请求
- 生产路径　CreateCoreSimModule ⇢ 后续输入/回执：SimModule::AcceptIccidIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_FALSE(current->ReadIccidRecords(*currentSession)) | EXPECT_FALSE(current->FindBinding({1})) | EXPECT_TRUE(current->FindBinding({1}))
- 边界　真实共享硬件、Provider 与重建上层接线
- 断点　[`CreateCoreSimModule`](../../infrastructure/assembly/sim_module_factory.cpp#L810)

### `AF2CardComposition.StopSeparatesPinDeviceAndIccidStoreEffects`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3680) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　卡侧跨操作资源与装配生命周期 / Stop Separates Pin Device And Iccid Store Effects。受控 Card/Radio/Store 边界的未结请求
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptIccidIoEvidence → SimModule::StopAcceptingAndDrain → SimModule::AcceptPinIoEvidence → SimModule::ReconcileDiscovery
- 替身　FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　ASSERT_EQ(fixture.io->commands.size(), 1u) | EXPECT_FALSE(module->FindBinding({0})) | EXPECT_EQ(fixture.host->results.size(), 1u)
- 边界　真实共享硬件、Provider 与重建上层接线
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2Data.AuthorizationPrecedesMissingCardAndMissingBinding`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4622) · [`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Data 与共享写集 / Authorization Precedes Missing Card And Missing Binding。受控双槽拓扑及参数结果
- 生产路径　SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId ⇢ 后续输入/回执：SimModule::ReconcileDiscovery → SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_FALSE(f.live.module->FindBinding({1})) | EXPECT_TRUE(f.live.input.parameters->writes.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u)
- 边界　产品权限、系统参数及广播交付
- 断点　[`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508)

### `AF2Data.CompletedParameterFailurePreservesLegacyResultAndKnownDisposition`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4721) · [`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Data 与共享写集 / Completed Parameter Failure Preserves Legacy Result And Known Disposition。受控双槽拓扑及参数结果
- 生产路径　SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(f.live.module->ReadAssignment().defaultData, SubscriptionId {41}) | EXPECT_FALSE(f.live.module->ReadDataParameterReceipt()) | EXPECT_EQ(f.host->accountsChanged, 1u)
- 边界　产品权限、系统参数及广播交付
- 断点　[`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508)

### `AF2Data.LiveDualSimSetDefaultDataThroughLegacyEntry`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4499) · [`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Data 与共享写集 / Live Dual Sim Set Default Data Through Legacy Entry。受控双槽拓扑及参数结果
- 生产路径　SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(f.host->accountsChanged, 2u) | EXPECT_TRUE(f.live.input.completion->results.empty()) | EXPECT_EQ(f.live.input.radio->commands, 0u)
- 边界　产品权限、系统参数及广播交付
- 断点　[`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508)

### `AF2Data.PrimaryAndDataRejectCompetingSharedWriteInBothOrders`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4666) · [`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Data 与共享写集 / Primary And Data Reject Competing Shared Write In Both Orders。受控双槽拓扑及参数结果
- 生产路径　SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->ReadAssignment().defaultData, SubscriptionId {primaryFirst ? 40 : 41}) | EXPECT_EQ(f.host->accountsChanged, 1u) | EXPECT_EQ(f.live.input.radio->commands, 0u)
- 边界　产品权限、系统参数及广播交付
- 断点　[`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508)

### `AF2Data.RepeatedSelectionAndMoveBackEachPublish`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4588) · [`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Data 与共享写集 / Repeated Selection And Move Back Each Publish。受控双槽拓扑及参数结果
- 生产路径　SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(input.parameters->writes, (std::vector<std::pair<std::string, std::string>> { {kData, "1"}, {kData, "1"}, {kData, "0"}})) | EXPECT_EQ(f.host->accountsChanged, 3u) | EXPECT_EQ(f.live.module->ReadAssignment().defaultData, SubscriptionId {40})
- 边界　产品权限、系统参数及广播交付
- 断点　[`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508)

### `AF2Data.ReplacementDuringOriginalWritePreventsProjectionToNewBinding`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4812) · [`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Data 与共享写集 / Replacement During Original Write Prevents Projection To New Binding。受控双槽拓扑及参数结果
- 生产路径　SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(f.host->accountsChanged, 0u) | EXPECT_FALSE(module->ReadDataParameterReceipt()) | EXPECT_EQ(module->ReadAssignment().defaultData, replacement->subscription)
- 边界　产品权限、系统参数及广播交付
- 断点　[`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508)

### `AF2Data.StopWaitsForParameterAndAccountNotification`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4856) · [`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Data 与共享写集 / Stop Waits For Parameter And Account Notification。受控双槽拓扑及参数结果
- 生产路径　SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileDataParameter
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_TRUE(receipt) | EXPECT_FALSE(module->ReconcileDataParameter(receipt->operation)) | EXPECT_EQ(f.host->accountsChanged, 1u)
- 边界　产品权限、系统参数及广播交付
- 断点　[`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508)

### `AF2Data.UnknownRetainsSharedWriteUntilOriginalEvidenceAfterStop`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4755) · [`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Data 与共享写集 / Unknown Retains Shared Write Until Original Evidence After Stop。受控双槽拓扑及参数结果
- 生产路径　SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain → SimModule::ReconcileDataParameter
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(parameters.writes.size(), 1u) | EXPECT_EQ(module->ReadAssignment().defaultData, returned ? std::optional<SubscriptionId>(SubscriptionId {41}) : std::nullopt) | EXPECT_EQ(f.host->accountsChanged, returned ? 1u : 0u)
- 边界　产品权限、系统参数及广播交付
- 断点　[`SimModule::SetDefaultCellularDataSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L508)

### `AF2Discovery.ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L876) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Application Precedes Identity And Stale Promotion Cannot Create Binding。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.module->FindBinding({1})) | EXPECT_EQ(f.module->FindBinding({1})->subscription, SubscriptionId {41}) | EXPECT_EQ(f.store->writes, 1u)
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Discovery.CompleteColumnEvidenceStillNeedsOriginalSubscriptionAfterStop`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1659) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Complete Column Evidence Still Needs Original Subscription After Stop。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.module->FindBinding({1})) | EXPECT_EQ(f.module->FindBinding({1})->subscription, SubscriptionId {41}) | EXPECT_EQ(f.store->writes, 1u)
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Discovery.KnownCardReinsertKeepsIdentityAndRejectsDuplicateAndOldSource`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1697) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Known Card Reinsert Keeps Identity And Rejects Duplicate And Old Source。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.module->FindBinding({1})->subscription.legacySimId, 77) | EXPECT_EQ(f.store->writes, 2u) | EXPECT_FALSE(f.store->lastPlan->roleFields.includeInStorage)
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Discovery.LiveBindingsFeedExistingC0AndStaleTargetCannotAdvance`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2032) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Live Bindings Feed Existing C0 And Stale Target Cannot Advance。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::StartPrimarySwitch → SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.input.parameters->writes.size(), before + 1) | EXPECT_FALSE(f.module->FindBinding({1})) | EXPECT_EQ(f.input.completion->results, (std::vector<int32_t> {0, -1}))
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1622) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Live Card Discovery Creates Account And Binding。空账户图，槽 1 的 USIM 上传已确认 ICCID，Store 分配稀疏订阅 41
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → TopologyService::RegisterCardDiscoveryObservation → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery → AssignmentService::AcceptDiscoveredRoleProjection → BindingIndex::PrepareBinding → AccountRegistry::PublishDiscovery → BindingIndex::PublishBinding
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　Store 插入一次，生产当前/历史 Account 与 Binding 指向 41，角色回执完成，Drain 成功
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) → [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) → [`TopologyService::ContinueDiscovery`](../../account/topology_service.cpp#L233)

### `AF2Discovery.LostRoleReceiptIsReReadWithoutReplayingPublishOrWrite`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1954) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Lost Role Receipt Is Re Read Without Replaying Publish Or Write。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FaultInjectingAccountRolePlanningPort → AccountRolePlanningPort（委托真实 AssignmentService）
- 断言　EXPECT_EQ(f.accountStore.writes, 1u) | EXPECT_EQ(f.topology.FindBinding({1})->bindingRevision, receipt.published->bindingRevision) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u)
- 边界　直接装配的服务与故障注入回执；SimModule、真实 Provider
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `AF2Discovery.ReconcileUsesOriginalConfirmedStoreProofAfterRoleDeferral`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1989) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Reconcile Uses Original Confirmed Store Proof After Role Deferral。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FaultInjectingAccountRolePlanningPort → AccountRolePlanningPort（委托真实 AssignmentService）
- 断言　EXPECT_EQ(f.accountStore.writes, 1u) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u) | EXPECT_FALSE(f.topology.ReadDiscoveryReceipt(original))
- 边界　直接装配的服务与故障注入回执；SimModule、真实 Provider
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `AF2Discovery.SameSlotOriginalsRecoverIndependentlyInBothResultOrders`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1791) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Same Slot Originals Recover Independently In Both Result Orders。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain → SimModule::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(oldRoles->call == first.call) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u) | EXPECT_EQ(f.store->writes, 2u)
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Discovery.StopBeforeSendGrantSealsNewWork`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1886) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Stop Before Send Grant Seals New Work。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.store->writes, 0u) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u) | EXPECT_FALSE(f.module->FindBinding({1}))
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Discovery.StopWhileWriteExecutesWaitsForRealReturnAndAllowsOriginalDisposition`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1914) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Stop While Write Executes Waits For Real Return And Allows Original Disposition。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.module->FindBinding({1})) | EXPECT_EQ(f.store->writes, 1u) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u)
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Discovery.UnreturnedMatchKeepsOriginalAndNeverAuthorizesWrite`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1852) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Unreturned Match Keeps Original And Never Authorizes Write。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.store->writes, 0u) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u) | EXPECT_FALSE(f.module->FindBinding({1}))
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Discovery.WrongProofAndPartialEvidenceKeepOriginalUntilAllColumnsAreProven`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1740) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　账户发现及原回执核销 / Wrong Proof And Partial Evidence Keep Original Until All Columns Are Proven。受控卡应用代次、可信 ICCID 和发现回执
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::ReconcileDiscovery → SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.module->ReadDiscoveryReceipt(original.call)) | EXPECT_EQ(f.store->writes, 1u) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u)
- 边界　EF 读卡、真实 Provider 与产品观察接线
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2EfRecords.OriginalRouteRevisionGatesReadBinaryAndGid1FailureClearsItsField`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1046) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　EF Records 隔离与加载 / Original Route Revision Gates Read Binary And Gid1 Failure Clears Its Field。受控卡应用、EF 命令和带路由代次的回复
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadGid1 → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptGid1IoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->ReadGid1Records(*session), "ABc0") | EXPECT_FALSE(module->FindBinding({1})) | EXPECT_EQ(fixture.store->writes, 0u)
- 边界　真实 EF 传输和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L964) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　EF Records 隔离与加载 / Refresh Iccid Leaves Same Card Gid1 And Neighbour In Flight。受控卡应用、EF 命令和带路由代次的回复
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_FALSE(module->ReadGid1Records(*current)) | EXPECT_TRUE(module->ReadIccidRecords(*current)) | EXPECT_TRUE(module->ReadIccidRecords(*neighbour))
- 边界　真实 EF 传输和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.ConflictingIdentityInOneApplicationCannotReplaceRecordsOrBinding`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1432) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Conflicting Identity In One Application Cannot Replace Records Or Binding。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->FindBinding({1})->subscription, bound->subscription) | EXPECT_EQ(module->FindBinding({1})->bindingRevision, bound->bindingRevision) | EXPECT_EQ(fixture.live.store->writes, 1u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.ContradictoryEarlyReplyKeepsOriginalDeviceResponsibility`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1471) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Contradictory Early Reply Keeps Original Device Responsibility。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(fixture.io->commands.size(), 1u) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.FailedAndMalformedRepliesCannotCreateBinding`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1186) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Failed And Malformed Replies Cannot Create Binding。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_FALSE(module->ReadIccidRecords(*session)) | EXPECT_FALSE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 0u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.FreshReadCanDiscoverAfterPriorMatchReleasesSameIdentity`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1348) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Fresh Read Can Discover After Prior Match Releases Same Identity。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_FALSE(module->FindBinding({1})) | EXPECT_TRUE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 1u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.InlineRepliesRetainEachOriginalIoStep`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1152) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Inline Replies Retain Each Original Io Step。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(fixture.io->commands[1].first.step.request, *request) | EXPECT_TRUE(module->ReadIccidRecords(*session)) | EXPECT_EQ(fixture.live.store->writes, 1u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.LateProofAfterUnknownReadClosesResourceWithoutPublishing`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1550) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Late Proof After Unknown Read Closes Resource Without Publishing。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_FALSE(module->ReadIccidRecords(*session)) | EXPECT_FALSE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 0u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.PaddedEfRetainsIdentityAlreadyReadFromCardState`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1395) · [`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Padded Ef Retains Identity Already Read From Card State。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->FindBinding({1})->subscription, bound->subscription) | EXPECT_EQ(module->FindBinding({1})->bindingRevision, bound->bindingRevision) | EXPECT_EQ(fixture.live.store->writes, 1u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveVerifiedCard`](../../infrastructure/assembly/sim_module_factory.cpp#L768)

### `AF2Iccid.PreIdentityApplicationReadsRawEfAndDiscoversOneAccount`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1093) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Pre Identity Application Reads Raw Ef And Discovers One Account。只观察卡应用，不提供可信 ICCID；交付两阶段 EF 响应
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead → TopologyService::RegisterCardDiscoveryObservation → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　校验 GET RESPONSE/READ BINARY 的原请求关联、解码 ICCID、生产 Records 与 Binding、一次 Store 写入
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) → [`EfRecordsRuntime::Load`](../../card/records/ef_records_runtime.cpp#L112) → [`LoadSession::AddMember`](../../card/records/load_session.cpp#L26) → [`EfRecordsRuntime::AcceptRead`](../../card/records/ef_records_runtime.cpp#L183) → [`LoadSession::TryConsumeRead`](../../card/records/load_session.cpp#L35)

### `AF2Iccid.RefreshAfterGetResponseHandoffPreventsOldReadBinary`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1276) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Refresh After Get Response Handoff Prevents Old Read Binary。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available) | EXPECT_FALSE(module->ReadIccidRecords(*session)) | EXPECT_EQ(fixture.live.store->writes, 0u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.RefreshRejectsOldReadAndLeavesNeighbourRunning`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1230) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Refresh Rejects Old Read And Leaves Neighbour Running。两个独立卡应用会话各接收 GET RESPONSE，刷新槽 1 后交付原 READ BINARY
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit ⇢ 刷新使用 SimModule::RefreshIccid → EfRecordsRuntime::Refresh → LoadSession::InvalidateAffectedReadMembers ⇢ 原/邻槽/重载回执：SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead → TopologyService::RegisterCardDiscoveryObservation → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　旧回执不发布 Records/Binding，邻槽完成，槽 1 重载后建立 Binding，Store 共写两次，Drain 完成
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) → [`EfRecordsRuntime::Load`](../../card/records/ef_records_runtime.cpp#L112) → [`LoadSession::AddMember`](../../card/records/load_session.cpp#L26) → [`EfRecordsRuntime::AcceptRead`](../../card/records/ef_records_runtime.cpp#L183) → [`LoadSession::TryConsumeRead`](../../card/records/load_session.cpp#L35)

### `AF2Iccid.RefreshRevokesOriginalProviderMatchBeforeItsWrite`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1307) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Refresh Revokes Original Provider Match Before Its Write。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(fixture.live.store->writes, 0u) | EXPECT_TRUE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 1u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.ReplacedApplicationCannotPublishOldIdentity`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1508) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Replaced Application Cannot Publish Old Identity。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->ReadIccidRecords(*replaced)->decimal, "8900000000000000002") | EXPECT_TRUE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 1u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Iccid.StopRetainsOriginalGetResponseAndRejectsContinuation`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L1592) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 会话、加载与账户发现 / Stop Retains Original Get Response And Rejects Continuation。受控应用代次及 EF 命令证据
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(fixture.io->commands.size(), 1u) | EXPECT_EQ(fixture.live.store->writes, 0u)
- 边界　真实 ICCID EF 传输、外部卡状态源和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2ImsPreference.ConfirmedWriteAfterReplacementKeepsRawReturnWithoutAdvancingVersions`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5956) · [`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402) · object_graph_integration · sim_test_target_host

- 业务与输入　IMS 偏好读写 / Confirmed Write After Replacement Keeps Raw Return Without Advancing Versions。受控账户绑定及 Provider 反馈
- 生产路径　SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 0u) | EXPECT_EQ(module->ReadAccount({56})->fields.imsPreference, 0u) | EXPECT_EQ(f.host->accountsChanged, 0u)
- 边界　IMS 服务和真实产品 Provider
- 断点　[`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402)

### `AF2ImsPreference.FieldIsolationAndStopDuringOriginalWrite`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5792) · [`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402) · object_graph_integration · sim_test_target_host

- 业务与输入　IMS 偏好读写 / Field Isolation And Stop During Original Write。受控账户绑定及 Provider 反馈
- 生产路径　SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(provider->Writes().size(), independent ? 4u : 2u) | EXPECT_EQ(f.host->accountsChanged, independent ? 2u : 0u)
- 边界　IMS 服务和真实产品 Provider
- 断点　[`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402)

### `AF2ImsPreference.LegacyProviderContract`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5692) · [`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402) · object_graph_integration · sim_test_target_host

- 业务与输入　IMS 偏好读写 / Legacy Provider Contract。受控账户绑定及 Provider 反馈
- 生产路径　SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(std::get<int32_t>(writes[3].value), 123) | EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 3u) | EXPECT_EQ(f.host->accountsChanged, 0u)
- 边界　IMS 服务和真实产品 Provider
- 断点　[`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402)

### `AF2ImsPreference.LiveDualSimSavesAndQueriesProviderPreference`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5623) · [`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402) · object_graph_integration · sim_test_target_host

- 业务与输入　IMS 偏好读写 / Live Dual Sim Saves And Queries Provider Preference。受控账户绑定及 Provider 反馈
- 生产路径　SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_TRUE(f.host->calls.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u) | EXPECT_EQ(f.live.input.radio->commands, 0u)
- 边界　IMS 服务和真实产品 Provider
- 断点　[`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402)

### `AF2ImsPreference.MissingBindingDoesNotAddressEmptyIccid`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5755) · [`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402) · object_graph_integration · sim_test_target_host

- 业务与输入　IMS 偏好读写 / Missing Binding Does Not Address Empty Iccid。受控账户绑定及 Provider 反馈
- 生产路径　SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
- 断言　ASSERT_FALSE(module->FindBinding({0})) | EXPECT_TRUE(provider->Writes().empty())
- 边界　IMS 服务和真实产品 Provider
- 断点　[`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402)

### `AF2ImsPreference.ReplacementDuringQueryKeepsOriginalIccidAndOpenCall`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5848) · [`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402) · object_graph_integration · sim_test_target_host

- 业务与输入　IMS 偏好读写 / Replacement During Query Keeps Original Iccid And Open Call。受控账户绑定及 Provider 反馈
- 生产路径　SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(running.get(), std::make_pair(0, 23)) | EXPECT_EQ(provider->Reads(), (std::vector<std::string> {kRaw1, replacementIccid})) | EXPECT_EQ(f.host->accountsChanged, 0u)
- 边界　IMS 服务和真实产品 Provider
- 断点　[`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402)

### `AF2ImsPreference.UnknownKeepsTheExactOriginalWriteUntilEvidenceAfterStop`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5906) · [`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402) · object_graph_integration · sim_test_target_host

- 业务与输入　IMS 偏好读写 / Unknown Keeps The Exact Original Write Until Evidence After Stop。受控账户绑定及 Provider 反馈
- 生产路径　SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::ReconcileAccountMetadata → SimModule::StopAcceptingAndDrain
- 替身　FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 0u) | EXPECT_EQ(module->ReadAccount({56})->fields.imsPreference, 0u) | EXPECT_EQ(f.host->accountsChanged, 0u)
- 边界　IMS 服务和真实产品 Provider
- 断点　[`SimModule::SaveImsSwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L402)

### `AF2Imsi.ImsiRecordsValueContract`

[测试源码](../cases/target/card/records/imsi_records_test.cpp#L83) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　IMSI Records / Imsi Records Value Contract。USIM 卡应用会话收到多组 IMSI EF，命令由 FakeEfIoPort 原样记录
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadImsi → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptImsiIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeImsi → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore（发现负控）
- 断言　IMSI/MCC/MNC 读取正确，ICCID/GID1 通道拒绝 IMSI 回执，无 Account 发现和 Binding
- 边界　真实 SIM EF、产品消息交付
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) → [`EfRecordsRuntime::Load`](../../card/records/ef_records_runtime.cpp#L112) → [`LoadSession::AddMember`](../../card/records/load_session.cpp#L26) → [`EfRecordsRuntime::AcceptRead`](../../card/records/ef_records_runtime.cpp#L183) → [`LoadSession::TryConsumeRead`](../../card/records/load_session.cpp#L35)

### `AF2Imsi.RefreshInvalidatesOnlyImsiAndRetainsOriginalInFlightResource`

[测试源码](../cases/target/card/records/imsi_records_test.cpp#L160) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　IMSI Records / Refresh Invalidates Only Imsi And Retains Original In Flight Resource。模拟 SIM/USIM 应用会话和 EF 响应
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadImsi → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptImsiIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore（发现负控）
- 断言　EXPECT_EQ(currentBinding->subscription, binding->subscription) | EXPECT_EQ(currentBinding->bindingRevision, binding->bindingRevision) | EXPECT_EQ(fixture.discoveryCalls(), (std::pair {1u, 1u}))
- 边界　真实 SIM EF、产品消息交付
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Imsi.RejectsMalformedLengthsDigitsTypeParityAndPadding`

[测试源码](../cases/target/card/records/imsi_records_test.cpp#L112) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　IMSI Records / Rejects Malformed Lengths Digits Type Parity And Padding。模拟 SIM/USIM 应用会话和 EF 响应
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadImsi → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptImsiIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore（发现负控）
- 断言　EXPECT_FALSE(module->ReadImsiRecords(*session)) | EXPECT_EQ(module->ReadImsiRecords(*session), "001012") | EXPECT_EQ(fixture.discoveryCalls(), (std::pair {0u, 0u}))
- 边界　真实 SIM EF、产品消息交付
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Imsi.ReplacementAndStopKeepTransportEvidenceOnOriginalSession`

[测试源码](../cases/target/card/records/imsi_records_test.cpp#L220) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　IMSI Records / Replacement And Stop Keep Transport Evidence On Original Session。模拟 SIM/USIM 应用会话和 EF 响应
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadImsi → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptImsiIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore（发现负控）
- 断言　EXPECT_FALSE(module->ReadImsiRecords(*original)) | EXPECT_FALSE(module->ReadImsiRecords(*replacement)) | EXPECT_EQ(fixture.discoveryCalls(), (std::pair {0u, 0u}))
- 边界　真实 SIM EF、产品消息交付
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2Module.AlreadyPrimaryUsesLiveModemMappingAfterEndpointRemap`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L292) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Already Primary Uses Live Modem Mapping After Endpoint Remap。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(input.completion->results, (std::vector<int32_t> {0, -1})) | EXPECT_EQ(input.radio->commands, 0u) | EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {0})
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Module.ConcurrentStopDuringCompletionSealsOldEntryAndKeepsOriginalFrame`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L577) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Concurrent Stop During Completion Seals Old Entry And Keeps Original Frame。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(module->StartPrimarySwitch(command)) | EXPECT_FALSE(module->ReadC0Receipt()) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {0})
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Module.DeviceBranchesAreRejectedBeforeAnyWriteOrCommand`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L543) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Device Branches Are Rejected Before Any Write Or Command。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(input.parameters->writes.empty()) | EXPECT_EQ(input.radio->commands, 0u) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {-1})
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Module.FactoryPublishesRealTopologyAndRunsC0`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L250) · [`CreateCoreSimModule`](../../infrastructure/assembly/sim_module_factory.cpp#L810) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Factory Publishes Real Topology And Runs C0。通过 Factory 注入双槽目录和可控端口
- 生产路径　CreateCoreSimModule ⇢ 后续输入/回执：SimModule::StartPrimarySwitch → SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1}) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {0}) | EXPECT_EQ(input.radio->commands, 0u)
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`CreateCoreSimModule`](../../infrastructure/assembly/sim_module_factory.cpp#L810)

### `AF2Module.MissingPortAndBadEvidenceNeverPublishAndReleasePartialGraph`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L498) · [`CreateCoreSimModule`](../../infrastructure/assembly/sim_module_factory.cpp#L810) · component_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Missing Port And Bad Evidence Never Publish And Release Partial Graph。通过 Factory 注入双槽目录和可控端口
- 生产路径　CreateCoreSimModule
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(std::get<SimModuleInitFailure>(CreateCoreSimModule(std::move(ports), input.catalog, {})).stage, Stage::InitializeResources) | EXPECT_EQ(std::get<SimModuleInitFailure>(CreateCoreSimModule(std::move(ports), input.catalog, accounts)).stage, Stage::SeedAccount) | EXPECT_TRUE(input.parameters->writes.empty())
- 边界　Factory 失败路径无可用 SimModule；产品 Core/SA 组装及真实依赖不可用
- 断点　[`CreateCoreSimModule`](../../infrastructure/assembly/sim_module_factory.cpp#L810)

### `AF2Module.SharedResourceAllowsOnlyOneCompetingOwner`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L671) · [`ResourceBarrier::Acquire`](../../device/resource/resource_barrier.cpp#L54) · component_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Shared Resource Allows Only One Competing Owner。通过 Factory 注入双槽目录和可控端口
- 生产路径　ResourceBarrier::Acquire ⇢ 后续输入/回执：ResourceBarrier::AcceptInitialRecoveryEvidence
- 替身　无
- 断言　ASSERT_TRUE(other) | EXPECT_TRUE(barrier.CancelConfirmedNotSent(*other)) | EXPECT_TRUE(barrier.CancelConfirmedNotSent(radioLease ? *radioLease : *cardLease))
- 边界　独立生产组件规则；完整 SimModule 与真实宿主调用
- 断点　[`ResourceBarrier::Acquire`](../../device/resource/resource_barrier.cpp#L54)

### `AF2Module.StopClaimsOwnerSealOnceWhenAcceptedPostThrows`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L464) · [`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Stop Claims Owner Seal Once When Accepted Post Throws。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->seals, 1u) | EXPECT_EQ(input.dispatch->cancels, 1u)
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628)

### `AF2Module.StopRetainsAcknowledgedSchedulerSealWhenRadioAuditFails`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L365) · [`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Stop Retains Acknowledged Scheduler Seal When Radio Audit Fails。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(input.dispatch->cancels, 0u) | EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->cancels, 1u)
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628)

### `AF2Module.StopRetriesAReportedSchedulerSealFailureBeforePostingOwnerClose`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L328) · [`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Stop Retries A Reported Scheduler Seal Failure Before Posting Owner Close。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StopAcceptingAndDrain ⇢ 后续输入/回执：SimModule::StartPrimarySwitch
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(input.dispatch->PendingOwnerTasks(), 1u) | EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->cancels, 1u)
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628)

### `AF2Module.StopRetriesFailedCancellationFromDeferredOwnerSeal`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L427) · [`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Stop Retries Failed Cancellation From Deferred Owner Seal。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(input.dispatch->PendingOwnerTasks(), 1u) | EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->cancels, 1u)
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628)

### `AF2Module.StopRetriesUnpostedOwnerSealAfterDispatchException`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L396) · [`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Stop Retries Unposted Owner Seal After Dispatch Exception。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(input.dispatch->cancels, 0u) | EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->cancels, 1u)
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StopAcceptingAndDrain`](../../infrastructure/assembly/sim_module_factory.cpp#L628)

### `AF2Module.UnknownParameterEffectRetainsOriginalResponsibility`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L629) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Host 装配与生命周期 / Unknown Parameter Effect Retains Original Responsibility。通过 Factory 注入双槽目录和可控端口
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(input.completion->results.empty()) | EXPECT_FALSE(module->StartPrimarySwitch(Command(*binding))) | EXPECT_TRUE(*retained)
- 边界　产品 Core/SA 组装、真实调度/存储/RIL
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.CompletedLegacyParameterErrorsReturnSuccessAndRetainOnlyIndeterminateEffects`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4358) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Completed Legacy Parameter Errors Return Success And Retain Only Indeterminate Effects。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain → SimModule::ReconcilePrimaryParameter
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.live.module->ReadC0Receipt()) | EXPECT_EQ(parameters.writes.size(), 4u) | EXPECT_EQ(f.host->accountsChanged, 1u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.DedicatedSwitchAwaitsOriginalCompletionThroughFormalModule`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3051) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Dedicated Switch Awaits Original Completion Through Formal Module。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch → PlanPrimarySwitch → AssignmentService::SubmitRadioOutsideCommit → ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → ResourceRadioRuntime::AcceptDeviceResult → AssignmentService::AcceptRadioStep
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1}) | EXPECT_FALSE(module->AcceptRadioDeviceResult(reply))
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) → [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) → [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) → [`ResourceRadioRuntime::AcceptDeviceResult`](../../device/resource/resource_radio_runtime.cpp#L400) → [`AssignmentService::AcceptRadioStep`](../../role_assignment/assignment_service.cpp#L1209)

### `AF2Primary.EntryPreservesPermissionSlotAndMissingBindingOrder`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4174) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Entry Preserves Permission Slot And Missing Binding Order。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.live.input.parameters->writes.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u) | EXPECT_TRUE(f.host->calls.empty())
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalC1BackgroundSuccessNotifiesOnceAfterOriginalCallerFails`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2894) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Background Success Notifies Once After Original Caller Fails。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(fixture.host->accountsChanged, 1u) | EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1})
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalC1CompleteReceiptedBeforeTimeoutStillAcceptsOriginalWholeRoundProof`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2718) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Complete Receipted Before Timeout Still Accepts Original Whole Round Proof。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::AcceptPrimarySwitchTimeout → SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_TRUE(pending.assignment.primary.front().deviceEnded) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL}) | EXPECT_TRUE(module->ReadCloseReceipt().radio.endedRounds.empty())
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.FormalC1LateFailedCompleteDoesNotConsumeWholeRoundRecovery`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2664) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Late Failed Complete Does Not Consume Whole Round Recovery。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::AcceptPrimarySwitchTimeout → SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　ASSERT_EQ(sent.phase, 4u) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL})
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.FormalC1PartialUpdateAfterStopRetainsWholeRoundAndRepublishesOriginalReceipt`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2492) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Partial Update After Stop Retains Whole Round And Republishes Original Receipt。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery → SimModule::AcceptRadioDeviceResult
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_TRUE(input.completion->results.empty()) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL}) | EXPECT_FALSE(module->AcceptRadioDeviceResult(update))
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.FormalC1ProtocolDeadlineCannotConsumeTheOriginalStoreRestore`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2983) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Protocol Deadline Cannot Consume The Original Store Restore。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_TRUE(module->AcceptRadioDeviceResult(reply)) | EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(6))) | EXPECT_EQ(fixture.host->accountsChanged, 0u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalC1RecoveryProtectsOriginalStoreReceiptUntilCompletion`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2602) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Recovery Protects Original Store Receipt Until Completion。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioDeviceResult → SimModule::ReconcilePrimaryParameter → SimModule::AcceptRadioC1RoundRecovery
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL}) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available) | EXPECT_EQ(input.completion->results.size(), 1u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.FormalC1RejectedRetryLeavesConfirmedOriginalRoundDrained`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2948) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Rejected Retry Leaves Confirmed Original Round Drained。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(fixture.input.dispatch->Audit().scheduled, 1u) | EXPECT_EQ(fixture.input.radio->history.size(), 4u) | EXPECT_EQ(fixture.host->accountsChanged, 0u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalC1RetainsSharedCardResourceAcrossOwnerStageGaps`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2320) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Retains Shared Card Resource Across Owner Stage Gaps。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::RefreshIccid → SimModule::AcceptIccidIoEvidence → SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(module->ReadPrimaryResourceState(), phase == 4 ? ResourceState::Available : ResourceState::InFlight) | EXPECT_EQ(iccid->commands.size(), before + (phase == 4 ? 1 : 0)) | ASSERT_EQ(iccid->commands.size(), independentBefore + 1)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalC1StopBeforeCheckOwnerConsumptionRequiresOriginalWholeRoundEvidence`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2380) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Stop Before Check Owner Consumption Requires Original Whole Round Evidence。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available) | EXPECT_TRUE(input.completion->results.empty()) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL})
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.FormalC1StopBeforeFirstUpdatePermitRecoversTheOriginalCheck`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2441) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Stop Before First Update Permit Recovers The Original Check。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery → SimModule::AcceptRadioDeviceResult
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(0))) | ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(1))) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL})
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.FormalC1SynchronousFirstCheckTimeoutRetainsFrozenUnsentMembers`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2553) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Synchronous First Check Timeout Retains Frozen Unsent Members。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptPrimarySwitchTimeout → SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioDeviceResult → SimModule::AcceptRadioC1RoundRecovery
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　ASSERT_TRUE(module->AcceptRadioDeviceResult(check)) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL})
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.FormalC1WaitFallbackKeepsOriginalCheckGroupUntilRecoveryAfterStop`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2841) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal C1 Wait Fallback Keeps Original Check Group Until Recovery After Stop。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioDeviceResult
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_FALSE(module->AcceptRadioDeviceResult(reply)) | EXPECT_TRUE(module->AcceptRadioDeviceResult(reply)) | EXPECT_EQ(fixture.host->accountsChanged, 0u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalDedicatedSwitchHandlesReplyBeforeSubmitReturns`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3151) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal Dedicated Switch Handles Reply Before Submit Returns。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(fixture.host->accountsChanged, 1u) | EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalDedicatedSwitchRetainsStoreReceiptDiscoveredAfterStartReturns`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3100) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal Dedicated Switch Retains Store Receipt Discovered After Start Returns。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain → SimModule::ReconcilePrimaryParameter
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(receipt->request, *original) | EXPECT_EQ(receipt->outstanding, AssignmentService::C0Stage::PrimaryParameters) | EXPECT_FALSE(module->StartPrimarySwitch(Command(*binding)))
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.FormalDedicatedTimeoutClosesOnlyAfterOriginalDeviceRecovery`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3183) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal Dedicated Timeout Closes Only After Original Device Recovery。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioDeviceResult
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available) | EXPECT_EQ(fixture.host->accountsChanged, 0u) | EXPECT_EQ(fixture.input.parameters->writes.size(), 1u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalThreePhaseDeadlineAndLegacyWaitDenyAPausedOriginalSend`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2780) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal Three Phase Deadline And Legacy Wait Deny A Paused Original Send。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptPrimarySwitchTimeout → SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(fixture.host->accountsChanged, 0u) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.FormalThreePhaseUsesTwoNativeMembersAndOriginalWait`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L2256) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Formal Three Phase Uses Two Native Members And Original Wait。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch → PlanPrimarySwitch → AssignmentService::SubmitRadioOutsideCommit → ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → ResourceRadioRuntime::AcceptDeviceResult → AssignmentService::AcceptRadioStep
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
- 断言　EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1}) | EXPECT_FALSE(module->ReadC0Receipt())
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) → [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) → [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) → [`ResourceRadioRuntime::AcceptDeviceResult`](../../device/resource/resource_radio_runtime.cpp#L400) → [`AssignmentService::AcceptRadioStep`](../../role_assignment/assignment_service.cpp#L1209)

### `AF2Primary.IndependentRepeatedSelectionPreservesLegacyMainAnnouncementDeduplication`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4462) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Independent Repeated Selection Preserves Legacy Main Announcement Deduplication。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.live.input.parameters->writes.size(), 8u) | EXPECT_EQ(f.host->accountsChanged, 2u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.InterruptedIccidWriteRetainsPrefixAndOnlyAcceptsOriginalEvidenceAfterStop`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4256) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Interrupted Iccid Write Retains Prefix And Only Accepts Original Evidence After Stop。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcilePrimaryParameter
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.live.module->ReadC0Receipt()) | EXPECT_EQ(parameters.writes.size(), 3u) | EXPECT_EQ(f.host->accountsChanged, 0u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4130) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Live Dual Sim Set Primary Through Legacy Entry。两张可信 USIM 已发现，槽 1 已映射到 Radio 已主卡端点，调用者可写
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch → PlanPrimarySwitch → AssignmentService::RunTrackedPrimaryParameters → AssignmentService::WriteTrackedParameter → AssignmentStoreAdapter::WriteC0Parameter → AssignmentService::CompleteOnce → LegacyCompletion::CompleteLegacyInt → LegacyCompletion::TakeRoleResult ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　返回成功，Primary/Data 都是槽 1，四个参数写入，primary/data 在账户通知前发出，Radio 命令与外部异步结果均为零，Drain 后释放
- 边界　C0 已主卡路径。B/C1 Radio 发送和回执、产品 IPC、系统参数和真实通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) → [`LegacySimFacade::SetPrimarySlotId`](../../infrastructure/compatibility/api/legacy_primary_entry.cpp#L9) → [`TopologyService::ReadPrimaryTarget`](../../account/topology_service.cpp#L50) → [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) → [`AssignmentService::RunTrackedPrimaryParameters`](../../role_assignment/assignment_service.cpp#L762)

### `AF2Primary.OriginalRadioDeliverySurvivesUnacknowledgedOwnerPost`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3224) · [`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Original Radio Delivery Survives Unacknowledged Owner Post。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.input.completion->results.empty()) | EXPECT_EQ(fixture.input.completion->results, std::vector<int32_t> {0}) | EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1})
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::StartPrimarySwitch`](../../infrastructure/assembly/sim_module_factory.cpp#L561)

### `AF2Primary.OriginalStoreReceiptCanBeReconciledDuringCloseObservation`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4316) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Original Store Receipt Can Be Reconciled During Close Observation。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::ReconcilePrimaryParameter → SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(receipt && receipt->writes[2]) | EXPECT_FALSE(module->ReadC0Receipt())
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.ReplacementDuringPrimarySlotWriteRevokesRemainingKeys`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4214) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Replacement During Primary Slot Write Revokes Remaining Keys。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.live.module->ReadAssignment().lastPrimary) | EXPECT_FALSE(f.live.module->ReadAssignment().lastData) | EXPECT_EQ(f.host->accountsChanged, 0u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Primary.StopInFlightAndDuringOriginalNotificationRetainsCallUntilReturn`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4417) · [`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489) · object_graph_integration · sim_test_target_host

- 业务与输入　Primary 兼容入口与原请求完成 / Stop In Flight And During Original Notification Retains Call Until Return。双槽绑定和可控 Radio/参数/调用者条件
- 生产路径　SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.host->accountsChanged, 1u) | EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(f.live.input.dispatch->seals, 1u)
- 边界　产品 IPC/权限、真实 Radio/参数和系统通知交付
- 断点　[`SimModule::SetPrimarySlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L489)

### `AF2Reload.AbsentMembershipRequiresCoverageAndTombstoneRejectsReappearance`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6963) · [`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119) · object_graph_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Absent Membership Requires Coverage And Tombstone Rejects Reappearance。独立视图及可控加载回执
- 生产路径　SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore（有装配时）
- 断言　EXPECT_TRUE(f.module->ReadAccount({40}, AccountReadView::Historical)) | EXPECT_GT(f.module->ReadAccount({40})->fields.number, original.number) | EXPECT_FALSE(f.module->FindBinding({0}))
- 边界　真实产品 Provider、后台触发及启动接线
- 断点　[`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119)

### `AF2Reload.FreshAccountReloadKeepsViewsIndependent`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6671) · [`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119) · object_graph_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Fresh Account Reload Keeps Views Independent。独立视图及可控加载回执
- 生产路径　SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload
- 替身　FakeDiscoveryAccountStore → AccountStore（有装配时）
- 断言　共享场景核对当前/历史视图独立及最终名称；稀疏场景另检查重排行和缺行仍按原订阅识别。重载未建 Binding，Drain 完成
- 边界　真实产品 Provider、后台触发及启动接线
- 断点　[`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119)

### `AF2Reload.IndependentViewsValidateCompleteMembershipAndExactRoleIdentity`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6909) · [`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119) · object_graph_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Independent Views Validate Complete Membership And Exact Role Identity。独立视图及可控加载回执
- 生产路径　SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore（有装配时）
- 断言　EXPECT_FALSE(f.module->ReloadAccounts(AccountReadView::Current).accounts.acceptedAttempt) | EXPECT_TRUE(f.module->ReadAccount({40})) | EXPECT_FALSE(f.module->FindBinding({0}))
- 边界　真实产品 Provider、后台触发及启动接线
- 断点　[`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119)

### `AF2Reload.LaterAttemptAndStopPreventAnInFlightReadFromPublishing`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L7013) · [`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119) · object_graph_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Later Attempt And Stop Prevent An In Flight Read From Publishing。独立视图及可控加载回执
- 生产路径　SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore（有装配时）
- 断言　EXPECT_FALSE(module->ReloadAccounts(AccountReadView::Historical).admitted) | EXPECT_EQ(inFlight.get().roles, RoleReloadDisposition::Revoked) | EXPECT_TRUE(module->ReadAccount({40}))
- 边界　真实产品 Provider、后台触发及启动接线
- 断点　[`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119)

### `AF2Reload.LiveAccountsAndRolesSurviveStaleReload`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6791) · [`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119) · object_graph_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Live Accounts And Roles Survive Stale Reload。独立视图及可控加载回执
- 生产路径　SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore（有装配时）
- 断言　EXPECT_EQ(module->FindBinding({0})->subscription, binding->subscription) | EXPECT_EQ(module->ReadAssignment().lastPrimary, assignment.lastPrimary) | EXPECT_EQ(module->ReadAssignment().defaultData, assignment.defaultData)
- 边界　真实产品 Provider、后台触发及启动接线
- 断点　[`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119)

### `AF2Reload.ReadWhileMetadataWriteIsUnresolved`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L7101) · [`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119) · object_graph_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Read While Metadata Write Is Unresolved。独立视图及可控加载回执
- 生产路径　SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::ReconcileAccountMetadata → SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore（有装配时）
- 断言　EXPECT_FALSE(module->ReconcileAccountMetadata(operation)) | EXPECT_TRUE(module->ReloadAccounts(AccountReadView::Current).accounts.acceptedAttempt) | EXPECT_EQ(metadata->Writes().size(), 1u)
- 边界　真实产品 Provider、后台触发及启动接线
- 断点　[`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119)

### `AF2Reload.RoleReceiptCanBeReadAgainWithoutReapplying`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L7066) · [`AccountRoleProtocol::AcceptReloadSet`](../../role_assignment/account_role_protocol.h#L113) · component_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Role Receipt Can Be Read Again Without Reapplying。独立视图及可控加载回执
- 生产路径　AccountRoleProtocol::AcceptReloadSet
- 替身　无
- 断言　EXPECT_EQ(batch.receipt.load(), RoleReloadDisposition::Accepted) | EXPECT_EQ(revoked.receipt.load(), RoleReloadDisposition::Revoked) | EXPECT_TRUE(owner.Projection(false).at({40}).sms)
- 边界　独立生产组件规则；完整 SimModule 与真实宿主调用
- 断点　[`AccountRoleProtocol::AcceptReloadSet`](../../role_assignment/account_role_protocol.h#L113)

### `AF2Reload.SparseAccountReloadKeepsPersistedIdentity`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6691) · [`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119) · object_graph_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Sparse Account Reload Keeps Persisted Identity。独立视图及可控加载回执
- 生产路径　SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload
- 替身　FakeDiscoveryAccountStore → AccountStore（有装配时）
- 断言　共享场景核对当前/历史视图独立及最终名称；稀疏场景另检查重排行和缺行仍按原订阅识别。重载未建 Binding，Drain 完成
- 边界　真实产品 Provider、后台触发及启动接线
- 断点　[`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119)

### `AF2Reload.SparseAccountsRebindToTheObservedApplications`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6711) · [`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119) · object_graph_integration · sim_test_target_host

- 业务与输入　账户与角色重载 / Sparse Accounts Rebind To The Observed Applications。独立视图及可控加载回执
- 生产路径　SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
- 替身　FakeDiscoveryAccountStore → AccountStore（有装配时）
- 断言　EXPECT_EQ(store.rows.at(kHistoricalReloadIccid).subscription, SubscriptionId {49}) | EXPECT_EQ(store.rows.at(kCurrentReloadIccid).legacyPosition, SlotId {1}) | EXPECT_EQ(store.rows.at(kHistoricalReloadIccid).legacyPosition, SlotId {0})
- 边界　真实产品 Provider、后台触发及启动接线
- 断点　[`SimModule::ReloadAccounts`](../../infrastructure/assembly/sim_module_factory.cpp#L119)

### `AF2SharedIccid.IccidFullDecimalContract`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L931) · [`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761) · object_graph_integration · sim_test_target_host

- 业务与输入　ICCID 完整值和十进制投影 / Iccid Full Decimal Contract。受控 GET RESPONSE 及 READ BINARY
- 生产路径　SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
- 替身　FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
- 断言　ASSERT_TRUE(records) | EXPECT_EQ(records->full, full) | EXPECT_EQ(records->decimal, decimal)
- 边界　真实 EF 传输和 Provider
- 断点　[`SimModule::ObserveCardApplication`](../../infrastructure/assembly/sim_module_factory.cpp#L761)

### `AF2ShowNumber.BackwriteRejectsStaleNumberRevisionOnSameBinding`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6551) · [`SimModule::GetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L165) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Backwrite Rejects Stale Number Revision On Same Binding。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::GetShowNumber → LegacySimFacade::CheckNumberEntry → ShowNumberQuery::QueryWithConditionalBackwrite ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_EQ(current->bindingRevision, binding->bindingRevision) | EXPECT_EQ(module->ReadAccount({41})->displayNumber, u"111") | EXPECT_EQ(module->ReadAccount({41}, AccountReadView::Historical)->displayNumber, u"111")
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::GetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L165)

### `AF2ShowNumber.CardFailureAndReplacementDoNotPersist`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6369) · [`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Card Failure And Replacement Do Not Persist。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_TRUE(module->ReadAccount({56})->displayNumber.empty()) | EXPECT_TRUE(module->ReadAccount({41})->displayNumber.empty()) | EXPECT_EQ(f.host->writes, (std::vector<std::pair<uint64_t, int32_t>> {{31, TELEPHONY_ERR_FAIL}, {32, TELEPHONY_ERR_FAIL}}))
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159)

### `AF2ShowNumber.EarlyReplyAndStoreFailurePreserveSeparateEffects`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6281) · [`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Early Reply And Store Failure Preserve Separate Effects。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_EQ(f.device->records.back().number, u"555") | EXPECT_EQ(f.device->commands.size(), 1u) | EXPECT_EQ(f.db->Writes().size(), 1u)
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159)

### `AF2ShowNumber.LiveCardNumberWriteUpdatesAccountAndCompletes`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6160) · [`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Live Card Number Write Updates Account And Completes。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_EQ(f.host->events, (std::vector<std::string> {"notify", "callback"})) | EXPECT_EQ(f.host->writes, (std::vector<std::pair<uint64_t, int32_t>> {{31, 0}})) | EXPECT_TRUE(f.host->retained.empty())
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159)

### `AF2ShowNumber.ProviderAccountFallbackAfterOriginalCardFailure`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6498) · [`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Provider Account Fallback After Original Card Failure。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　ASSERT_EQ(f.host->writes.size(), 1u) | EXPECT_TRUE(f.db->Writes().empty()) | EXPECT_EQ(read.source, NumberSource::AccountDisplay)
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159)

### `AF2ShowNumber.QueryUsesRealSourcesAndBackwritePinsOriginalAccount`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6228) · [`SimModule::GetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L165) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Query Uses Real Sources And Backwrite Pins Original Account。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::GetShowNumber → LegacySimFacade::CheckNumberEntry → ShowNumberQuery::QueryWithConditionalBackwrite ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_EQ(f.db->Writes().size(), 1u) | EXPECT_TRUE(module->ReadAccount({56})->displayNumber.empty()) | EXPECT_TRUE(f.device->commands.empty())
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::GetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L165)

### `AF2ShowNumber.QueueAdmissionAndExecutionPointUseLegacyOrder`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6456) · [`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Queue Admission And Execution Point Use Legacy Order。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_EQ(f.device->commands[0].ticket.session.sessionGeneration, 2u) | ASSERT_EQ(f.db->Writes().size(), 1u) | EXPECT_EQ(f.db->Writes()[0].operation.subscription.legacySimId, 56)
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159)

### `AF2ShowNumber.ReplacementBeforeCardSendPermissionDoesNotIssueOriginalCommand`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6107) · [`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Replacement Before Card Send Permission Does Not Issue Original Command。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_EQ(fixture.device->commands.front().ticket.session.sessionGeneration, 2u) | ASSERT_EQ(fixture.db->Writes().size(), 1u) | EXPECT_EQ(fixture.db->Writes().front().operation.subscription, SubscriptionId {56})
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159)

### `AF2ShowNumber.TimeoutQuarantinesOriginalResourcesUntilCorrelatedProofAfterStop`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6322) · [`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Timeout Quarantines Original Resources Until Correlated Proof After Stop。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptMsisdnEvidence
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_EQ(f.host->writes.size(), 1u) | EXPECT_TRUE(f.db->Writes().empty()) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available)
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159)

### `AF2ShowNumber.UnresolvedStoreRetainsNumberFieldAndUsesOriginalEvidence`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L6408) · [`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159) · object_graph_integration · sim_test_target_host

- 业务与输入　卡号码 EF 与账户更新/查询 / Unresolved Store Retains Number Field And Uses Original Evidence。受控号码回调、账户及 MSISDN 设备状态
- 生产路径　SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::ReconcileAccountMetadata → SimModule::StopAcceptingAndDrain
- 替身　FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
- 断言　EXPECT_TRUE(module->ReconcileAccountMetadata(original)) | EXPECT_EQ(f.host->writes.size(), 1u) | EXPECT_TRUE(module->ReadAccount({41})->displayNumber.empty())
- 边界　产品调用权限、真实号码 EF 及 Provider
- 断点　[`SimModule::SetShowNumber`](../../infrastructure/assembly/sim_module_factory.cpp#L159)

### `AF2UnlockPin.PermissionsAndQueueRejectionPrecedeTransport`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4094) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　PIN 解锁和兼容回执 / Permissions And Queue Rejection Precede Transport。受控会话、锁状态和 PIN 设备回执
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_TRUE(fixture.io->commands.empty()) | EXPECT_TRUE(fixture.host->results.empty())
- 边界　真实 SIM PIN 和产品回调传输
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2UnlockPin.PreIdentityApplicationCompletesInlineAndMovesOnlyToNotReady`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3851) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　PIN 解锁和兼容回执 / Pre Identity Application Completes Inline And Moves Only To Not Ready。受控会话、锁状态和 PIN 设备回执
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(fixture.host->results[0].remaining, 3) | EXPECT_EQ(module->ReadLockState(*session), CardLockState::NotReady) | EXPECT_FALSE(module->FindBinding({1}))
- 边界　真实 SIM PIN 和产品回调传输
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2UnlockPin.ReplacedApplicationKeepsItsOwnLockedState`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3983) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　PIN 解锁和兼容回执 / Replaced Application Keeps Its Own Locked State。受控会话、锁状态和 PIN 设备回执
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　ASSERT_EQ(fixture.host->results.size(), 1u) | EXPECT_EQ(fixture.host->results[0].status, TELEPHONY_ERR_RIL_CMD_FAIL) | EXPECT_EQ(module->ReadLockState(*replacement), CardLockState::Locked)
- 边界　真实 SIM PIN 和产品回调传输
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2UnlockPin.TransportFailureAndWaitExpirationUseDistinctOriginalErrors`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3938) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　PIN 解锁和兼容回执 / Transport Failure And Wait Expiration Use Distinct Original Errors。受控会话、锁状态和 PIN 设备回执
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(fixture.host->results[1].status, CORE_ERR_SIM_CARD_UPDATE_FAILED) | EXPECT_FALSE(fixture.host->results[1].unlockResult) | EXPECT_EQ(fixture.host->results.size(), 2u)
- 边界　真实 SIM PIN 和产品回调传输
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2UnlockPin.WrongPasswordPreservesSuccessfulApiAndRemainingAttemptsAcrossTwoCards`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3897) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　PIN 解锁和兼容回执 / Wrong Password Preserves Successful Api And Remaining Attempts Across Two Cards。受控会话、锁状态和 PIN 设备回执
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(wrong.unlockResult, -1) | EXPECT_EQ(module->ReadLockState(*first), CardLockState::Locked) | EXPECT_EQ(module->ReadLockState(*second), CardLockState::NotReady)
- 边界　真实 SIM PIN 和产品回调传输
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3403) · [`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336) · object_graph_integration · sim_test_target_host

- 业务与输入　PIN 解锁和兼容回执 / Wrong Then Successful Uses Original Api Contract。受控会话、锁状态和 PIN 设备回执
- 生产路径　SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(module->ReadLockState(*session), CardLockState::Locked) | EXPECT_EQ(module->ReadLockState(*session), CardLockState::NotReady)
- 边界　真实 SIM PIN 和产品回调传输
- 断点　[`SimModule::UnlockPin`](../../infrastructure/assembly/sim_module_factory.cpp#L336)

### `AF2UnlockPuk.CharacterizesUnobservedRemovedAndUnavailableDevice`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3574) · [`SimModule::UnlockPuk`](../../infrastructure/assembly/sim_module_factory.cpp#L342) · object_graph_integration · sim_test_target_host

- 业务与输入　PUK 解锁和原设备请求 / Characterizes Unobserved Removed And Unavailable Device。受控会话、锁状态和 PUK 设备回执
- 生产路径　SimModule::UnlockPuk → SimModule::QueuePinEntry → PinUnlockRuntime::UnlockPuk → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(fixture.io->pukCommands.front().ticket.session, *application) | EXPECT_FALSE(module->ReadLockState(*application)) | EXPECT_EQ(fixture.io->pukCommands.size(), 1u)
- 边界　真实 SIM PUK 和产品回调传输
- 断点　[`SimModule::UnlockPuk`](../../infrastructure/assembly/sim_module_factory.cpp#L342)

### `AF2UnlockPuk.ConfirmsOnlyOriginalCommandAndRetainsSharedResourceUntilDeviceEnd`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3507) · [`SimModule::UnlockPuk`](../../infrastructure/assembly/sim_module_factory.cpp#L342) · object_graph_integration · sim_test_target_host

- 业务与输入　PUK 解锁和原设备请求 / Confirms Only Original Command And Retains Shared Resource Until Device End。受控会话、锁状态和 PUK 设备回执
- 生产路径　SimModule::UnlockPuk → SimModule::QueuePinEntry → PinUnlockRuntime::UnlockPuk → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(fixture.host->results[2].status, TELEPHONY_ERR_RIL_CMD_FAIL) | EXPECT_EQ(module->ReadLockState(*session), CardLockState::Locked) | EXPECT_EQ(fixture.host->results.size(), 3u)
- 边界　真实 SIM PUK 和产品回调传输
- 断点　[`SimModule::UnlockPuk`](../../infrastructure/assembly/sim_module_factory.cpp#L342)

### `AF2UnlockPuk.WrongThenSuccessfulUsesOriginalApiContract`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L3445) · [`SimModule::UnlockPuk`](../../infrastructure/assembly/sim_module_factory.cpp#L342) · object_graph_integration · sim_test_target_host

- 业务与输入　PUK 解锁和原设备请求 / Wrong Then Successful Uses Original Api Contract。受控会话、锁状态和 PUK 设备回执
- 生产路径　SimModule::UnlockPuk → SimModule::QueuePinEntry → PinUnlockRuntime::UnlockPuk → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
- 断言　EXPECT_EQ(fixture.host->results.size(), 2u) | EXPECT_TRUE(fixture.io->commands.empty()) | EXPECT_FALSE(module->FindBinding({0}))
- 边界　真实 SIM PUK 和产品回调传输
- 断点　[`SimModule::UnlockPuk`](../../infrastructure/assembly/sim_module_factory.cpp#L342)

### `AF2VoiceSms.CurrentRoleVersionRejectsPreMutationReload`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5233) · [`AccountRoleProtocol::AcceptReloadSet`](../../role_assignment/account_role_protocol.h#L113) · component_integration · sim_test_target_host

- 业务与输入　默认 Voice/SMS 分配和回执 / Current Role Version Rejects Pre Mutation Reload。受控双槽拓扑及角色 Provider 事务结果
- 生产路径　AccountRoleProtocol::AcceptReloadSet ⇢ 后续输入/回执：AccountRoleProtocol::NoteLocalRoleMutation
- 替身　无
- 断言　EXPECT_FALSE(protocol.Projection(false).at({40}).voice) | EXPECT_TRUE(protocol.Projection(true).at({40}).voice)
- 边界　独立生产组件规则；完整 SimModule 与真实宿主调用
- 断点　[`AccountRoleProtocol::AcceptReloadSet`](../../role_assignment/account_role_protocol.h#L113)

### `AF2VoiceSms.DefaultSmsProviderAndNotificationContract`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5026) · [`SimModule::SetDefaultSmsSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L522) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Voice/SMS 分配和回执 / Default Sms Provider And Notification Contract。两张已发现卡；选择与清除角色，模拟一次 Provider 拒绝及通知失败
- 生产路径　SimModule::SetDefaultSmsSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole
- 替身　FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
- 断言　角色选择/清除返回值，按 simId 的 Provider 写入序列，最终清除偏好，角色及账户通知，参数写入为零
- 边界　真实 Provider、产品权限及广播交付
- 断点　[`SimModule::SetDefaultSmsSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L522)

### `AF2VoiceSms.DefaultVoiceProviderAndNotificationContract`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5006) · [`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Voice/SMS 分配和回执 / Default Voice Provider And Notification Contract。两张已发现卡；选择与清除角色，模拟一次 Provider 拒绝及通知失败
- 生产路径　SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole
- 替身　FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
- 断言　角色选择/清除返回值，按 simId 的 Provider 写入序列，最终清除偏好，角色及账户通知，参数写入为零
- 边界　真实 Provider、产品权限及广播交付
- 断点　[`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517)

### `AF2VoiceSms.InFlightVoiceOrdersOnlyIntersectingWriters`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5046) · [`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Voice/SMS 分配和回执 / In Flight Voice Orders Only Intersecting Writers。受控双槽拓扑及角色 Provider 事务结果
- 生产路径　SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileRoleProvider
- 替身　FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
- 断言　EXPECT_FALSE(module->ReconcileRoleProvider(pending->operation)) | EXPECT_EQ(provider->writes.size(), independent ? 2u : 1u) | EXPECT_EQ(module->ReadAssignment().defaultVoice, SubscriptionId {41})
- 边界　真实 Provider、产品权限及广播交付
- 断点　[`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517)

### `AF2VoiceSms.KnownPartialAndStaleAppliedNeverCommitCurrentRoles`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5155) · [`SimModule::SetDefaultSmsSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L522) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Voice/SMS 分配和回执 / Known Partial And Stale Applied Never Commit Current Roles。受控双槽拓扑及角色 Provider 事务结果
- 生产路径　SimModule::SetDefaultSmsSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
- 断言　EXPECT_FALSE(module->ReadAssignment().defaultVoice) | EXPECT_TRUE(f.live.input.output->roleChanges.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u)
- 边界　真实 Provider、产品权限及广播交付
- 断点　[`SimModule::SetDefaultSmsSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L522)

### `AF2VoiceSms.LiveDualSimSelectsFourRolesThroughLegacyEntries`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4903) · [`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Voice/SMS 分配和回执 / Live Dual Sim Selects Four Roles Through Legacy Entries。受控双槽拓扑及角色 Provider 事务结果
- 生产路径　SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
- 断言　EXPECT_EQ(provider->persisted[DefaultRole::Sms], 40) | EXPECT_EQ(f.host->accountsChanged, 4u) | EXPECT_EQ(f.live.input.radio->commands, 0u)
- 边界　真实 Provider、产品权限及广播交付
- 断点　[`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517)

### `AF2VoiceSms.PermissionsAndBindingRejectBeforeProvider`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5195) · [`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Voice/SMS 分配和回执 / Permissions And Binding Reject Before Provider。受控双槽拓扑及角色 Provider 事务结果
- 生产路径　SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole ⇢ 后续输入/回执：SimModule::ReconcileDiscovery → SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
- 断言　EXPECT_EQ(f.live.module->SetDefaultSmsSlotId(-1, {7}), TELEPHONY_ERR_FAIL) | EXPECT_TRUE(provider->writes.empty()) | EXPECT_TRUE(f.live.module->ReconcileDiscovery(plan.call))
- 边界　真实 Provider、产品权限及广播交付
- 断点　[`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517)

### `AF2VoiceSms.StaleUnknownVoiceEffectRetainsOnlyItsOriginalWriteSet`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L5100) · [`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517) · object_graph_integration · sim_test_target_host

- 业务与输入　默认 Voice/SMS 分配和回执 / Stale Unknown Voice Effect Retains Only Its Original Write Set。受控双槽拓扑及角色 Provider 事务结果
- 生产路径　SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::ReconcileRoleProvider → SimModule::StopAcceptingAndDrain
- 替身　FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
- 断言　EXPECT_EQ(provider->writes.size(), 2u) | EXPECT_EQ(f.live.input.output->roleChanges.size(), 1u) | EXPECT_EQ(f.host->accountsChanged, 2u)
- 边界　真实 Provider、产品权限及广播交付
- 断点　[`SimModule::SetDefaultVoiceSlotId`](../../infrastructure/assembly/sim_module_factory.cpp#L517)

### `MigrationP21T01.PhysicalCardStateProjection`

[测试源码](../cases/target/card/runtime/physical_card_state_test.cpp#L39) · [`SessionRegistry::ObservePhysicalCard`](../../card/state/session_registry.cpp#L85) · component_integration · sim_test_target_host

- 业务与输入　物理卡状态及会话投影 / Physical Card State Projection。受控物理状态及 SessionRef
- 生产路径　SessionRegistry::ObservePhysicalCard
- 替身　无；RecordingPhysicalCardUpdates 记录生产更新值
- 断言　EXPECT_FALSE(registry.ObservePhysicalCard(slot, sequence, PhysicalIccStatus::Absent, PhysicalCardType::Unknown, origin)) | EXPECT_EQ(status.has_value(), observed) | EXPECT_EQ(status->reason, last->reason)
- 边界　产品可信观察、查询/通知接线
- 断点　[`SessionRegistry::ObservePhysicalCard`](../../card/state/session_registry.cpp#L85)

### `MigrationP21T01.SameRawReplacementInitializesNewSession`

[测试源码](../cases/target/card/runtime/physical_card_state_test.cpp#L126) · [`SessionRegistry::ObservePhysicalCard`](../../card/state/session_registry.cpp#L85) · component_integration · sim_test_target_host

- 业务与输入　物理卡状态及会话投影 / Same Raw Replacement Initializes New Session。受控物理状态及 SessionRef
- 生产路径　SessionRegistry::ObservePhysicalCard
- 替身　无；RecordingPhysicalCardUpdates 记录生产更新值
- 断言　EXPECT_EQ(unchanged->type, PhysicalCardType::Usim) | EXPECT_EQ(unchanged->reason, PhysicalLockReason::Puk) | EXPECT_EQ(registry.ReadLockState(adjacent), CardLockState::Locked)
- 边界　产品可信观察、查询/通知接线
- 断点　[`SessionRegistry::ObservePhysicalCard`](../../card/state/session_registry.cpp#L85)

### `MigrationP21T01.SameRawReplacementPublishesOnlyItsOwnPinCredential`

[测试源码](../cases/target/infrastructure/sim_module_integration_test.cpp#L4017) · [`PinUnlockRuntime::Unlock`](../../card/security/pin_unlock_runtime.cpp#L14) · component_integration · sim_test_target_host

- 业务与输入　物理卡状态及会话投影 / Same Raw Replacement Publishes Only Its Own Pin Credential。独立装配 CardObservationRuntime、SessionRegistry 和 PinUnlockRuntime；USIM 同 raw PIN 状态换代
- 生产路径　PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard → CardCommandTransport::Submit ⇢ 原回执：CardCommandTransport::AcceptEvidence
- 替身　FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort
- 断言　上一会话的迟到响应只完成原调用错误，替换会话仍 Locked；仅当前会话自己的成功回执进入 NotReady 并发布凭据
- 边界　产品可信观察、查询/通知接线
- 断点　[`PinUnlockRuntime::Unlock`](../../card/security/pin_unlock_runtime.cpp#L14)

### `MigrationP21T02.PreservesCharacterizedBehavior`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L124) · [`CardObservationRuntime::ObserveVerifiedCard`](../../card/runtime/card_observation_runtime.cpp#L37) · component_integration · sim_test_target_host

- 业务与输入　可信观察与卡应用失效 / Preserves Characterized Behavior。手工装配 CardObservationRuntime、SessionRegistry 和 Topology
- 生产路径　CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount ⇢ 后续输入/回执：CardObservationRuntime::InvalidateVerifiedCard
- 替身　FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(f.graph.accountStore.writes, 3u) | EXPECT_EQ(f.graph.accountStore.otherWrites.load(), 0u) | EXPECT_EQ(f.graph.accountStore.inserts, 0u)
- 边界　Factory/SimModule、真实卡观察来源和 Provider
- 断点　[`CardObservationRuntime::ObserveVerifiedCard`](../../card/runtime/card_observation_runtime.cpp#L37)

### `MigrationP21T02.TrustedCurrentInvalidationClearsOnlyItsBinding`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L201) · [`CardObservationRuntime::ObserveVerifiedCard`](../../card/runtime/card_observation_runtime.cpp#L37) · component_integration · sim_test_target_host

- 业务与输入　可信观察与卡应用失效 / Trusted Current Invalidation Clears Only Its Binding。手工装配 CardObservationRuntime、SessionRegistry 和 Topology
- 生产路径　CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount ⇢ 后续输入/回执：CardObservationRuntime::InvalidateVerifiedCard
- 替身　FakeDiscoveryAccountStore → AccountStore
- 断言　EXPECT_EQ(f.graph.accountStore.writes, 4u) | EXPECT_EQ(f.graph.accountStore.otherWrites.load(), 0u) | EXPECT_EQ(f.graph.accountStore.inserts, 0u)
- 边界　Factory/SimModule、真实卡观察来源和 Provider
- 断点　[`CardObservationRuntime::ObserveVerifiedCard`](../../card/runtime/card_observation_runtime.cpp#L37)

### `TargetAdapterIntegration.C0DoesNotCompleteUnconfirmedWrites`

[测试源码](../cases/target/role_assignment/primary/c0_store_adapter_integration_test.cpp#L202) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 参数适配 / C0 Does Not Complete Unconfirmed Writes。受控参数读写结果和完成证据
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value()) | EXPECT_FALSE(data.service.ReadLegacyAssignment().lastData.has_value()) | EXPECT_TRUE(data.service.ReadLegacyAssignment().primarySwitchInProgress)
- 边界　完整 SimModule、真实系统参数和 Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetAdapterIntegration.C0PreservesLegacySuccessForCompletedParameterFailures`

[测试源码](../cases/target/role_assignment/primary/c0_store_adapter_integration_test.cpp#L163) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 参数适配 / C0 Preserves Legacy Success For Completed Parameter Failures。受控参数读写结果和完成证据
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(data.completion.results, (std::vector<int32_t> {0})) | EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value()) | EXPECT_TRUE(data.service.ReadLegacyAssignment().lastData.has_value())
- 边界　完整 SimModule、真实系统参数和 Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetAdapterIntegration.C0UsesRealAssignmentStoreAdapter`

[测试源码](../cases/target/role_assignment/primary/c0_store_adapter_integration_test.cpp#L128) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 参数适配 / C0 Uses Real Assignment Store Adapter。受控参数读写结果和完成证据
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(view.lastPrimary->legacySlotId, 1) | EXPECT_EQ(view.lastData->legacySlotId, 1) | EXPECT_FALSE(view.primarySwitchInProgress)
- 边界　完整 SimModule、真实系统参数和 Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetAdapterIntegration.RestoreKeepsLegacyValidSlotAndConditionalIccidRules`

[测试源码](../cases/target/role_assignment/primary/c0_store_adapter_integration_test.cpp#L242) · [`AssignmentStoreAdapter::RestorePrimaryIfLegacyValid`](../../role_assignment/assignment_store_adapter.cpp#L170) · component_integration · sim_test_target_host

- 业务与输入　Primary C0 参数适配 / Restore Keeps Legacy Valid Slot And Conditional Iccid Rules。受控参数读写结果和完成证据
- 生产路径　AssignmentStoreAdapter::RestorePrimaryIfLegacyValid
- 替身　FakeAssignmentParameterPort → AssignmentParameterPort；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_EQ(adapter.WritePrimaryParameters(SlotId {1}, "").parameterResult, 0) | ASSERT_EQ(parameters.calls.size(), writesBefore + 1u) | EXPECT_EQ(parameters.calls.back().key, kPrimary)
- 边界　完整 SimModule、真实系统参数和 Radio
- 断点　[`AssignmentStoreAdapter::RestorePrimaryIfLegacyValid`](../../role_assignment/assignment_store_adapter.cpp#L170)

### `TargetArchitecture.C0PrimaryPlanUsesNoDeviceSwitch`

[测试源码](../cases/target/role_assignment/primary/primary_plan_test.cpp#L23) · [`PlanPrimarySwitch`](../../role_assignment/primary/primary_switch_plan.cpp#L21) · production_function_unit · sim_test_target_host

- 业务与输入　Primary C0 计划 / C0 Primary Plan Uses No Device Switch。无设备切换的已主卡观察
- 生产路径　PlanPrimarySwitch
- 替身　无
- 断言　EXPECT_EQ(plan->onDeviceSuccess.back(), PrimaryAction::ReturnOriginalResult) | EXPECT_EQ(std::count(plan->onDeviceSuccess.begin(), plan->onDeviceSuccess.end(), PrimaryAction::ExecuteThreePhase), 0)
- 边界　计划纯函数，不运行 Assignment 或设备
- 断点　[`PlanPrimarySwitch`](../../role_assignment/primary/primary_switch_plan.cpp#L21)

### `TargetPrimary.C0AssignmentServiceAlreadyPrimary`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L211) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Assignment Service Already Primary。显式槽、绑定和完成路由
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(request.owner, RequestOwner::Assignment) | EXPECT_EQ(f.completion.results.size(), 1u) | EXPECT_FALSE(f.service.ReadLegacyAssignment().primarySwitchInProgress)
- 边界　完整 SimModule、真实 Topology 和持久化/Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimary.C0DifferentDomainsRejectNestedSharedRoleWrite`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L437) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Different Domains Reject Nested Shared Role Write。显式槽、绑定和完成路由
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(completion.results, (std::vector<int32_t> {-1, 0})) | EXPECT_EQ(store.roleWrites, 2u) | EXPECT_EQ(output.notifications, (std::vector<std::string> {"primary:0", "data:0:1"}))
- 边界　完整 SimModule、真实 Topology 和持久化/Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimary.C0KeepsUnfinishedWritesUncommittedAndQualified`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L495) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Keeps Unfinished Writes Uncommitted And Qualified。显式槽、绑定和完成路由
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value()) | EXPECT_FALSE(data.service.ReadLegacyAssignment().lastData.has_value()) | EXPECT_TRUE(data.service.ReadLegacyAssignment().primarySwitchInProgress)
- 边界　完整 SimModule、真实 Topology 和持久化/Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimary.C0OperationAdmissionRejectsOldEpochStepAndDuplicateCompletion`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L542) · [`RuntimeOperationStore::Begin`](../../infrastructure/request/runtime_operation_store.h#L133) · component_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Operation Admission Rejects Old Epoch Step And Duplicate Completion。显式槽、绑定和完成路由
- 生产路径　RuntimeOperationStore::Begin ⇢ 后续输入/回执：RuntimeOperationStore::AcceptResult → RuntimeOperationStore::AcceptLateEvidence
- 替身　无
- 断言　EXPECT_TRUE(store.ClaimCompletion(request)) | EXPECT_FALSE(store.ClaimCompletion(request)) | EXPECT_EQ(operation->terminal, TerminalState::Succeeded)
- 边界　独立生产组件规则；完整 SimModule 与真实宿主调用
- 断点　[`RuntimeOperationStore::Begin`](../../infrastructure/request/runtime_operation_store.h#L133)

### `TargetPrimary.C0OperationConsumesNotSentAndKeepsLateEvidenceSeparate`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L617) · [`RuntimeOperationStore::Begin`](../../infrastructure/request/runtime_operation_store.h#L133) · component_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Operation Consumes Not Sent And Keeps Late Evidence Separate。显式槽、绑定和完成路由
- 生产路径　RuntimeOperationStore::Begin ⇢ 后续输入/回执：RuntimeOperationStore::AcceptResult → RuntimeOperationStore::AcceptLateEvidence
- 替身　无
- 断言　ASSERT_TRUE(store.TryMarkTerminal(request, TerminalState::NeedsReconciliation)) | EXPECT_FALSE(store.TryMarkTerminal(request, TerminalState::Succeeded)) | EXPECT_TRUE(store.ClaimCompletion(request))
- 边界　独立生产组件规则；完整 SimModule 与真实宿主调用
- 断点　[`RuntimeOperationStore::Begin`](../../infrastructure/request/runtime_operation_store.h#L133)

### `TargetPrimary.C0PreservesPartialEffectsWhenStoreWriteFails`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L343) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Preserves Partial Effects When Store Write Fails。显式槽、绑定和完成路由
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(primary.service.ReadLegacyAssignment().lastData.has_value()) | EXPECT_EQ(data.completion.results, (std::vector<int32_t> {0})) | EXPECT_EQ(data.output.notifications, (std::vector<std::string> {"primary:1", "data:1:1"}))
- 边界　完整 SimModule、真实 Topology 和持久化/Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimary.C0RejectsConflictingRequestAndCanRestartAfterFailure`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L393) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Rejects Conflicting Request And Can Restart After Failure。显式槽、绑定和完成路由
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_EQ(retry.completion.results.size(), 2u) | EXPECT_NE(retry.completion.results[0], 0) | EXPECT_EQ(retry.completion.results[1], 0)
- 边界　完整 SimModule、真实 Topology 和持久化/Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimary.C0RejectsMissingInactiveOrChangedTopologyFacts`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L263) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Rejects Missing Inactive Or Changed Topology Facts。显式槽、绑定和完成路由
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(omitted.store.userWrites, 0u) | ASSERT_EQ(omitted.completion.results.size(), 1u) | EXPECT_NE(omitted.completion.results[0], 0)
- 边界　完整 SimModule、真实 Topology 和持久化/Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimary.C0RejectsUnknownStaleOrDifferentRadioObservation`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L312) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / C0 Rejects Unknown Stale Or Different Radio Observation。显式槽、绑定和完成路由
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.output.notifications.empty()) | ASSERT_EQ(f.completion.results.size(), 1u) | EXPECT_NE(f.completion.results[0], 0)
- 边界　完整 SimModule、真实 Topology 和持久化/Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimary.RadioStepRegistrationDoesNotRequireACardApplication`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L584) · [`RuntimeOperationStore::Begin`](../../infrastructure/request/runtime_operation_store.h#L133) · component_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / Radio Step Registration Does Not Require A Card Application。显式槽、绑定和完成路由
- 生产路径　RuntimeOperationStore::Begin
- 替身　无
- 断言　EXPECT_FALSE(record->context.sentSession) | ASSERT_TRUE(store.AdvanceStep(original, 2, 0, std::nullopt)) | EXPECT_TRUE(store.RecordRadioStep({request, 2, 0}))
- 边界　独立生产组件规则；完整 SimModule 与真实宿主调用
- 断点　[`RuntimeOperationStore::Begin`](../../infrastructure/request/runtime_operation_store.h#L133)

### `TargetPrimary.SharedWriteSetRejectsDifferentDomainButDisjointRoleAdvances`

[测试源码](../cases/target/role_assignment/primary/c0_assignment_service_test.cpp#L661) · [`AssignmentAggregate::AdmitRoleWriteSet`](../../role_assignment/assignment_aggregate.cpp#L39) · component_integration · sim_test_target_host

- 业务与输入　Primary C0 操作 / Shared Write Set Rejects Different Domain But Disjoint Role Advances。显式槽、绑定和完成路由
- 生产路径　AssignmentAggregate::AdmitRoleWriteSet
- 替身　无
- 断言　EXPECT_TRUE(assignment.ReleaseRoleWriteSet(12, kVoiceParameters | kSmsParameters)) | EXPECT_TRUE(assignment.ReleaseRoleWriteSet(10, kPrimaryRoleWriteSet)) | EXPECT_TRUE(assignment.AdmitRoleWriteSet(11, kDefaultDataWriteSet))
- 边界　独立生产组件规则；完整 SimModule 与真实宿主调用
- 断点　[`AssignmentAggregate::AdmitRoleWriteSet`](../../role_assignment/assignment_aggregate.cpp#L39)

### `TargetPrimaryB.BErrorKeepsPreviousRolesAndCompletesOriginalFailure`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3301) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / B Error Keeps Previous Roles And Completes Original Failure。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.output.roles.empty()) | EXPECT_EQ(f.output.phases.back(),std::make_pair(std::string("done"),true)) | EXPECT_FALSE(f.service.ReadLegacyAssignment().primarySwitchInProgress)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.BQueuedNormalEvidenceRemainsAttributableWhenTimeoutWins`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2951) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / B Queued Normal Evidence Remains Attributable When Timeout Wins。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult → AssignmentService::AcceptPrimarySwitchTimeout
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull})) | EXPECT_TRUE(fixture.output.roles.empty()) | EXPECT_FALSE(fixture.service->ReadLegacyAssignment().lastPrimary)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.BSuccessCommitsOnlyAfterMatchingReply`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L694) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / B Success Commits Only After Matching Reply。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep → AssignmentService::AcceptPrimarySwitchTimeout
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.output.phases.back(),std::make_pair(std::string("done"),true)) | EXPECT_EQ(roleVisible, true) | EXPECT_FALSE(f.service.ReadLegacyAssignment().primarySwitchInProgress)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.BSynchronousRecoveryBeforeUnknownHandoffReturnsPreservesEvidence`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2989) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / B Synchronous Recovery Before Unknown Handoff Returns Preserves Evidence。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_TRUE(fixture.output.roles.empty()) | EXPECT_TRUE(fixture.completion.results.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.BTimeoutAt45000KeepsRolesAndRejectsLateReply`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3331) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / B Timeout At45000 Keeps Roles And Rejects Late Reply。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptPrimarySwitchTimeout → AssignmentService::AcceptRadioStep → AssignmentService::AcceptLateRadioEvidence
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.service.ReadLegacyAssignment().primarySwitchInProgress) | EXPECT_EQ(f.completion.results.size(),2u) | EXPECT_NE(f.completion.results.back(),0)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.BindingChangeAndUnknownEffectsPreserveIsolation`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3371) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Binding Change And Unknown Effects Preserve Isolation。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep → AssignmentService::AcceptLateRadioEvidence
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(conflict.output.roles.empty()) | ASSERT_EQ(conflict.completion.results.size(),2u) | EXPECT_EQ(conflict.completion.results.size(),2u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C0ReentrantPrimaryNotificationCannotAdmitConflictingRequest`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3526) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C0 Reentrant Primary Notification Cannot Admit Conflicting Request。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{-1,0})) | EXPECT_EQ(f.output.roles,(std::vector<std::string>{"primary","data"}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1BackgroundRetryUsesControlledAsyncScheduler`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3945) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Background Retry Uses Controlled Async Scheduler。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_EQ(f.output.phases.size(),12u) | EXPECT_EQ(f.completion.results.size(),1u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1BindingChangeRestoresPrewrittenPrimaryParameters`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3558) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Binding Change Restores Prewritten Primary Parameters。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_FALSE(f.service.ReadLegacyAssignment().primarySwitchInProgress) | EXPECT_TRUE(f.output.roles.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1BindingRevocationAfterSlotPrewriteRestoresOriginalKeysWithoutCheck`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3827) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Binding Revocation After Slot Prewrite Restores Original Keys Without Check。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.output.roles.empty()) | EXPECT_FALSE(fixture.service->ReadC0Receipt()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1BuffersSynchronousUpdateErrorAndNotifySeparately`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1591) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Buffers Synchronous Update Error And Notify Separately。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(4 + member, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1CheckFailureRestoresAndExhaustsFiveRetries`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4388) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Check Failure Restores And Exhausts Five Retries。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.output.phases.size(),12u) | EXPECT_FALSE(phase.second) | EXPECT_TRUE(f.output.roles.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1CompletedPrewriteErrorKeepsLegacyReturnSemantics`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1903) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Completed Prewrite Error Keeps Legacy Return Semantics。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(5, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_EQ(fixture.service->ReadLegacyAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1ConfirmedUnsentFirstCheckRestoresOriginalPrewrite`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3865) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Confirmed Unsent First Check Restores Original Prewrite。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.service->ReadLegacyAssignment().lastPrimary, SlotId {0}) | EXPECT_EQ(fixture.output.phases, (std::vector<std::pair<std::string, bool>> {{"start", false}, {"done", false}})) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1DataReportUsesTheAlreadyAdmittedPublication`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1828) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Data Report Uses The Already Admitted Publication。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(5, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_FALSE(fixture.topology.FindBinding({1})) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1DestroyedOwnerRejectsQueuedRetryWithoutUaf`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4212) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Destroyed Owner Rejects Queued Retry Without Uaf。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.requests.size(),4u) | EXPECT_EQ(f.completion.results.size(),1u) | EXPECT_EQ(f.scheduler.Audit().rejected,1u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1FailedSnapshotReadNeverActsLikeConfirmedEmptyOldValue`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3753) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Failed Snapshot Read Never Acts Like Confirmed Empty Old Value。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.parameters.writes.empty()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{-1}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1FinalStoreFollowsOriginalPublicationOrder`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1736) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Final Store Follows Original Publication Order。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.service->ReadLegacyAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(fixture.service->ReadLegacyAssignment().lastData, SlotId {1}) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1FinalUnknownDataRetainsOriginalStoreResponsibility`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1777) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Final Unknown Data Retains Original Store Responsibility。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：PrimaryHostLifecycle::StopAcceptingAndDrain → AssignmentService::ReconcileC0Parameter
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.output.roles, (std::vector<std::string> {"primary"})) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1InlineRepliesFinishWithoutAccessingRetiredRound`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1417) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Inline Replies Finish Without Accessing Retired Round。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(phases, (std::vector<uint32_t>{1, 1, 2, 2, 4, 4})) | EXPECT_EQ(f.completion.results, (std::vector<int32_t>{0})) | EXPECT_EQ(f.radio.ReadResourceState(f.key), ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1KnownUnappliedRestoreDoesNotProjectOldSlotOrRetry`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3721) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Known Unapplied Restore Does Not Project Old Slot Or Retry。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(fixture.service->ReadC0Receipt()) | EXPECT_EQ(fixture.service->ReadLegacyAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1LateUpdateErrorDoesNotRewriteSentComplete`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1637) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Late Update Error Does Not Rewrite Sent Complete。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(fixture.ResultAt(2, EffectKnowledge::ConfirmedNotApplied, kLegacyLocalPointerNull)) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1MissingNativeCapabilityDoesNotPrepareParameters`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1505) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Missing Native Capability Does Not Prepare Parameters。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.parameters.writes.empty()) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {-1}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1RecoveryOfFirstRestoreKeyContinuesOriginalIccidBeforeReleasing`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3647) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Recovery Of First Restore Key Continues Original Iccid Before Releasing。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::ReconcileC0Parameter
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(fixture.service->ReadC0Receipt()) | EXPECT_EQ(fixture.service->ReadLegacyAssignment().lastPrimary, SlotId {0}) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1RetainedUpdateAckCannotReplaceMissingMemberRecovery`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1697) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Retained Update Ack Cannot Replace Missing Member Recovery。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptPrimarySwitchTimeout
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(3, EffectKnowledge::ConfirmedApplied, 0, true, true, true, true)) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1RetryDueAndStopRaceDrainsCallbackBeforeResultDecision`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4182) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Retry Due And Stop Race Drains Callback Before Result Decision。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_EQ(f.service->HasPendingDeviceEffects(),activeRound) | EXPECT_TRUE(f.service->StopAcceptingAndCancelScheduledRetries() == drained)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1RetryFreezesFreshNativeRoutesOnlyForNewAttempt`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4032) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Retry Freezes Fresh Native Routes Only For New Attempt。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(9, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1RetrySchedulerRejectsDuplicateAndBindingChange`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4001) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Retry Scheduler Rejects Duplicate And Binding Change。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results.size(),1u) | EXPECT_FALSE(f.service->HasPendingDeviceEffects()) | EXPECT_FALSE(f.scheduler.RedeliverLastOnOwner(f.service))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1RetrySchedulerStopCancelsAndOldEpochCannotRun`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4143) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Retry Scheduler Stop Cancels And Old Epoch Cannot Run。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results.size(),1u) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull,-1}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1RevokedBindingCannotAcceptSuccessfulCompleteAsBusinessSuccess`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1864) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Revoked Binding Cannot Accept Successful Complete As Business Success。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.output.roles.empty()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull})) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1SchedulingTheOriginalRetryDoesNotHoldAssignmentCommitLock`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4086) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Scheduling The Original Retry Does Not Hold Assignment Commit Lock。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(2, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_TRUE(completion.get()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1SharedWriteQualificationBlocksC0InDifferentDomainUntilRelease`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3485) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Shared Write Qualification Blocks C0 In Different Domain Until Release。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{-1})) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{-1,0})) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{-1,0,0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1SnapshotDoesNotHoldAssignmentLockAndRechecksBinding`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3898) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Snapshot Does Not Hold Assignment Lock And Rechecks Binding。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.parameters.writes.empty()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{-1}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1StopAndQueuedRadioCallbacksRemainOwnerSerialized`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4310) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Stop And Queued Radio Callbacks Remain Owner Serialized。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(service->StopAcceptingAndCancelScheduledRetries()) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0})) | EXPECT_FALSE(f.service->HasPendingDeviceEffects())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1StopDuringActiveRoundCancelsRetryAfterConfirmedComplete`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4278) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Stop During Active Round Cancels Retry After Confirmed Complete。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.service->HasPendingDeviceEffects()) | EXPECT_TRUE(f.service->StopAcceptingAndCancelScheduledRetries()) | EXPECT_EQ(f.radio.requests.size(),4u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1StopReportsDrainFailureUntilActiveDeviceResultEnds`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4243) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Stop Reports Drain Failure Until Active Device Result Ends。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.service->StopAcceptingAndCancelScheduledRetries()) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0})) | EXPECT_FALSE(f.scheduler.PostOwner([&] { ADD_FAILURE(); }))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1StopWithCheckInFlightDoesNotAuthorizeAnotherPhase`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2079) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Stop With Check In Flight Does Not Authorize Another Phase。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(member, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_TRUE(fixture.output.roles.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1ThreePhaseSuccessRejectsStaleSession`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3426) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Three Phase Success Rejects Stale Session。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0})) | EXPECT_EQ(f.output.roles,(std::vector<std::string>{"primary","data"})) | EXPECT_EQ(f.output.phases,(std::vector<std::pair<std::string,bool>>{{"start",false},{"done",false}}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1UncertainPrewriteRetainsOriginalPrefixAndRestoresItAfterProof`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3780) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Uncertain Prewrite Retains Original Prefix And Restores It After Proof。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::ReconcileC0Parameter
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_FALSE(fixture.service->ReadC0Receipt()) | EXPECT_EQ(fixture.service->ReadLegacyAssignment().lastPrimary, SlotId {0})
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1UncertainRollbackRetainsOriginalKeyAfterComplete`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3596) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Uncertain Rollback Retains Original Key After Complete。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::ReconcileC0Parameter
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.output.phases, (std::vector<std::pair<std::string, bool>> {{"start", false}, {"done", false}})) | EXPECT_FALSE(fixture.service->ReadC0Receipt()) | EXPECT_TRUE(fixture.output.roles.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1UnknownDoesNotScheduleRetry`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4355) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Unknown Does Not Schedule Retry。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep → AssignmentService::AcceptLateRadioEvidence
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_EQ(f.completion.results.size(),1u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.C1UpdateErrorAckAndNotifyHaveIndependentResponsibilities`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1532) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / C1 Update Error Ack And Notify Have Independent Responsibilities。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.output.roles.empty()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ConflictingNativeMemberRoutesRejectBeforeStoreAndSubmit`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1934) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Conflicting Native Member Routes Reject Before Store And Submit。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.parameters.writes.empty()) | EXPECT_EQ(fixture.completion.results, std::vector<int32_t> {-1}) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.DeviceSuccessDoesNotRetireUncertainPrimaryParameter`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2597) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Device Success Does Not Retire Uncertain Primary Parameter。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::ReconcileC0Parameter
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull})) | EXPECT_FALSE(fixture.service->ReadC0Receipt()) | EXPECT_FALSE(fixture.service->ReadLegacyAssignment().lastPrimary)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.HostLifecycleCancelsQueuedRetryAndOldEpochCannotRun`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1013) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Cancels Queued Retry And Old Epoch Cannot Run。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.scheduler.PostOwner([&] { ADD_FAILURE(); })) | EXPECT_FALSE(f.service->AcceptScheduledC1Retry({request,1,1})) | EXPECT_EQ(f.platform.requests.size(),4u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleCloseIntentRejectsStartBeforeOwnerSeal`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L817) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Close Intent Rejects Start Before Owner Seal。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain ⇢ 后续输入/回执：AssignmentService::StartPrimarySwitch → ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{-1})) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{-1,0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleConcurrentStopCannotDrainBeforeSeals`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L884) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Concurrent Stop Cannot Drain Before Seals。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.scheduler.WaitStopEntered()) | ASSERT_TRUE(f.scheduler.WaitOwnerIdle())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleConcurrentStopHasOneCleaner`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L914) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Concurrent Stop Has One Cleaner。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.service->IsStoppingPrimaryRequests()) | ASSERT_TRUE(f.scheduler.WaitOwnerIdle()) | EXPECT_TRUE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleDoesNotStopUnrelatedSharedRilConsumer`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1078) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Does Not Stop Unrelated Shared Ril Consumer。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.platform.unrelatedRilRequests,1u) | EXPECT_EQ(request.epoch,RuntimeEpoch({6,2})) | EXPECT_EQ(f.platform.requests.size(),1u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleHandoffUnknownKeepsDeviceResponsibility`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1267) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Handoff Unknown Keeps Device Responsibility。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Quarantined) | EXPECT_TRUE(f.radio.ReadResourceState(f.key))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleOldAndNewInstancesRemainIsolated`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1112) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Old And New Instances Remain Isolated。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(oldHost.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_TRUE(newHost.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_EQ(newHost.completion.results,(std::vector<int32_t>{0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleOldHandleRejectedAndAcceptedRequestCompletes`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L778) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Old Handle Rejected And Accepted Request Completes。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain ⇢ 后续输入/回执：AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{-1,0})) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleOwnerDispatchFailureIsNotDeviceDrain`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L948) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Owner Dispatch Failure Is Not Device Drain。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_TRUE(f.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecyclePostedSealOutlivesCoordinator`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L855) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Posted Seal Outlives Coordinator。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.scheduler.WaitOwnerIdle()) | EXPECT_TRUE(f.service->IsStoppingPrimaryRequests())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleQuarantinedResultIsNotDrained`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1300) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Quarantined Result Is Not Drained。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0,false,false,false)) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Quarantined)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleStopAndExternalResultRaceCompletesOnce`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1182) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Stop And External Result Race Completes Once。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep → AssignmentService::AcceptPrimarySwitchTimeout
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(service->AcceptPrimarySwitchTimeout(result.step.request,0)) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleStopAndLateEvidencePreserveOriginalCompletion`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1225) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Stop And Late Evidence Preserve Original Completion。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep → AssignmentService::AcceptLateRadioEvidence
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_EQ(f.completion.results,(std::vector<int32_t>{83886087})) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{83886087}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleStopDuringC1CheckPreservesMemberResponsibility`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1149) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Stop During C1 Check Preserves Member Responsibility。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_TRUE(f.ResultAt(1,EffectKnowledge::ConfirmedApplied,0))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleStopOnEmptyHostIsIdempotent`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L984) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Stop On Empty Host Is Idempotent。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.scheduler.WaitOwnerIdle()) | EXPECT_TRUE(lifecycle.IsStopped()) | EXPECT_TRUE(f.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.HostLifecycleStopRequestedFromOwnerCallbackDoesNotJoinSelf`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1045) · [`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Host Lifecycle Stop Requested From Owner Callback Does Not Join Self。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　PrimaryHostLifecycle::StopAcceptingAndDrain
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.scheduler.PostRadioOwnerTask([&] { result.set_value(lifecycle.StopAcceptingAndDrain()); })) | EXPECT_TRUE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`PrimaryHostLifecycle::StopAcceptingAndDrain`](../../infrastructure/assembly/primary_host_lifecycle.cpp#L17)

### `TargetPrimaryB.PlatformHandoffDoesNotHoldAssignmentCommitLock`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2262) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Platform Handoff Does Not Hold Assignment Commit Lock。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(readyWhileBlocked, std::future_status::ready) | EXPECT_TRUE(inspect.get())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.RadioProtocolsUseNativeMembersInsteadOfEndpointCount`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1456) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Radio Protocols Use Native Members Instead Of Endpoint Count。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.completion.results, std::vector<int32_t> {0}) | EXPECT_EQ(fixture.radio.SubmittedCommands(), 6u) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.RejectsWrongAssociationAndDoesNotAdvanceNewRequest`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L4446) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Rejects Wrong Association And Does Not Advance New Request。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptRadioStep
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_EQ(f.completion.results.size(),1u) | EXPECT_EQ(f.completion.results.back(),0)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.RemovedBindingDeniesSendEvenWhenNativeRoutesStayCurrent`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2002) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Removed Binding Denies Send Even When Native Routes Stay Current。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.radio.ReadResourceState(fixture.key), ResourceState::Available) | EXPECT_TRUE(fixture.output.roles.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierBEndsBeforeResultIsDelivered`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2683) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier B Ends Before Result Is Delivered。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available) | EXPECT_FALSE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_EQ(f.radio.RejectedStaleResults(),1u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierBTimeoutQuarantinesUntilRealRecovery`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2802) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier B Timeout Quarantines Until Real Recovery。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptPrimarySwitchTimeout
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Quarantined) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierC1AutomaticallyRetriesOnlyAfterEachPhaseEnded`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3126) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier C1 Automatically Retries Only After Each Phase Ended。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_EQ(f.output.phases.size(),12u) | EXPECT_TRUE(f.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierC1UpdateNotifyCannotCompleteWithoutReuseEvidence`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3175) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier C1 Update Notify Cannot Complete Without Reuse Evidence。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.ResultAt(2,EffectKnowledge::ConfirmedApplied,0,true,true,true,true)) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available) | EXPECT_EQ(f.completion.results.size(),1u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierCheckingBlocksSendUntilInitialRecovery`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L736) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier Checking Blocks Send Until Initial Recovery。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(radio.ReadResourceState(key),ResourceState::Checking) | EXPECT_EQ(radio.ReadResourceState(key),ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetPrimaryB.ResourceBarrierConfirmedNotSentReturnsAvailable`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2507) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier Confirmed Not Sent Returns Available。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull})) | EXPECT_TRUE(f.ResultAt(0, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_EQ(f.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull, 0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierDoesNotScheduleRetryBeforeCompleteMembersEnd`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3214) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier Does Not Schedule Retry Before Complete Members End。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.ResultAt(2,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_TRUE(f.ResultAt(3,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierIsNotAcquiredForC0`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2482) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier Is Not Acquired For C0。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierLateBResultRecoversOnlyWithCurrentStateProof`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2920) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier Late B Result Recovers Only With Current State Proof。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptPrimarySwitchTimeout
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{kLegacyLocalPointerNull})) | EXPECT_FALSE(f.service->ReadLegacyAssignment().lastPrimary.has_value())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierRejectsDuplicateMemberSubmission`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2776) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier Rejects Duplicate Member Submission。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.SwitchPrimaryRadio(duplicate, kOnlyRadioQualification), RadioSubmitDisposition::HandoffUnknown) | EXPECT_EQ(f.platform.requests.size(),2u) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::InFlight)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetPrimaryB.ResourceBarrierRejectsWrongBindingWithoutReleasingLease`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2716) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier Rejects Wrong Binding Without Releasing Lease。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceBarrierStopSeparatesOwnerAndDeviceDrain`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3272) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Barrier Stop Separates Owner And Device Drain。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_TRUE(f.radio.DeviceResourcesDrained()) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceC1ConcurrentMemberCallbacksStayOwnerSerialized`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3088) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource C1 Concurrent Member Callbacks Stay Owner Serialized。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.scheduler.WaitOwnerIdle()) | EXPECT_EQ(f.platform.requests.size(),4u) | EXPECT_TRUE(f.radio.ReadResourceState(f.key)==ResourceState::InFlight)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceCallbackAfterOwnerDestructionCannotAccessDanglingSink`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3244) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Callback After Owner Destruction Cannot Access Dangling Sink。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.ResultAt(0,EffectKnowledge::ConfirmedApplied,0)) | EXPECT_EQ(f.completion.results.size(),0u) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceHandoffAcceptedRequiresExpectedSerial`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1331) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Handoff Accepted Requires Expected Serial。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.SwitchPrimaryRadio(request, kOnlyRadioQualification), RadioSubmitDisposition::HandoffUnknown) | EXPECT_EQ(f.platform.requests.size(),1u) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Quarantined)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetPrimaryB.ResourceRejectsOldSerialOnCurrentTransportToken`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2747) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Rejects Old Serial On Current Transport Token。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.radio.AcceptDeviceResult({sent.first,response,true,true})) | EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::InFlight) | EXPECT_EQ(f.radio.RejectedStaleResults(),2u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceRequiresDispatcherBeforeProductSubmit`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3062) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Requires Dispatcher Before Product Submit。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.platform.requests.size(),0u)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceRetainsOwnerDeliveryWhenDispatchIsStopped`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L3030) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Retains Owner Delivery When Dispatch Is Stopped。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available) | EXPECT_TRUE(f.service->ReadLegacyAssignment().primarySwitchInProgress) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceStopSealsUnsubmittedMembersAndRetainsOriginalTransmission`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2436) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Stop Seals Unsubmitted Members And Retains Original Transmission。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(fixture.radio.DeviceResourcesDrained()) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.radio.ReadResourceState(fixture.key), ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetPrimaryB.ResourceSubmitConfirmedNotSentRejectsContradictoryCallback`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2348) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Submit Confirmed Not Sent Rejects Contradictory Callback。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Quarantined) | EXPECT_TRUE(f.completion.results.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceSubmitDuplicatesDeduplicateAndConflictsQuarantine`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2305) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Submit Duplicates Deduplicate And Conflicts Quarantine。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(duplicate.radio.ReadResourceState(duplicate.key),ResourceState::Available) | EXPECT_EQ(conflict.radio.ReadResourceState(conflict.key),ResourceState::Quarantined) | EXPECT_TRUE(conflict.completion.results.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceSubmitMemberCannotDuplicateOrReleaseAnotherInSubmit`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2377) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Submit Member Cannot Duplicate Or Release Another In Submit。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(rivalCalls, 0u) | EXPECT_EQ(f.radio.ReadResourceState(f.key), ResourceState::Quarantined) | EXPECT_EQ(f.radio.ReadResourceState(f.key), ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetPrimaryB.ResourceSubmitResponseBeforeReturnIsBufferedUntilHandoffClassified`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1387) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Submit Response Before Return Is Buffered Until Handoff Classified。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.radio.ReadResourceState(f.key),ResourceState::Available) | EXPECT_EQ(f.completion.results,(std::vector<int32_t>{0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceSubmitUnknownQuarantinesInsteadOfConfirmedCancel`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1357) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Submit Unknown Quarantines Instead Of Confirmed Cancel。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptPrimarySwitchTimeout
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.completion.results.empty()) | EXPECT_EQ(f.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull})) | EXPECT_EQ(f.radio.ReadResourceState(f.key), ResourceState::Quarantined)
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceTimeoutDuringSubmitReleasesOnlyAfterConfirmedNotSent`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2833) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Timeout During Submit Releases Only After Confirmed Not Sent。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptPrimarySwitchTimeout → ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.radio.ReadResourceState(fixture.key), ResourceState::Available) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.ResourceTimeoutDuringSubmitRetainsAcceptedOrUnknownHandoff`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2880) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Resource Timeout During Submit Retains Accepted Or Unknown Handoff。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptPrimarySwitchTimeout
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(0, EffectKnowledge::ConfirmedNotApplied, kLegacyLocalPointerNull, false, true, true, true)) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.RevocationAfterPermissionKeepsFirstMemberAndDeniesRemainingMembers`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2041) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Revocation After Permission Keeps First Member And Denies Remaining Members。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.ResultAt(0, EffectKnowledge::ConfirmedApplied, 0, false, true, true, true)) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_TRUE(fixture.output.roles.empty())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.RouteRevocationStopsUnsentMemberAndKeepsOriginalRound`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L1961) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Route Revocation Stops Unsent Member And Keeps Original Round。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(fixture.completion.results.empty()) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained()) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.StopDuringTopologyQualificationDeniesFinalPermission`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2111) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Stop During Topology Qualification Denies Final Permission。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　RecordingRadioExecutionPort → RadioExecutionPort 或 FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.parameters.writes.size(), c1 ? 0u : 1u) | EXPECT_EQ(fixture.radio.SubmittedCommands(), 0u) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.SuccessfulDeviceEndAfterBindingRemovalCannotReportBusinessSuccess`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2644) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Successful Device End After Binding Removal Cannot Report Business Success。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(fixture.service->ReadLegacyAssignment().lastPrimary) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull})) | EXPECT_TRUE(fixture.radio.DeviceResourcesDrained())
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.TimeoutSealsPermissionBeforeBlockingInPlatformEnd`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2182) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Timeout Seals Permission Before Blocking In Platform End。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::AcceptPrimarySwitchTimeout
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {-1, kLegacyLocalPointerNull})) | EXPECT_TRUE(fixture.ResultAt(0, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {-1, kLegacyLocalPointerNull, 0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetPrimaryB.UncertainPreferenceRetainsOriginalStoreReceiptWithoutRadioCommand`

[测试源码](../cases/target/role_assignment/primary/b_async_primary_test.cpp#L2540) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　Primary B/C1 协议及设备资源 / Uncertain Preference Retains Original Store Receipt Without Radio Command。受控 Radio 能力、请求代次和同一请求的回执/时序
- 生产路径　AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：AssignmentService::ReconcileC0Parameter
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRetryScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull, -1})) | EXPECT_TRUE(fixture.ResultAt(0, EffectKnowledge::ConfirmedApplied, 0)) | EXPECT_EQ(fixture.completion.results, (std::vector<int32_t> {kLegacyLocalPointerNull, -1, 0}))
- 边界　完整 SimModule、真实 Radio/RIL、系统参数和设备时间
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetRadioReceipt.EarlyDeliveryCannotOverwriteOriginalSubmitResult`

[测试源码](../cases/target/device/radio_receipt_test.cpp#L376) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Radio 回执及 Owner 交付 / Early Delivery Cannot Overwrite Original Submit Result。受控 Submit 回执和 Owner 队列
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
- 断言　EXPECT_TRUE(runtime.AcceptDeviceResult(Reply(1))) | EXPECT_EQ(runtime.SubmittedCommands(), 1u) | EXPECT_EQ(runtime.ReadResourceState(key), ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL 和宿主调度
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetRadioReceipt.FinishedDeliveryDuringOwnerAuditInvalidatesTheOriginalObservation`

[测试源码](../cases/target/device/radio_receipt_test.cpp#L217) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Radio 回执及 Owner 交付 / Finished Delivery During Owner Audit Invalidates The Original Observation。受控 Submit 回执和 Owner 队列
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
- 断言　EXPECT_TRUE(runtime.AcceptDeviceResult(Reply(1))) | EXPECT_EQ(runtime.ReadCloseReceipt().ownerActivity, observed)
- 边界　完整 SimModule、真实 Radio/RIL 和宿主调度
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetRadioReceipt.FlushCannotRepostWhileOriginalPostIsStillInFlight`

[测试源码](../cases/target/device/radio_receipt_test.cpp#L313) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Radio 回执及 Owner 交付 / Flush Cannot Repost While Original Post Is Still In Flight。受控 Submit 回执和 Owner 队列
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
- 断言　EXPECT_EQ(sink->deliveries, std::vector<uint64_t> {1}) | EXPECT_TRUE(runtime.OwnerCallbacksDrained()) | EXPECT_TRUE(runtime.StopAcceptingAndObserveDrained())
- 边界　完整 SimModule、真实 Radio/RIL 和宿主调度
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetRadioReceipt.NewDeliveryDuringOwnerAuditPreventsDrainAndRepost`

[测试源码](../cases/target/device/radio_receipt_test.cpp#L153) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Radio 回执及 Owner 交付 / New Delivery During Owner Audit Prevents Drain And Repost。受控 Submit 回执和 Owner 队列
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
- 断言　EXPECT_TRUE(sink->deliveries.empty()) | EXPECT_TRUE(runtime.OwnerCallbacksDrained()) | EXPECT_EQ(sink->deliveries, std::vector<uint64_t> {1})
- 边界　完整 SimModule、真实 Radio/RIL 和宿主调度
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetRadioReceipt.OwnerAuditLetsAnotherThreadReadTheOriginalResource`

[测试源码](../cases/target/device/radio_receipt_test.cpp#L104) · [`ResourceRadioRuntime::OwnerCallbacksDrained`](../../device/resource/resource_radio_runtime.cpp#L85) · component_integration · sim_test_target_host

- 业务与输入　Radio 回执及 Owner 交付 / Owner Audit Lets Another Thread Read The Original Resource。受控 Submit 回执和 Owner 队列
- 生产路径　ResourceRadioRuntime::OwnerCallbacksDrained
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
- 断言　EXPECT_TRUE(drained) | EXPECT_TRUE(readBeforeReturning) | EXPECT_EQ(caller.get(), ResourceState::Available)
- 边界　完整 SimModule、真实 Radio/RIL 和宿主调度
- 断点　[`ResourceRadioRuntime::OwnerCallbacksDrained`](../../device/resource/resource_radio_runtime.cpp#L85)

### `TargetRadioReceipt.RefusedPostDoesNotRemoveAnotherRequestsReceipt`

[测试源码](../cases/target/device/radio_receipt_test.cpp#L260) · [`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199) · component_integration · sim_test_target_host

- 业务与输入　Radio 回执及 Owner 交付 / Refused Post Does Not Remove Another Requests Receipt。受控 Submit 回执和 Owner 队列
- 生产路径　ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
- 替身　FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
- 断言　EXPECT_TRUE(acceptedSecond) | EXPECT_TRUE(runtime.FlushOwnerDeliveries()) | EXPECT_EQ(sink->deliveries, (std::vector<uint64_t> {2, 1}))
- 边界　完整 SimModule、真实 Radio/RIL 和宿主调度
- 断点　[`ResourceRadioRuntime::SwitchPrimaryRadio`](../../device/resource/resource_radio_runtime.cpp#L199)

### `TargetRealSimCount.ThirdSlotVisibilityFollowsCaller`

[测试源码](../cases/target/compatibility/real_sim_count_test.cpp#L37) · [`RealSimCountQuery::ReadForCaller`](../../infrastructure/compatibility/api/real_sim_count_query.cpp#L24) · component_integration · sim_test_target_host

- 业务与输入　第三槽可见性投影 / Third Slot Visibility Follows Caller。分别传入有无第三槽可见性的调用者和不同原始槽数
- 生产路径　RealSimCountQuery::ReadForCaller
- 替身　RecordingRealSimCountHostPort → RealSimCountHostPort
- 断言　读取次数逐次加一，参数化约定验证第三槽对普通调用者的裁剪及特权调用者的完整槽数
- 边界　调用者鉴权来源、Core/EXT 原始槽数、产品入口
- 断点　[`RealSimCountQuery::ReadForCaller`](../../infrastructure/compatibility/api/real_sim_count_query.cpp#L24)

### `TargetTopologyIntegration.BindingAbaAndAccountViewLifetimeProtectC0`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L1142) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / Binding Aba And Account View Lifetime Protect C0。受控账户行/ICCID 观察和回执
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.topology.ReadAccount({1}, AccountReadView::Historical)->activeProjection) | EXPECT_GT(rebound.bindingRevision, same.bindingRevision) | EXPECT_NE(f.topology.ReadPrimaryTarget(SlotId {1})->binding.bindingRevision, same.bindingRevision)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetTopologyIntegration.BindingChangeDuringAssignmentReadRejectsOldRequest`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L1191) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / Binding Change During Assignment Read Rejects Old Request。受控账户行/ICCID 观察和回执
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_EQ(f.completion.results.size(), 1u) | EXPECT_NE(f.completion.results[0], 0)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetTopologyIntegration.C0RejectsUnboundInactiveChangedAndStaleIdentity`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L1101) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / C0 Rejects Unbound Inactive Changed And Stale Identity。受控账户行/ICCID 观察和回执
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_GT(replacement.bindingRevision, inactive.bindingRevision) | EXPECT_EQ(f.parameters.writes.size(), 0u) | EXPECT_EQ(f.completion.results.back(), 0)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetTopologyIntegration.C0UsesRealRegistryBindingIndexAndTopologyService`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L1063) · [`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / C0 Uses Real Registry Binding Index And Topology Service。受控账户行/ICCID 观察和回执
- 生产路径　AssignmentService::StartPrimarySwitch
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(facts->binding.subscription == target.subscription) | EXPECT_EQ(facts->binding.bindingRevision, target.bindingRevision) | EXPECT_EQ(f.completion.results, (std::vector<int32_t> {0}))
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`AssignmentService::StartPrimarySwitch`](../../role_assignment/assignment_service.cpp#L305)

### `TargetTopologyIntegration.T1ConcurrentInvalidationRejectsBlockedProviderReturn`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L460) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Concurrent Invalidation Rejects Blocked Provider Return。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(accepted.bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1ConfirmedNotAppliedDoesNotCreateBinding`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L520) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Confirmed Not Applied Does Not Create Binding。首次 USIM 观察，Store 报告 ConfirmedNotApplied
- 生产路径　TopologyService::DiscoverAccount → DiscoveryObservationLedger::BeginStore → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery（Store 原回执为 ConfirmedNotApplied）
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　写请求一次，返回 bindingAccepted=false，目标槽没有 Binding；未直接读取 Account 或 Store 行
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) → [`TopologyService::ContinueDiscovery`](../../account/topology_service.cpp#L233)

### `TargetTopologyIntegration.T1DuplicateObservationDoesNotRepeatStore`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L405) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Duplicate Observation Does Not Repeat Store。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(duplicate.bindingAccepted) | EXPECT_EQ(f.accountStore.matches,1u) | EXPECT_EQ(f.accountStore.writes,1u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1KnownAccountAlreadyBoundCannotShadowMove`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L377) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Known Account Already Bound Cannot Shadow Move。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.topology.FindBinding({0}).has_value()) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1KnownIccidReusesIdentityWithoutNewInsertSemantics`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L351) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Known Iccid Reuses Identity Without New Insert Semantics。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(acceptance.bindingAccepted) | EXPECT_EQ(f.topology.FindBinding({1})->subscription.legacySimId,7) | EXPECT_EQ(f.accountStore.writes,1u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1MatchFailureBeforeWriteDoesNotReserveProviderEffect`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L599) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Match Failure Before Write Does Not Reserve Provider Effect。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(result.bindingAccepted) | EXPECT_EQ(f.accountStore.matches,1u) | EXPECT_EQ(f.accountStore.writes,0u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1NewDiscoveryExecutesOneProviderWriteAndAcceptsTARoles`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L282) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 New Discovery Executes One Provider Write And Accepts TA Roles。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(binding.has_value()) | EXPECT_EQ(binding->subscription.legacySimId,41) | ASSERT_TRUE(f.topology.ReadAccount({41},AccountReadView::Current).has_value())
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1ObservationInvalidatedDuringWriteKeepsEffectWithoutBinding`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L431) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Observation Invalidated During Write Keeps Effect Without Binding。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(acceptance.bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1OldEpochCannotEnterNewTopology`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L1039) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Old Epoch Cannot Enter New Topology。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.topology.DiscoverAccount(old).bindingAccepted) | EXPECT_EQ(f.accountStore.matches,0u) | EXPECT_EQ(f.accountStore.writes,0u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1PendingDiscoveryPreventsReloadedRoleReplacement`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L544) · [`TopologyService::PrepareAccountReload`](../../account/topology_service.cpp#L501) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Pending Discovery Prevents Reloaded Role Replacement。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::PrepareAccountReload ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(acceptance.bindingAccepted) | EXPECT_TRUE(f.topology.FindBinding({1})) | EXPECT_TRUE(f.topology.ReadAccount({41}, AccountReadView::Current))
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::PrepareAccountReload`](../../account/topology_service.cpp#L501)

### `TargetTopologyIntegration.T1ProviderIdentityMismatchForKnownIccidIsRejected`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L574) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Provider Identity Mismatch For Known Iccid Is Rejected。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1ProviderIoDoesNotHoldTLockAcrossAReadWrite`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L319) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Provider Io Does Not Hold T Lock Across A Read Write。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：AssignmentService::StartPrimarySwitch
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(zero.has_value()) | ASSERT_EQ(primary.wait_for(std::chrono::seconds(3)),std::future_status::ready) | EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1ProviderReconnectRequiresFreshObservationNotCachedRetry`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L712) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Provider Reconnect Requires Fresh Observation Not Cached Retry。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.topology.ReconcileDiscovery(*f.accountStore.lastMatchCall)) | EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1SameSlotNewCardDoesNotInheritOldCompletedWrite`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L745) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Same Slot New Card Does Not Inherit Old Completed Write。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_EQ(f.topology.FindBinding({1})->subscription.legacySimId, 42) | EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current)) | EXPECT_TRUE(f.topology.ReadAccount({41},AccountReadView::Historical))
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T1UnknownStoreEffectIsNotRetriedByDuplicateObservation`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L494) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T1 Unknown Store Effect Is Not Retried By Duplicate Observation。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.topology.DiscoverAccount(observation).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value())
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T2AcceptedRoleReservationSurvivesLaterUnrelatedRoleMutation`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L625) · [`AccountRoleProtocol::Prepare`](../../role_assignment/account_role_protocol.h#L28) · component_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Accepted Role Reservation Survives Later Unrelated Role Mutation。受控账户行/ICCID 观察和回执
- 生产路径　AccountRoleProtocol::Prepare ⇢ 后续输入/回执：AccountRoleProtocol::NoteLocalRoleMutation
- 替身　无
- 断言　ASSERT_TRUE(roles.AcceptDiscovered(*planned,{41})) | EXPECT_TRUE(roles.StillOwns(*planned)) | EXPECT_TRUE(roles.Finalize(*planned,{true,EffectKnowledge::ConfirmedApplied,true}))
- 边界　独立生产组件规则；完整 SimModule 与真实宿主调用
- 断点　[`AccountRoleProtocol::Prepare`](../../role_assignment/account_role_protocol.h#L28)

### `TargetTopologyIntegration.T2C1InFlightDoesNotBlockUnrelatedDiscoveryReservation`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L813) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 C1 In Flight Does Not Block Unrelated Discovery Reservation。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：AssignmentService::StartPrimarySwitch
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted) | EXPECT_TRUE(f.topology.FindBinding({0}).has_value()) | EXPECT_TRUE(f.topology.FindBinding({1}).has_value())
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T2FailedViewDoesNotClearOtherOrSameView`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L916) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Failed View Does Not Clear Other Or Same View。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.topology.ReadAccount({41},AccountReadView::Current).has_value()) | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->identityRevision, original->identityRevision) | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Historical)->displayName,u"history")
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T2OlderReloadCannotOverwriteFieldUpdatedAfterAttempt`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L949) · [`TopologyService::PrepareAccountReload`](../../account/topology_service.cpp#L501) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Older Reload Cannot Overwrite Field Updated After Attempt。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::PrepareAccountReload ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.AcceptActivationProjection({41},AccountReadView::Current, before->fields.active,false),AccountAcceptance::Accepted) | EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current)->activeProjection)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::PrepareAccountReload`](../../account/topology_service.cpp#L501)

### `TargetTopologyIntegration.T2OutOfOrderAttemptsUseLatestOnly`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L979) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Out Of Order Attempts Use Latest Only。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->displayName,u"latest")
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T2RecoveryDoesNotReleaseRoleForMissingProviderRow`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L681) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Recovery Does Not Release Role For Missing Provider Row。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.accountStore.lastPlan) | EXPECT_TRUE(f.topology.FindBinding({1})) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T2ReloadCurrentAndHistoricalAcceptIndependentAttempts`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L881) · [`TopologyService::PrepareAccountReload`](../../account/topology_service.cpp#L501) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Reload Current And Historical Accept Independent Attempts。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::PrepareAccountReload ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->displayName,u"loaded") | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Historical)->displayName,u"loaded")
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::PrepareAccountReload`](../../account/topology_service.cpp#L501)

### `TargetTopologyIntegration.T2ReloadDoesNotRemovePostAttemptNewAccount`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L1009) · [`TopologyService::PrepareAccountReload`](../../account/topology_service.cpp#L501) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Reload Does Not Remove Post Attempt New Account。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::PrepareAccountReload ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(0,2,"second-card")).bindingAccepted) | EXPECT_TRUE(f.topology.ReadAccount({42},AccountReadView::Current).has_value())
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::PrepareAccountReload`](../../account/topology_service.cpp#L501)

### `TargetTopologyIntegration.T2SameIccidDifferentSlotIsRejectedBeforeProviderWrite`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L779) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Same Iccid Different Slot Is Rejected Before Provider Write。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(0,2,kRaw1)).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u) | EXPECT_TRUE(first.get().bindingAccepted)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T2StaleAppliedCanReconcileWithoutRestoringOldBinding`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L651) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Stale Applied Can Reconcile Without Restoring Old Binding。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current)) | EXPECT_TRUE(f.topology.ReadAccount({41},AccountReadView::Historical)) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)

### `TargetTopologyIntegration.T2UnrelatedDiscoveryDoesNotSharePendingRoleReservation`

[测试源码](../cases/target/account/discovery/topology_service_test.cpp#L842) · [`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101) · service_integration · sim_test_target_host

- 业务与输入　账户发现、绑定与角色投影 / T2 Unrelated Discovery Does Not Share Pending Role Reservation。受控账户行/ICCID 观察和回执
- 生产路径　TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
- 替身　FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
- 断言　EXPECT_TRUE(second.bindingAccepted) | EXPECT_TRUE(first.get().bindingAccepted)
- 边界　完整 SimModule、真实 Provider 和 Radio
- 断点　[`TopologyService::DiscoverAccount`](../../account/topology_service.cpp#L101)
