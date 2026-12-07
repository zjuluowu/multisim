// SPDX-License-Identifier: Apache-2.0
#include "topology_test_ports.h"

#include <chrono>
#include <future>
#include <tuple>

#include "card/runtime/card_observation_runtime.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr SimSubscriptionId kAdjacentSubscription {49};
constexpr SimSubscriptionId kOriginalSubscription {77};
constexpr SimSubscriptionId kReplacementSubscription {101};
constexpr SimSlotId kSubjectSlot {1};
constexpr SimSlotId kAdjacentSlot {0};
constexpr auto kReplacementIccid = "8900000000000000002";

auto BindingFields(const std::optional<SimBindingRef> &binding)
{
    using Fields = std::tuple<int32_t, int32_t, uint64_t>;
    return binding ? std::optional<Fields> {{binding->simSubscription_.simLegacySimId_, binding->simSlot_.simLegacySlotId_,
                         binding->simBindingRevision_}} : std::nullopt;
}

auto SessionFields(const std::optional<SimSessionRef> &session)
{
    using Fields = std::tuple<SimRuntimeEpoch, int32_t, std::string, uint64_t>;
    return session ? std::optional<Fields> {{session->simEpoch_, session->simApplication_.simSlot_.simLegacySlotId_,
                         session->simApplication_.simApplicationKey_, session->simSessionGeneration_}} : std::nullopt;
}

auto AccountFields(const std::optional<SimAccountView> &account)
{
    using Fields = std::tuple<int32_t, SimAccountReadView, std::u16string, std::u16string, bool, uint64_t,
        std::array<uint64_t, 6>, std::optional<int32_t>>;
    if (!account) { return std::optional<Fields> {}; }
    const auto &fields = account->simFields_;
    return std::optional<Fields> {{account->simSubscription_.simLegacySimId_, account->simView_, account->simDisplayName_,
        account->simDisplayNumber_, account->simActiveProjection_, account->simIdentityRevision_,
        {fields.simName_, fields.simNumber_, fields.simActive_, fields.simLabel_, fields.simImsPreference_, fields.simPosition_},
        account->simLegacyLabel_}};
}

/**
 * @brief Assembles card observation, sessions, and topology for trusted-state tests.
 *
 * Only observation and role/output boundaries are recorded; account matching,
 * session generation, and binding behavior remain production-owned.
 */
struct CardObservationTestFixture {
    TopologyDiscoveryTestFixture simGraph_;
    SimSessionRegistry simSessions_ {{5, 9}};
    SimCardObservationRuntime simCard_ {simGraph_.simCatalog_, simSessions_, simGraph_.simTopology_, {5, 9}};

    CardObservationTestFixture()
    {
        EXPECT_TRUE(simGraph_.simTopology_.AcceptSlotAssembly(kAdjacentSlot, true));
        simGraph_.simAccountStore_.simPersistRows_ = true;
        simGraph_.simAccountStore_.simRows_.emplace(kRaw0,
            SimAccountStorageRow {kAdjacentSubscription, kRaw0, kAdjacentSlot, u"adjacent", u"10", true, 1, 0});
        simGraph_.simAccountStore_.simRows_.emplace(kRaw1,
            SimAccountStorageRow {kOriginalSubscription, kRaw1, kSubjectSlot, u"original", u"20", true, 2, 1});
        simGraph_.simAccountStore_.simRows_.emplace(kReplacementIccid,
            SimAccountStorageRow {kReplacementSubscription, kReplacementIccid, std::nullopt, u"replacement",
                u"30", true, 3, 0});
        simGraph_.simAccountStore_.simProduceStore_ = [](const SimAccountDiscoveryWritePlan &plan) {
            EXPECT_TRUE(plan.simExistingSubscription_);
            return plan.simExistingSubscription_ ? Stored(*plan.simExistingSubscription_) : SimAccountDiscoveryStoreResult {
                -1, std::nullopt, false, true, SimEffectKnowledge::Rejected};
        };
    }

    auto ReadSlot(const SimSessionRef &session)
    {
        const auto &application = session.simApplication_;
        return std::make_tuple(BindingFields(simGraph_.simTopology_.FindBinding(application.simSlot_)),
            SessionFields(simGraph_.simTopology_.ReadNumberSession(application.simSlot_)),
            SessionFields(simCard_.ReadCurrentApplication(application)), simCard_.ReadLockState(session));
    }

    auto ReadAccounts()
    {
        return std::make_tuple(
            AccountFields(simGraph_.simTopology_.ReadAccount(kOriginalSubscription)),
            AccountFields(simGraph_.simTopology_.ReadAccount(kOriginalSubscription, SimAccountReadView::Historical)),
            AccountFields(simGraph_.simTopology_.ReadAccount(kReplacementSubscription)),
            AccountFields(simGraph_.simTopology_.ReadAccount(kReplacementSubscription, SimAccountReadView::Historical)),
            AccountFields(simGraph_.simTopology_.ReadAccount(kAdjacentSubscription)),
            AccountFields(simGraph_.simTopology_.ReadAccount(kAdjacentSubscription, SimAccountReadView::Historical)));
    }

    auto ReadProvider()
    {
        using RowFields = std::tuple<int32_t, std::string, int32_t, std::u16string, std::u16string, bool,
            std::optional<int32_t>, std::optional<int32_t>, uint8_t>;
        std::vector<RowFields> rows;
        for (const auto &[key, row] : simGraph_.simAccountStore_.simRows_) {
            EXPECT_EQ(key, row.simIccid_);
            rows.emplace_back(row.simSubscription_.simLegacySimId_, row.simIccid_,
                row.simLegacyPosition_ ? row.simLegacyPosition_->simLegacySlotId_ : -1, row.simName_, row.simNumber_, row.simActive_,
                row.simLegacyLabel_, row.simImsPreference_, row.simValidReloadFields_);
        }
        return std::make_tuple(simGraph_.simAccountStore_.simMatches_, simGraph_.simAccountStore_.simWrites_, simGraph_.simAccountStore_.simInserts_,
            simGraph_.simAccountStore_.simOtherWrites_.load(), rows);
    }

    auto ReadSnapshot(const SimSessionRef &subject, const SimSessionRef &adjacent)
    {
        return std::make_tuple(ReadSlot(subject), ReadSlot(adjacent), ReadAccounts(), ReadProvider());
    }
};
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T02.PreservesCharacterizedBehavior
// business: 可信观察与卡应用失效 / Preserves Characterized Behavior
// preconditions: 手工装配 SimCardObservationRuntime、SimSessionRegistry 和 Topology
// level: component_integration
// entry_type: direct_component
// production_entry: SimCardObservationRuntime::ObserveVerifiedCard
// production_source: card/runtime/card_observation_runtime.cpp
// call_chain: SimCardObservationRuntime::ObserveVerifiedCard → SimSessionRegistry::PublishVerifiedSession → SimTopologyService::DiscoverAccount ⇢ 后续输入/回执：SimCardObservationRuntime::InvalidateVerifiedCard
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore
// assertions: EXPECT_EQ(f.graph.accountStore.writes, 3u) | EXPECT_EQ(f.graph.accountStore.otherWrites.load(), 0u) | EXPECT_EQ(f.graph.accountStore.inserts, 0u)
// breakpoints: card/runtime/card_observation_runtime.cpp#SimCardObservationRuntime::ObserveVerifiedCard
// coverage_boundary: Factory/SimModule、真实卡观察来源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T02, PreservesCharacterizedBehavior)
{
    for (const bool sameIccid : {true, false}) {
        SCOPED_TRACE(sameIccid ? "same identity" : "different identity");
        CardObservationTestFixture f;
        const auto adjacent = f.simCard_.ObserveVerifiedCard({kAdjacentSlot, "USIM"}, 1, kRaw0);
        ASSERT_TRUE(adjacent);
        const auto adjacentBinding = f.simGraph_.simTopology_.FindBinding(kAdjacentSlot);
        ASSERT_TRUE(adjacentBinding);
        ASSERT_EQ(adjacentBinding->simSubscription_, kAdjacentSubscription);
        ASSERT_EQ(adjacentBinding->simSlot_, kAdjacentSlot);
        ASSERT_TRUE(f.simCard_.ObservePinLocked(*adjacent));
        ASSERT_EQ(f.simCard_.AcceptPinUnlock(*adjacent), std::optional<bool> {true});
        const auto g1 = f.simCard_.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 1, kRaw1);
        ASSERT_TRUE(g1);
        const auto initial = f.simGraph_.simTopology_.FindBinding(kSubjectSlot);
        ASSERT_TRUE(initial);
        ASSERT_EQ(initial->simSubscription_, kOriginalSubscription);
        ASSERT_EQ(f.simGraph_.simTopology_.ReadNumberSession(kSubjectSlot), g1);
        ASSERT_TRUE(f.simGraph_.simAccountStore_.simLastPlan_);
        const auto original = f.simGraph_.simAccountStore_.simLastPlan_->simObservation_;

        const auto *newIccid = sameIccid ? kRaw1 : kReplacementIccid;
        const auto expected = sameIccid ? kOriginalSubscription : kReplacementSubscription;
        const auto g2 = f.simCard_.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 2, newIccid);
        ASSERT_TRUE(g2);
        ASSERT_TRUE(f.simCard_.ObservePinLocked(*g2));
        const auto admitted = f.simGraph_.simTopology_.FindBinding(kSubjectSlot);
        ASSERT_TRUE(admitted);
        EXPECT_EQ(admitted->simSubscription_, expected);
        EXPECT_EQ(admitted->simBindingRevision_, initial->simBindingRevision_ + 2);
        EXPECT_EQ(f.simGraph_.simTopology_.ReadNumberSession(kSubjectSlot), g2);
        EXPECT_EQ(f.simGraph_.simTopology_.ReadNumberSession(kAdjacentSlot), adjacent);
        EXPECT_EQ(f.simCard_.ReadLockState(*g2), SimCardLockState::Locked);
        EXPECT_EQ(f.simCard_.ReadLockState(*adjacent), SimCardLockState::NotReady);

        const auto before = f.ReadSnapshot(*g2, *adjacent);
        for (const auto id : {expected, kAdjacentSubscription}) {
            ASSERT_TRUE(f.simGraph_.simTopology_.ReadAccount(id, SimAccountReadView::Current));
            ASSERT_TRUE(f.simGraph_.simTopology_.ReadAccount(id, SimAccountReadView::Historical));
        }
        EXPECT_FALSE(f.simCard_.InvalidateVerifiedCard(*g1));
        f.simGraph_.simTopology_.AcceptCardSessionInvalidation({original.simSession_, original.simObservationSequence_});
        EXPECT_EQ(f.ReadSnapshot(*g2, *adjacent), before);
        // A larger sequence also cannot authorize a different session to revoke g2.
        const auto higher = f.simGraph_.simAccountStore_.simLastPlan_->simObservation_.simObservationSequence_ + 1;
        f.simGraph_.simTopology_.AcceptCardSessionInvalidation({original.simSession_, higher});
        const auto after = f.ReadSnapshot(*g2, *adjacent);
        EXPECT_EQ(after, before);
        EXPECT_EQ(f.simGraph_.simTopology_.MatchesObservedIdentity(*g2, newIccid), std::optional<bool> {true});
        EXPECT_FALSE(f.simGraph_.simTopology_.MatchesObservedIdentity(*g1, kRaw1));
        EXPECT_FALSE(f.simCard_.ReadLockState(*g1));
        EXPECT_EQ(f.simGraph_.simAccountStore_.simWrites_, 3u);
        EXPECT_EQ(f.simGraph_.simAccountStore_.simOtherWrites_.load(), 0u);
        EXPECT_EQ(f.simGraph_.simAccountStore_.simInserts_, 0u);
        RecordProperty(sameIccid ? "same_before" : "different_before", testing::PrintToString(before));
        RecordProperty(sameIccid ? "same_after" : "different_after", testing::PrintToString(after));
        RecordProperty(sameIccid ? "same_stale_sequence" : "different_stale_sequence",
            std::to_string(original.simObservationSequence_) + "," + std::to_string(higher));
    }
}

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T02.TrustedCurrentInvalidationClearsOnlyItsBinding
// business: 可信观察与卡应用失效 / Trusted Current Invalidation Clears Only Its Binding
// preconditions: 手工装配 SimCardObservationRuntime、SimSessionRegistry 和 Topology
// level: component_integration
// entry_type: direct_component
// production_entry: SimCardObservationRuntime::ObserveVerifiedCard
// production_source: card/runtime/card_observation_runtime.cpp
// call_chain: SimCardObservationRuntime::ObserveVerifiedCard → SimSessionRegistry::PublishVerifiedSession → SimTopologyService::DiscoverAccount ⇢ 后续输入/回执：SimCardObservationRuntime::InvalidateVerifiedCard
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore
// assertions: EXPECT_EQ(f.graph.accountStore.writes, 4u) | EXPECT_EQ(f.graph.accountStore.otherWrites.load(), 0u) | EXPECT_EQ(f.graph.accountStore.inserts, 0u)
// breakpoints: card/runtime/card_observation_runtime.cpp#SimCardObservationRuntime::ObserveVerifiedCard
// coverage_boundary: Factory/SimModule、真实卡观察来源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T02, TrustedCurrentInvalidationClearsOnlyItsBinding)
{
    CardObservationTestFixture f;
    const auto adjacent = f.simCard_.ObserveVerifiedCard({kAdjacentSlot, "USIM"}, 1, kRaw0);
    ASSERT_TRUE(adjacent);
    const auto adjacentBinding = f.simGraph_.simTopology_.FindBinding(kAdjacentSlot);
    ASSERT_TRUE(adjacentBinding);
    ASSERT_EQ(adjacentBinding->simSubscription_, kAdjacentSubscription);
    ASSERT_EQ(adjacentBinding->simSlot_, kAdjacentSlot);
    ASSERT_TRUE(f.simCard_.ObservePinLocked(*adjacent));
    const auto g1 = f.simCard_.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 1, kRaw1);
    ASSERT_TRUE(g1);
    const auto g2 = f.simCard_.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 2, kRaw1);
    ASSERT_TRUE(g2);
    ASSERT_TRUE(f.simCard_.ObservePinLocked(*g2));
    const auto admitted = f.simGraph_.simTopology_.FindBinding(kSubjectSlot);
    ASSERT_TRUE(admitted);
    ASSERT_EQ(f.simGraph_.simTopology_.ReadNumberSession(kSubjectSlot), g2);
    ASSERT_EQ(f.simGraph_.simTopology_.ReadNumberSession(kAdjacentSlot), adjacent);
    ASSERT_EQ(f.simGraph_.simAccountStore_.simWrites_, 3u);
    ASSERT_TRUE(f.simGraph_.simTopology_.ReadAccount(kOriginalSubscription, SimAccountReadView::Historical));
    ASSERT_TRUE(f.simGraph_.simAccountStore_.simLastPlan_);
    const auto g2Sequence = f.simGraph_.simAccountStore_.simLastPlan_->simObservation_.simObservationSequence_;

    const auto before = f.ReadSnapshot(*g2, *adjacent);
    ASSERT_TRUE(f.simCard_.InvalidateVerifiedCard(*g2));
    const auto absent = f.ReadSnapshot(*g2, *adjacent);
    EXPECT_FALSE(f.simGraph_.simTopology_.FindBinding(kSubjectSlot));
    EXPECT_FALSE(f.simGraph_.simTopology_.ReadNumberSession(kSubjectSlot));
    EXPECT_FALSE(f.simCard_.ReadCurrentApplication(g2->simApplication_));
    EXPECT_FALSE(f.simCard_.ReadLockState(*g2));
    EXPECT_EQ(f.simGraph_.simTopology_.MatchesObservedIdentity(*g2, kRaw1), std::optional<bool> {false});
    EXPECT_EQ(f.ReadSlot(*adjacent), std::get<1>(before));
    EXPECT_EQ(f.ReadAccounts(), std::get<2>(before));
    EXPECT_EQ(f.ReadProvider(), std::get<3>(before));

    EXPECT_FALSE(f.simCard_.InvalidateVerifiedCard(*g2));
    EXPECT_FALSE(f.simCard_.InvalidateVerifiedCard(*g1));
    // No card observation intervened between the g2 publication and its trusted invalidation.
    f.simGraph_.simTopology_.AcceptCardSessionInvalidation({*g2, g2Sequence + 1});
    f.simGraph_.simTopology_.AcceptCardSessionInvalidation({*g1, g2Sequence + 2});
    const auto replay = f.ReadSnapshot(*g2, *adjacent);
    EXPECT_EQ(replay, absent);

    const auto g3 = f.simCard_.ObserveVerifiedCard({kSubjectSlot, "USIM"}, 3, kRaw1);
    ASSERT_TRUE(g3);
    const auto rebound = f.simGraph_.simTopology_.FindBinding(kSubjectSlot);
    ASSERT_TRUE(rebound);
    EXPECT_EQ(rebound->simSubscription_, kOriginalSubscription);
    EXPECT_EQ(rebound->simSlot_, kSubjectSlot);
    EXPECT_EQ(rebound->simBindingRevision_, admitted->simBindingRevision_ + 2);
    EXPECT_EQ(f.simGraph_.simTopology_.ReadNumberSession(kSubjectSlot), g3);
    EXPECT_EQ(f.simCard_.ReadLockState(*g3), SimCardLockState::Unknown);
    EXPECT_EQ(f.ReadSlot(*adjacent), std::get<1>(before));
    const auto viewsAfterRebind = f.ReadAccounts();
    EXPECT_EQ(std::get<4>(viewsAfterRebind), std::get<4>(std::get<2>(before)));
    EXPECT_EQ(std::get<5>(viewsAfterRebind), std::get<5>(std::get<2>(before)));
    EXPECT_EQ(f.simGraph_.simAccountStore_.simWrites_, 4u);
    EXPECT_EQ(f.simGraph_.simAccountStore_.simOtherWrites_.load(), 0u);
    EXPECT_EQ(f.simGraph_.simAccountStore_.simInserts_, 0u);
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
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(binding.has_value()) | EXPECT_EQ(binding->subscription.legacySimId,41) | ASSERT_TRUE(f.topology.ReadAccount({41},SimAccountReadView::Current).has_value())
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1NewDiscoveryExecutesOneProviderWriteAndAcceptsTARoles)
{
    TopologyDiscoveryTestFixture f;
    auto observation=Discovery(1,1,kRaw1);
    observation.simLegacyLabel_=2;
    observation.simIsEsim_=true;
    const auto acceptance=f.simTopology_.DiscoverAccount(observation);
    EXPECT_TRUE(acceptance.simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simMatches_,1u);
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
    ASSERT_TRUE(f.simAccountStore_.simLastPlan_.has_value());
    EXPECT_TRUE(f.simAccountStore_.simLastPlan_->simRoleFields_.simIncludeInStorage_);
    EXPECT_EQ(f.simAccountStore_.simLastPlan_->simAccountFields_.simLegacyLabel_,std::optional<int32_t>{2});
    EXPECT_TRUE(f.simAccountStore_.simLastPlan_->simAccountFields_.simIsEsim_);
    EXPECT_FALSE(f.simAccountStore_.simLastPlan_->simExistingSubscription_.has_value());
    const auto binding=f.simTopology_.FindBinding({1});
    ASSERT_TRUE(binding.has_value());
    EXPECT_EQ(binding->simSubscription_.simLegacySimId_,41);
    ASSERT_TRUE(f.simTopology_.ReadAccount({41},SimAccountReadView::Current).has_value());
    EXPECT_EQ(f.simTopology_.ReadPrimaryTarget({1})->simIccid_,kRaw1);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ProviderIoDoesNotHoldTLockAcrossAReadWrite
// business: 账户发现、绑定与角色投影 / T1 Provider Io Does Not Hold T Lock Across A Read Write
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimAssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(zero.has_value()) | ASSERT_EQ(primary.wait_for(std::chrono::seconds(3)),std::future_status::ready) | EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ProviderIoDoesNotHoldTLockAcrossAReadWrite)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.simTopology_.AcceptSlotAssembly({0},true));
    auto zero=f.simTopology_.AcceptStoredDiscovery(Discovery(0,1,kRaw0),
        Account({2},kRaw0),Stored({2}));
    ASSERT_TRUE(zero.has_value());
    f.simAccountStore_.simBeforeStoreReturn_=[&](const SimAccountDiscoveryWritePlan &) {
        auto primary=std::async(std::launch::async,[&] {
            return f.simService_.StartPrimarySwitch(Command(*zero));
        });
        ASSERT_EQ(primary.wait_for(std::chrono::seconds(3)),std::future_status::ready);
        (void)primary.get(); // C1 may remain in device pending; readiness proves no T/A lock cycle.
    };
    EXPECT_TRUE(f.simTopology_.DiscoverAccount(Discovery(1,2,kRaw1)).simBindingAccepted_);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1KnownIccidReusesIdentityWithoutNewInsertSemantics
// business: 账户发现、绑定与角色投影 / T1 Known Iccid Reuses Identity Without New Insert Semantics
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(acceptance.bindingAccepted) | EXPECT_EQ(f.topology.FindBinding({1})->subscription.legacySimId,7) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1KnownIccidReusesIdentityWithoutNewInsertSemantics)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simMatched_=SimAccountStorageRow{{7},kRaw1,SimSlotId{0},u"old",u"100",true,3,0};
    f.simAccountStore_.simStored_={0,SimSubscriptionId{7},true,true,SimEffectKnowledge::ConfirmedApplied};
    const auto acceptance=f.simTopology_.DiscoverAccount(Discovery(1,2,kRaw1));
    EXPECT_TRUE(acceptance.simBindingAccepted_);
    EXPECT_EQ(f.simTopology_.FindBinding({1})->simSubscription_.simLegacySimId_,7);
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1KnownAccountAlreadyBoundCannotShadowMove
// business: 账户发现、绑定与角色投影 / T1 Known Account Already Bound Cannot Shadow Move
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.FindBinding({0}).has_value()) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1KnownAccountAlreadyBoundCannotShadowMove)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.simTopology_.AcceptSlotAssembly({0},true));
    f.simAccountStore_.simMatched_=SimAccountStorageRow{{7},kRaw1,SimSlotId{0},u"",u"",true,std::nullopt,0};
    f.simAccountStore_.simStored_={0,SimSubscriptionId{7},true,true,SimEffectKnowledge::ConfirmedApplied};
    EXPECT_TRUE(f.simTopology_.DiscoverAccount(Discovery(0,1,kRaw1)).simBindingAccepted_);
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(Discovery(1,2,kRaw1)).simBindingAccepted_);
    ASSERT_TRUE(f.simTopology_.FindBinding({0}).has_value());
    EXPECT_FALSE(f.simTopology_.FindBinding({1}).has_value());
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1DuplicateObservationDoesNotRepeatStore
// business: 账户发现、绑定与角色投影 / T1 Duplicate Observation Does Not Repeat Store
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(duplicate.bindingAccepted) | EXPECT_EQ(f.accountStore.matches,1u) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1DuplicateObservationDoesNotRepeatStore)
{
    TopologyDiscoveryTestFixture f;
    const auto observation=Discovery(1,1,kRaw1);
    EXPECT_TRUE(f.simTopology_.DiscoverAccount(observation).simBindingAccepted_);
    const auto duplicate=f.simTopology_.DiscoverAccount(observation);
    EXPECT_FALSE(duplicate.simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simMatches_,1u);
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ObservationInvalidatedDuringWriteKeepsEffectWithoutBinding
// business: 账户发现、绑定与角色投影 / T1 Observation Invalidated During Write Keeps Effect Without Binding
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(acceptance.bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ObservationInvalidatedDuringWriteKeepsEffectWithoutBinding)
{
    TopologyDiscoveryTestFixture f;
    const auto observation=Discovery(1,1,kRaw1);
    f.simAccountStore_.simBeforeStoreReturn_=[&](const SimAccountDiscoveryWritePlan &) {
        f.simTopology_.AcceptCardSessionInvalidation({observation.simSession_,observation.simObservationSequence_+1});
    };
    const auto acceptance=f.simTopology_.DiscoverAccount(observation);
    EXPECT_FALSE(acceptance.simBindingAccepted_);
    ASSERT_TRUE(acceptance.simStoredSubscription_.has_value());
    EXPECT_FALSE(f.simTopology_.FindBinding({1}).has_value());
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ConcurrentInvalidationRejectsBlockedProviderReturn
// business: 账户发现、绑定与角色投影 / T1 Concurrent Invalidation Rejects Blocked Provider Return
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(accepted.bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ConcurrentInvalidationRejectsBlockedProviderReturn)
{
    TopologyDiscoveryTestFixture f;
    std::promise<void> entered,release;
    auto released=release.get_future().share();
    const auto observation=Discovery(1,1,kRaw1);
    f.simAccountStore_.simBeforeStoreReturn_=[&](const SimAccountDiscoveryWritePlan &) {
        entered.set_value(); released.wait();
    };
    auto discover=std::async(std::launch::async,[&] { return f.simTopology_.DiscoverAccount(observation); });
    ASSERT_EQ(entered.get_future().wait_for(std::chrono::seconds(3)),std::future_status::ready);
    f.simTopology_.AcceptCardSessionInvalidation({observation.simSession_,observation.simObservationSequence_+1});
    release.set_value();
    const auto accepted=discover.get();
    EXPECT_FALSE(accepted.simBindingAccepted_);
    EXPECT_FALSE(f.simTopology_.FindBinding({1}).has_value());
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1UnknownStoreEffectIsNotRetriedByDuplicateObservation
// business: 账户发现、绑定与角色投影 / T1 Unknown Store Effect Is Not Retried By Duplicate Observation
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.DiscoverAccount(observation).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value())
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1UnknownStoreEffectIsNotRetriedByDuplicateObservation)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simStored_={-1,SimSubscriptionId{41},false,true,SimEffectKnowledge::Unknown};
    const auto observation=Discovery(1,1,kRaw1);
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(observation).simBindingAccepted_);
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(observation).simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
    EXPECT_FALSE(f.simTopology_.FindBinding({1}).has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ConfirmedNotAppliedDoesNotCreateBinding
// business: 账户发现、绑定与角色投影 / T1 Confirmed Not Applied Does Not Create Binding
// preconditions: 首次 USIM 观察，Store 报告 ConfirmedNotApplied
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimDiscoveryObservationLedger::BeginStore → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery（Store 原回执为 ConfirmedNotApplied）
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: 写请求一次，返回 bindingAccepted=false，目标槽没有 Binding；未直接读取 Account 或 Store 行
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount | account/topology_service.cpp#SimTopologyService::ContinueDiscovery
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ConfirmedNotAppliedDoesNotCreateBinding)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simStored_={0,std::nullopt,false,true,SimEffectKnowledge::ConfirmedNotApplied};
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    EXPECT_FALSE(f.simTopology_.FindBinding({1}).has_value());
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1PendingDiscoveryPreventsReloadedRoleReplacement
// business: 账户发现、绑定与角色投影 / T1 Pending Discovery Prevents Reloaded Role Replacement
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::PrepareAccountReload
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::PrepareAccountReload ⇢ 后续输入/回执：SimTopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(acceptance.bindingAccepted) | EXPECT_TRUE(f.topology.FindBinding({1})) | EXPECT_TRUE(f.topology.ReadAccount({41}, SimAccountReadView::Current))
// breakpoints: account/topology_service.cpp#SimTopologyService::PrepareAccountReload
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1PendingDiscoveryPreventsReloadedRoleReplacement)
{
    TopologyDiscoveryTestFixture f;
    ASSERT_TRUE(f.simTopology_.AcceptSlotAssembly({1}, true));
    f.simAccountStore_.simBeforeStoreReturn_ = [&](const SimAccountDiscoveryWritePlan &) {
        const auto reload = f.simTopology_.PrepareAccountReload(SimAccountReadView::Current);
        const auto result = f.simTopology_.AcceptAccountReload(reload, {reload.simStoreRequest_, 0, true, true, {}, {}});
        EXPECT_NE(result.simRoles_, SimRoleReloadDisposition::Accepted);
    };
    const auto acceptance = f.simTopology_.DiscoverAccount(Discovery(1, 1, kRaw1));
    EXPECT_TRUE(acceptance.simBindingAccepted_);
    EXPECT_TRUE(f.simTopology_.FindBinding({1}));
    EXPECT_TRUE(f.simTopology_.ReadAccount({41}, SimAccountReadView::Current));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ProviderIdentityMismatchForKnownIccidIsRejected
// business: 账户发现、绑定与角色投影 / T1 Provider Identity Mismatch For Known Iccid Is Rejected
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_FALSE(f.topology.FindBinding({1}).has_value()) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ProviderIdentityMismatchForKnownIccidIsRejected)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simMatched_=SimAccountStorageRow{{7},kRaw1,SimSlotId{0},u"",u"",true,std::nullopt,0};
    f.simAccountStore_.simStored_={0,SimSubscriptionId{9},true,true,SimEffectKnowledge::ConfirmedApplied};
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    EXPECT_FALSE(f.simTopology_.FindBinding({1}).has_value());
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1MatchFailureBeforeWriteDoesNotReserveProviderEffect
// business: 账户发现、绑定与角色投影 / T1 Match Failure Before Write Does Not Reserve Provider Effect
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(result.bindingAccepted) | EXPECT_EQ(f.accountStore.matches,1u) | EXPECT_EQ(f.accountStore.writes,0u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1MatchFailureBeforeWriteDoesNotReserveProviderEffect)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simMatchFinished_=false;
    f.simAccountStore_.simMatchResult_=-1;
    const auto result=f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1));
    EXPECT_FALSE(result.simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simMatches_,1u);
    EXPECT_EQ(f.simAccountStore_.simWrites_,0u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2AcceptedRoleReservationSurvivesLaterUnrelatedRoleMutation
// business: 账户发现、绑定与角色投影 / T2 Accepted Role Reservation Survives Later Unrelated Role Mutation
// preconditions: 受控账户行/ICCID 观察和回执
// level: component_integration
// entry_type: direct_component
// production_entry: SimAccountRoleProtocol::Prepare
// production_source: role_assignment/account_role_protocol.h
// call_chain: SimAccountRoleProtocol::Prepare ⇢ 后续输入/回执：SimAccountRoleProtocol::NoteLocalRoleMutation
// test_doubles: 无
// assertions: ASSERT_TRUE(roles.AcceptDiscovered(*planned,{41})) | EXPECT_TRUE(roles.StillOwns(*planned)) | EXPECT_TRUE(roles.Finalize(*planned,{true,SimEffectKnowledge::ConfirmedApplied,true}))
// breakpoints: role_assignment/account_role_protocol.h#SimAccountRoleProtocol::Prepare
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2AcceptedRoleReservationSurvivesLaterUnrelatedRoleMutation)
{
    SimAccountRoleProtocol roles;
    const auto planned=roles.Prepare({std::nullopt,{1},false});
    ASSERT_TRUE(planned.has_value());
    ASSERT_TRUE(roles.AcceptDiscovered(*planned,{41}));
    roles.NoteLocalRoleMutation();
    EXPECT_TRUE(roles.StillOwns(*planned));
    EXPECT_TRUE(roles.Finalize(*planned,{true,SimEffectKnowledge::ConfirmedApplied,true}));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2StaleAppliedCanReconcileWithoutRestoringOldBinding
// business: 账户发现、绑定与角色投影 / T2 Stale Applied Can Reconcile Without Restoring Old Binding
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimTopologyService::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.ReadAccount({41},SimAccountReadView::Current)) | EXPECT_TRUE(f.topology.ReadAccount({41},SimAccountReadView::Historical)) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2StaleAppliedCanReconcileWithoutRestoringOldBinding)
{
    TopologyDiscoveryTestFixture f;
    auto observation=Discovery(1,1,kRaw1);
    f.simAccountStore_.simBeforeStoreReturn_=[&](const SimAccountDiscoveryWritePlan &) {
        f.simTopology_.AcceptCardSessionInvalidation({observation.simSession_,observation.simObservationSequence_+1});
    };
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(observation).simBindingAccepted_);
    EXPECT_FALSE(f.simTopology_.ReconcileDiscovery(observation)); // Confirmed stale effect was already disposed.
    EXPECT_FALSE(f.simTopology_.FindBinding({1}));
    EXPECT_FALSE(f.simTopology_.ReadAccount({41},SimAccountReadView::Current));
    EXPECT_TRUE(f.simTopology_.ReadAccount({41},SimAccountReadView::Historical));
    EXPECT_EQ(f.simService_.PendingDiscoveryRoles(), 0u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2RecoveryDoesNotReleaseRoleForMissingProviderRow
// business: 账户发现、绑定与角色投影 / T2 Recovery Does Not Release Role For Missing Provider Row
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimTopologyService::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.accountStore.lastPlan) | EXPECT_TRUE(f.topology.FindBinding({1})) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2RecoveryDoesNotReleaseRoleForMissingProviderRow)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simStored_={-1,SimSubscriptionId{41},false,true,SimEffectKnowledge::Unknown};
    const auto observation=Discovery(1,1,kRaw1);
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(observation).simBindingAccepted_);
    EXPECT_FALSE(f.simTopology_.ReconcileDiscovery(observation));
    f.simAccountStore_.simMatched_=SimAccountStorageRow{{41},kRaw1,SimSlotId{1},u"",u"",true,std::nullopt,0};
    EXPECT_FALSE(f.simTopology_.ReconcileDiscovery(observation)); // A matching row cannot attribute the original write.
    ASSERT_TRUE(f.simAccountStore_.simLastPlan_);
    f.simAccountStore_.ProveApplied(*f.simAccountStore_.simLastPlan_, {41});
    EXPECT_TRUE(f.simTopology_.ReconcileDiscovery(observation));
    EXPECT_TRUE(f.simTopology_.FindBinding({1}));
    EXPECT_EQ(f.simService_.PendingDiscoveryRoles(), 0u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1ProviderReconnectRequiresFreshObservationNotCachedRetry
// business: 账户发现、绑定与角色投影 / T1 Provider Reconnect Requires Fresh Observation Not Cached Retry
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimTopologyService::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.topology.ReconcileDiscovery(*f.accountStore.lastMatchCall)) | EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1ProviderReconnectRequiresFreshObservationNotCachedRetry)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simMatchFinished_=false;
    f.simAccountStore_.simMatchResult_=-1;
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simWrites_,0u);
    f.simAccountStore_.simMatchFinished_=true;
    f.simAccountStore_.simMatchResult_=0;
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simWrites_,0u);
    ASSERT_TRUE(f.simAccountStore_.simLastMatchCall_);
    f.simAccountStore_.simReturnedMatch_ = f.simAccountStore_.simLastMatchCall_;
    EXPECT_TRUE(f.simTopology_.ReconcileDiscovery(*f.simAccountStore_.simLastMatchCall_));
    EXPECT_TRUE(f.simTopology_.DiscoverAccount(Discovery(1,2,kRaw1)).simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1SameSlotNewCardDoesNotInheritOldCompletedWrite
// business: 账户发现、绑定与角色投影 / T1 Same Slot New Card Does Not Inherit Old Completed Write
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(f.topology.FindBinding({1})->subscription.legacySimId, 42) | EXPECT_FALSE(f.topology.ReadAccount({41},SimAccountReadView::Current)) | EXPECT_TRUE(f.topology.ReadAccount({41},SimAccountReadView::Historical))
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1SameSlotNewCardDoesNotInheritOldCompletedWrite)
{
    TopologyDiscoveryTestFixture f;
    const auto old=Discovery(1,1,"old-card");
    f.simAccountStore_.simBeforeStoreReturn_=[&](const SimAccountDiscoveryWritePlan &) {
        f.simTopology_.AcceptCardSessionInvalidation({old.simSession_,old.simObservationSequence_+1});
    };
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(old).simBindingAccepted_);
    f.simAccountStore_.simBeforeStoreReturn_={};
    f.simAccountStore_.simStored_={0,SimSubscriptionId{42},true,true,SimEffectKnowledge::ConfirmedApplied};
    auto replacement = Discovery(1,2,"new-card");
    replacement.simObservationSequence_ = old.simObservationSequence_ + 2; // After the old source's revocation.
    EXPECT_TRUE(f.simTopology_.DiscoverAccount(replacement).simBindingAccepted_);
    ASSERT_TRUE(f.simTopology_.FindBinding({1}));
    EXPECT_EQ(f.simTopology_.FindBinding({1})->simSubscription_.simLegacySimId_, 42);
    EXPECT_FALSE(f.simTopology_.ReadAccount({41},SimAccountReadView::Current));
    EXPECT_TRUE(f.simTopology_.ReadAccount({41},SimAccountReadView::Historical));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2SameIccidDifferentSlotIsRejectedBeforeProviderWrite
// business: 账户发现、绑定与角色投影 / T2 Same Iccid Different Slot Is Rejected Before Provider Write
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(0,2,kRaw1)).bindingAccepted) | EXPECT_EQ(f.accountStore.writes,1u) | EXPECT_TRUE(first.get().bindingAccepted)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2SameIccidDifferentSlotIsRejectedBeforeProviderWrite)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.simTopology_.AcceptSlotAssembly({0},true));
    std::promise<void> entered,release;
    auto released=release.get_future().share();
    f.simAccountStore_.simBeforeStoreReturn_=[&](const SimAccountDiscoveryWritePlan &plan) {
        if (plan.simAccountFields_.simLegacyPosition_.simLegacySlotId_==1) {
            entered.set_value(); released.wait();
        }
    };
    auto first=std::async(std::launch::async,[&] { return f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)); });
    ASSERT_EQ(entered.get_future().wait_for(std::chrono::seconds(3)),std::future_status::ready);
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(Discovery(0,2,kRaw1)).simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simWrites_,1u);
    release.set_value();
    EXPECT_TRUE(first.get().simBindingAccepted_);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2C1InFlightDoesNotBlockUnrelatedDiscoveryReservation
// business: 账户发现、绑定与角色投影 / T2 C1 In Flight Does Not Block Unrelated Discovery Reservation
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimAssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.topology.DiscoverAccount(Discovery(1,2,kRaw1)).bindingAccepted) | EXPECT_TRUE(f.topology.FindBinding({0}).has_value()) | EXPECT_TRUE(f.topology.FindBinding({1}).has_value())
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2C1InFlightDoesNotBlockUnrelatedDiscoveryReservation)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.simTopology_.AcceptSlotAssembly({0},true));
    const auto zero=f.simTopology_.AcceptStoredDiscovery(Discovery(0,1,kRaw0),
        Account({2},kRaw0),Stored({2}));
    ASSERT_TRUE(zero.has_value());
    f.simService_.StartPrimarySwitch(Command(*zero));
    EXPECT_GT(f.simRadio_.simSwitches_,0u);
    EXPECT_TRUE(f.simTopology_.DiscoverAccount(Discovery(1,2,kRaw1)).simBindingAccepted_);
    EXPECT_TRUE(f.simTopology_.FindBinding({0}).has_value());
    EXPECT_TRUE(f.simTopology_.FindBinding({1}).has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2UnrelatedDiscoveryDoesNotSharePendingRoleReservation
// business: 账户发现、绑定与角色投影 / T2 Unrelated Discovery Does Not Share Pending Role Reservation
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(second.bindingAccepted) | EXPECT_TRUE(first.get().bindingAccepted)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2UnrelatedDiscoveryDoesNotSharePendingRoleReservation)
{
    TopologyDiscoveryTestFixture f;
    EXPECT_TRUE(f.simTopology_.AcceptSlotAssembly({0},true));
    std::promise<void> entered,release;
    auto released=release.get_future().share();
    f.simAccountStore_.simBeforeStoreReturn_=[&](const SimAccountDiscoveryWritePlan &plan) {
        if (plan.simAccountFields_.simLegacyPosition_.simLegacySlotId_==1) {
            entered.set_value(); released.wait();
        }
    };
    auto first=std::async(std::launch::async,[&] { return f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)); });
    ASSERT_EQ(entered.get_future().wait_for(std::chrono::seconds(3)),std::future_status::ready);
    f.simAccountStore_.simProduceStore_=[](const SimAccountDiscoveryWritePlan &plan) {
        return SimAccountDiscoveryStoreResult{0,
            SimSubscriptionId{plan.simAccountFields_.simLegacyPosition_.simLegacySlotId_==0 ? 42 : 41},
            true,true,SimEffectKnowledge::ConfirmedApplied};
    };
    auto second=f.simTopology_.DiscoverAccount(Discovery(0,2,"other-card"));
    EXPECT_TRUE(second.simBindingAccepted_);
    release.set_value();
    EXPECT_TRUE(first.get().simBindingAccepted_);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2ReloadCurrentAndHistoricalAcceptIndependentAttempts
// business: 账户发现、绑定与角色投影 / T2 Reload Current And Historical Accept Independent Attempts
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::PrepareAccountReload
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::PrepareAccountReload ⇢ 后续输入/回执：SimTopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.ReadAccount({41},SimAccountReadView::Current)->displayName,u"loaded") | EXPECT_EQ(f.topology.ReadAccount({41},SimAccountReadView::Historical)->displayName,u"loaded")
// breakpoints: account/topology_service.cpp#SimTopologyService::PrepareAccountReload
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2ReloadCurrentAndHistoricalAcceptIndependentAttempts)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simStored_={0,SimSubscriptionId{41},true,true,SimEffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    const auto current=f.simTopology_.PrepareAccountReload(SimAccountReadView::Current);
    const auto historical=f.simTopology_.PrepareAccountReload(SimAccountReadView::Historical);
    const SimAccountStorageRow row {{41},kRaw1,SimSlotId{1},u"loaded",u"100",true,2,0};
    f.simAccountStore_.simLoad_=[&](const SimAccountLoadRequest &r) {
        return SimAccountLoadResult{r,0,true,r.simView_==SimAccountReadView::Current,{row},
            {{ {41}, true,false,true,true }}};
    };
    const auto historicalLoad=f.simAccountStore_.LoadAccounts(historical.simStoreRequest_);
    const auto currentLoad=f.simAccountStore_.LoadAccounts(current.simStoreRequest_);
    f.simTopology_.AcceptAccountReload(historical,historicalLoad);
    f.simTopology_.AcceptAccountReload(current,currentLoad);
    EXPECT_EQ(f.simTopology_.ReadAccount({41},SimAccountReadView::Current)->simDisplayName_,u"loaded");
    EXPECT_EQ(f.simTopology_.ReadAccount({41},SimAccountReadView::Historical)->simDisplayName_,u"loaded");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2FailedViewDoesNotClearOtherOrSameView
// business: 账户发现、绑定与角色投影 / T2 Failed View Does Not Clear Other Or Same View
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimTopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.ReadAccount({41},SimAccountReadView::Current).has_value()) | EXPECT_EQ(f.topology.ReadAccount({41},SimAccountReadView::Current)->identityRevision, original->identityRevision) | EXPECT_EQ(f.topology.ReadAccount({41},SimAccountReadView::Historical)->displayName,u"history")
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2FailedViewDoesNotClearOtherOrSameView)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simStored_={0,SimSubscriptionId{41},true,true,SimEffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    const auto original=f.simTopology_.ReadAccount({41},SimAccountReadView::Current);
    const auto current=f.simTopology_.PrepareAccountReload(SimAccountReadView::Current);
    f.simTopology_.AcceptAccountReload(current,{current.simStoreRequest_,-1,false,false,{}, {}});
    ASSERT_TRUE(f.simTopology_.ReadAccount({41},SimAccountReadView::Current).has_value());
    EXPECT_EQ(f.simTopology_.ReadAccount({41},SimAccountReadView::Current)->simIdentityRevision_,
        original->simIdentityRevision_);
    const auto historical=f.simTopology_.PrepareAccountReload(SimAccountReadView::Historical);
    const SimAccountStorageRow row {{41},kRaw1,SimSlotId{1},u"history",u"200",true,2,0};
    f.simTopology_.AcceptAccountReload(historical,{historical.simStoreRequest_,0,true,true,{row},
        {{{41},false,false,false,false}}});
    EXPECT_EQ(f.simTopology_.ReadAccount({41},SimAccountReadView::Historical)->simDisplayName_,u"history");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2OlderReloadCannotOverwriteFieldUpdatedAfterAttempt
// business: 账户发现、绑定与角色投影 / T2 Older Reload Cannot Overwrite Field Updated After Attempt
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::PrepareAccountReload
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::PrepareAccountReload ⇢ 后续输入/回执：SimTopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.AcceptActivationProjection({41},SimAccountReadView::Current, before->fields.active,false),SimAccountAcceptance::Accepted) | EXPECT_FALSE(f.topology.ReadAccount({41},SimAccountReadView::Current)->activeProjection)
// breakpoints: account/topology_service.cpp#SimTopologyService::PrepareAccountReload
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2OlderReloadCannotOverwriteFieldUpdatedAfterAttempt)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simStored_={0,SimSubscriptionId{41},true,true,SimEffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    auto before=f.simTopology_.ReadAccount({41},SimAccountReadView::Current);
    const auto reload=f.simTopology_.PrepareAccountReload(SimAccountReadView::Current);
    EXPECT_EQ(f.simTopology_.AcceptActivationProjection({41},SimAccountReadView::Current,
        before->simFields_.simActive_, false), SimAccountAcceptance::Accepted);
    const SimAccountStorageRow oldRow {{41},kRaw1,SimSlotId{1},u"name",u"old",true,2,0};
    f.simTopology_.AcceptAccountReload(reload,{reload.simStoreRequest_,0,true,true,{oldRow},
        {{{41},false,false,false,false}}});
    EXPECT_FALSE(f.simTopology_.ReadAccount({41},SimAccountReadView::Current)->simActiveProjection_);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2OutOfOrderAttemptsUseLatestOnly
// business: 账户发现、绑定与角色投影 / T2 Out Of Order Attempts Use Latest Only
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount → SimAssignmentService::PrepareAccountRoleFragment → SimTopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimTopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | EXPECT_EQ(f.topology.ReadAccount({41},SimAccountReadView::Current)->displayName,u"latest")
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2OutOfOrderAttemptsUseLatestOnly)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simStored_={0,SimSubscriptionId{41},true,true,SimEffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    auto first=f.simTopology_.PrepareAccountReload(SimAccountReadView::Current);
    auto second=f.simTopology_.PrepareAccountReload(SimAccountReadView::Current);
    const SimAccountStorageRow row {{41},kRaw1,SimSlotId{1},u"latest",u"1",true,2,0};
    f.simTopology_.AcceptAccountReload(second,{second.simStoreRequest_,0,true,true,{row},
        {{{41},false,false,false,false}}});
    f.simTopology_.AcceptAccountReload(first,{first.simStoreRequest_,0,true,true,{row},
        {{{41},false,false,false,false}}});
    EXPECT_EQ(f.simTopology_.ReadAccount({41},SimAccountReadView::Current)->simDisplayName_,u"latest");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T2ReloadDoesNotRemovePostAttemptNewAccount
// business: 账户发现、绑定与角色投影 / T2 Reload Does Not Remove Post Attempt New Account
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::PrepareAccountReload
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::PrepareAccountReload ⇢ 后续输入/回执：SimTopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1,1,kRaw1)).bindingAccepted) | ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(0,2,"second-card")).bindingAccepted) | EXPECT_TRUE(f.topology.ReadAccount({42},SimAccountReadView::Current).has_value())
// breakpoints: account/topology_service.cpp#SimTopologyService::PrepareAccountReload
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T2ReloadDoesNotRemovePostAttemptNewAccount)
{
    TopologyDiscoveryTestFixture f;
    f.simAccountStore_.simStored_={0,SimSubscriptionId{41},true,true,SimEffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.simTopology_.DiscoverAccount(Discovery(1,1,kRaw1)).simBindingAccepted_);
    const auto reload=f.simTopology_.PrepareAccountReload(SimAccountReadView::Current);
    EXPECT_TRUE(f.simTopology_.AcceptSlotAssembly({0},true));
    f.simAccountStore_.simStored_={0,SimSubscriptionId{42},true,true,SimEffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.simTopology_.DiscoverAccount(Discovery(0,2,"second-card")).simBindingAccepted_);
    const SimAccountStorageRow oldOnly {{41},kRaw1,SimSlotId{1},u"old",u"",true,2,0};
    f.simTopology_.AcceptAccountReload(reload,{reload.simStoreRequest_,0,true,true,{oldOnly},
        {{{41},false,false,false,false}}});
    EXPECT_TRUE(f.simTopology_.ReadAccount({42},SimAccountReadView::Current).has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.T1OldEpochCannotEnterNewTopology
// business: 账户发现、绑定与角色投影 / T1 Old Epoch Cannot Enter New Topology
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimTopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: SimTopologyService::DiscoverAccount
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.topology.DiscoverAccount(old).bindingAccepted) | EXPECT_EQ(f.accountStore.matches,0u) | EXPECT_EQ(f.accountStore.writes,0u)
// breakpoints: account/topology_service.cpp#SimTopologyService::DiscoverAccount
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, T1OldEpochCannotEnterNewTopology)
{
    TopologyDiscoveryTestFixture f;
    SimCardDiscoveryObservation old {{SimRuntimeEpoch{4,9},SimCardApplicationTarget{{1},"USIM"},1},11,kRaw1};
    EXPECT_FALSE(f.simTopology_.DiscoverAccount(old).simBindingAccepted_);
    EXPECT_EQ(f.simAccountStore_.simMatches_,0u);
    EXPECT_EQ(f.simAccountStore_.simWrites_,0u);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.C0UsesRealRegistryBindingIndexAndTopologyService
// business: 账户发现、绑定与角色投影 / C0 Uses Real Registry Binding Index And Topology Service
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimAssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: SimAssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(facts->binding.subscription == target.subscription) | EXPECT_EQ(facts->binding.bindingRevision, target.bindingRevision) | EXPECT_EQ(f.completion.results, (std::vector<int32_t> {0}))
// breakpoints: role_assignment/assignment_service.cpp#SimAssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, C0UsesRealRegistryBindingIndexAndTopologyService)
{
    PrimaryTopologyTestFixture f;
    const auto zero = f.seed(0, {2}, kRaw0);
    const auto target = f.seed(1, {1}, kRaw1);
    const auto facts = f.simTopology_.ReadPrimaryTarget(SimSlotId {1});
    ASSERT_TRUE(facts.has_value());
    EXPECT_TRUE(facts->simBinding_.simSubscription_ == target.simSubscription_);
    EXPECT_EQ(facts->simBinding_.simBindingRevision_, target.simBindingRevision_);
    EXPECT_EQ(facts->simIccid_, kRaw1);
    EXPECT_TRUE(facts->simActive_);
    f.simService_.StartPrimarySwitch(Command(target));
    EXPECT_EQ(f.simCompletion_.simResults_, (std::vector<int32_t> {0}));
    EXPECT_EQ(f.simParameters_.simWrites_, (std::vector<std::pair<std::string, std::string>> {
        {kPreference, "true"}, {kPrimary, "1"}, {kIccid, kEncoded1}, {kData, "1"}}));
    EXPECT_EQ(f.simOutput_.simEvents_, (std::vector<std::string> {"primary", "data"}));
    EXPECT_EQ(f.simRadio_.simSwitches_, 0u);
    EXPECT_TRUE(zero.simSubscription_ == SimSubscriptionId {2});
    RecordProperty("validation_level", "topology_integration");
    RecordProperty("binding_revision", std::to_string(target.simBindingRevision_));
    RecordProperty("target_business_path", "SimAccountRegistry/SimBindingIndex/SimTopologyService/SimAssignmentService/SimAssignmentStoreAdapter");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.C0RejectsUnboundInactiveChangedAndStaleIdentity
// business: 账户发现、绑定与角色投影 / C0 Rejects Unbound Inactive Changed And Stale Identity
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimAssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: SimAssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_GT(replacement.bindingRevision, inactive.bindingRevision) | EXPECT_EQ(f.parameters.writes.size(), 0u) | EXPECT_EQ(f.completion.results.back(), 0)
// breakpoints: role_assignment/assignment_service.cpp#SimAssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, C0RejectsUnboundInactiveChangedAndStaleIdentity)
{
    PrimaryTopologyTestFixture f;
    f.simTopology_.AcceptSlotAssembly(SimSlotId {1}, true);
    const auto wrongSubscription = f.simTopology_.AcceptStoredDiscovery(Discovery(1, 1, kRaw1),
        Account({1}, kRaw1), Stored({9}));
    EXPECT_FALSE(wrongSubscription.has_value());
    EXPECT_FALSE(f.simTopology_.ReadPrimaryTarget(SimSlotId {1}).has_value());
    const auto inactive = f.seed(1, {1}, kRaw1, false);
    EXPECT_FALSE(f.simTopology_.ReadPrimaryTarget(SimSlotId {1})->simActive_);
    auto oldEpoch = Command(inactive);
    oldEpoch.simParent_ = SimStepRef {{8, SimRuntimeEpoch {4, 8}, SimRequestOwner::Activation}, 0, 0};
    f.simService_.StartPrimarySwitch(oldEpoch);
    EXPECT_EQ(f.simCompletion_.simResults_.size(), 1u);
    EXPECT_NE(f.simCompletion_.simResults_[0], 0);

    f.simTopology_.AcceptCardRemoval(inactive);
    EXPECT_FALSE(f.simTopology_.ReadPrimaryTarget(SimSlotId {1}).has_value());
    const auto replacement = f.seed(1, {3}, "new-card", true);
    EXPECT_GT(replacement.simBindingRevision_, inactive.simBindingRevision_);
    f.simService_.StartPrimarySwitch(Command(inactive));
    EXPECT_EQ(f.simParameters_.simWrites_.size(), 0u);
    f.simService_.StartPrimarySwitch(Command(replacement));
    EXPECT_EQ(f.simCompletion_.simResults_.back(), 0);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.BindingAbaAndAccountViewLifetimeProtectC0
// business: 账户发现、绑定与角色投影 / Binding Aba And Account View Lifetime Protect C0
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimAssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: SimAssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.topology.ReadAccount({1}, SimAccountReadView::Historical)->activeProjection) | EXPECT_GT(rebound.bindingRevision, same.bindingRevision) | EXPECT_NE(f.topology.ReadPrimaryTarget(SimSlotId {1})->binding.bindingRevision, same.bindingRevision)
// breakpoints: role_assignment/assignment_service.cpp#SimAssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, BindingAbaAndAccountViewLifetimeProtectC0)
{
    PrimaryTopologyTestFixture f;
    auto first = f.seed(1, {1}, kRaw1);
    f.simTopology_.AcceptCardRemoval(first);
    auto same = f.seed(1, {1}, kRaw1);
    EXPECT_GT(same.simBindingRevision_, first.simBindingRevision_);
    EXPECT_NE(f.simTopology_.ReadPrimaryTarget(SimSlotId {1})->simBinding_.simBindingRevision_, first.simBindingRevision_);
    f.simService_.StartPrimarySwitch(Command(first));
    EXPECT_NE(f.simCompletion_.simResults_.back(), 0);
    EXPECT_TRUE(f.simParameters_.simWrites_.empty());

    const auto current = f.simTopology_.ReadAccount({1}, SimAccountReadView::Current);
    const auto historical = f.simTopology_.ReadAccount({1}, SimAccountReadView::Historical);
    ASSERT_TRUE(current.has_value());
    ASSERT_TRUE(historical.has_value());
    EXPECT_EQ(f.simTopology_.AcceptActivationProjection({1}, SimAccountReadView::Current,
        current->simFields_.simActive_, false), SimAccountAcceptance::Accepted);
    EXPECT_TRUE(f.simTopology_.ReadAccount({1}, SimAccountReadView::Historical)->simActiveProjection_);
    EXPECT_FALSE(f.simTopology_.ReadPrimaryTarget(SimSlotId {1})->simActive_);
    f.simCompletion_.simResults_.clear();
    f.simService_.StartPrimarySwitch(Command(same));
    EXPECT_NE(f.simCompletion_.simResults_.back(), 0);

    f.simTopology_.AcceptCardRemoval(same);
    EXPECT_FALSE(f.simTopology_.ReadPrimaryTarget(SimSlotId {1}).has_value());
    const auto wrongIdentity = f.simTopology_.AcceptStoredDiscovery(Discovery(1, ++f.simDiscoveryGeneration_, kRaw1),
        Account({9}, kRaw1), Stored({9}));
    EXPECT_FALSE(wrongIdentity.has_value());
    auto rebound = f.seed(1, {1}, kRaw1);
    EXPECT_GT(rebound.simBindingRevision_, same.simBindingRevision_);
    EXPECT_NE(f.simTopology_.ReadPrimaryTarget(SimSlotId {1})->simBinding_.simBindingRevision_, same.simBindingRevision_);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetTopologyIntegration.BindingChangeDuringAssignmentReadRejectsOldRequest
// business: 账户发现、绑定与角色投影 / Binding Change During Assignment Read Rejects Old Request
// preconditions: 受控账户行/ICCID 观察和回执
// level: service_integration
// entry_type: direct_service
// production_entry: SimAssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: SimAssignmentService::StartPrimarySwitch
// test_doubles: FakeDiscoveryAccountStore → SimAccountStore；FakeAssignmentParameterPort → SimAssignmentParameterPort；RecordingRadioExecutionPort → SimRadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_EQ(f.completion.results.size(), 1u) | EXPECT_NE(f.completion.results[0], 0)
// breakpoints: role_assignment/assignment_service.cpp#SimAssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Provider 和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetTopologyIntegration, BindingChangeDuringAssignmentReadRejectsOldRequest)
{
    PrimaryTopologyTestFixture f;
    const auto old = f.seed(1, {1}, kRaw1);
    f.simRadio_.simBeforeRead_ = [&] {
        f.simTopology_.AcceptCardRemoval(old);
        f.seed(1, {3}, "replacement-card");
    };
    f.simService_.StartPrimarySwitch(Command(old));
    ASSERT_EQ(f.simCompletion_.simResults_.size(), 1u);
    EXPECT_NE(f.simCompletion_.simResults_[0], 0);
    EXPECT_TRUE(f.simParameters_.simValues_[kPrimary] == "0");
    EXPECT_TRUE(f.simOutput_.simEvents_.empty());
    EXPECT_EQ(f.simRadio_.simSwitches_, 0u);
}
} // namespace OHOS::Telephony::MultiSim::Test
