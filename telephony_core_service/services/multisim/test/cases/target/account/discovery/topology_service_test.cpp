// SPDX-License-Identifier: Apache-2.0
#include "topology_test_ports.h"

#include <chrono>
#include <future>
#include <tuple>

#include "card/runtime/card_observation_runtime.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr SubscriptionId kAdjacentSubscription {49};
constexpr SubscriptionId kOriginalSubscription {77};
constexpr SubscriptionId kReplacementSubscription {101};
constexpr SlotId kSubjectSlot {1};
constexpr SlotId kAdjacentSlot {0};
constexpr auto kReplacementIccid = "8900000000000000002";

auto BindingFields(const std::optional<BindingRef> &binding)
{
    using Fields = std::tuple<int32_t, int32_t, uint64_t>;
    return binding ? std::optional<Fields> {{binding->subscription.legacySimId, binding->slot.legacySlotId,
                         binding->bindingRevision}} : std::nullopt;
}

auto SessionFields(const std::optional<SessionRef> &session)
{
    using Fields = std::tuple<RuntimeEpoch, int32_t, std::string, uint64_t>;
    return session ? std::optional<Fields> {{session->epoch, session->application.slot.legacySlotId,
                         session->application.applicationKey, session->sessionGeneration}} : std::nullopt;
}

auto AccountFields(const std::optional<AccountView> &account)
{
    using Fields = std::tuple<int32_t, AccountReadView, std::u16string, std::u16string, bool, uint64_t,
        std::array<uint64_t, 6>, std::optional<int32_t>>;
    if (!account) { return std::optional<Fields> {}; }
    const auto &fields = account->fields;
    return std::optional<Fields> {{account->subscription.legacySimId, account->view, account->displayName,
        account->displayNumber, account->activeProjection, account->identityRevision,
        {fields.name, fields.number, fields.active, fields.label, fields.imsPreference, fields.position},
        account->legacyLabel}};
}

struct CardObservationTestFixture {
    TopologyDiscoveryTestFixture graph;
    SessionRegistry sessions {{5, 9}};
    CardObservationRuntime card {graph.catalog, sessions, graph.topology, {5, 9}};

    CardObservationTestFixture()
    {
        EXPECT_TRUE(graph.topology.AcceptSlotAssembly(kAdjacentSlot, true));
        graph.accountStore.persistRows = true;
        graph.accountStore.rows.emplace(kRaw0,
            AccountStorageRow {kAdjacentSubscription, kRaw0, kAdjacentSlot, u"adjacent", u"10", true, 1, 0});
        graph.accountStore.rows.emplace(kRaw1,
            AccountStorageRow {kOriginalSubscription, kRaw1, kSubjectSlot, u"original", u"20", true, 2, 1});
        graph.accountStore.rows.emplace(kReplacementIccid,
            AccountStorageRow {kReplacementSubscription, kReplacementIccid, std::nullopt, u"replacement",
                u"30", true, 3, 0});
        graph.accountStore.produceStore = [](const AccountDiscoveryWritePlan &plan) {
            EXPECT_TRUE(plan.existingSubscription);
            return plan.existingSubscription ? Stored(*plan.existingSubscription) : AccountDiscoveryStoreResult {
                -1, std::nullopt, false, true, EffectKnowledge::Rejected};
        };
    }

    auto ReadSlot(const SessionRef &session)
    {
        const auto &application = session.application;
        return std::make_tuple(BindingFields(graph.topology.FindBinding(application.slot)),
            SessionFields(graph.topology.ReadNumberSession(application.slot)),
            SessionFields(card.ReadCurrentApplication(application)), card.ReadLockState(session));
    }

    auto ReadAccounts()
    {
        return std::make_tuple(
            AccountFields(graph.topology.ReadAccount(kOriginalSubscription)),
            AccountFields(graph.topology.ReadAccount(kOriginalSubscription, AccountReadView::Historical)),
            AccountFields(graph.topology.ReadAccount(kReplacementSubscription)),
            AccountFields(graph.topology.ReadAccount(kReplacementSubscription, AccountReadView::Historical)),
            AccountFields(graph.topology.ReadAccount(kAdjacentSubscription)),
            AccountFields(graph.topology.ReadAccount(kAdjacentSubscription, AccountReadView::Historical)));
    }

    auto ReadProvider()
    {
        using RowFields = std::tuple<int32_t, std::string, int32_t, std::u16string, std::u16string, bool,
            std::optional<int32_t>, std::optional<int32_t>, uint8_t>;
        std::vector<RowFields> rows;
        for (const auto &[key, row] : graph.accountStore.rows) {
            EXPECT_EQ(key, row.iccid);
            rows.emplace_back(row.subscription.legacySimId, row.iccid,
                row.legacyPosition ? row.legacyPosition->legacySlotId : -1, row.name, row.number, row.active,
                row.legacyLabel, row.imsPreference, row.validReloadFields);
        }
        return std::make_tuple(graph.accountStore.matches, graph.accountStore.writes, graph.accountStore.inserts,
            graph.accountStore.otherWrites.load(), rows);
    }

    auto ReadSnapshot(const SessionRef &subject, const SessionRef &adjacent)
    {
        return std::make_tuple(ReadSlot(subject), ReadSlot(adjacent), ReadAccounts(), ReadProvider());
    }
};
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T02.PreservesCharacterizedBehavior
// business: 可信观察与卡应用失效 / Preserves Characterized Behavior
// preconditions: 手工装配 CardObservationRuntime、SessionRegistry 和 Topology
// level: component_integration
// entry_type: direct_component
// production_entry: CardObservationRuntime::ObserveVerifiedCard
// production_source: card/runtime/card_observation_runtime.cpp
// call_chain: CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount ⇢ 后续输入/回执：CardObservationRuntime::InvalidateVerifiedCard
// test_doubles: FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(f.graph.accountStore.writes, 3u) | EXPECT_EQ(f.graph.accountStore.otherWrites.load(), 0u) | EXPECT_EQ(f.graph.accountStore.inserts, 0u)
// breakpoints: card/runtime/card_observation_runtime.cpp#CardObservationRuntime::ObserveVerifiedCard
// coverage_boundary: Factory/SimModule、真实卡观察来源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T02, PreservesCharacterizedBehavior)
{
    for (const bool sameIccid : {true, false}) {
        SCOPED_TRACE(sameIccid ? "same identity" : "different identity");
        CardObservationTestFixture f;
        const auto adjacent = f.card.ObserveVerifiedCard({kAdjacentSlot, "USIM"}, 1, kRaw0);
        ASSERT_TRUE(adjacent);
        const auto adjacentBinding = f.graph.topology.FindBinding(kAdjacentSlot);
        ASSERT_TRUE(adjacentBinding);
        ASSERT_EQ(adjacentBinding->subscription, kAdjacentSubscription);
        ASSERT_EQ(adjacentBinding->slot, kAdjacentSlot);
        ASSERT_TRUE(f.card.ObservePinLocked(*adjacent));
        ASSERT_EQ(f.card.AcceptPinUnlock(*adjacent), std::optional<bool> {true});
        const auto g1 = f.card.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 1, kRaw1);
        ASSERT_TRUE(g1);
        const auto initial = f.graph.topology.FindBinding(kSubjectSlot);
        ASSERT_TRUE(initial);
        ASSERT_EQ(initial->subscription, kOriginalSubscription);
        ASSERT_EQ(f.graph.topology.ReadNumberSession(kSubjectSlot), g1);
        ASSERT_TRUE(f.graph.accountStore.lastPlan);
        const auto original = f.graph.accountStore.lastPlan->observation;

        const auto *newIccid = sameIccid ? kRaw1 : kReplacementIccid;
        const auto expected = sameIccid ? kOriginalSubscription : kReplacementSubscription;
        const auto g2 = f.card.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 2, newIccid);
        ASSERT_TRUE(g2);
        ASSERT_TRUE(f.card.ObservePinLocked(*g2));
        const auto admitted = f.graph.topology.FindBinding(kSubjectSlot);
        ASSERT_TRUE(admitted);
        EXPECT_EQ(admitted->subscription, expected);
        EXPECT_EQ(admitted->bindingRevision, initial->bindingRevision + 2);
        EXPECT_EQ(f.graph.topology.ReadNumberSession(kSubjectSlot), g2);
        EXPECT_EQ(f.graph.topology.ReadNumberSession(kAdjacentSlot), adjacent);
        EXPECT_EQ(f.card.ReadLockState(*g2), CardLockState::Locked);
        EXPECT_EQ(f.card.ReadLockState(*adjacent), CardLockState::NotReady);

        const auto before = f.ReadSnapshot(*g2, *adjacent);
        for (const auto id : {expected, kAdjacentSubscription}) {
            ASSERT_TRUE(f.graph.topology.ReadAccount(id, AccountReadView::Current));
            ASSERT_TRUE(f.graph.topology.ReadAccount(id, AccountReadView::Historical));
        }
        EXPECT_FALSE(f.card.InvalidateVerifiedCard(*g1));
        f.graph.topology.AcceptCardSessionInvalidation({original.session, original.observationSequence});
        EXPECT_EQ(f.ReadSnapshot(*g2, *adjacent), before);
        // A larger sequence also cannot authorize a different session to revoke g2.
        const auto higher = f.graph.accountStore.lastPlan->observation.observationSequence + 1;
        f.graph.topology.AcceptCardSessionInvalidation({original.session, higher});
        const auto after = f.ReadSnapshot(*g2, *adjacent);
        EXPECT_EQ(after, before);
        EXPECT_EQ(f.graph.topology.MatchesObservedIdentity(*g2, newIccid), std::optional<bool> {true});
        EXPECT_FALSE(f.graph.topology.MatchesObservedIdentity(*g1, kRaw1));
        EXPECT_FALSE(f.card.ReadLockState(*g1));
        EXPECT_EQ(f.graph.accountStore.writes, 3u);
        EXPECT_EQ(f.graph.accountStore.otherWrites.load(), 0u);
        EXPECT_EQ(f.graph.accountStore.inserts, 0u);
        RecordProperty(sameIccid ? "same_before" : "different_before", testing::PrintToString(before));
        RecordProperty(sameIccid ? "same_after" : "different_after", testing::PrintToString(after));
        RecordProperty(sameIccid ? "same_stale_sequence" : "different_stale_sequence",
            std::to_string(original.observationSequence) + "," + std::to_string(higher));
    }
}

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T02.TrustedCurrentInvalidationClearsOnlyItsBinding
// business: 可信观察与卡应用失效 / Trusted Current Invalidation Clears Only Its Binding
// preconditions: 手工装配 CardObservationRuntime、SessionRegistry 和 Topology
// level: component_integration
// entry_type: direct_component
// production_entry: CardObservationRuntime::ObserveVerifiedCard
// production_source: card/runtime/card_observation_runtime.cpp
// call_chain: CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount ⇢ 后续输入/回执：CardObservationRuntime::InvalidateVerifiedCard
// test_doubles: FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(f.graph.accountStore.writes, 4u) | EXPECT_EQ(f.graph.accountStore.otherWrites.load(), 0u) | EXPECT_EQ(f.graph.accountStore.inserts, 0u)
// breakpoints: card/runtime/card_observation_runtime.cpp#CardObservationRuntime::ObserveVerifiedCard
// coverage_boundary: Factory/SimModule、真实卡观察来源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T02, TrustedCurrentInvalidationClearsOnlyItsBinding)
{
    CardObservationTestFixture f;
    const auto adjacent = f.card.ObserveVerifiedCard({kAdjacentSlot, "USIM"}, 1, kRaw0);
    ASSERT_TRUE(adjacent);
    const auto adjacentBinding = f.graph.topology.FindBinding(kAdjacentSlot);
    ASSERT_TRUE(adjacentBinding);
    ASSERT_EQ(adjacentBinding->subscription, kAdjacentSubscription);
    ASSERT_EQ(adjacentBinding->slot, kAdjacentSlot);
    ASSERT_TRUE(f.card.ObservePinLocked(*adjacent));
    const auto g1 = f.card.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 1, kRaw1);
    ASSERT_TRUE(g1);
    const auto g2 = f.card.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 2, kRaw1);
    ASSERT_TRUE(g2);
    ASSERT_TRUE(f.card.ObservePinLocked(*g2));
    const auto admitted = f.graph.topology.FindBinding(kSubjectSlot);
    ASSERT_TRUE(admitted);
    ASSERT_EQ(f.graph.topology.ReadNumberSession(kSubjectSlot), g2);
    ASSERT_EQ(f.graph.topology.ReadNumberSession(kAdjacentSlot), adjacent);
    ASSERT_EQ(f.graph.accountStore.writes, 3u);
    ASSERT_TRUE(f.graph.topology.ReadAccount(kOriginalSubscription, AccountReadView::Historical));
    ASSERT_TRUE(f.graph.accountStore.lastPlan);
    const auto g2Sequence = f.graph.accountStore.lastPlan->observation.observationSequence;

    const auto before = f.ReadSnapshot(*g2, *adjacent);
    ASSERT_TRUE(f.card.InvalidateVerifiedCard(*g2));
    const auto absent = f.ReadSnapshot(*g2, *adjacent);
    EXPECT_FALSE(f.graph.topology.FindBinding(kSubjectSlot));
    EXPECT_FALSE(f.graph.topology.ReadNumberSession(kSubjectSlot));
    EXPECT_FALSE(f.card.ReadCurrentApplication(g2->application));
    EXPECT_FALSE(f.card.ReadLockState(*g2));
    EXPECT_EQ(f.graph.topology.MatchesObservedIdentity(*g2, kRaw1), std::optional<bool> {false});
    EXPECT_EQ(f.ReadSlot(*adjacent), std::get<1>(before));
    EXPECT_EQ(f.ReadAccounts(), std::get<2>(before));
    EXPECT_EQ(f.ReadProvider(), std::get<3>(before));

    EXPECT_FALSE(f.card.InvalidateVerifiedCard(*g2));
    EXPECT_FALSE(f.card.InvalidateVerifiedCard(*g1));
    // No card observation intervened between the g2 publication and its trusted invalidation.
    f.graph.topology.AcceptCardSessionInvalidation({*g2, g2Sequence + 1});
    f.graph.topology.AcceptCardSessionInvalidation({*g1, g2Sequence + 2});
    const auto replay = f.ReadSnapshot(*g2, *adjacent);
    EXPECT_EQ(replay, absent);

    const auto g3 = f.card.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 3, kRaw1);
    ASSERT_TRUE(g3);
    const auto rebound = f.graph.topology.FindBinding(kSubjectSlot);
    ASSERT_TRUE(rebound);
    EXPECT_EQ(rebound->subscription, kOriginalSubscription);
    EXPECT_EQ(rebound->slot, kSubjectSlot);
    EXPECT_EQ(rebound->bindingRevision, admitted->bindingRevision + 2);
    EXPECT_EQ(f.graph.topology.ReadNumberSession(kSubjectSlot), g3);
    EXPECT_EQ(f.card.ReadLockState(*g3), CardLockState::Unknown);
    EXPECT_EQ(f.ReadSlot(*adjacent), std::get<1>(before));
    const auto viewsAfterRebind = f.ReadAccounts();
    EXPECT_EQ(std::get<4>(viewsAfterRebind), std::get<4>(std::get<2>(before)));
    EXPECT_EQ(std::get<5>(viewsAfterRebind), std::get<5>(std::get<2>(before)));
    EXPECT_EQ(f.graph.accountStore.writes, 4u);
    EXPECT_EQ(f.graph.accountStore.otherWrites.load(), 0u);
    EXPECT_EQ(f.graph.accountStore.inserts, 0u);
    RecordProperty("before_g2_invalidation", testing::PrintToString(before));
    RecordProperty("g2_absent", testing::PrintToString(absent));
    RecordProperty("after_repeat_and_stale", testing::PrintToString(replay));
    RecordProperty("after_g3_rebind", testing::PrintToString(f.ReadSnapshot(*g3, *adjacent)));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1NewDiscoveryExecutesOneProviderWriteAndAcceptsTARoles
// business: 账户发现、绑定与角色投影 / T1 New Discovery Executes One Provider Write And Accepts TA Roles
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(binding.has_value()) | EXPECT_EQ(binding->subscription.legacySimId,41) | ASSERT_TRUE(f.topology.ReadAccount({41},AccountReadView::Current).has_value())
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1NewDiscoveryExecutesOneProviderWriteAndAcceptsTARoles)
{
    TopologyDiscoveryTestFixture f;
    auto observation=Discovery(1,1,kRaw1);
    observation.legacyLabel=2;
    observation.isEsim=true;
    const auto acceptance=f.topology.DiscoverAccount(observation);
    EXPECT_TRUE(acceptance.bindingAccepted);
    EXPECT_EQ(f.accountStore.matches,1u);
    EXPECT_EQ(f.accountStore.writes,1u);
    ASSERT_TRUE(f.accountStore.lastPlan.has_value());
    EXPECT_TRUE(f.accountStore.lastPlan->roleFields.includeInStorage);
    EXPECT_EQ(f.accountStore.lastPlan->accountFields.legacyLabel,std::optional<int32_t>{2});
    EXPECT_TRUE(f.accountStore.lastPlan->accountFields.isEsim);
    EXPECT_FALSE(f.accountStore.lastPlan->existingSubscription.has_value());
    const auto binding=f.topology.FindBinding({1});
    ASSERT_TRUE(binding.has_value());
    EXPECT_EQ(binding->subscription.legacySimId,41);
    ASSERT_TRUE(f.topology.ReadAccount({41},AccountReadView::Current).has_value());
    EXPECT_EQ(f.topology.ReadPrimaryTarget({1})->iccid,kRaw1);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ProviderIoDoesNotHoldTLockAcrossAReadWrite
// business: 账户发现、绑定与角色投影 / T1 Provider Io Does Not Hold T Lock Across A Read Write
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：AssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(zero.has_value()) | ASSERT_EQ(primary.wait_for(std::chrono::seconds(3)),std::future_status::ready) | EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ProviderIoDoesNotHoldTLockAcrossAReadWrite)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.topology.AcceptSlotAssembly({0},true));
    auto zero=f.topology.AcceptStoredDiscovery(Discovery(0,1,kRaw0),
        Account({2},kRaw0),Stored({2}));
    ASSERT_TRUE(zero.has_value());
    f.accountStore.beforeStoreReturn=[&](const AccountDiscoveryWritePlan &) {
        auto primary=std::async(std::launch::async,[&] {
            return f.service.StartPrimarySwitch(Command(*zero));
        });
        ASSERT_EQ(primary.wait_for(std::chrono::seconds(3)),std::future_status::ready);
        (void)primary.get(); // C1 may remain in device pending; readiness proves no T/A lock cycle.
    };
    EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1KnownIccidReusesIdentityWithoutNewInsertSemantics
// business: 账户发现、绑定与角色投影 / T1 Known Iccid Reuses Identity Without New Insert Semantics
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(acceptance.bindingAccepted) | EXPECT_EQ(f.topology.FindBinding({1})->subscription.legacySimId,7) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1KnownIccidReusesIdentityWithoutNewInsertSemantics)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.matched=AccountStorageRow{{7},kRaw1,SlotId{0},u"old",u"100",true,3,0};
    f.accountStore.stored={0,SubscriptionId{7},true,true,EffectKnowledge::ConfirmedApplied};
    const auto acceptance=f.topology.DiscoverAccount(Discovery(1,2,kRaw1));
    EXPECT_TRUE(acceptance.bindingAccepted);
    EXPECT_EQ(f.topology.FindBinding({1})->subscription.legacySimId,7);
    EXPECT_EQ(f.accountStore.writes,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1KnownAccountAlreadyBoundCannotShadowMove
// business: 账户发现、绑定与角色投影 / T1 Known Account Already Bound Cannot Shadow Move
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.FindBinding({0}).has_value()) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1KnownAccountAlreadyBoundCannotShadowMove)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.topology.AcceptSlotAssembly({0},true));
    f.accountStore.matched=AccountStorageRow{{7},kRaw1,SlotId{0},u"",u"",true,std::nullopt,0};
    f.accountStore.stored={0,SubscriptionId{7},true,true,EffectKnowledge::ConfirmedApplied};
    EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(0,1,kRaw1)).bindingAccepted);
    EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted);
    ASSERT_TRUE(f.topology.FindBinding({0}).has_value());
    EXPECT_FALSE(f.topology.FindBinding({1}).has_value());
    EXPECT_EQ(f.accountStore.writes,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1DuplicateObservationDoesNotRepeatStore
// business: 账户发现、绑定与角色投影 / T1 Duplicate Observation Does Not Repeat Store
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(duplicate.bindingAccepted) | EXPECT_EQ(f.accountStore.matches,1u) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1DuplicateObservationDoesNotRepeatStore)
{
    TopologyDiscoveryTestFixture f;
    const auto observation=Discovery(1,1,kRaw1);
    EXPECT_TRUE(f.topology.DiscoverAccount(observation).bindingAccepted);
    const auto duplicate=f.topology.DiscoverAccount(observation);
    EXPECT_FALSE(duplicate.bindingAccepted);
    EXPECT_EQ(f.accountStore.matches,1u);
    EXPECT_EQ(f.accountStore.writes,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ObservationInvalidatedDuringWriteKeepsEffectWithoutBinding
// business: 账户发现、绑定与角色投影 / T1 Observation Invalidated During Write Keeps Effect Without Binding
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(acceptance.bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ObservationInvalidatedDuringWriteKeepsEffectWithoutBinding)
{
    TopologyDiscoveryTestFixture f;
    const auto observation=Discovery(1,1,kRaw1);
    f.accountStore.beforeStoreReturn=[&](const AccountDiscoveryWritePlan &) {
        f.topology.AcceptCardSessionInvalidation({observation.session,observation.observationSequence+1});
    };
    const auto acceptance=f.topology.DiscoverAccount(observation);
    EXPECT_FALSE(acceptance.bindingAccepted);
    ASSERT_TRUE(acceptance.storedSubscription.has_value());
    EXPECT_FALSE(f.topology.FindBinding({1}).has_value());
    EXPECT_EQ(f.accountStore.writes,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ConcurrentInvalidationRejectsBlockedProviderReturn
// business: 账户发现、绑定与角色投影 / T1 Concurrent Invalidation Rejects Blocked Provider Return
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(accepted.bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ConcurrentInvalidationRejectsBlockedProviderReturn)
{
    TopologyDiscoveryTestFixture f;
    std::promise<void> entered,release;
    auto released=release.get_future().share();
    const auto observation=Discovery(1,1,kRaw1);
    f.accountStore.beforeStoreReturn=[&](const AccountDiscoveryWritePlan &) {
        entered.set_value(); released.wait();
    };
    auto discover=std::async(std::launch::async,[&] { return f.topology.DiscoverAccount(observation); });
    ASSERT_EQ(entered.get_future().wait_for(std::chrono::seconds(3)),std::future_status::ready);
    f.topology.AcceptCardSessionInvalidation({observation.session,observation.observationSequence+1});
    release.set_value();
    const auto accepted=discover.get();
    EXPECT_FALSE(accepted.bindingAccepted);
    EXPECT_FALSE(f.topology.FindBinding({1}).has_value());
    EXPECT_EQ(f.accountStore.writes,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1UnknownStoreEffectIsNotRetriedByDuplicateObservation
// business: 账户发现、绑定与角色投影 / T1 Unknown Store Effect Is Not Retried By Duplicate Observation
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.DiscoverAccount(observation).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value())
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1UnknownStoreEffectIsNotRetriedByDuplicateObservation)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.stored={-1,SubscriptionId{41},false,true,EffectKnowledge::Unknown};
    const auto observation=Discovery(1,1,kRaw1);
    EXPECT_FALSE(f.topology.DiscoverAccount(observation).bindingAccepted);
    EXPECT_FALSE(f.topology.DiscoverAccount(observation).bindingAccepted);
    EXPECT_EQ(f.accountStore.writes,1u);
    EXPECT_FALSE(f.topology.FindBinding({1}).has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ConfirmedNotAppliedDoesNotCreateBinding
// business: 账户发现、绑定与角色投影 / T1 Confirmed Not Applied Does Not Create Binding
// preconditions: 首次 USIM 观察，Store 报告 ConfirmedNotApplied
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → DiscoveryObservationLedger::BeginStore → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery（Store 原回执为 ConfirmedNotApplied）
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: 写请求一次，返回 bindingAccepted=false，目标槽没有 Binding；未直接读取 Account 或 Store 行
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount | account/topology_service.cpp#TopologyService::ContinueDiscovery
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ConfirmedNotAppliedDoesNotCreateBinding)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.stored={0,std::nullopt,false,true,EffectKnowledge::ConfirmedNotApplied};
    EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    EXPECT_FALSE(f.topology.FindBinding({1}).has_value());
    EXPECT_EQ(f.accountStore.writes,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1PendingDiscoveryPreventsReloadedRoleReplacement
// business: 账户发现、绑定与角色投影 / T1 Pending Discovery Prevents Reloaded Role Replacement
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::PrepareAccountReload
// production_source: account/topology_service.cpp
// call_chain: TopologyService::PrepareAccountReload ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(acceptance.bindingAccepted) | EXPECT_TRUE(f.topology.FindBinding({1})) | EXPECT_TRUE(f.topology.ReadAccount({41}, AccountReadView::Current))
// breakpoints: account/topology_service.cpp#TopologyService::PrepareAccountReload
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1PendingDiscoveryPreventsReloadedRoleReplacement)
{
    TopologyDiscoveryTestFixture f;
    ASSERT_TRUE(f.topology.AcceptSlotAssembly({1}, true));
    f.accountStore.beforeStoreReturn = [&](const AccountDiscoveryWritePlan &) {
        const auto reload = f.topology.PrepareAccountReload(AccountReadView::Current, 1);
        const auto result = f.topology.AcceptAccountReload(reload, {reload.storeRequest, 0, true, true, {}, {}});
        EXPECT_NE(result.roles, RoleReloadDisposition::Accepted);
    };
    const auto acceptance = f.topology.DiscoverAccount(Discovery(1, 1, kRaw1));
    EXPECT_TRUE(acceptance.bindingAccepted);
    EXPECT_TRUE(f.topology.FindBinding({1}));
    EXPECT_TRUE(f.topology.ReadAccount({41}, AccountReadView::Current));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ProviderIdentityMismatchForKnownIccidIsRejected
// business: 账户发现、绑定与角色投影 / T1 Provider Identity Mismatch For Known Iccid Is Rejected
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ProviderIdentityMismatchForKnownIccidIsRejected)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.matched=AccountStorageRow{{7},kRaw1,SlotId{0},u"",u"",true,std::nullopt,0};
    f.accountStore.stored={0,SubscriptionId{9},true,true,EffectKnowledge::ConfirmedApplied};
    EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    EXPECT_FALSE(f.topology.FindBinding({1}).has_value());
    EXPECT_EQ(f.accountStore.writes,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1MatchFailureBeforeWriteDoesNotReserveProviderEffect
// business: 账户发现、绑定与角色投影 / T1 Match Failure Before Write Does Not Reserve Provider Effect
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(result.bindingAccepted) | EXPECT_EQ(f.accountStore.matches,1u) | EXPECT_EQ(f.accountStore.writes,0u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1MatchFailureBeforeWriteDoesNotReserveProviderEffect)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.matchFinished=false;
    f.accountStore.matchResult=-1;
    const auto result=f.topology.DiscoverAccount(Discovery(1,1,kRaw1));
    EXPECT_FALSE(result.bindingAccepted);
    EXPECT_EQ(f.accountStore.matches,1u);
    EXPECT_EQ(f.accountStore.writes,0u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2AcceptedRoleReservationSurvivesLaterUnrelatedRoleMutation
// business: 账户发现、绑定与角色投影 / T2 Accepted Role Reservation Survives Later Unrelated Role Mutation
// preconditions: 受控账户行/ICCID 观察和回执
// level: component_integration
// entry_type: direct_component
// production_entry: AccountRoleProtocol::Prepare
// production_source: role_assignment/account_role_protocol.h
// call_chain: AccountRoleProtocol::Prepare ⇢ 后续输入/回执：AccountRoleProtocol::NoteLocalRoleMutation
// test_doubles: 无
// assertions: ASSERT_TRUE(roles.AcceptDiscovered(*planned,{41})) | EXPECT_TRUE(roles.StillOwns(*planned)) | EXPECT_TRUE(roles.Finalize(*planned,{true,EffectKnowledge::ConfirmedApplied,true}))
// breakpoints: role_assignment/account_role_protocol.h#AccountRoleProtocol::Prepare
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2AcceptedRoleReservationSurvivesLaterUnrelatedRoleMutation)
{
    AccountRoleProtocol roles;
    const auto planned=roles.Prepare({std::nullopt,{1},false});
    ASSERT_TRUE(planned.has_value());
    ASSERT_TRUE(roles.AcceptDiscovered(*planned,{41}));
    roles.NoteLocalRoleMutation();
    EXPECT_TRUE(roles.StillOwns(*planned));
    EXPECT_TRUE(roles.Finalize(*planned,{true,EffectKnowledge::ConfirmedApplied,true}));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2StaleAppliedCanReconcileWithoutRestoringOldBinding
// business: 账户发现、绑定与角色投影 / T2 Stale Applied Can Reconcile Without Restoring Old Binding
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current)) | EXPECT_TRUE(f.topology.ReadAccount({41},AccountReadView::Historical)) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2StaleAppliedCanReconcileWithoutRestoringOldBinding)
{
    TopologyDiscoveryTestFixture f;
    auto observation=Discovery(1,1,kRaw1);
    f.accountStore.beforeStoreReturn=[&](const AccountDiscoveryWritePlan &) {
        f.topology.AcceptCardSessionInvalidation({observation.session,observation.observationSequence+1});
    };
    EXPECT_FALSE(f.topology.DiscoverAccount(observation).bindingAccepted);
    EXPECT_FALSE(f.topology.ReconcileDiscovery(observation)); // Confirmed stale effect was already disposed.
    EXPECT_FALSE(f.topology.FindBinding({1}));
    EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current));
    EXPECT_TRUE(f.topology.ReadAccount({41},AccountReadView::Historical));
    EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2RecoveryDoesNotReleaseRoleForMissingProviderRow
// business: 账户发现、绑定与角色投影 / T2 Recovery Does Not Release Role For Missing Provider Row
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.accountStore.lastPlan) | EXPECT_TRUE(f.topology.FindBinding({1})) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2RecoveryDoesNotReleaseRoleForMissingProviderRow)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.stored={-1,SubscriptionId{41},false,true,EffectKnowledge::Unknown};
    const auto observation=Discovery(1,1,kRaw1);
    EXPECT_FALSE(f.topology.DiscoverAccount(observation).bindingAccepted);
    EXPECT_FALSE(f.topology.ReconcileDiscovery(observation));
    f.accountStore.matched=AccountStorageRow{{41},kRaw1,SlotId{1},u"",u"",true,std::nullopt,0};
    EXPECT_FALSE(f.topology.ReconcileDiscovery(observation)); // A matching row cannot attribute the original write.
    ASSERT_TRUE(f.accountStore.lastPlan);
    f.accountStore.ProveApplied(*f.accountStore.lastPlan, {41});
    EXPECT_TRUE(f.topology.ReconcileDiscovery(observation));
    EXPECT_TRUE(f.topology.FindBinding({1}));
    EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ProviderReconnectRequiresFreshObservationNotCachedRetry
// business: 账户发现、绑定与角色投影 / T1 Provider Reconnect Requires Fresh Observation Not Cached Retry
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.topology.ReconcileDiscovery(*f.accountStore.lastMatchCall)) | EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ProviderReconnectRequiresFreshObservationNotCachedRetry)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.matchFinished=false;
    f.accountStore.matchResult=-1;
    EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    EXPECT_EQ(f.accountStore.writes,0u);
    f.accountStore.matchFinished=true;
    f.accountStore.matchResult=0;
    EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    EXPECT_EQ(f.accountStore.writes,0u);
    ASSERT_TRUE(f.accountStore.lastMatchCall);
    f.accountStore.returnedMatch = f.accountStore.lastMatchCall;
    EXPECT_TRUE(f.topology.ReconcileDiscovery(*f.accountStore.lastMatchCall));
    EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted);
    EXPECT_EQ(f.accountStore.writes,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1SameSlotNewCardDoesNotInheritOldCompletedWrite
// business: 账户发现、绑定与角色投影 / T1 Same Slot New Card Does Not Inherit Old Completed Write
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(f.topology.FindBinding({1})->subscription.legacySimId, 42) | EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current)) | EXPECT_TRUE(f.topology.ReadAccount({41},AccountReadView::Historical))
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1SameSlotNewCardDoesNotInheritOldCompletedWrite)
{
    TopologyDiscoveryTestFixture f;
    const auto old=Discovery(1,1,"old-card");
    f.accountStore.beforeStoreReturn=[&](const AccountDiscoveryWritePlan &) {
        f.topology.AcceptCardSessionInvalidation({old.session,old.observationSequence+1});
    };
    EXPECT_FALSE(f.topology.DiscoverAccount(old).bindingAccepted);
    f.accountStore.beforeStoreReturn={};
    f.accountStore.stored={0,SubscriptionId{42},true,true,EffectKnowledge::ConfirmedApplied};
    auto replacement = Discovery(1,2,"new-card");
    replacement.observationSequence = old.observationSequence + 2; // After the old source's revocation.
    EXPECT_TRUE(f.topology.DiscoverAccount(replacement).bindingAccepted);
    ASSERT_TRUE(f.topology.FindBinding({1}));
    EXPECT_EQ(f.topology.FindBinding({1})->subscription.legacySimId, 42);
    EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current));
    EXPECT_TRUE(f.topology.ReadAccount({41},AccountReadView::Historical));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2SameIccidDifferentSlotIsRejectedBeforeProviderWrite
// business: 账户发现、绑定与角色投影 / T2 Same Iccid Different Slot Is Rejected Before Provider Write
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(0,2,kRaw1)).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u) | EXPECT_TRUE(first.get().bindingAccepted)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2SameIccidDifferentSlotIsRejectedBeforeProviderWrite)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.topology.AcceptSlotAssembly({0},true));
    std::promise<void> entered,release;
    auto released=release.get_future().share();
    f.accountStore.beforeStoreReturn=[&](const AccountDiscoveryWritePlan &plan) {
        if (plan.accountFields.legacyPosition.legacySlotId==1) {
            entered.set_value(); released.wait();
        }
    };
    auto first=std::async(std::launch::async,[&] { return f.topology.DiscoverAccount(Discovery(1,1,kRaw1)); });
    ASSERT_EQ(entered.get_future().wait_for(std::chrono::seconds(3)),std::future_status::ready);
    EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(0,2,kRaw1)).bindingAccepted);
    EXPECT_EQ(f.accountStore.writes,1u);
    release.set_value();
    EXPECT_TRUE(first.get().bindingAccepted);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2C1InFlightDoesNotBlockUnrelatedDiscoveryReservation
// business: 账户发现、绑定与角色投影 / T2 C1 In Flight Does Not Block Unrelated Discovery Reservation
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：AssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted) | EXPECT_TRUE(f.topology.FindBinding({0}).has_value()) | EXPECT_TRUE(f.topology.FindBinding({1}).has_value())
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2C1InFlightDoesNotBlockUnrelatedDiscoveryReservation)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.topology.AcceptSlotAssembly({0},true));
    const auto zero=f.topology.AcceptStoredDiscovery(Discovery(0,1,kRaw0),
        Account({2},kRaw0),Stored({2}));
    ASSERT_TRUE(zero.has_value());
    f.service.StartPrimarySwitch(Command(*zero));
    EXPECT_GT(f.radio.switches,0u);
    EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted);
    EXPECT_TRUE(f.topology.FindBinding({0}).has_value());
    EXPECT_TRUE(f.topology.FindBinding({1}).has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2UnrelatedDiscoveryDoesNotSharePendingRoleReservation
// business: 账户发现、绑定与角色投影 / T2 Unrelated Discovery Does Not Share Pending Role Reservation
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(second.bindingAccepted) | EXPECT_TRUE(first.get().bindingAccepted)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2UnrelatedDiscoveryDoesNotSharePendingRoleReservation)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.topology.AcceptSlotAssembly({0},true));
    std::promise<void> entered,release;
    auto released=release.get_future().share();
    f.accountStore.beforeStoreReturn=[&](const AccountDiscoveryWritePlan &plan) {
        if (plan.accountFields.legacyPosition.legacySlotId==1) {
            entered.set_value(); released.wait();
        }
    };
    auto first=std::async(std::launch::async,[&] { return f.topology.DiscoverAccount(Discovery(1,1,kRaw1)); });
    ASSERT_EQ(entered.get_future().wait_for(std::chrono::seconds(3)),std::future_status::ready);
    f.accountStore.produceStore=[](const AccountDiscoveryWritePlan &plan) {
        return AccountDiscoveryStoreResult{0,
            SubscriptionId{plan.accountFields.legacyPosition.legacySlotId==0 ? 42 : 41},
            true,true,EffectKnowledge::ConfirmedApplied};
    };
    auto second=f.topology.DiscoverAccount(Discovery(0,2,"other-card"));
    EXPECT_TRUE(second.bindingAccepted);
    release.set_value();
    EXPECT_TRUE(first.get().bindingAccepted);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2ReloadCurrentAndHistoricalAcceptIndependentAttempts
// business: 账户发现、绑定与角色投影 / T2 Reload Current And Historical Accept Independent Attempts
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::PrepareAccountReload
// production_source: account/topology_service.cpp
// call_chain: TopologyService::PrepareAccountReload ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->displayName,u"loaded") | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Historical)->displayName,u"loaded")
// breakpoints: account/topology_service.cpp#TopologyService::PrepareAccountReload
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2ReloadCurrentAndHistoricalAcceptIndependentAttempts)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.stored={0,SubscriptionId{41},true,true,EffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    const auto current=f.topology.PrepareAccountReload(AccountReadView::Current,91);
    const auto historical=f.topology.PrepareAccountReload(AccountReadView::Historical,92);
    const AccountStorageRow row {{41},kRaw1,SlotId{1},u"loaded",u"100",true,2,0};
    f.accountStore.load=[&](const AccountLoadRequest &r) {
        return AccountLoadResult{r,0,true,r.view==AccountReadView::Current,{row},
            {{ {41}, true,false,true,true }}};
    };
    const auto historicalLoad=f.accountStore.LoadAccounts(historical.storeRequest);
    const auto currentLoad=f.accountStore.LoadAccounts(current.storeRequest);
    f.topology.AcceptAccountReload(historical,historicalLoad);
    f.topology.AcceptAccountReload(current,currentLoad);
    EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->displayName,u"loaded");
    EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Historical)->displayName,u"loaded");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2FailedViewDoesNotClearOtherOrSameView
// business: 账户发现、绑定与角色投影 / T2 Failed View Does Not Clear Other Or Same View
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.ReadAccount({41},AccountReadView::Current).has_value()) | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->identityRevision, original->identityRevision) | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Historical)->displayName,u"history")
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2FailedViewDoesNotClearOtherOrSameView)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.stored={0,SubscriptionId{41},true,true,EffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    const auto original=f.topology.ReadAccount({41},AccountReadView::Current);
    const auto current=f.topology.PrepareAccountReload(AccountReadView::Current,1);
    f.topology.AcceptAccountReload(current,{current.storeRequest,-1,false,false,{}, {}});
    ASSERT_TRUE(f.topology.ReadAccount({41},AccountReadView::Current).has_value());
    EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->identityRevision,
        original->identityRevision);
    const auto historical=f.topology.PrepareAccountReload(AccountReadView::Historical,2);
    const AccountStorageRow row {{41},kRaw1,SlotId{1},u"history",u"200",true,2,0};
    f.topology.AcceptAccountReload(historical,{historical.storeRequest,0,true,true,{row},
        {{{41},false,false,false,false}}});
    EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Historical)->displayName,u"history");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2OlderReloadCannotOverwriteFieldUpdatedAfterAttempt
// business: 账户发现、绑定与角色投影 / T2 Older Reload Cannot Overwrite Field Updated After Attempt
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::PrepareAccountReload
// production_source: account/topology_service.cpp
// call_chain: TopologyService::PrepareAccountReload ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.AcceptActivationProjection({41},AccountReadView::Current, before->fields.active,false),AccountAcceptance::Accepted) | EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current)->activeProjection)
// breakpoints: account/topology_service.cpp#TopologyService::PrepareAccountReload
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2OlderReloadCannotOverwriteFieldUpdatedAfterAttempt)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.stored={0,SubscriptionId{41},true,true,EffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    auto before=f.topology.ReadAccount({41},AccountReadView::Current);
    const auto reload=f.topology.PrepareAccountReload(AccountReadView::Current,1);
    EXPECT_EQ(f.topology.AcceptActivationProjection({41},AccountReadView::Current,
        before->fields.active,false),AccountAcceptance::Accepted);
    const AccountStorageRow oldRow {{41},kRaw1,SlotId{1},u"name",u"old",true,2,0};
    f.topology.AcceptAccountReload(reload,{reload.storeRequest,0,true,true,{oldRow},
        {{{41},false,false,false,false}}});
    EXPECT_FALSE(f.topology.ReadAccount({41},AccountReadView::Current)->activeProjection);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2OutOfOrderAttemptsUseLatestOnly
// business: 账户发现、绑定与角色投影 / T2 Out Of Order Attempts Use Latest Only
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->displayName,u"latest")
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2OutOfOrderAttemptsUseLatestOnly)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.stored={0,SubscriptionId{41},true,true,EffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    auto first=f.topology.PrepareAccountReload(AccountReadView::Current,1);
    auto second=f.topology.PrepareAccountReload(AccountReadView::Current,2);
    const AccountStorageRow row {{41},kRaw1,SlotId{1},u"latest",u"1",true,2,0};
    f.topology.AcceptAccountReload(second,{second.storeRequest,0,true,true,{row},
        {{{41},false,false,false,false}}});
    f.topology.AcceptAccountReload(first,{first.storeRequest,0,true,true,{row},
        {{{41},false,false,false,false}}});
    EXPECT_EQ(f.topology.ReadAccount({41},AccountReadView::Current)->displayName,u"latest");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2ReloadDoesNotRemovePostAttemptNewAccount
// business: 账户发现、绑定与角色投影 / T2 Reload Does Not Remove Post Attempt New Account
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::PrepareAccountReload
// production_source: account/topology_service.cpp
// call_chain: TopologyService::PrepareAccountReload ⇢ 后续输入/回执：TopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(0,2,"second-card")).bindingAccepted) | EXPECT_TRUE(f.topology.ReadAccount({42},AccountReadView::Current).has_value())
// breakpoints: account/topology_service.cpp#TopologyService::PrepareAccountReload
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2ReloadDoesNotRemovePostAttemptNewAccount)
{
    TopologyDiscoveryTestFixture f;
    f.accountStore.stored={0,SubscriptionId{41},true,true,EffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted);
    const auto reload=f.topology.PrepareAccountReload(AccountReadView::Current,1);
    EXPECT_TRUE(f.topology.AcceptSlotAssembly({0},true));
    f.accountStore.stored={0,SubscriptionId{42},true,true,EffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(0,2,"second-card")).bindingAccepted);
    const AccountStorageRow oldOnly {{41},kRaw1,SlotId{1},u"old",u"",true,2,0};
    f.topology.AcceptAccountReload(reload,{reload.storeRequest,0,true,true,{oldOnly},
        {{{41},false,false,false,false}}});
    EXPECT_TRUE(f.topology.ReadAccount({42},AccountReadView::Current).has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1OldEpochCannotEnterNewTopology
// business: 账户发现、绑定与角色投影 / T1 Old Epoch Cannot Enter New Topology
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.DiscoverAccount(old).bindingAccepted) | EXPECT_EQ(f.accountStore.matches,0u) | EXPECT_EQ(f.accountStore.writes,0u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1OldEpochCannotEnterNewTopology)
{
    TopologyDiscoveryTestFixture f;
    CardDiscoveryObservation old {{RuntimeEpoch{4,9},CardApplicationTarget{{1},"USIM"},1},11,kRaw1};
    EXPECT_FALSE(f.topology.DiscoverAccount(old).bindingAccepted);
    EXPECT_EQ(f.accountStore.matches,0u);
    EXPECT_EQ(f.accountStore.writes,0u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.C0UsesRealRegistryBindingIndexAndTopologyService
// business: 账户发现、绑定与角色投影 / C0 Uses Real Registry Binding Index And Topology Service
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(facts->binding.subscription == target.subscription) | EXPECT_EQ(facts->binding.bindingRevision, target.bindingRevision) | EXPECT_EQ(f.completion.results, (std::vector<int32_t> {0}))
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, C0UsesRealRegistryBindingIndexAndTopologyService)
{
    PrimaryTopologyTestFixture f;
    const auto zero = f.seed(0, {2}, kRaw0);
    const auto target = f.seed(1, {1}, kRaw1);
    const auto facts = f.topology.ReadPrimaryTarget(SlotId {1});
    ASSERT_TRUE(facts.has_value());
    EXPECT_TRUE(facts->binding.subscription == target.subscription);
    EXPECT_EQ(facts->binding.bindingRevision, target.bindingRevision);
    EXPECT_EQ(facts->iccid, kRaw1);
    EXPECT_TRUE(facts->active);
    f.service.StartPrimarySwitch(Command(target));
    EXPECT_EQ(f.completion.results, (std::vector<int32_t> {0}));
    EXPECT_EQ(f.parameters.writes, (std::vector<std::pair<std::string, std::string>> {
        {kPreference, "true"}, {kPrimary, "1"}, {kIccid, kEncoded1}, {kData, "1"}}));
    EXPECT_EQ(f.output.events, (std::vector<std::string> {"primary", "data"}));
    EXPECT_EQ(f.radio.switches, 0u);
    EXPECT_TRUE(zero.subscription == SubscriptionId {2});
    RecordProperty("validation_level", "topology_integration");
    RecordProperty("binding_revision", std::to_string(target.bindingRevision));
    RecordProperty("target_business_path", "AccountRegistry/BindingIndex/TopologyService/AssignmentService/AssignmentStoreAdapter");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.C0RejectsUnboundInactiveChangedAndStaleIdentity
// business: 账户发现、绑定与角色投影 / C0 Rejects Unbound Inactive Changed And Stale Identity
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_GT(replacement.bindingRevision, inactive.bindingRevision) | EXPECT_EQ(f.parameters.writes.size(), 0u) | EXPECT_EQ(f.completion.results.back(), 0)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, C0RejectsUnboundInactiveChangedAndStaleIdentity)
{
    PrimaryTopologyTestFixture f;
    f.topology.AcceptSlotAssembly(SlotId {1}, true);
    const auto wrongSubscription = f.topology.AcceptStoredDiscovery(Discovery(1, 1, kRaw1),
        Account({1}, kRaw1), Stored({9}));
    EXPECT_FALSE(wrongSubscription.has_value());
    EXPECT_FALSE(f.topology.ReadPrimaryTarget(SlotId {1}).has_value());
    const auto inactive = f.seed(1, {1}, kRaw1, false);
    EXPECT_FALSE(f.topology.ReadPrimaryTarget(SlotId {1})->active);
    auto oldEpoch = Command(inactive);
    oldEpoch.parent = StepRef {{8, RuntimeEpoch {4, 8}, RequestOwner::Activation}, 0, 0};
    f.service.StartPrimarySwitch(oldEpoch);
    EXPECT_EQ(f.completion.results.size(), 1u);
    EXPECT_NE(f.completion.results[0], 0);

    f.topology.AcceptCardRemoval(inactive);
    EXPECT_FALSE(f.topology.ReadPrimaryTarget(SlotId {1}).has_value());
    const auto replacement = f.seed(1, {3}, "new-card", true);
    EXPECT_GT(replacement.bindingRevision, inactive.bindingRevision);
    f.service.StartPrimarySwitch(Command(inactive));
    EXPECT_EQ(f.parameters.writes.size(), 0u);
    f.service.StartPrimarySwitch(Command(replacement));
    EXPECT_EQ(f.completion.results.back(), 0);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.BindingAbaAndAccountViewLifetimeProtectC0
// business: 账户发现、绑定与角色投影 / Binding Aba And Account View Lifetime Protect C0
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.topology.ReadAccount({1}, AccountReadView::Historical)->activeProjection) | EXPECT_GT(rebound.bindingRevision, same.bindingRevision) | EXPECT_NE(f.topology.ReadPrimaryTarget(SlotId {1})->binding.bindingRevision, same.bindingRevision)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, BindingAbaAndAccountViewLifetimeProtectC0)
{
    PrimaryTopologyTestFixture f;
    auto first = f.seed(1, {1}, kRaw1);
    f.topology.AcceptCardRemoval(first);
    auto same = f.seed(1, {1}, kRaw1);
    EXPECT_GT(same.bindingRevision, first.bindingRevision);
    EXPECT_NE(f.topology.ReadPrimaryTarget(SlotId {1})->binding.bindingRevision, first.bindingRevision);
    f.service.StartPrimarySwitch(Command(first));
    EXPECT_NE(f.completion.results.back(), 0);
    EXPECT_TRUE(f.parameters.writes.empty());

    const auto current = f.topology.ReadAccount({1}, AccountReadView::Current);
    const auto historical = f.topology.ReadAccount({1}, AccountReadView::Historical);
    ASSERT_TRUE(current.has_value());
    ASSERT_TRUE(historical.has_value());
    EXPECT_EQ(f.topology.AcceptActivationProjection({1}, AccountReadView::Current,
        current->fields.active, false), AccountAcceptance::Accepted);
    EXPECT_TRUE(f.topology.ReadAccount({1}, AccountReadView::Historical)->activeProjection);
    EXPECT_FALSE(f.topology.ReadPrimaryTarget(SlotId {1})->active);
    f.completion.results.clear();
    f.service.StartPrimarySwitch(Command(same));
    EXPECT_NE(f.completion.results.back(), 0);

    f.topology.AcceptCardRemoval(same);
    EXPECT_FALSE(f.topology.ReadPrimaryTarget(SlotId {1}).has_value());
    const auto wrongIdentity = f.topology.AcceptStoredDiscovery(Discovery(1, ++f.discoveryGeneration, kRaw1),
        Account({9}, kRaw1), Stored({9}));
    EXPECT_FALSE(wrongIdentity.has_value());
    auto rebound = f.seed(1, {1}, kRaw1);
    EXPECT_GT(rebound.bindingRevision, same.bindingRevision);
    EXPECT_NE(f.topology.ReadPrimaryTarget(SlotId {1})->binding.bindingRevision, same.bindingRevision);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.BindingChangeDuringAssignmentReadRejectsOldRequest
// business: 账户发现、绑定与角色投影 / Binding Change During Assignment Read Rejects Old Request
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_EQ(f.completion.results.size(), 1u) | EXPECT_NE(f.completion.results[0], 0)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, BindingChangeDuringAssignmentReadRejectsOldRequest)
{
    PrimaryTopologyTestFixture f;
    const auto old = f.seed(1, {1}, kRaw1);
    f.radio.beforeRead = [&] {
        f.topology.AcceptCardRemoval(old);
        f.seed(1, {3}, "replacement-card");
    };
    f.service.StartPrimarySwitch(Command(old));
    ASSERT_EQ(f.completion.results.size(), 1u);
    EXPECT_NE(f.completion.results[0], 0);
    EXPECT_TRUE(f.parameters.values[kPrimary] == "0");
    EXPECT_TRUE(f.output.events.empty());
    EXPECT_EQ(f.radio.switches, 0u);
}
} // namespace OHOS::Telephony::MultiSim::Test
