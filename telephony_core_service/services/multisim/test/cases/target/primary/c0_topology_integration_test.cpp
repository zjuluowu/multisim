#include "../../../framework/internal/common/primary_observation.h"
#include "../../../framework/sim_test.h"
#include <gtest/gtest.h>
#include "telephony_errors.h"
#include "../../shared/account_metadata_scenario.h"
#include "../../shared/default_call_message_scenario.h"
#include "../../shared/ims_preference_scenario.h"
#include "../../shared/cellular_selection_scenario.h"
#include "../../shared/show_number_scenario.h"
#include "../../shared/account_reload_scenario.h"
#include "../../shared/primary_b_c1_iccid_scenario.h"
#include "../../shared/unlock_pin_scenario.h"
#include "../../shared/unlock_puk_scenario.h"
#include "../card/ef_module_fixture.h"
#include "core_service_errors.h"

#include <algorithm>
#include <atomic>
#include <tuple>
#include <condition_variable>
#include <deque>
#include <future>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "account/account_store_adapter.h"
#include "account/topology_service.h"
#include "card/runtime/card_observation_runtime.h"
#include "infrastructure/assembly/sim_module.h"
#include "role_assignment/assignment_service.h"
#include "role_assignment/assignment_store_adapter.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr auto kRaw0 = "8900000000000000000";
constexpr auto kRaw1 = "8900000000000000001";
constexpr auto kEncoded1 = "AB2FA72FFEABDAB4E56CB9230C9A119AB236ECE269144D4E335A36E2D26558F2";
constexpr auto kPrimary = "persist.telephony.MainSlotId";
constexpr auto kIccid = "persist.telephony.MainCard.Iccid";
constexpr auto kData = "persist.telephony.MainCellularDataSlotId";
constexpr auto kPreference = "persist.telephony.userPreferPrimarySlot";

class StubRejectingAccountStore final : public AccountStore {
public:
    AccountStoreWriteResult WriteDisplayNumber(const AccountNumberPatch &) override { return {-1, false, true}; }
    AccountStoreWriteResult WriteActiveProjection(const AccountActivePatch &) override { return {-1, false, true}; }
    AccountStoreWriteResult WriteDisplayName(const AccountNamePatch &) override { return {-1, false, true}; }
    AccountStoreWriteResult WriteLabel(const AccountLabelPatch &) override { return {-1, false, true}; }
    AccountLoadResult LoadAccounts(const AccountLoadRequest &r) override { return {r, -1, false, false, {}, {},}; }
    AccountIdentityMatch MatchAccountByIccid(const std::string &) override { return {-1, true, std::nullopt}; }
    AccountDiscoveryStoreResult WriteDiscoveredAccount(const AccountDiscoveryWritePlan &) override
    { return {-1, std::nullopt, false, true, EffectKnowledge::Rejected}; }
    AccountStoreWriteResult WriteRemoval(const AccountRemovalPatch &) override { return {-1, false, true}; }
};

class FakeDiscoveryAccountStore final : public AccountStore {
public:
    std::optional<AccountStorageRow> matched;
    int32_t matchResult {0};
    bool matchFinished {true};
    AccountDiscoveryStoreResult stored {0, SubscriptionId{41}, true, true, EffectKnowledge::ConfirmedApplied};
    std::function<void(const AccountDiscoveryWritePlan &)> beforeStoreReturn;
    std::function<AccountDiscoveryStoreResult(const AccountDiscoveryWritePlan &)> produceStore;
    unsigned matches {0};
    unsigned writes {0};
    std::atomic<unsigned> otherWrites {0};
    std::function<AccountLoadResult(const AccountLoadRequest &)> load;
    std::atomic<unsigned> loads {0};
    std::optional<AccountDiscoveryWritePlan> lastPlan;
    std::optional<DiscoveryCallRef> lastMatchCall;
    std::optional<DiscoveryCallRef> returnedMatch;
    std::map<uint64_t, AccountDiscoveryStoreResult> originalEvidence;
    std::mutex callsMutex;
    bool persistRows {false};
    size_t inserts {0};
    std::map<std::string, AccountStorageRow> rows;
    std::function<void(DiscoveryCallRef)> beforeMatchReturn;

    void RecordWrite(const AccountDiscoveryWritePlan &plan, SubscriptionId assigned)
    {
        if (!persistRows) { return; }
        std::lock_guard<std::mutex> guard(callsMutex);
        if (!plan.existingSubscription) { ++inserts; }
        auto &row = rows[plan.accountFields.iccid];
        row.subscription = assigned;
        row.iccid = plan.accountFields.iccid;
        row.legacyPosition = plan.accountFields.legacyPosition;
        row.active = plan.accountFields.active;
        if (plan.accountFields.legacyLabel) { row.legacyLabel = plan.accountFields.legacyLabel; }
    }
    AccountIdentityMatch MatchDiscoveryAccount(DiscoveryCallRef call, const std::string &iccid) override
    {
        {
            std::lock_guard<std::mutex> guard(callsMutex);
            lastMatchCall = call;
        }
        const auto match = MatchAccountByIccid(iccid);
        if (beforeMatchReturn) { beforeMatchReturn(call); }
        return match;
    }
    bool DiscoveryMatchReturned(DiscoveryCallRef call) override { return returnedMatch == call; }
    std::optional<AccountDiscoveryStoreResult> ReadDiscoveryEvidence(DiscoveryCallRef call) override
    {
        const auto found = originalEvidence.find(call.admission);
        return found == originalEvidence.end() ? std::nullopt : std::make_optional(found->second);
    }
    void ProveApplied(const AccountDiscoveryWritePlan &plan, SubscriptionId assigned)
    {
        RecordWrite(plan, assigned);
        originalEvidence.insert_or_assign(plan.call.admission, AccountDiscoveryStoreResult {
            0, assigned, true, true, EffectKnowledge::ConfirmedApplied, DiscoveryWriteEvidence {plan.call, plan.Columns(), 0}});
    }
    AccountStoreWriteResult WriteDisplayNumber(const AccountNumberPatch &) override { return CountUnsupportedWrite(); }
    AccountStoreWriteResult WriteActiveProjection(const AccountActivePatch &) override { return CountUnsupportedWrite(); }
    AccountStoreWriteResult WriteDisplayName(const AccountNamePatch &) override { return CountUnsupportedWrite(); }
    AccountStoreWriteResult WriteLabel(const AccountLabelPatch &) override { return CountUnsupportedWrite(); }
    AccountLoadResult LoadAccounts(const AccountLoadRequest &r) override
    {
        ++loads;
        return load ? load(r) : AccountLoadResult{r,-1,false,false,{}, {}};
    }
    AccountIdentityMatch MatchAccountByIccid(const std::string &iccid) override
    {
        std::lock_guard<std::mutex> guard(callsMutex);
        ++matches;
        const auto row = rows.find(iccid);
        return {matchResult, matchFinished, row == rows.end() ? matched : std::make_optional(row->second)};
    }
    AccountDiscoveryStoreResult WriteDiscoveredAccount(const AccountDiscoveryWritePlan &plan) override
    {
        auto result = stored;
        const auto produce = produceStore;
        const auto beforeReturn = beforeStoreReturn;
        {
            std::lock_guard<std::mutex> guard(callsMutex);
            ++writes;
            lastPlan = plan;
        }
        if (beforeReturn) { beforeReturn(plan); }
        if (produce) { result = produce(plan); }
        if (!result.evidence && result.writeConfirmed && result.effect == EffectKnowledge::ConfirmedApplied) {
            if (result.assignedSubscription) { RecordWrite(plan, *result.assignedSubscription); }
            result.evidence = DiscoveryWriteEvidence {plan.call, plan.Columns(), 0};
        }
        if (!result.evidence && result.effect == EffectKnowledge::ConfirmedNotApplied) {
            result.evidence = DiscoveryWriteEvidence {plan.call, 0, plan.Columns()};
        }
        return result;
    }
    AccountStoreWriteResult WriteRemoval(const AccountRemovalPatch &) override { return CountUnsupportedWrite(); }
private:
    AccountStoreWriteResult CountUnsupportedWrite()
    {
        ++otherWrites;
        return {-1, false, true};
    }
};

class FakeAssignmentParameterPort final : public AssignmentParameterPort {
public:
    std::map<std::string, std::string> values {{kPrimary, "0"}, {kData, "0"},
        {kIccid, "previous"}, {kPreference, "false"}};
    std::vector<std::pair<std::string, std::string>> writes;
    std::function<AssignmentParameterResult(const std::string &)> writeResult;
    std::vector<C0ParameterOperation> originals;
    std::optional<C0ParameterEvidence> evidence;
    std::function<C0ParameterOutcome(const C0ParameterOperation &, AssignmentParameterResult)> classify;
    size_t evidenceReads {0};
    C0ParameterOutcome WriteC0Parameter(const C0ParameterOperation &operation, const std::string &key,
        const std::string &value) override
    {
        originals.push_back(operation);
        if (classify) { return classify(operation, Write(key, value)); }
        return AssignmentParameterPort::WriteC0Parameter(operation, key, value);
    }
    std::optional<C0ParameterEvidence> ReadC0ParameterEvidence(const C0ParameterOperation &) override
    {
        ++evidenceReads;
        return evidence;
    }
    AssignmentParameterResult Read(const std::string &key, const std::string &fallback,
        std::string &value) override
    { value = values.count(key) ? values[key] : fallback; return {0, true}; }
    AssignmentParameterResult Write(const std::string &key, const std::string &value) override
    {
        writes.emplace_back(key, value);
        const auto result = writeResult ? writeResult(key) : AssignmentParameterResult {0, true};
        if (result.callFinished && result.parameterResult == 0) { values[key] = value; }
        return result;
    }
};
class RecordingRadioExecutionPort final : public RadioExecutionPort {
public:
    unsigned switches {0};
    mutable std::function<void()> beforeRead;
    PrimaryRadioObservation ReadPrimaryRadioObservation(SlotId slot) const override
    {
        if (beforeRead) { const_cast<RecordingRadioExecutionPort *>(this)->beforeRead(); beforeRead = {}; }
        return {slot, slot == SlotId {1} ? 0 : 1, false, false, 9, true,
            PrimaryProtocolRouting {slot == SlotId {0} ? 100u : 200u,
                {{100, {0}, 8, RadioProtocolCapability {1, 0x22}},
                 {200, {1}, 9, RadioProtocolCapability {0, 0x11}}}}};
    }
    RadioSubmitDisposition SwitchPrimaryRadio(const RadioSwitchRequest &, const RadioSendQualification &) override
    { ++switches; return RadioSubmitDisposition::HandoffAccepted; }
    void EndLegacySenseSwitch(const StepRef &, const RadioDomainId &) override { ++switches; }
};
class FakeAssignmentRoleProviderPort final : public AssignmentRoleProviderPort {
public:
    bool independent {true};
    std::function<RoleProviderOutcome(const RoleProviderOperation &)> control;
    std::optional<RoleProviderEvidence> originalEvidence;
    std::mutex mutex;
    std::vector<std::pair<DefaultRole, int32_t>> writes;
    std::map<DefaultRole, int32_t> persisted;

    bool HasIndependentRoleTransactions() const override { return independent; }
    RoleProviderOutcome UpdateDefaultCard(const RoleProviderOperation &operation, std::string_view uri,
        const RoleProviderValues &values) override
    {
        EXPECT_EQ(uri, "datashare:///com.ohos.simability/sim/sim_info/set_card");
        EXPECT_EQ(values[0].first, "sim_id");
        EXPECT_EQ(values[1].first, "card_type");
        EXPECT_EQ(values[1].second, operation.role == DefaultRole::Voice ? 1 : 2);
        {
            std::lock_guard<std::mutex> lock(mutex);
            writes.emplace_back(operation.role, values[0].second);
        }
        const auto outcome = control ? control(operation) : RoleProviderOutcome {0, true, RoleProviderEffect::Applied};
        if (outcome.effect == RoleProviderEffect::Applied) {
            std::lock_guard<std::mutex> lock(mutex);
            persisted[operation.role] = values[0].second;
        }
        return outcome;
    }
    std::optional<RoleProviderEvidence> ReadRoleProviderEvidence(const RoleProviderOperation &) override
    {
        std::lock_guard<std::mutex> lock(mutex);
        return originalEvidence;
    }
};
class RecordingAssignmentOutputPort final : public AssignmentOutputPort {
public:
    std::vector<std::string> events;
    std::vector<std::pair<SlotId, SubscriptionId>> mainChanges;
    std::vector<std::pair<SlotId, SubscriptionId>> dataChanges;
    std::function<void()> onPrimaryPhaseDone;
    void PublishPrimaryPhase(bool done, bool) override
    {
        if (done && onPrimaryPhaseDone) { onPrimaryPhaseDone(); }
    }
    void PublishMainCardChanged(SlotId) override { events.emplace_back("primary"); }
    void PublishMainCardChanged(SlotId slot, SubscriptionId subscription) override
    {
        mainChanges.emplace_back(slot, subscription);
        PublishMainCardChanged(slot);
    }
    std::vector<std::pair<DefaultRole, std::optional<SubscriptionId>>> roleChanges;
    bool publishRole {true};
    bool PublishDefaultRoleChanged(DefaultRole role, std::optional<SubscriptionId> subscription) override
    {
        roleChanges.emplace_back(role, subscription);
        events.emplace_back(role == DefaultRole::Voice ? "voice" : "sms");
        return publishRole;
    }
    std::function<void(SubscriptionId)> onDataChanged;
    std::function<void(SlotId)> onDataBehavior;
    void ReportDefaultDataSelection(SlotId slot) override
    {
        events.emplace_back("data-behavior");
        dataBehavior.push_back(slot);
        if (onDataBehavior) { onDataBehavior(slot); }
    }
    std::vector<SlotId> dataBehavior;
    void PublishDefaultDataChanged(SlotId slot, SubscriptionId subscription) override
    {
        dataChanges.emplace_back(slot, subscription);
        events.emplace_back("data");
        if (onDataChanged) { onDataChanged(subscription); }
    }
};
class RecordingLegacyIntCompletionPort final : public LegacyIntCompletionPort {
public:
    std::vector<int32_t> results;
    std::function<void()> callback;
    void CompleteLegacyInt(const CompletionPlan &, int32_t result) override
    {
        results.push_back(result);
        if (callback) { callback(); }
    }
};

AccountRecord Account(SubscriptionId subscription, const std::string &iccid, bool active = true)
{
    AccountProjection current;
    current.active = active;
    current.legacyPosition = SlotId {subscription.legacySimId};
    AccountProjection historical = current;
    return {subscription, iccid, 1, current, historical};
}
CardDiscoveryObservation Discovery(int slot, uint64_t generation, const std::string &iccid)
{ return {{RuntimeEpoch {5, 9}, CardApplicationTarget {SlotId {slot}, "USIM"}, generation},
          generation + 10, iccid}; }
AccountDiscoveryStoreResult Stored(SubscriptionId subscription)
{ return {0, subscription, true, true, EffectKnowledge::ConfirmedApplied}; }

struct TopologyDiscoveryTestFixture {
    SlotCatalog catalog {{
        {SlotId {0}, EndpointKind::Physical, 1, RadioDomainId {"modem-1"}, VisibilityClass::Ordinary, false},
        {SlotId {1}, EndpointKind::Physical, 0, RadioDomainId {"modem-0"}, VisibilityClass::Ordinary, false}},
        {2, 2, 2, 2, 2}};
    FakeDiscoveryAccountStore accountStore;
    TopologyService topology {catalog, accountStore, RuntimeEpoch {5, 9}};
    FakeAssignmentParameterPort parameters;
    AssignmentStoreAdapter store {parameters};
    RecordingRadioExecutionPort radio;
    RecordingAssignmentOutputPort output;
    RecordingLegacyIntCompletionPort completion;
    AssignmentService service {catalog, store, radio, output, topology, completion, RuntimeEpoch {5, 9}};
    TopologyDiscoveryTestFixture()
    {
        topology.BindRolePlanner(service);
        EXPECT_TRUE(topology.AcceptSlotAssembly({1},true));
    }
};

struct PrimaryTopologyTestFixture {
    SlotCatalog catalog {{
        {SlotId {0}, EndpointKind::Physical, 1, RadioDomainId {"modem-1"}, VisibilityClass::Ordinary, false},
        {SlotId {1}, EndpointKind::Physical, 0, RadioDomainId {"modem-0"}, VisibilityClass::Ordinary, false}},
        {2, 2, 2, 2, 2}};
    StubRejectingAccountStore accountStore;
    TopologyService topology {catalog, accountStore, RuntimeEpoch {5, 9}};
    FakeAssignmentParameterPort parameters;
    AssignmentStoreAdapter store {parameters};
    RecordingRadioExecutionPort radio;
    RecordingAssignmentOutputPort output;
    RecordingLegacyIntCompletionPort completion;
    AssignmentService service {catalog, store, radio, output, topology, completion, RuntimeEpoch {5, 9}};
    uint64_t discoveryGeneration {0};
    BindingRef seed(int slot, SubscriptionId subscription, const std::string &iccid, bool active = true)
    {
        EXPECT_TRUE(topology.AcceptSlotAssembly(SlotId {slot}, true));
        auto binding = topology.AcceptStoredDiscovery(Discovery(slot, ++discoveryGeneration, iccid),
            Account(subscription, iccid, active), Stored(subscription));
        EXPECT_TRUE(binding.has_value());
        return binding.value_or(BindingRef {});
    }
};

SwitchPrimaryCommand Command(const BindingRef &binding, bool withBinding = true)
{
    return {SlotTarget {binding.slot}, true,
        {SynchronousCompletionRoute {SynchronousWaitRef {31}}, false}, std::nullopt,
        withBinding ? std::optional<BindingRef>{binding} : std::nullopt};
}
} // namespace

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
                         session->application.applicationKey, session->bindingGeneration}} : std::nullopt;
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

namespace {
class FakeRadioPlatformPort final : public RadioPlatformPort {
public:
    bool requiresDevice {false};
    SlotId primaryEndpoint {1};
    unsigned commands {0};
    RadioSubmitDisposition disposition {RadioSubmitDisposition::HandoffAccepted};
    std::optional<PrimaryProtocolRouting> routing;
    std::optional<std::pair<RadioSwitchRequest, uint64_t>> sent;
    std::vector<std::pair<RadioSwitchRequest, uint64_t>> history;
    std::function<void(const RadioSwitchRequest &)> beforeSendPermit;
    std::function<void()> beforeSubmitReturn;
    PrimaryRadioObservation ReadPrimaryRadioObservation(SlotId slot) const override
    { return {slot, slot == primaryEndpoint ? 0 : 1, requiresDevice, false, 7, true, routing}; }
    RadioSubmitResult SubmitPrimaryRadio(const RadioSwitchRequest &request, uint64_t token,
        const RadioSendPermit &permit) override
    {
        if (beforeSendPermit) { beforeSendPermit(request); }
        if (!routing || !request.member || std::none_of(routing->members.begin(), routing->members.end(),
            [&](const auto &member) { return member.MatchesRoute(*request.member); }) || !permit()) {
            return {RadioSubmitDisposition::ConfirmedNotSent, std::nullopt};
        }
        ++commands;
        sent.emplace(request, token);
        history.emplace_back(request, token);
        if (beforeSubmitReturn) { beforeSubmitReturn(); }
        return {disposition, static_cast<int32_t>(token)};
    }
    void EndLegacySenseSwitch(const StepRef &, const RadioDomainId &) override { ++commands; }
};

class FakeModuleOwnerScheduler final : public RetrySchedulerPort, public RadioOwnerDispatchPort {
public:
    bool defer {false};
    bool rejectOwnerPost {false};
    bool rejectRetryRegistration {false};
    bool failNextOwnerCancel {false};
    bool failNextOwnerPost {false};
    bool failNextOwnerPostAfterEnqueue {false};
    bool failNextSeal {false};
    mutable bool failNextOwnerAudit {false};
    std::function<void()> afterAudit;
    unsigned seals {0};
    unsigned cancels {0};
    std::optional<uint64_t> ScheduleRetry(const ScheduledRetryEvent &event, uint64_t delay,
        const std::weak_ptr<ScheduledRetrySink> &sink) override
    {
        std::lock_guard<std::mutex> guard(lock_);
        if (!audit_.accepting || (rejectRetryRegistration && event.purpose == ScheduledRetryEvent::Purpose::Retry)) {
            return std::nullopt;
        }
        const auto id = nextTask_++;
        scheduled_.push_back({id, clock_ + delay, event, sink});
        ++audit_.scheduled;
        return id;
    }
    bool CancelRetry(uint64_t id) override
    {
        std::lock_guard<std::mutex> guard(lock_);
        const auto found = std::find_if(scheduled_.begin(), scheduled_.end(), [id](const auto &task) {
            return task.id == id;
        });
        if (found == scheduled_.end()) { return false; }
        scheduled_.erase(found);
        ++audit_.cancelled;
        return true;
    }
    size_t CancelAllForOwner(RuntimeEpoch epoch, RequestOwner owner) override
    {
        std::lock_guard<std::mutex> guard(lock_);
        if (std::exchange(failNextOwnerCancel, false)) {
            throw std::runtime_error("Owner retry cancellation not completed");
        }
        ++cancels;
        const auto old = scheduled_.size();
        scheduled_.erase(std::remove_if(scheduled_.begin(), scheduled_.end(), [&](const auto &task) {
            return task.event.request.epoch == epoch && task.event.request.owner == owner;
        }), scheduled_.end());
        audit_.cancelled += old - scheduled_.size();
        return old - scheduled_.size();
    }
    void StopAcceptingAndCancel() override
    {
        std::lock_guard<std::mutex> guard(lock_);
        if (std::exchange(failNextSeal, false)) { throw std::runtime_error("scheduler seal not completed"); }
        ++seals;
        audit_.accepting = false;
        audit_.cancelled += scheduled_.size();
        scheduled_.clear();
    }
    RetrySchedulerAudit Audit() const override
    {
        RetrySchedulerAudit audit;
        {
            std::lock_guard<std::mutex> guard(lock_);
            audit = audit_;
            audit.pending = scheduled_.size();
        }
        if (afterAudit) { afterAudit(); }
        return audit;
    }
    void Advance(uint64_t milliseconds)
    {
        std::unique_lock<std::mutex> guard(lock_);
        clock_ += milliseconds;
        for (;;) {
            const auto due = std::find_if(scheduled_.begin(), scheduled_.end(), [&](const auto &task) {
                return task.due <= clock_;
            });
            if (due == scheduled_.end()) { return; }
            const auto task = *due;
            scheduled_.erase(due);
            ++audit_.running;
            guard.unlock();
            const auto sink = task.sink.lock();
            const bool delivered = sink && sink->AcceptScheduledC1Retry(task.event);
            guard.lock();
            --audit_.running;
            if (delivered) { ++audit_.delivered; } else { ++audit_.rejected; }
        }
    }
    bool PostRadioOwnerTask(std::function<void()> task) override
    {
        if (std::exchange(failNextOwnerPost, false)) {
            throw std::runtime_error("Owner queue unavailable before enqueue");
        }
        if (rejectOwnerPost) { return false; }
        if (defer) { ownerTasks_.push_back(std::move(task)); } else { task(); }
        if (std::exchange(failNextOwnerPostAfterEnqueue, false)) {
            throw std::runtime_error("Owner queue accepted original work without acknowledgment");
        }
        return true;
    }
    bool RadioOwnerCallbacksDrained() const override
    {
        if (std::exchange(failNextOwnerAudit, false)) { throw std::runtime_error("Owner audit unavailable"); }
        return ownerTasks_.empty() && ownerRunning_ == 0;
    }
    size_t PendingOwnerTasks() const { return ownerTasks_.size(); }
    void RunOwnerTasks()
    {
        while (!ownerTasks_.empty()) {
            auto task = std::move(ownerTasks_.front());
            ownerTasks_.pop_front();
            ++ownerRunning_;
            task();
            --ownerRunning_;
        }
    }
private:
    struct Task {
        uint64_t id;
        uint64_t due;
        ScheduledRetryEvent event;
        std::weak_ptr<ScheduledRetrySink> sink;
    };
    mutable std::mutex lock_;
    std::vector<Task> scheduled_;
    RetrySchedulerAudit audit_;
    uint64_t nextTask_ {1};
    uint64_t clock_ {0};
    std::deque<std::function<void()>> ownerTasks_;
    size_t ownerRunning_ {0};
};

struct ModuleTestPorts {
    std::shared_ptr<SlotCatalog> catalog = std::make_shared<SlotCatalog>(std::vector<SlotDescriptor> {
        {{0}, EndpointKind::Physical, 1, RadioDomainId {"m1"}, VisibilityClass::Ordinary, false},
        {{1}, EndpointKind::Physical, 0, RadioDomainId {"m0"}, VisibilityClass::Ordinary, false}},
        LegacyCapacityMeasures {2, 2, 2, 2, 2});
    std::shared_ptr<FakeAssignmentParameterPort> parameters = std::make_shared<FakeAssignmentParameterPort>();
    std::shared_ptr<FakeRadioPlatformPort> radio = std::make_shared<FakeRadioPlatformPort>();
    std::shared_ptr<RecordingAssignmentOutputPort> output = std::make_shared<RecordingAssignmentOutputPort>();
    std::shared_ptr<RecordingLegacyIntCompletionPort> completion = std::make_shared<RecordingLegacyIntCompletionPort>();
    std::shared_ptr<FakeModuleOwnerScheduler> dispatch = std::make_shared<FakeModuleOwnerScheduler>();
    std::shared_ptr<AccountStore> accountStore = std::make_shared<StubRejectingAccountStore>();
    CoreSimModulePorts Ports(std::shared_ptr<FakeAssignmentRoleProviderPort> provider = {})
    {
        // The adapter borrows the parameter port; keep the pair in one shared control block.
        struct AssignmentStoreTestPorts {
            AssignmentStoreTestPorts(std::shared_ptr<FakeAssignmentParameterPort> port, std::shared_ptr<FakeAssignmentRoleProviderPort> database)
                : parameters(std::move(port)), provider(std::move(database)), store(*parameters, provider.get()) {}
            std::shared_ptr<FakeAssignmentParameterPort> parameters;
            std::shared_ptr<FakeAssignmentRoleProviderPort> provider;
            AssignmentStoreAdapter store;
        };
        const auto adapter = std::make_shared<AssignmentStoreTestPorts>(parameters, std::move(provider));
        return {accountStore, std::shared_ptr<AssignmentStore>(adapter, &adapter->store),
            output, completion, radio, dispatch, dispatch, [](const ResourceKey &key, RuntimeEpoch epoch) {
                EXPECT_EQ(key.verifiedPhysicalDomain, "primary-shared");
                return InitialRecoveryEvidence {epoch, true, true};
            }};
    }
    const std::vector<ConfirmedSlotAccount> accounts {
        {{{0}, "USIM"}, 1, Account({40}, kRaw0), Stored({40})},
        {{{1}, "USIM"}, 1, Account({41}, kRaw1), Stored({41})}};
};
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.FactoryPublishesRealTopologyAndRunsC0
// business: Host 装配与生命周期 / Factory Publishes Real Topology And Runs C0
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: host_factory
// production_entry: CreateCoreSimModule
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: CreateCoreSimModule ⇢ 后续输入/回执：SimModule::StartPrimarySwitch → SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1}) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {0}) | EXPECT_EQ(input.radio->commands, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#CreateCoreSimModule
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, FactoryPublishesRealTopologyAndRunsC0)
{
    ModuleTestPorts input;
    auto result = CreateCoreSimModule(input.Ports(), input.catalog, input.accounts);
    ASSERT_TRUE(std::holds_alternative<CoreSimModuleHandle>(result));
    auto module = std::get<CoreSimModuleHandle>(std::move(result));
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    EXPECT_EQ(binding->subscription.legacySimId, 41);
    ASSERT_TRUE(module->ReadAccount({41}));
    EXPECT_EQ(module->Catalog().Slots().size(), 2u);
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    const auto request = module->StartPrimarySwitch(Command(*binding));
    ASSERT_TRUE(request);
    EXPECT_EQ(request->epoch, module->Epoch());
    EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1});
    EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1});
    EXPECT_EQ(input.parameters->values.at(kIccid), kEncoded1);
    EXPECT_EQ(input.output->events, (std::vector<std::string> {"primary", "data"}));
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {0});
    EXPECT_EQ(input.radio->commands, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    const std::weak_ptr<SimModule> weak = module;
    module.reset();
    EXPECT_TRUE(weak.expired());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.AlreadyPrimaryUsesLiveModemMappingAfterEndpointRemap
// business: Host 装配与生命周期 / Already Primary Uses Live Modem Mapping After Endpoint Remap
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(input.completion->results, (std::vector<int32_t> {0, -1})) | EXPECT_EQ(input.radio->commands, 0u) | EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {0})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, AlreadyPrimaryUsesLiveModemMappingAfterEndpointRemap)
{
    ModuleTestPorts input;
    input.radio->primaryEndpoint = {0};
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    const auto current = module->FindBinding({0});
    const auto previous = module->FindBinding({1});
    ASSERT_TRUE(current && previous);
    ASSERT_EQ(module->Catalog().Find({0})->rilInstance, 1);
    ASSERT_EQ(module->Catalog().Find({1})->rilInstance, 0);

    ASSERT_TRUE(module->StartPrimarySwitch(Command(*current)));
    ASSERT_TRUE(module->StartPrimarySwitch(Command(*previous)));

    EXPECT_EQ(input.completion->results, (std::vector<int32_t> {0, -1}));
    EXPECT_EQ(input.radio->commands, 0u);
    EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {0});
    EXPECT_EQ(input.parameters->values.at(kPrimary), "0");
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.StopRetriesAReportedSchedulerSealFailureBeforePostingOwnerClose
// business: Host 装配与生命周期 / Stop Retries A Reported Scheduler Seal Failure Before Posting Owner Close
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StopAcceptingAndDrain
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StopAcceptingAndDrain ⇢ 后续输入/回执：SimModule::StartPrimarySwitch
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(input.dispatch->PendingOwnerTasks(), 1u) | EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->cancels, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StopAcceptingAndDrain
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, StopRetriesAReportedSchedulerSealFailureBeforePostingOwnerClose)
{
    ModuleTestPorts input;
    input.dispatch->failNextSeal = true;
    input.dispatch->defer = true;
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    using Drain = SimModule::DrainResult;

    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    EXPECT_FALSE(module->StartPrimarySwitch(Command(*module->FindBinding({1}))));
    EXPECT_EQ(input.dispatch->seals, 0u);
    EXPECT_EQ(input.dispatch->PendingOwnerTasks(), 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->PendingOwnerTasks(), 1u);
    input.dispatch->RunOwnerTasks();
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 1u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.StopRetainsAcknowledgedSchedulerSealWhenRadioAuditFails
// business: Host 装配与生命周期 / Stop Retains Acknowledged Scheduler Seal When Radio Audit Fails
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StopAcceptingAndDrain
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(input.dispatch->cancels, 0u) | EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->cancels, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StopAcceptingAndDrain
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, StopRetainsAcknowledgedSchedulerSealWhenRadioAuditFails)
{
    ModuleTestPorts input;
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    input.dispatch->failNextOwnerAudit = true;
    using Drain = SimModule::DrainResult;

    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 1u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.StopRetriesUnpostedOwnerSealAfterDispatchException
// business: Host 装配与生命周期 / Stop Retries Unposted Owner Seal After Dispatch Exception
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StopAcceptingAndDrain
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(input.dispatch->cancels, 0u) | EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->cancels, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StopAcceptingAndDrain
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, StopRetriesUnpostedOwnerSealAfterDispatchException)
{
    ModuleTestPorts input;
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    input.dispatch->failNextOwnerPost = true;
    using Drain = SimModule::DrainResult;

    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 1u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.StopRetriesFailedCancellationFromDeferredOwnerSeal
// business: Host 装配与生命周期 / Stop Retries Failed Cancellation From Deferred Owner Seal
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StopAcceptingAndDrain
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(input.dispatch->PendingOwnerTasks(), 1u) | EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->cancels, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StopAcceptingAndDrain
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, StopRetriesFailedCancellationFromDeferredOwnerSeal)
{
    ModuleTestPorts input;
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    input.dispatch->defer = true;
    input.dispatch->failNextOwnerCancel = true;
    using Drain = SimModule::DrainResult;

    ASSERT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    ASSERT_EQ(input.dispatch->PendingOwnerTasks(), 1u);
    EXPECT_NO_THROW(input.dispatch->RunOwnerTasks());
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    EXPECT_EQ(input.dispatch->PendingOwnerTasks(), 1u);
    input.dispatch->RunOwnerTasks();
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 1u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.StopClaimsOwnerSealOnceWhenAcceptedPostThrows
// business: Host 装配与生命周期 / Stop Claims Owner Seal Once When Accepted Post Throws
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StopAcceptingAndDrain
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(input.dispatch->seals, 1u) | EXPECT_EQ(input.dispatch->cancels, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StopAcceptingAndDrain
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, StopClaimsOwnerSealOnceWhenAcceptedPostThrows)
{
    ModuleTestPorts input;
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    input.dispatch->defer = true;
    input.dispatch->failNextOwnerPostAfterEnqueue = true;
    using Drain = SimModule::DrainResult;

    ASSERT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    ASSERT_EQ(input.dispatch->PendingOwnerTasks(), 1u);
    ASSERT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    ASSERT_EQ(input.dispatch->PendingOwnerTasks(), 2u);
    input.dispatch->RunOwnerTasks();
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 1u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.MissingPortAndBadEvidenceNeverPublishAndReleasePartialGraph
// business: Host 装配与生命周期 / Missing Port And Bad Evidence Never Publish And Release Partial Graph
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: component_integration
// entry_type: host_factory
// production_entry: CreateCoreSimModule
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: CreateCoreSimModule
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(std::get<SimModuleInitFailure>(CreateCoreSimModule(std::move(ports), input.catalog, {})).stage, Stage::InitializeResources) | EXPECT_EQ(std::get<SimModuleInitFailure>(CreateCoreSimModule(std::move(ports), input.catalog, accounts)).stage, Stage::SeedAccount) | EXPECT_TRUE(input.parameters->writes.empty())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#CreateCoreSimModule
// coverage_boundary: Factory 失败路径无可用 SimModule；产品 Core/SA 组装及真实依赖不可用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, MissingPortAndBadEvidenceNeverPublishAndReleasePartialGraph)
{
    using Stage = SimModuleInitFailure::Stage;
    ModuleTestPorts input;
    auto ports = input.Ports();
    ports.output.reset();
    EXPECT_EQ(std::get<SimModuleInitFailure>(CreateCoreSimModule(std::move(ports), input.catalog, {})).stage,
        Stage::BindHostPorts);
    ports = input.Ports();
    ports.accountStore = std::make_shared<StubRejectingAccountStore>();
    const std::weak_ptr<AccountStore> released = ports.accountStore;
    ports.initialEvidence = [](const ResourceKey &, RuntimeEpoch epoch) {
        ++epoch[1];
        return InitialRecoveryEvidence {epoch, true, true};
    };
    EXPECT_EQ(std::get<SimModuleInitFailure>(CreateCoreSimModule(std::move(ports), input.catalog, {})).stage,
        Stage::InitializeResources);
    EXPECT_TRUE(released.expired());

    ports = input.Ports();
    ports.accountStore = std::make_shared<StubRejectingAccountStore>();
    const std::weak_ptr<AccountStore> seedFailed = ports.accountStore;
    auto accounts = input.accounts;
    accounts.back().stored.writeConfirmed = false;
    EXPECT_EQ(std::get<SimModuleInitFailure>(CreateCoreSimModule(std::move(ports), input.catalog, accounts)).stage,
        Stage::SeedAccount);
    EXPECT_TRUE(seedFailed.expired());
    EXPECT_TRUE(input.parameters->writes.empty());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.DeviceBranchesAreRejectedBeforeAnyWriteOrCommand
// business: Host 装配与生命周期 / Device Branches Are Rejected Before Any Write Or Command
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(input.parameters->writes.empty()) | EXPECT_EQ(input.radio->commands, 0u) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {-1})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, DeviceBranchesAreRejectedBeforeAnyWriteOrCommand)
{
    ModuleTestPorts input;
    input.radio->requiresDevice = true;
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    ASSERT_TRUE(module->StartPrimarySwitch(Command(*binding)));
    EXPECT_TRUE(input.parameters->writes.empty());
    EXPECT_TRUE(input.output->events.empty());
    EXPECT_EQ(input.radio->commands, 0u);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {-1});
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    ModuleTestPorts nextInput;
    auto next = std::get<CoreSimModuleHandle>(CreateCoreSimModule(nextInput.Ports(), nextInput.catalog, {}));
    EXPECT_NE(next->Epoch(), module->Epoch());
    EXPECT_EQ(next->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.ConcurrentStopDuringCompletionSealsOldEntryAndKeepsOriginalFrame
// business: Host 装配与生命周期 / Concurrent Stop During Completion Seals Old Entry And Keeps Original Frame
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(module->StartPrimarySwitch(command)) | EXPECT_FALSE(module->ReadC0Receipt()) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {0})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, ConcurrentStopDuringCompletionSealsOldEntryAndKeepsOriginalFrame)
{
    ModuleTestPorts input;
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    const auto command = Command(*binding);
    std::promise<void> entered;
    auto notification = entered.get_future();
    std::promise<void> release;
    auto released = release.get_future();
    input.completion->callback = [&] {
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
        const auto receipt = module->ReadC0Receipt();
        EXPECT_TRUE(receipt && receipt->outstanding == AssignmentService::C0Stage::Completion);
        entered.set_value();
        released.wait();
    };
    auto running = std::async(std::launch::async, [&] { return module->StartPrimarySwitch(command); });
    notification.wait();
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_FALSE(module->StartPrimarySwitch(command));
    EXPECT_EQ(input.dispatch->seals, 0u);
    release.set_value();
    EXPECT_TRUE(running.get());
    EXPECT_FALSE(module->ReadC0Receipt());
    input.dispatch->defer = true;
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    ASSERT_EQ(input.dispatch->PendingOwnerTasks(), 1u);
    input.dispatch->RunOwnerTasks();
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_EQ(input.dispatch->seals, 1u);
    EXPECT_EQ(input.dispatch->cancels, 1u);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {0});
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.UnknownParameterEffectRetainsOriginalResponsibility
// business: Host 装配与生命周期 / Unknown Parameter Effect Retains Original Responsibility
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: StubRejectingAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(input.completion->results.empty()) | EXPECT_FALSE(module->StartPrimarySwitch(Command(*binding))) | EXPECT_TRUE(*retained)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 Core/SA 组装、真实调度/存储/RIL
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, UnknownParameterEffectRetainsOriginalResponsibility)
{
    ModuleTestPorts input;
    input.parameters->writeResult = [](const std::string &key) {
        return key == kData ? AssignmentParameterResult {-1, false} : AssignmentParameterResult {0, true};
    };
    auto module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(input.Ports(), input.catalog, input.accounts));
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    const auto request = module->StartPrimarySwitch(Command(*binding));
    ASSERT_TRUE(request);
    const auto receipt = module->ReadC0Receipt();
    ASSERT_TRUE(receipt);
    EXPECT_EQ(receipt->request, *request);
    EXPECT_EQ(receipt->outstanding, AssignmentService::C0Stage::DataParameters);
    EXPECT_TRUE(input.completion->results.empty());
    EXPECT_EQ(input.output->events, std::vector<std::string> {"primary"});
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    EXPECT_FALSE(module->StartPrimarySwitch(Command(*binding)));
    const std::weak_ptr<SimModule> weak = module;
    module.reset();
    EXPECT_FALSE(weak.expired());
    // A process-lifetime host holds the deliberately unresolved graph for the test process.
    static const auto *const retained = new CoreSimModuleHandle(weak.lock());
    EXPECT_TRUE(*retained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Module.SharedResourceAllowsOnlyOneCompetingOwner
// business: Host 装配与生命周期 / Shared Resource Allows Only One Competing Owner
// preconditions: 通过 Factory 注入双槽目录和可控端口
// level: component_integration
// entry_type: direct_component
// production_entry: ResourceBarrier::Acquire
// production_source: device/resource/resource_barrier.cpp
// call_chain: ResourceBarrier::Acquire ⇢ 后续输入/回执：ResourceBarrier::AcceptInitialRecoveryEvidence
// test_doubles: 无
// assertions: ASSERT_TRUE(other) | EXPECT_TRUE(barrier.CancelConfirmedNotSent(*other)) | EXPECT_TRUE(barrier.CancelConfirmedNotSent(radioLease ? *radioLease : *cardLease))
// breakpoints: device/resource/resource_barrier.cpp#ResourceBarrier::Acquire
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Module, SharedResourceAllowsOnlyOneCompetingOwner)
{
    const RuntimeEpoch epoch {9, 3};
    const ResourceKey shared {"shared"};
    const ResourceKey independent {"independent"};
    ResourceBarrier barrier(epoch);
    ASSERT_TRUE(barrier.RegisterForInitialCheck(shared));
    ASSERT_TRUE(barrier.RegisterForInitialCheck(independent));
    ASSERT_TRUE(barrier.AcceptInitialRecoveryEvidence(shared, {epoch, true, true}));
    ASSERT_TRUE(barrier.AcceptInitialRecoveryEvidence(independent, {epoch, true, true}));
    const StepRef first {{1, epoch, RequestOwner::Assignment}, 1, 0};
    const StepRef second {{1, epoch, RequestOwner::ShowNumber}, 1, 0};
    std::promise<void> start;
    auto begin = start.get_future().share();
    auto caller = [&](StepRef owner) {
        begin.wait();
        return barrier.Acquire({shared}, owner);
    };
    auto radio = std::async(std::launch::async, caller, first);
    auto card = std::async(std::launch::async, caller, second);
    start.set_value();
    auto radioLease = radio.get();
    auto cardLease = card.get();
    ASSERT_NE(radioLease.has_value(), cardLease.has_value());
    const auto other = barrier.Acquire({independent}, radioLease ? second : first);
    ASSERT_TRUE(other);
    EXPECT_TRUE(barrier.CancelConfirmedNotSent(*other));
    EXPECT_TRUE(barrier.CancelConfirmedNotSent(radioLease ? *radioLease : *cardLease));
}

namespace {
class FakeAccountMetadataProviderPort final : public AccountMetadataProviderPort {
public:
    struct Write {
        AccountMetadataOperation operation;
        std::string selector;
        std::string predicate;
        std::string field;
        AccountMetadataValue value;
    };

    bool independent {true};
    std::function<AccountMetadataOutcome(const Write &)> respond;
    std::optional<AccountMetadataEvidence> evidence;
    std::function<ImsPreferenceRead(const std::string &)> readIms;

    bool HasIndependentMetadataFields() const override { return independent; }
    AccountMetadataOutcome UpdateAccountField(const AccountMetadataOperation &operation, std::string_view uri,
        std::string_view selector, const std::string &predicate, std::string_view field,
        const AccountMetadataValue &value) override
    {
        EXPECT_EQ(uri, "datashare:///com.ohos.simability/sim/sim_info");
        Write write {operation, std::string(selector), predicate, std::string(field), value};
        {
            std::lock_guard<std::mutex> guard(lock_);
            writes_.push_back(write);
        }
        const auto outcome = respond ? respond(write) :
            AccountMetadataOutcome {0, true, EffectKnowledge::ConfirmedApplied};
        if (field == "ims_switch" && outcome.callFinished && outcome.effect == EffectKnowledge::ConfirmedApplied) {
            SetImsValue(predicate, std::get<int32_t>(value));
        }
        return outcome;
    }
    ImsPreferenceRead QueryAccountField(std::string_view uri, std::string_view selector,
        const std::string &predicate, std::string_view field) override
    {
        EXPECT_EQ(uri, "datashare:///com.ohos.simability/sim/sim_info");
        EXPECT_EQ(selector, "icc_id");
        EXPECT_EQ(field, "ims_switch");
        {
            std::lock_guard<std::mutex> guard(lock_);
            reads_.push_back(predicate);
        }
        return readIms ? readIms(predicate) : StoredImsValue(predicate);
    }
    ImsPreferenceRead StoredImsValue(const std::string &iccid)
    {
        std::lock_guard<std::mutex> guard(lock_);
        const auto row = ims_.find(iccid);
        return row == ims_.end() ? ImsPreferenceRead {ImsPreferenceReadStatus::NoRow} :
            ImsPreferenceRead {ImsPreferenceReadStatus::Value, row->second};
    }
    void SetImsValue(const std::string &iccid, int32_t value)
    {
        std::lock_guard<std::mutex> guard(lock_);
        ims_.insert_or_assign(iccid, value);
    }
    std::vector<std::string> Reads()
    {
        std::lock_guard<std::mutex> guard(lock_);
        return reads_;
    }
    std::optional<AccountMetadataEvidence> ReadMetadataEvidence(const AccountMetadataOperation &) override
    { return evidence; }
    std::vector<Write> Writes()
    {
        std::lock_guard<std::mutex> guard(lock_);
        return writes_;
    }
private:
    std::mutex lock_;
    std::vector<Write> writes_;
    std::vector<std::string> reads_;
    std::map<std::string, int32_t> ims_;
};

struct MetadataStoreTestPorts {
    std::shared_ptr<FakeDiscoveryAccountStore> discovery;
    std::shared_ptr<FakeAccountMetadataProviderPort> provider;
    AccountStoreAdapter adapter;
};

struct LiveCardDiscoveryTestFixture {
    ModuleTestPorts input;
    std::shared_ptr<FakeDiscoveryAccountStore> store = std::make_shared<FakeDiscoveryAccountStore>();
    CoreSimModuleHandle module;

    explicit LiveCardDiscoveryTestFixture(std::shared_ptr<LegacyPrimaryHostPort> primaryHost = {},
        std::shared_ptr<SlotCatalog> catalog = {}, std::shared_ptr<FakeAssignmentRoleProviderPort> provider = {},
        std::shared_ptr<FakeAccountMetadataProviderPort> metadata = {},
        std::shared_ptr<LegacyNumberHostPort> numberHost = {}, std::shared_ptr<MsisdnPlatformPort> msisdn = {},
        std::shared_ptr<EfIoPort> efIo = {}, std::shared_ptr<PinIoPort> pinIo = {},
        std::shared_ptr<LegacyPinHostPort> pinHost = {})
    {
        if (catalog) { input.catalog = std::move(catalog); }
        store->persistRows = true;
        input.accountStore = store;
        if (metadata) {
            auto owner = std::make_shared<MetadataStoreTestPorts>(MetadataStoreTestPorts {
                store, metadata, AccountStoreAdapter(*store, *metadata)});
            input.accountStore = std::shared_ptr<AccountStore>(owner, &owner->adapter);
        }
        auto ports = input.Ports(std::move(provider));
        ports.primaryHost = std::move(primaryHost);
        ports.numberHost = std::move(numberHost);
        ports.msisdn = std::move(msisdn);
        ports.efIo = std::move(efIo);
        ports.pinIo = std::move(pinIo);
        ports.pinHost = std::move(pinHost);
        if (ports.efIo || ports.pinIo) {
            ports.initialEvidence = [](const ResourceKey &key, RuntimeEpoch epoch) {
                EXPECT_TRUE(key.verifiedPhysicalDomain == "primary-shared" ||
                    key.verifiedPhysicalDomain == "other-card-ef" || key.verifiedPhysicalDomain == "same-card-gid1");
                return InitialRecoveryEvidence {epoch, true, true};
            };
        }
        module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(std::move(ports), input.catalog, {}));
    }
};

class FaultInjectingAccountRolePlanningPort final : public AccountRolePlanningPort {
public:
    explicit FaultInjectingAccountRolePlanningPort(AssignmentService &owner) : owner_(owner) {}
    bool refuseFirstProjection {false};
    unsigned projectionAttempts {0};
    unsigned finalizations {0};

    std::optional<AccountRoleFragment> PrepareAccountRoleFragment(const AccountRolePlanningInput &input) override
    { return owner_.PrepareAccountRoleFragment(input); }
    bool StillOwnsInitialRoleReservation(const AccountRoleFragment &plan) const override
    { return owner_.StillOwnsInitialRoleReservation(plan); }
    bool AcceptDiscoveredRoleProjection(const AccountRoleFragment &plan, SubscriptionId assigned) override
    {
        ++projectionAttempts;
        if (std::exchange(refuseFirstProjection, false)) { return false; }
        return owner_.AcceptDiscoveredRoleProjection(plan, assigned);
    }
    bool FinalizeInitialRoleReservation(const AccountRoleFragment &plan,
        const InitialRoleFinalizationEvidence &evidence) override
    {
        const bool applied = owner_.FinalizeInitialRoleReservation(plan, evidence);
        return ++finalizations > 1 && applied;
    }
    void ConfirmInitialRoleReceipt(const AccountRoleFragment &plan,
        const InitialRoleFinalizationEvidence &evidence) override
    { owner_.ConfirmInitialRoleReceipt(plan, evidence); }
    uint64_t ReadRoleProjectionRevision(bool historical) const override
    { return owner_.ReadRoleProjectionRevision(historical); }
    void AcceptReloadedRoleProjectionSet(const RoleReloadDelivery &delivery) override
    { owner_.AcceptReloadedRoleProjectionSet(delivery); }
private:
    AssignmentService &owner_;
};
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding
// business: 账户发现及原回执核销 / Application Precedes Identity And Stale Promotion Cannot Create Binding
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.module->FindBinding({1})) | EXPECT_EQ(f.module->FindBinding({1})->subscription, SubscriptionId {41}) | EXPECT_EQ(f.store->writes, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, ApplicationPrecedesIdentityAndStalePromotionCannotCreateBinding)
{
    LiveCardDiscoveryTestFixture f;
    const CardApplicationTarget application {{1}, "USIM"};
    const auto first = f.module->ObserveCardApplication(application, 1);
    ASSERT_TRUE(first);
    EXPECT_EQ(f.module->ObserveCardApplication(application, 1), first);
    EXPECT_FALSE(f.module->ReadAccount({41}));
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_EQ(f.store->writes, 0u);

    const auto replacement = f.module->ObserveCardApplication(application, 2);
    ASSERT_TRUE(replacement);
    EXPECT_FALSE(f.module->ObserveVerifiedCard(application, 1, kRaw1));
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_EQ(f.store->writes, 0u);

    EXPECT_EQ(f.module->ObserveVerifiedCard(application, 2, kRaw1), replacement);
    ASSERT_TRUE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->FindBinding({1})->subscription, SubscriptionId {41});
    EXPECT_EQ(f.store->writes, 1u);
    EXPECT_FALSE(f.module->ObserveVerifiedCard(application, 2, kRaw1));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_FALSE(f.module->ObserveCardApplication(application, 3));
}

namespace {

struct IccidRecordsTestFixture {
    std::shared_ptr<FakeEfIoPort> io = std::make_shared<FakeEfIoPort>();
    LiveCardDiscoveryTestFixture live {{}, {}, {}, {}, {}, {}, io};
};
} // namespace

EfModuleTestFixture MakeEfModule(const std::shared_ptr<EfIoPort> &device)
{
    LiveCardDiscoveryTestFixture fixture {{}, {}, {}, {}, {}, {}, device};
    return {fixture.module, [store = fixture.store] { return std::pair {store->matches, store->writes}; }};
}

// SIM_TEST_FLOW_BEGIN
// id: AF2SharedIccid.IccidFullDecimalContract
// business: ICCID 完整值和十进制投影 / Iccid Full Decimal Contract
// preconditions: 受控 GET RESPONSE 及 READ BINARY
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: ASSERT_TRUE(records) | EXPECT_EQ(records->full, full) | EXPECT_EQ(records->decimal, decimal)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 EF 传输和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2SharedIccid, IccidFullDecimalContract)
{
    SimGuard::ExerciseIccidEfContract([&](const char *raw, const char *full, const char *decimal) {
        IccidRecordsTestFixture fixture;
        const auto &module = fixture.live.module;
        const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
        ASSERT_TRUE(session);
        ASSERT_TRUE(module->LoadIccid(*session));
        ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
        ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(1, raw)));
        const auto records = module->ReadIccidRecords(*session);
        ASSERT_TRUE(records);
        EXPECT_EQ(records->full, full);
        EXPECT_EQ(records->decimal, decimal);
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    });
}

// SIM_TEST_FLOW_BEGIN
// id: AF2EfRecords.RefreshIccidLeavesSameCardGid1AndNeighbourInFlight
// business: EF Records 隔离与加载 / Refresh Iccid Leaves Same Card Gid1 And Neighbour In Flight
// preconditions: 受控卡应用、EF 命令和带路由代次的回复
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_FALSE(module->ReadGid1Records(*current)) | EXPECT_TRUE(module->ReadIccidRecords(*current)) | EXPECT_TRUE(module->ReadIccidRecords(*neighbour))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 EF 传输和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2EfRecords, RefreshIccidLeavesSameCardGid1AndNeighbourInFlight)
{
    const auto io = std::make_shared<FakeEfIoPort>(true);
    LiveCardDiscoveryTestFixture fixture {{}, {}, {}, {}, {}, {}, io};
    const auto module = fixture.module;
    const auto current = module->ObserveCardApplication({{1}, "USIM"}, 1);
    const auto neighbour = module->ObserveCardApplication({{0}, "SIM"}, 1);
    ASSERT_TRUE(current && neighbour);
    fixture.store->produceStore = [](const auto &plan) {
        return Stored({plan.accountFields.legacyPosition.legacySlotId == 0 ? 40 : 41});
    };
    ASSERT_TRUE(module->LoadIccid(*current));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(io->Reply(0, kIccidMetadata)));
    ASSERT_TRUE(module->LoadGid1(*current));
    ASSERT_TRUE(module->AcceptGid1IoEvidence(io->Reply(2, kGid1Metadata)));
    ASSERT_TRUE(module->LoadIccid(*neighbour));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(io->Reply(4, kIccidMetadata)));
    ASSERT_EQ(io->commands.size(), 6u);
    EXPECT_EQ(io->commands[1].first.session, *current);
    EXPECT_EQ(io->commands[3].first.session, *current);
    EXPECT_EQ(io->commands[5].first.session, *neighbour);
    EXPECT_EQ(io->commands[3].second.code, EfIoCommand::Code::ReadBinary);
    EXPECT_EQ(io->commands[3].second.fileId, 0x6f3e);
    EXPECT_EQ(io->commands[3].second.path, "3F007FFF");
    EXPECT_EQ(io->commands[3].second.size, 2u);
    EXPECT_EQ(fixture.store->writes, 0u);

    ASSERT_TRUE(module->RefreshIccid(*current));
    const auto gid = io->Reply(3, "A0fe");
    EXPECT_FALSE(module->AcceptIccidIoEvidence(gid));
    EXPECT_TRUE(module->AcceptGid1IoEvidence(gid));
    EXPECT_EQ(module->ReadGid1Records(*current), "A0fe");
    EXPECT_FALSE(module->ReadGid1Records(*neighbour));
    EXPECT_EQ(fixture.store->writes, 0u);

    EXPECT_TRUE(module->AcceptIccidIoEvidence(io->Reply(5, "980000000000000000F2")));
    ASSERT_TRUE(module->ReadIccidRecords(*neighbour));
    EXPECT_EQ(module->ReadIccidRecords(*neighbour)->decimal, "8900000000000000002");
    EXPECT_TRUE(module->FindBinding({0}));
    const auto obsolete = io->Reply(1, kFirstRawIccid);
    EXPECT_TRUE(module->AcceptIccidIoEvidence(obsolete));
    EXPECT_FALSE(module->AcceptIccidIoEvidence(obsolete));
    EXPECT_FALSE(module->ReadIccidRecords(*current));
    EXPECT_FALSE(module->FindBinding({1}));

    ASSERT_TRUE(module->LoadIccid(*current));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(io->Reply(6, kIccidMetadata)));
    const auto malformed = io->Reply(7, "ZZ");
    EXPECT_TRUE(module->AcceptIccidIoEvidence(malformed));
    EXPECT_FALSE(module->AcceptIccidIoEvidence(malformed));
    EXPECT_FALSE(module->ReadIccidRecords(*current));
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_EQ(module->ReadGid1Records(*current), "A0fe");

    ASSERT_TRUE(module->LoadIccid(*current));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(io->Reply(8, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(io->Reply(9, kFirstRawIccid)));
    EXPECT_EQ(fixture.store->writes, 2u);
    EXPECT_TRUE(module->FindBinding({1}));
    EXPECT_EQ(module->ReadGid1Records(*current), "A0fe");
    EXPECT_TRUE(module->RefreshGid1(*current));
    EXPECT_FALSE(module->ReadGid1Records(*current));
    EXPECT_TRUE(module->ReadIccidRecords(*current));
    EXPECT_TRUE(module->ReadIccidRecords(*neighbour));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2EfRecords.OriginalRouteRevisionGatesReadBinaryAndGid1FailureClearsItsField
// business: EF Records 隔离与加载 / Original Route Revision Gates Read Binary And Gid1 Failure Clears Its Field
// preconditions: 受控卡应用、EF 命令和带路由代次的回复
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadGid1 → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptGid1IoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->ReadGid1Records(*session), "ABc0") | EXPECT_FALSE(module->FindBinding({1})) | EXPECT_EQ(fixture.store->writes, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 EF 传输和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2EfRecords, OriginalRouteRevisionGatesReadBinaryAndGid1FailureClearsItsField)
{
    const auto io = std::make_shared<FakeEfIoPort>(true);
    LiveCardDiscoveryTestFixture fixture {{}, {}, {}, {}, {}, {}, io};
    const auto module = fixture.module;
    const auto session = module->ObserveCardApplication({{1}, "SIM"}, 1);
    ASSERT_TRUE(session);
    ASSERT_TRUE(module->LoadGid1(*session));
    ASSERT_EQ(io->commands.size(), 1u);
    EXPECT_EQ(io->commands.front().second.path, "3F007F20");
    ++io->routeRevision;
    EXPECT_TRUE(module->AcceptGid1IoEvidence(io->Reply(0, kGid1Metadata)));
    EXPECT_EQ(io->commands.size(), 1u);
    EXPECT_FALSE(module->ReadGid1Records(*session));

    ASSERT_TRUE(module->LoadGid1(*session));
    ASSERT_TRUE(module->AcceptGid1IoEvidence(io->Reply(1, kGid1Metadata)));
    ASSERT_TRUE(module->AcceptGid1IoEvidence(io->Reply(2, "ABc0")));
    EXPECT_EQ(module->ReadGid1Records(*session), "ABc0");
    ASSERT_TRUE(module->LoadGid1(*session));
    ASSERT_TRUE(module->AcceptGid1IoEvidence(io->Reply(3, kGid1Metadata)));
    auto failure = io->Reply(4, "");
    failure.effect = EffectKnowledge::ConfirmedNotApplied;
    failure.legacyWaitSucceeded = false;
    EXPECT_TRUE(module->AcceptGid1IoEvidence(failure));
    EXPECT_FALSE(module->AcceptGid1IoEvidence(failure));
    EXPECT_FALSE(module->ReadGid1Records(*session));
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_EQ(fixture.store->writes, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.PreIdentityApplicationReadsRawEfAndDiscoversOneAccount
// business: ICCID 会话、加载与账户发现 / Pre Identity Application Reads Raw Ef And Discovers One Account
// preconditions: 只观察卡应用，不提供可信 ICCID；交付两阶段 EF 响应
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead → TopologyService::RegisterCardDiscoveryObservation → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: 校验 GET RESPONSE/READ BINARY 的原请求关联、解码 ICCID、生产 Records 与 Binding、一次 Store 写入
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication | card/records/ef_records_runtime.cpp#EfRecordsRuntime::Load | card/records/load_session.cpp#LoadSession::AddMember | card/records/ef_records_runtime.cpp#EfRecordsRuntime::AcceptRead | card/records/load_session.cpp#LoadSession::TryConsumeRead
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, PreIdentityApplicationReadsRawEfAndDiscoversOneAccount)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    ASSERT_FALSE(module->FindBinding({1}));
    const auto request = module->LoadIccid(*session);
    ASSERT_TRUE(request);
    ASSERT_EQ(fixture.io->commands.size(), 1u);
    const auto [getTicket, getCommand] = fixture.io->commands.front();
    EXPECT_EQ(getTicket.step.request, *request);
    EXPECT_EQ(getTicket.session, *session);
    EXPECT_EQ(getCommand.code, EfIoCommand::Code::GetResponse);
    EXPECT_EQ(getCommand.fileId, 0x2fe2);
    EXPECT_EQ(getCommand.path, "3F00");
    EXPECT_EQ(getCommand.size, 15);

    const auto metadata = fixture.io->Reply(0, kIccidMetadata);
    ASSERT_TRUE(module->AcceptIccidIoEvidence(metadata));
    ASSERT_EQ(fixture.io->commands.size(), 2u);
    const auto [readTicket, readCommand] = fixture.io->commands.back();
    EXPECT_EQ(readTicket.step.request, *request);
    EXPECT_NE(readTicket.fence, getTicket.fence);
    EXPECT_EQ(readCommand.code, EfIoCommand::Code::ReadBinary);
    EXPECT_EQ(readCommand.size, 10);
    EXPECT_FALSE(module->ReadIccidRecords(*session));
    EXPECT_FALSE(module->AcceptIccidIoEvidence(metadata));

    const auto reply = fixture.io->Reply(1, kFirstRawIccid);
    ASSERT_TRUE(module->AcceptIccidIoEvidence(reply));
    ASSERT_FALSE(module->AcceptIccidIoEvidence(reply));
    const auto record = module->ReadIccidRecords(*session);
    ASSERT_TRUE(record);
    EXPECT_EQ(record->full, "8900000000000000001F");
    EXPECT_EQ(record->decimal, "8900000000000000001");
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    EXPECT_EQ(binding->subscription, SubscriptionId {41});
    EXPECT_EQ(fixture.live.store->rows.count(record->full), 1u);
    EXPECT_EQ(fixture.live.store->writes, 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.InlineRepliesRetainEachOriginalIoStep
// business: ICCID 会话、加载与账户发现 / Inline Replies Retain Each Original Io Step
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(fixture.io->commands[1].first.step.request, *request) | EXPECT_TRUE(module->ReadIccidRecords(*session)) | EXPECT_EQ(fixture.live.store->writes, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, InlineRepliesRetainEachOriginalIoStep)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "SIM"}, 1);
    ASSERT_TRUE(session);
    fixture.io->replyInline = [&](const CardCommandEvidence &reply) {
        EXPECT_TRUE(module->AcceptIccidIoEvidence(reply));
    };
    const auto request = module->LoadIccid(*session);
    ASSERT_TRUE(request);
    ASSERT_EQ(fixture.io->commands.size(), 2u);
    EXPECT_EQ(fixture.io->commands[0].first.step.request, *request);
    EXPECT_EQ(fixture.io->commands[1].first.step.request, *request);
    EXPECT_TRUE(module->ReadIccidRecords(*session));
    EXPECT_EQ(fixture.live.store->writes, 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.FailedAndMalformedRepliesCannotCreateBinding
// business: ICCID 会话、加载与账户发现 / Failed And Malformed Replies Cannot Create Binding
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_FALSE(module->ReadIccidRecords(*session)) | EXPECT_FALSE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, FailedAndMalformedRepliesCannotCreateBinding)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);

    ASSERT_TRUE(module->LoadIccid(*session));
    auto failed = fixture.io->Reply(0, kIccidMetadata);
    failed.effect = EffectKnowledge::ConfirmedNotApplied;
    failed.legacyWaitSucceeded = false;
    EXPECT_TRUE(module->AcceptIccidIoEvidence(failed));
    EXPECT_FALSE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    ASSERT_EQ(fixture.io->commands.size(), 1u);

    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(1, kIccidMetadata)));
    EXPECT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(2, "980")));
    EXPECT_FALSE(module->ReadIccidRecords(*session));

    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(3, kIccidMetadata)));
    EXPECT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(4, std::string(20, 'F'))));
    EXPECT_FALSE(module->ReadIccidRecords(*session));
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_EQ(fixture.live.store->writes, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.RefreshRejectsOldReadAndLeavesNeighbourRunning
// business: ICCID 会话、加载与账户发现 / Refresh Rejects Old Read And Leaves Neighbour Running
// preconditions: 两个独立卡应用会话各接收 GET RESPONSE，刷新槽 1 后交付原 READ BINARY
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit ⇢ 刷新使用 SimModule::RefreshIccid → EfRecordsRuntime::Refresh → LoadSession::InvalidateAffectedReadMembers ⇢ 原/邻槽/重载回执：SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead → TopologyService::RegisterCardDiscoveryObservation → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: 旧回执不发布 Records/Binding，邻槽完成，槽 1 重载后建立 Binding，Store 共写两次，Drain 完成
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication | card/records/ef_records_runtime.cpp#EfRecordsRuntime::Load | card/records/load_session.cpp#LoadSession::AddMember | card/records/ef_records_runtime.cpp#EfRecordsRuntime::AcceptRead | card/records/load_session.cpp#LoadSession::TryConsumeRead
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, RefreshRejectsOldReadAndLeavesNeighbourRunning)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto old = module->ObserveCardApplication({{1}, "USIM"}, 1);
    const auto peer = module->ObserveCardApplication({{0}, "SIM"}, 1);
    ASSERT_TRUE(old && peer);
    fixture.live.store->produceStore = [](const auto &plan) {
        return Stored({plan.accountFields.legacyPosition.legacySlotId == 0 ? 40 : 41});
    };
    ASSERT_TRUE(module->LoadIccid(*old));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    ASSERT_TRUE(module->LoadIccid(*peer));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(2, kIccidMetadata)));
    ASSERT_TRUE(module->RefreshIccid(*old));

    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(1, kFirstRawIccid)));
    EXPECT_FALSE(module->ReadIccidRecords(*old));
    EXPECT_FALSE(module->FindBinding({1}));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(3, "980000000000000000F2")));
    ASSERT_TRUE(module->ReadIccidRecords(*peer));
    EXPECT_EQ(module->ReadIccidRecords(*peer)->decimal, "8900000000000000002");

    ASSERT_TRUE(module->LoadIccid(*old));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(4, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(5, kFirstRawIccid)));
    EXPECT_TRUE(module->FindBinding({1}));
    EXPECT_EQ(fixture.live.store->writes, 2u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.RefreshAfterGetResponseHandoffPreventsOldReadBinary
// business: ICCID 会话、加载与账户发现 / Refresh After Get Response Handoff Prevents Old Read Binary
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available) | EXPECT_FALSE(module->ReadIccidRecords(*session)) | EXPECT_EQ(fixture.live.store->writes, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, RefreshAfterGetResponseHandoffPreventsOldReadBinary)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->RefreshIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    EXPECT_EQ(fixture.io->commands.size(), 1u);
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    EXPECT_FALSE(module->ReadIccidRecords(*session));
    EXPECT_EQ(fixture.live.store->writes, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.RefreshRevokesOriginalProviderMatchBeforeItsWrite
// business: ICCID 会话、加载与账户发现 / Refresh Revokes Original Provider Match Before Its Write
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(fixture.live.store->writes, 0u) | EXPECT_TRUE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, RefreshRevokesOriginalProviderMatchBeforeItsWrite)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    fixture.live.store->beforeMatchReturn = [&](DiscoveryCallRef) {
        EXPECT_TRUE(module->RefreshIccid(*session));
    };

    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(1, kFirstRawIccid)));
    EXPECT_FALSE(module->ReadIccidRecords(*session));
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_EQ(fixture.live.store->writes, 0u);

    fixture.live.store->beforeMatchReturn = {};
    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(2, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(3, kFirstRawIccid)));
    EXPECT_TRUE(module->FindBinding({1}));
    EXPECT_EQ(fixture.live.store->writes, 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.FreshReadCanDiscoverAfterPriorMatchReleasesSameIdentity
// business: ICCID 会话、加载与账户发现 / Fresh Read Can Discover After Prior Match Releases Same Identity
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_FALSE(module->FindBinding({1})) | EXPECT_TRUE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, FreshReadCanDiscoverAfterPriorMatchReleasesSameIdentity)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    bool reloadedDuringMatch = false;
    fixture.live.store->beforeMatchReturn = [&](DiscoveryCallRef) {
        if (reloadedDuringMatch) { return; }
        reloadedDuringMatch = true;
        ASSERT_TRUE(module->RefreshIccid(*session));
        ASSERT_TRUE(module->LoadIccid(*session));
        ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(2, kIccidMetadata)));
        ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(3, kFirstRawIccid)));
        EXPECT_FALSE(module->FindBinding({1}));
    };

    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(1, kFirstRawIccid)));
    EXPECT_TRUE(reloadedDuringMatch);
    EXPECT_FALSE(module->FindBinding({1}));

    fixture.live.store->beforeMatchReturn = {};
    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(4, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(5, kFirstRawIccid)));
    EXPECT_TRUE(module->FindBinding({1}));
    EXPECT_EQ(fixture.live.store->writes, 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.PaddedEfRetainsIdentityAlreadyReadFromCardState
// business: ICCID 会话、加载与账户发现 / Padded Ef Retains Identity Already Read From Card State
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->FindBinding({1})->subscription, bound->subscription) | EXPECT_EQ(module->FindBinding({1})->bindingRevision, bound->bindingRevision) | EXPECT_EQ(fixture.live.store->writes, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, PaddedEfRetainsIdentityAlreadyReadFromCardState)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1);
    ASSERT_TRUE(session);
    const auto bound = module->FindBinding({1});
    ASSERT_TRUE(bound);
    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(1, kFirstRawIccid)));
    const auto records = module->ReadIccidRecords(*session);
    ASSERT_TRUE(records);
    EXPECT_EQ(records->full, "8900000000000000001F");
    EXPECT_EQ(records->decimal, kRaw1);
    EXPECT_EQ(module->FindBinding({1})->subscription, bound->subscription);
    EXPECT_EQ(module->FindBinding({1})->bindingRevision, bound->bindingRevision);
    EXPECT_EQ(fixture.live.store->writes, 1u);
    EXPECT_EQ(fixture.live.store->rows.count(kRaw1), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.ConflictingIdentityInOneApplicationCannotReplaceRecordsOrBinding
// business: ICCID 会话、加载与账户发现 / Conflicting Identity In One Application Cannot Replace Records Or Binding
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->FindBinding({1})->subscription, bound->subscription) | EXPECT_EQ(module->FindBinding({1})->bindingRevision, bound->bindingRevision) | EXPECT_EQ(fixture.live.store->writes, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, ConflictingIdentityInOneApplicationCannotReplaceRecordsOrBinding)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(1, kFirstRawIccid)));
    const auto bound = module->FindBinding({1});
    ASSERT_TRUE(bound);
    ASSERT_TRUE(module->RefreshIccid(*session));

    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(2, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(3, "980000000000000000F2")));
    EXPECT_FALSE(module->ReadIccidRecords(*session));
    ASSERT_TRUE(module->FindBinding({1}));
    EXPECT_EQ(module->FindBinding({1})->subscription, bound->subscription);
    EXPECT_EQ(module->FindBinding({1})->bindingRevision, bound->bindingRevision);
    EXPECT_EQ(fixture.live.store->writes, 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.ContradictoryEarlyReplyKeepsOriginalDeviceResponsibility
// business: ICCID 会话、加载与账户发现 / Contradictory Early Reply Keeps Original Device Responsibility
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(fixture.io->commands.size(), 1u) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, ContradictoryEarlyReplyKeepsOriginalDeviceResponsibility)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    fixture.io->handoffAccepted = false;
    fixture.io->replyInline = [&](const CardCommandEvidence &reply) {
        EXPECT_TRUE(module->AcceptIccidIoEvidence(reply));
    };

    ASSERT_TRUE(module->LoadIccid(*session));
    EXPECT_EQ(fixture.io->commands.size(), 1u);
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    auto proof = fixture.io->Reply(0, kIccidMetadata);
    proof.currentStateVerified = true;
    EXPECT_TRUE(module->AcceptIccidIoEvidence(proof));
    EXPECT_EQ(fixture.io->commands.size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.ReplacedApplicationCannotPublishOldIdentity
// business: ICCID 会话、加载与账户发现 / Replaced Application Cannot Publish Old Identity
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → DecodeIccid → CardObservationRuntime::PublishRecordIdentity → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->ReadIccidRecords(*replaced)->decimal, "8900000000000000002") | EXPECT_TRUE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, ReplacedApplicationCannotPublishOldIdentity)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto original = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(original);
    ASSERT_TRUE(module->LoadIccid(*original));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    const auto replaced = module->ObserveCardApplication({{1}, "USIM"}, 2);
    ASSERT_TRUE(replaced);

    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(1, kFirstRawIccid)));
    EXPECT_FALSE(module->ReadIccidRecords(*original));
    EXPECT_FALSE(module->ReadIccidRecords(*replaced));
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_EQ(fixture.live.store->writes, 0u);

    ASSERT_TRUE(module->LoadIccid(*replaced));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(2, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(3, "980000000000000000F2")));
    ASSERT_TRUE(module->ReadIccidRecords(*replaced));
    EXPECT_EQ(module->ReadIccidRecords(*replaced)->decimal, "8900000000000000002");
    EXPECT_TRUE(module->FindBinding({1}));
    EXPECT_EQ(fixture.live.store->writes, 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.LateProofAfterUnknownReadClosesResourceWithoutPublishing
// business: ICCID 会话、加载与账户发现 / Late Proof After Unknown Read Closes Resource Without Publishing
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence → EfRecordsRuntime::AcceptRead → LoadSession::TryConsumeRead
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_FALSE(module->ReadIccidRecords(*session)) | EXPECT_FALSE(module->FindBinding({1})) | EXPECT_EQ(fixture.live.store->writes, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, LateProofAfterUnknownReadClosesResourceWithoutPublishing)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    auto early = fixture.io->Reply(1, "");
    early.effect = EffectKnowledge::Unknown;
    early.commandEnded = false;
    early.resourceReusable = false;
    early.legacyWaitSucceeded = false;
    ASSERT_TRUE(module->AcceptIccidIoEvidence(early));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    EXPECT_FALSE(module->ReadIccidRecords(*session));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);

    auto late = fixture.io->Reply(1, kFirstRawIccid);
    EXPECT_FALSE(module->AcceptIccidIoEvidence(late));
    late.currentStateVerified = true;
    EXPECT_TRUE(module->AcceptIccidIoEvidence(late));
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_EQ(fixture.live.store->writes, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Iccid.StopRetainsOriginalGetResponseAndRejectsContinuation
// business: ICCID 会话、加载与账户发现 / Stop Retains Original Get Response And Rejects Continuation
// preconditions: 受控应用代次及 EF 命令证据
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveCardApplication
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveCardApplication → CardObservationRuntime::ObserveCardApplication → SessionRegistry::PublishApplicationSession ⇢ 后续输入/回执：SimModule::LoadIccid → EfRecordsRuntime::Load → LoadSession::AddMember → EfRecordsRuntime::Submit → CardCommandTransport::Submit → SimModule::AcceptIccidIoEvidence → SimModule::AcceptEfIoEvidence → CardCommandTransport::AcceptEvidence
// test_doubles: FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(fixture.io->commands.size(), 1u) | EXPECT_EQ(fixture.live.store->writes, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveCardApplication
// coverage_boundary: 真实 ICCID EF 传输、外部卡状态源和 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Iccid, StopRetainsOriginalGetResponseAndRejectsContinuation)
{
    IccidRecordsTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    ASSERT_TRUE(module->LoadIccid(*session));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    EXPECT_FALSE(module->LoadIccid(*session));
    EXPECT_TRUE(module->AcceptIccidIoEvidence(fixture.io->Reply(0, kIccidMetadata)));
    EXPECT_EQ(fixture.io->commands.size(), 1u);
    EXPECT_EQ(fixture.live.store->writes, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.LiveCardDiscoveryCreatesAccountAndBinding
// business: 账户发现及原回执核销 / Live Card Discovery Creates Account And Binding
// preconditions: 空账户图，槽 1 的 USIM 上传已确认 ICCID，Store 分配稀疏订阅 41
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → TopologyService::RegisterCardDiscoveryObservation → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery → AssignmentService::AcceptDiscoveredRoleProjection → BindingIndex::PrepareBinding → AccountRegistry::PublishDiscovery → BindingIndex::PublishBinding
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: Store 插入一次，生产当前/历史 Account 与 Binding 指向 41，角色回执完成，Drain 成功
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard | account/topology_service.cpp#TopologyService::DiscoverAccount | account/topology_service.cpp#TopologyService::ContinueDiscovery
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, LiveCardDiscoveryCreatesAccountAndBinding)
{
    LiveCardDiscoveryTestFixture f;
    ASSERT_FALSE(f.module->FindBinding({1}));
    ASSERT_TRUE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    EXPECT_EQ(f.store->writes, 1u);
    EXPECT_EQ(f.store->rows.at(kRaw1).subscription.legacySimId, 41);
    EXPECT_EQ(f.store->inserts, 1u);
    ASSERT_TRUE(f.module->ReadAccount({41}));
    ASSERT_TRUE(f.module->ReadAccount({41}, AccountReadView::Historical));
    ASSERT_TRUE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->FindBinding({1})->subscription.legacySimId, 41);
    EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u);
    const auto roles = f.module->ReadConfirmedDiscoveryRoles({41});
    ASSERT_TRUE(roles);
    EXPECT_TRUE(roles->call == f.store->lastPlan->call);
    EXPECT_FALSE(roles->stored.mainCardColumn);
    EXPECT_FALSE(roles->historicalOnly);
    EXPECT_FALSE(f.module->ReadDiscoveryReceipt(f.store->lastPlan->call));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.CompleteColumnEvidenceStillNeedsOriginalSubscriptionAfterStop
// business: 账户发现及原回执核销 / Complete Column Evidence Still Needs Original Subscription After Stop
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(f.module->FindBinding({1})) | EXPECT_EQ(f.module->FindBinding({1})->subscription, SubscriptionId {41}) | EXPECT_EQ(f.store->writes, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, CompleteColumnEvidenceStillNeedsOriginalSubscriptionAfterStop)
{
    LiveCardDiscoveryTestFixture f;
    f.store->stored = {0, {}, true, true, EffectKnowledge::ConfirmedApplied};
    ASSERT_TRUE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    ASSERT_TRUE(f.store->lastPlan);
    const auto original = *f.store->lastPlan;
    const auto receipt = f.module->ReadDiscoveryReceipt(original.call);
    ASSERT_TRUE(receipt);
    EXPECT_EQ(receipt->applied, original.Columns());
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);

    f.store->originalEvidence[original.call.admission] = {0, SubscriptionId {41}, true, true,
        EffectKnowledge::ConfirmedApplied, DiscoveryWriteEvidence {original.call, original.Columns(), 0}};
    EXPECT_TRUE(f.module->ReconcileDiscovery(original.call));
    ASSERT_TRUE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->FindBinding({1})->subscription, SubscriptionId {41});
    EXPECT_EQ(f.store->writes, 1u);
    EXPECT_FALSE(f.module->ReconcileDiscovery(original.call));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.KnownCardReinsertKeepsIdentityAndRejectsDuplicateAndOldSource
// business: 账户发现及原回执核销 / Known Card Reinsert Keeps Identity And Rejects Duplicate And Old Source
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(f.module->FindBinding({1})->subscription.legacySimId, 77) | EXPECT_EQ(f.store->writes, 2u) | EXPECT_FALSE(f.store->lastPlan->roleFields.includeInStorage)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, KnownCardReinsertKeepsIdentityAndRejectsDuplicateAndOldSource)
{
    LiveCardDiscoveryTestFixture f;
    f.store->rows.emplace(kRaw1, AccountStorageRow {{77}, kRaw1, SlotId {1}, u"known", u"22", true, 3, {}});
    f.store->stored.assignedSubscription = SubscriptionId {77};
    auto first = f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1);
    ASSERT_TRUE(first);
    const auto old = f.module->FindBinding({1});
    ASSERT_TRUE(old);
    EXPECT_TRUE(f.module->ReadAccount({77})->displayName == u"known");
    EXPECT_FALSE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    EXPECT_FALSE(f.module->ObserveVerifiedCard({{1}, "ISIM"}, 1, "other-application"));
    EXPECT_TRUE(f.module->InvalidateVerifiedCard({f.module->Epoch(), {{1}, "ISIM"}, 1}));
    EXPECT_EQ(f.module->FindBinding({1})->bindingRevision, old->bindingRevision);
    EXPECT_TRUE(f.module->InvalidateVerifiedCard(*first));
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_TRUE(f.module->ReadAccount({77}, AccountReadView::Historical));
    ASSERT_TRUE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 2, kRaw1));
    ASSERT_TRUE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->FindBinding({1})->bindingRevision, old->bindingRevision + 2);
    EXPECT_FALSE(f.module->InvalidateVerifiedCard(*first));
    EXPECT_EQ(f.module->FindBinding({1})->subscription.legacySimId, 77);
    EXPECT_EQ(f.store->writes, 2u);
    EXPECT_EQ(f.store->inserts, 0u);
    EXPECT_FALSE(f.store->lastPlan->roleFields.includeInStorage);
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.WrongProofAndPartialEvidenceKeepOriginalUntilAllColumnsAreProven
// business: 账户发现及原回执核销 / Wrong Proof And Partial Evidence Keep Original Until All Columns Are Proven
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::ReconcileDiscovery → SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.module->ReadDiscoveryReceipt(original.call)) | EXPECT_EQ(f.store->writes, 1u) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, WrongProofAndPartialEvidenceKeepOriginalUntilAllColumnsAreProven)
{
    LiveCardDiscoveryTestFixture f;
    f.store->stored = {-1, {}, false, true, EffectKnowledge::Unknown};
    ASSERT_TRUE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    const auto original = *f.store->lastPlan;
    ASSERT_TRUE(f.module->ReadDiscoveryReceipt(original.call));
    EXPECT_EQ(f.module->PendingDiscoveryRoles(), 1u);
    f.store->rows.emplace(kRaw1, AccountStorageRow {{41}, kRaw1, SlotId {1}, u"", u"", true, {}, {}});
    EXPECT_FALSE(f.module->ReconcileDiscovery(original.call)); // Same-value row does not attribute.
    auto wrong = original.call;
    ++wrong.epoch[1];
    f.store->originalEvidence[original.call.admission] = {0, SubscriptionId {41}, true, true,
        EffectKnowledge::ConfirmedApplied, DiscoveryWriteEvidence {wrong, original.Columns(), 0}};
    EXPECT_FALSE(f.module->ReconcileDiscovery(original.call));
    f.store->originalEvidence[original.call.admission] = {0, SubscriptionId {41}, false, true,
        EffectKnowledge::Unknown, DiscoveryWriteEvidence {original.call, DiscoveryIccid, 0}};
    EXPECT_FALSE(f.module->ReconcileDiscovery(original.call));
    ASSERT_TRUE(f.module->ReadDiscoveryReceipt(original.call));
    EXPECT_EQ(f.module->ReadDiscoveryReceipt(original.call)->applied, DiscoveryIccid);
    EXPECT_FALSE(f.module->ReadAccount({41}));
    EXPECT_FALSE(f.module->FindBinding({1}));
    const auto remaining = static_cast<uint16_t>(original.Columns() & ~DiscoveryIccid);
    f.store->originalEvidence[original.call.admission] = {0, SubscriptionId {41}, true, true,
        EffectKnowledge::ConfirmedApplied, DiscoveryWriteEvidence {original.call, remaining, 0}};
    EXPECT_TRUE(f.module->ReconcileDiscovery(original.call));
    ASSERT_TRUE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->FindBinding({1})->bindingRevision, 1u);
    EXPECT_TRUE(f.module->ReadAccount({41}));
    EXPECT_FALSE(f.module->ReadDiscoveryReceipt(original.call));
    EXPECT_FALSE(f.module->ReconcileDiscovery(original.call));
    EXPECT_EQ(f.store->writes, 1u);
    EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u);
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.SameSlotOriginalsRecoverIndependentlyInBothResultOrders
// business: 账户发现及原回执核销 / Same Slot Originals Recover Independently In Both Result Orders
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain → SimModule::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(oldRoles->call == first.call) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u) | EXPECT_EQ(f.store->writes, 2u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, SameSlotOriginalsRecoverIndependentlyInBothResultOrders)
{
    for (const bool newerFirst : {false, true}) {
        LiveCardDiscoveryTestFixture f;
        f.store->stored = {-1, {}, false, true, EffectKnowledge::Unknown};
        const auto old = f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw0);
        ASSERT_TRUE(old);
        const auto first = *f.store->lastPlan;
        ASSERT_TRUE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 2, kRaw1));
        const auto second = *f.store->lastPlan;
        EXPECT_FALSE(first.call == second.call);
        EXPECT_EQ(f.module->PendingDiscoveryRoles(), 2u);
        EXPECT_FALSE(f.module->InvalidateVerifiedCard(*old));
        EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
        EXPECT_FALSE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 3, "third-card"));
        f.store->ProveApplied(first, {40});
        f.store->ProveApplied(second, {41});
        if (newerFirst) {
            EXPECT_TRUE(f.module->ReconcileDiscovery(second.call));
            ASSERT_TRUE(f.module->FindBinding({1}));
            EXPECT_EQ(f.module->FindBinding({1})->subscription.legacySimId, 41);
            EXPECT_TRUE(f.module->ReadDiscoveryReceipt(first.call));
            EXPECT_TRUE(f.module->ReconcileDiscovery(first.call));
        } else {
            EXPECT_TRUE(f.module->ReconcileDiscovery(first.call));
            EXPECT_FALSE(f.module->FindBinding({1}));
            EXPECT_TRUE(f.module->ReadDiscoveryReceipt(second.call));
            EXPECT_TRUE(f.module->ReconcileDiscovery(second.call));
        }
        ASSERT_TRUE(f.module->FindBinding({1}));
        EXPECT_EQ(f.module->FindBinding({1})->subscription.legacySimId, 41);
        EXPECT_FALSE(f.module->ReadAccount({40}));
        EXPECT_TRUE(f.module->ReadAccount({40}, AccountReadView::Historical));
        const auto oldRoles = f.module->ReadConfirmedDiscoveryRoles({40});
        ASSERT_TRUE(oldRoles);
        EXPECT_TRUE(oldRoles->historicalOnly);
        EXPECT_TRUE(oldRoles->call == first.call);
        EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u);
        EXPECT_EQ(f.store->writes, 2u);
        EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
        const std::weak_ptr<SimModule> remained = f.module;
        f.module.reset();
        EXPECT_TRUE(remained.expired());
    }
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.UnreturnedMatchKeepsOriginalAndNeverAuthorizesWrite
// business: 账户发现及原回执核销 / Unreturned Match Keeps Original And Never Authorizes Write
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(f.store->writes, 0u) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u) | EXPECT_FALSE(f.module->FindBinding({1}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, UnreturnedMatchKeepsOriginalAndNeverAuthorizesWrite)
{
    LiveCardDiscoveryTestFixture f;
    f.store->matchFinished = false;
    f.store->matchResult = -1;
    ASSERT_TRUE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    const auto original = *f.store->lastMatchCall;
    ASSERT_TRUE(f.module->ReadDiscoveryReceipt(original));
    EXPECT_EQ(f.module->ReadDiscoveryReceipt(original)->phase, TopologyService::DiscoveryPhase::WaitingMatch);
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    EXPECT_FALSE(f.module->ReconcileDiscovery(original));
    f.store->returnedMatch = original;
    EXPECT_TRUE(f.module->ReconcileDiscovery(original));
    EXPECT_EQ(f.store->writes, 0u);
    EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u);
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.StopBeforeSendGrantSealsNewWork
// business: 账户发现及原回执核销 / Stop Before Send Grant Seals New Work
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(f.store->writes, 0u) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u) | EXPECT_FALSE(f.module->FindBinding({1}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, StopBeforeSendGrantSealsNewWork)
{
    LiveCardDiscoveryTestFixture f;
    f.store->beforeMatchReturn = [&](DiscoveryCallRef) {
        EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    };
    ASSERT_TRUE(f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    EXPECT_EQ(f.store->writes, 0u);
    EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u);
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.StopWhileWriteExecutesWaitsForRealReturnAndAllowsOriginalDisposition
// business: 账户发现及原回执核销 / Stop While Write Executes Waits For Real Return And Allows Original Disposition
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.module->FindBinding({1})) | EXPECT_EQ(f.store->writes, 1u) | EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, StopWhileWriteExecutesWaitsForRealReturnAndAllowsOriginalDisposition)
{
    LiveCardDiscoveryTestFixture f;
    std::promise<void> entered, release;
    auto enteredSignal = entered.get_future();
    auto resume = release.get_future();
    f.store->beforeStoreReturn = [&](const AccountDiscoveryWritePlan &) { entered.set_value(); resume.wait(); };
    auto writing = std::async(std::launch::async, [&] { return f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1); });
    if (enteredSignal.wait_for(std::chrono::seconds(3)) != std::future_status::ready) {
        release.set_value();
        FAIL() << "Store call did not enter";
    }
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_FALSE(f.module->ReconcileDiscovery(f.store->lastPlan->call));
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_FALSE(f.module->ObserveVerifiedCard({{0}, "USIM"}, 1, kRaw0));
    release.set_value();
    EXPECT_TRUE(writing.get());
    EXPECT_TRUE(f.module->FindBinding({1}));
    EXPECT_EQ(f.store->writes, 1u);
    EXPECT_EQ(f.module->PendingDiscoveryRoles(), 0u);
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.LostRoleReceiptIsReReadWithoutReplayingPublishOrWrite
// business: 账户发现及原回执核销 / Lost Role Receipt Is Re Read Without Replaying Publish Or Write
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FaultInjectingAccountRolePlanningPort → AccountRolePlanningPort（委托真实 AssignmentService）
// assertions: EXPECT_EQ(f.accountStore.writes, 1u) | EXPECT_EQ(f.topology.FindBinding({1})->bindingRevision, receipt.published->bindingRevision) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u)
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 直接装配的服务与故障注入回执；SimModule、真实 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, LostRoleReceiptIsReReadWithoutReplayingPublishOrWrite)
{
    TopologyDiscoveryTestFixture f;
    FaultInjectingAccountRolePlanningPort port(f.service);
    f.topology.BindRolePlanner(port);
    ASSERT_TRUE(f.topology.DiscoverAccount(Discovery(1, 1, kRaw1)).bindingAccepted);
    const auto ticket = f.accountStore.lastPlan->call;
    ASSERT_TRUE(f.topology.ReadDiscoveryReceipt(ticket));
    const auto receipt = *f.topology.ReadDiscoveryReceipt(ticket);
    EXPECT_EQ(receipt.phase, TopologyService::DiscoveryPhase::Finalizing);
    ASSERT_TRUE(receipt.published);
    EXPECT_EQ(f.service.PendingDiscoveryRoles(), 1u);
    EXPECT_TRUE(f.topology.ReconcileDiscovery(ticket));
    EXPECT_EQ(port.finalizations, 2u);
    EXPECT_EQ(f.accountStore.writes, 1u);
    EXPECT_EQ(f.topology.FindBinding({1})->bindingRevision, receipt.published->bindingRevision);
    EXPECT_FALSE(f.topology.ReconcileDiscovery(ticket));
    EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.ReconcileUsesOriginalConfirmedStoreProofAfterRoleDeferral
// business: 账户发现及原回执核销 / Reconcile Uses Original Confirmed Store Proof After Role Deferral
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: service_integration
// entry_type: direct_service
// production_entry: TopologyService::DiscoverAccount
// production_source: account/topology_service.cpp
// call_chain: TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：TopologyService::ReconcileDiscovery
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FaultInjectingAccountRolePlanningPort → AccountRolePlanningPort（委托真实 AssignmentService）
// assertions: EXPECT_EQ(f.accountStore.writes, 1u) | EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u) | EXPECT_FALSE(f.topology.ReadDiscoveryReceipt(original))
// breakpoints: account/topology_service.cpp#TopologyService::DiscoverAccount
// coverage_boundary: 直接装配的服务与故障注入回执；SimModule、真实 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, ReconcileUsesOriginalConfirmedStoreProofAfterRoleDeferral)
{
    TopologyDiscoveryTestFixture f;
    FaultInjectingAccountRolePlanningPort port(f.service);
    port.refuseFirstProjection = true;
    f.topology.BindRolePlanner(port);

    EXPECT_FALSE(f.topology.DiscoverAccount(Discovery(1, 1, kRaw1)).bindingAccepted);
    ASSERT_TRUE(f.accountStore.lastPlan);
    const auto original = f.accountStore.lastPlan->call;
    const auto receipt = f.topology.ReadDiscoveryReceipt(original);
    ASSERT_TRUE(receipt);
    EXPECT_EQ(receipt->phase, TopologyService::DiscoveryPhase::WaitingEvidence);
    EXPECT_EQ(receipt->applied, f.accountStore.lastPlan->Columns());
    EXPECT_EQ(port.projectionAttempts, 1u);
    EXPECT_EQ(f.service.PendingDiscoveryRoles(), 1u);
    EXPECT_FALSE(f.topology.FindBinding({1}));

    EXPECT_FALSE(f.topology.ReconcileDiscovery(original)); // The first role finalization receipt is dropped.
    EXPECT_EQ(port.projectionAttempts, 2u);
    ASSERT_TRUE(f.topology.FindBinding({1}));
    EXPECT_TRUE(f.topology.ReconcileDiscovery(original));
    EXPECT_EQ(port.projectionAttempts, 2u);
    EXPECT_EQ(f.accountStore.writes, 1u);
    EXPECT_EQ(f.service.PendingDiscoveryRoles(), 0u);
    EXPECT_FALSE(f.topology.ReadDiscoveryReceipt(original));
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Discovery.LiveBindingsFeedExistingC0AndStaleTargetCannotAdvance
// business: 账户发现及原回执核销 / Live Bindings Feed Existing C0 And Stale Target Cannot Advance
// preconditions: 受控卡应用代次、可信 ICCID 和发现回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ObserveVerifiedCard
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ObserveVerifiedCard → CardObservationRuntime::ObserveVerifiedCard → SessionRegistry::PublishVerifiedSession → TopologyService::DiscoverAccount → AssignmentService::PrepareAccountRoleFragment → TopologyService::ContinueDiscovery ⇢ 后续输入/回执：SimModule::StartPrimarySwitch → SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(f.input.parameters->writes.size(), before + 1) | EXPECT_FALSE(f.module->FindBinding({1})) | EXPECT_EQ(f.input.completion->results, (std::vector<int32_t> {0, -1}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ObserveVerifiedCard
// coverage_boundary: EF 读卡、真实 Provider 与产品观察接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Discovery, LiveBindingsFeedExistingC0AndStaleTargetCannotAdvance)
{
    LiveCardDiscoveryTestFixture f;
    f.store->produceStore = [](const AccountDiscoveryWritePlan &plan) {
        return Stored({plan.accountFields.legacyPosition.legacySlotId == 0 ? 40 : 41});
    };
    ASSERT_TRUE(f.module->ObserveVerifiedCard({{0}, "USIM"}, 1, kRaw0));
    auto second = f.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1);
    ASSERT_TRUE(second);
    ASSERT_TRUE(f.module->FindBinding({0}));
    const auto binding = f.module->FindBinding({1});
    ASSERT_TRUE(binding);
    ASSERT_TRUE(f.module->StartPrimarySwitch(Command(*binding)));
    EXPECT_EQ(f.module->ReadAssignment().lastPrimary, SlotId {1});
    EXPECT_EQ(f.module->ReadAssignment().lastData, SlotId {1});
    EXPECT_TRUE(f.module->ReadAccount({40}));
    EXPECT_TRUE(f.module->ReadAccount({41}));
    EXPECT_EQ(f.input.radio->commands, 0u);
    const auto before = f.input.parameters->writes.size();
    f.input.parameters->writeResult = [&](const std::string &key) {
        if (key == kPreference) { EXPECT_TRUE(f.module->InvalidateVerifiedCard(*second)); }
        return AssignmentParameterResult {0, true};
    };
    ASSERT_TRUE(f.module->StartPrimarySwitch(Command(*binding)));
    EXPECT_EQ(f.input.parameters->writes.size(), before + 1); // Only the original admitted preference.
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_EQ(f.input.completion->results, (std::vector<int32_t> {0, -1}));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

namespace {
class RecordingLegacyPrimaryHostPort final : public LegacyPrimaryHostPort {
public:
    bool system {true};
    bool permitted {true};
    bool slotSupported {true};
    bool readable {true};
    unsigned accountsChanged {0};
    std::vector<std::string> calls;
    std::function<void()> onAccountChanged;

    bool IsSystemCaller(LegacyCallerRef) override { calls.emplace_back("system"); return system; }
    bool CanSetTelephonyState(LegacyCallerRef) override { calls.emplace_back("permission"); return permitted; }
    bool CanGetTelephonyState(LegacyCallerRef) override { calls.emplace_back("read-permission"); return readable; }
    bool SupportsPrimarySlot(SlotId) override { calls.emplace_back("slot"); return slotSupported; }
    void NotifyOriginalAccountChanged() override
    {
        ++accountsChanged;
        if (onAccountChanged) { onAccountChanged(); }
    }
    int32_t PrimaryError(LegacyPrimaryError error) const override
    {
        using namespace OHOS::Telephony;
        switch (error) {
            case LegacyPrimaryError::Unavailable: return TELEPHONY_ERR_LOCAL_PTR_NULL;
            case LegacyPrimaryError::NonSystemCaller: return TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API;
            case LegacyPrimaryError::PermissionDenied: return TELEPHONY_ERR_PERMISSION_ERR;
            case LegacyPrimaryError::InvalidSlot: return TELEPHONY_ERR_SLOTID_INVALID;
            case LegacyPrimaryError::NoCard: return TELEPHONY_ERR_NO_SIM_CARD;
            case LegacyPrimaryError::Failed: return TELEPHONY_ERR_FAIL;
            case LegacyPrimaryError::InactiveCard: return CORE_SERVICE_SIM_CARD_IS_NOT_ACTIVE;
            case LegacyPrimaryError::DatabaseWriteFailed: return TELEPHONY_ERR_DATABASE_WRITE_FAIL;
            case LegacyPrimaryError::InvalidArgument: return TELEPHONY_ERR_ARGUMENT_INVALID;
            case LegacyPrimaryError::HistoricalMissing: return TELEPHONY_ERR_ARRAY_OUT_OF_BOUNDS;
            case LegacyPrimaryError::BroadcastFailed: return TELEPHONY_ERR_PUBLISH_BROADCAST_FAIL;
        }
        return TELEPHONY_ERR_FAIL;
    }
};

class FakeLegacyPrimaryWaitPort final : public LegacyPrimaryWaitPort {
public:
    uint64_t expectedBudget {LEGACY_DEDICATED_PRIMARY_WAIT_MS};
    bool AwaitPrimaryResult(SynchronousWaitRef waiter, std::optional<uint64_t> budget,
        const std::function<bool()> &ready) override
    {
        std::unique_lock<std::mutex> lock(lock_);
        if (budget) {
            EXPECT_EQ(*budget, expectedBudget);
            awaiting_ = waiter;
            changed_.notify_all();
        }
        const bool signalled = changed_.wait_for(lock, std::chrono::seconds(5),
            [&] { return ready() || (budget && expired_); });
        EXPECT_TRUE(signalled) << "Host wait received neither the original completion nor the controlled deadline";
        return ready();
    }
    void NotifyPrimaryResult(SynchronousWaitRef waiter) override
    {
        std::lock_guard<std::mutex> lock(lock_);
        if (awaiting_) { EXPECT_EQ(waiter.value, awaiting_->value); }
        changed_.notify_all();
    }
    bool WaitUntilCallerIsWaiting()
    {
        std::unique_lock<std::mutex> lock(lock_);
        return changed_.wait_for(lock, std::chrono::seconds(3), [&] { return awaiting_.has_value(); });
    }
    void Expire()
    {
        std::lock_guard<std::mutex> lock(lock_);
        expired_ = true;
        changed_.notify_all();
    }
private:
    std::mutex lock_;
    std::condition_variable changed_;
    std::optional<SynchronousWaitRef> awaiting_;
    bool expired_ {false};
};

struct DedicatedPrimaryTestFixture {
    ModuleTestPorts input;
    std::shared_ptr<RecordingLegacyPrimaryHostPort> host = std::make_shared<RecordingLegacyPrimaryHostPort>();
    std::shared_ptr<FakeLegacyPrimaryWaitPort> wait = std::make_shared<FakeLegacyPrimaryWaitPort>();
    std::shared_ptr<FakeAssignmentRoleProviderPort> roles = std::make_shared<FakeAssignmentRoleProviderPort>();
    CoreSimModuleHandle module;

    explicit DedicatedPrimaryTestFixture(bool threePhase = false, const std::shared_ptr<FakeEfIoPort> &iccid = {},
        const std::function<void(CoreSimModulePorts &)> &configure = {})
    {
        input.radio->requiresDevice = !threePhase;
        input.radio->routing = PrimaryProtocolRouting {200,
            {{100, {0}, 7, RadioProtocolCapability {0, 0x11}},
             {200, {1}, 7, RadioProtocolCapability {1, 0x22}}}};
        if (threePhase) {
            input.radio->primaryEndpoint = {0};
            wait->expectedBudget = 60000;
            input.catalog = std::make_shared<SlotCatalog>(std::vector<SlotDescriptor> {
                {{0}, EndpointKind::Physical, 0, RadioDomainId {"m0"}, VisibilityClass::Ordinary, false},
                {{1}, EndpointKind::Physical, 1, RadioDomainId {"m1"}, VisibilityClass::Ordinary, false},
                {{2}, EndpointKind::Physical, 0, RadioDomainId {"m0"}, VisibilityClass::Ordinary, false},
                {{3}, EndpointKind::Physical, 1, RadioDomainId {"m1"}, VisibilityClass::Ordinary, false}},
                LegacyCapacityMeasures {2, 2, 2, 2, 2});
        }
        auto ports = input.Ports(roles);
        ports.primaryHost = host;
        ports.primaryWait = wait;
        if (iccid) {
            ports.efIo = iccid;
            ports.initialEvidence = [](const ResourceKey &key, RuntimeEpoch epoch) -> std::optional<InitialRecoveryEvidence> {
                if (key.verifiedPhysicalDomain != "primary-shared" && key.verifiedPhysicalDomain != "other-card-ef") {
                    return std::nullopt;
                }
                return InitialRecoveryEvidence {epoch, true, true};
            };
        }
        if (configure) { configure(ports); }
        module = std::get<CoreSimModuleHandle>(CreateCoreSimModule(std::move(ports), input.catalog, input.accounts));
    }
    RadioDeviceResult Reply(EffectKnowledge effect, int32_t result, bool currentStateVerified = false) const
    {
        const auto &[request, token] = input.radio->sent.value();
        return {token, {request.step, request.target, request.expectedBinding, request.protocolSession,
            request.phase, false, effect, result}, true, true, currentStateVerified, static_cast<int32_t>(token)};
    }
    RadioDeviceResult ReplyAt(size_t index, bool notify = false) const
    {
        const auto &[request, token] = input.radio->history.at(index);
        return {token, {request.step, request.target, request.expectedBinding, request.protocolSession,
            request.phase, notify, EffectKnowledge::ConfirmedApplied, 0}, true, true, false, static_cast<int32_t>(token)};
    }
    RadioC1RoundRecovery VerifyAbortedRound() const
    {
        // The controlled platform verifies the original CHECK command set
        // ended, the original effect is absent and its physical domains are reusable.
        const auto &first = input.radio->history.at(0).first;
        EXPECT_EQ(first.phase, 1u);
        EXPECT_EQ(first.roundMembers, input.radio->routing->members);
        return {first.step, first.protocolSession, input.radio->routing->members,
            EffectKnowledge::ConfirmedNotApplied, true, true, true};
    }
    void FinishFailedCheck()
    {
        ASSERT_EQ(input.radio->history.size(), 2u);
        for (size_t index = 0; index < 2; ++index) {
            auto reply = ReplyAt(index);
            reply.result.effect = EffectKnowledge::ConfirmedNotApplied;
            reply.result.legacyResult = OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
            EXPECT_TRUE(module->AcceptRadioDeviceResult(reply));
        }
        ASSERT_EQ(input.radio->history.size(), 4u);
        for (size_t index = 2; index < 4; ++index) {
            const auto &request = input.radio->history[index].first;
            ASSERT_TRUE(request.payload);
            EXPECT_EQ(request.payload->status, RadioProtocolStatus::Fail);
            EXPECT_TRUE(module->AcceptRadioDeviceResult(ReplyAt(index)));
        }
    }
};

struct LivePrimaryTestFixture {
    std::shared_ptr<RecordingLegacyPrimaryHostPort> host = std::make_shared<RecordingLegacyPrimaryHostPort>();
    explicit LivePrimaryTestFixture(std::shared_ptr<SlotCatalog> catalog = {}, std::shared_ptr<FakeAssignmentRoleProviderPort> provider = {},
        std::shared_ptr<FakeAccountMetadataProviderPort> metadata = {})
        : live(host, std::move(catalog), std::move(provider), std::move(metadata)) {}
    LiveCardDiscoveryTestFixture live;

    void DiscoverBoth()
    {
        live.store->produceStore = [](const AccountDiscoveryWritePlan &plan) {
            return Stored({plan.accountFields.legacyPosition.legacySlotId == 0 ? 40 : 41});
        };
        ASSERT_TRUE(live.module->ObserveVerifiedCard({{0}, "USIM"}, 1, kRaw0));
        ASSERT_TRUE(live.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    }
};
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalThreePhaseUsesTwoNativeMembersAndOriginalWait
// business: Primary 兼容入口与原请求完成 / Formal Three Phase Uses Two Native Members And Original Wait
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch → PlanPrimarySwitch → AssignmentService::SubmitRadioOutsideCommit → ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → ResourceRadioRuntime::AcceptDeviceResult → AssignmentService::AcceptRadioStep
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1}) | EXPECT_FALSE(module->ReadC0Receipt())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId | role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch | device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::SwitchPrimaryRadio | device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::AcceptDeviceResult | role_assignment/assignment_service.cpp#AssignmentService::AcceptRadioStep
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalThreePhaseUsesTwoNativeMembersAndOriginalWait)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto module = fixture.module;
    auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
    if (!fixture.wait->WaitUntilCallerIsWaiting()) {
        fixture.wait->Expire();
        FAIL() << "The formal C1 entry did not retain its compatibility waiter";
    }
    EXPECT_EQ(module->Catalog().Slots().size(), 4u);
    const auto &commands = fixture.input.radio->history;
    ASSERT_EQ(commands.size(), 2u);
    const auto original = commands.front().first.step.request;
    const auto session = commands.front().first.protocolSession;
    auto stale = fixture.ReplyAt(0);
    ++stale.result.protocolSession;
    EXPECT_FALSE(module->AcceptRadioDeviceResult(stale));
    EXPECT_EQ(commands.size(), 2u);
    EXPECT_EQ(fixture.input.dispatch->Audit().pending, 1u);

    for (const uint32_t phase : {1u, 2u, 4u}) {
        const size_t first = phase == 1 ? 0u : phase == 2 ? 2u : 4u;
        ASSERT_EQ(commands.size(), first + 2);
        for (size_t member = 0; member < 2; ++member) {
            const auto request = commands[first + member].first;
            EXPECT_EQ(request.step.request, original);
            EXPECT_EQ(request.protocolSession, session);
            EXPECT_EQ(request.mode, PrimarySwitchMode::ThreePhaseProtocol);
            EXPECT_EQ(request.phase, phase);
            ASSERT_TRUE(request.member);
            EXPECT_EQ(request.member->nativeMember, member == 0 ? 100u : 200u);
            ASSERT_TRUE(request.payload);
            EXPECT_EQ(request.payload->status, phase == 4 ? RadioProtocolStatus::Success : RadioProtocolStatus::None);
            const int32_t modem = static_cast<int32_t>(phase == 1 ? member : 1 - member);
            EXPECT_EQ(request.payload->capability, (RadioProtocolCapability {modem, modem == 0 ? 0x11 : 0x22}));
            EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(first + member, phase == 2)));
        }
    }
    EXPECT_EQ(caller.get(), 0);
    EXPECT_EQ(commands.size(), 6u);
    EXPECT_EQ(fixture.input.dispatch->Audit().cancelled, 1u);
    EXPECT_EQ(fixture.input.dispatch->Audit().pending, 0u);
    EXPECT_EQ(fixture.host->accountsChanged, 1u);
    EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1});
    EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1});
    EXPECT_FALSE(module->ReadC0Receipt());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1RetainsSharedCardResourceAcrossOwnerStageGaps
// business: Primary 兼容入口与原请求完成 / Formal C1 Retains Shared Card Resource Across Owner Stage Gaps
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::RefreshIccid → SimModule::AcceptIccidIoEvidence → SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(module->ReadPrimaryResourceState(), phase == 4 ? ResourceState::Available : ResourceState::InFlight) | EXPECT_EQ(iccid->commands.size(), before + (phase == 4 ? 1 : 0)) | ASSERT_EQ(iccid->commands.size(), independentBefore + 1)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1RetainsSharedCardResourceAcrossOwnerStageGaps)
{
    const auto iccid = std::make_shared<FakeEfIoPort>();
    DedicatedPrimaryTestFixture fixture(true, iccid);
    const auto module = fixture.module;
    const auto shared = module->ObserveCardApplication({{1}, "USIM"}, 1);
    const auto independent = module->ObserveCardApplication({{0}, "USIM"}, 1);
    ASSERT_TRUE(shared && independent);
    auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
    if (!fixture.wait->WaitUntilCallerIsWaiting()) {
        fixture.wait->Expire();
        FAIL() << "The formal C1 entry did not retain its compatibility waiter";
    }
    fixture.input.dispatch->defer = true;
    auto releaseEf = [&](const SessionRef &session, size_t index) {
        EXPECT_TRUE(module->RefreshIccid(session));
        EXPECT_TRUE(module->AcceptIccidIoEvidence(iccid->Reply(index, kIccidMetadata)));
    };
    for (const uint32_t phase : {1u, 2u, 4u}) {
        SCOPED_TRACE(phase);
        const size_t first = phase == 1 ? 0u : phase == 2 ? 2u : 4u;
        ASSERT_EQ(fixture.input.radio->history.size(), first + 2);
        EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(first, phase == 2)));
        EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(first + 1, phase == 2)));
        EXPECT_EQ(fixture.input.dispatch->PendingOwnerTasks(), 2u);
        EXPECT_EQ(fixture.input.radio->history.size(), first + 2);
        EXPECT_EQ(module->ReadPrimaryResourceState(), phase == 4 ? ResourceState::Available : ResourceState::InFlight);

        const auto before = iccid->commands.size();
        EXPECT_TRUE(module->LoadIccid(*shared));
        EXPECT_EQ(iccid->commands.size(), before + (phase == 4 ? 1 : 0));
        if (iccid->commands.size() == before + 1) { releaseEf(*shared, before); }
        if (phase == 1) {
            const auto independentBefore = iccid->commands.size();
            EXPECT_TRUE(module->LoadIccid(*independent));
            ASSERT_EQ(iccid->commands.size(), independentBefore + 1);
            releaseEf(*independent, independentBefore);
        }
        fixture.input.dispatch->RunOwnerTasks();
    }
    fixture.input.dispatch->defer = false;
    EXPECT_EQ(caller.get(), 0);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1StopBeforeCheckOwnerConsumptionRequiresOriginalWholeRoundEvidence
// business: Primary 兼容入口与原请求完成 / Formal C1 Stop Before Check Owner Consumption Requires Original Whole Round Evidence
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available) | EXPECT_TRUE(input.completion->results.empty()) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1StopBeforeCheckOwnerConsumptionRequiresOriginalWholeRoundEvidence)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto &module = fixture.module;
    const auto &input = fixture.input;
    const auto oldSlot = input.parameters->values.at(kPrimary);
    const auto oldIccid = input.parameters->values.at(kIccid);
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    input.dispatch->defer = true;
    ASSERT_TRUE(module->StartPrimarySwitch(Command(*binding)));
    ASSERT_EQ(input.radio->history.size(), 2u);
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(0)));
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(1)));
    ASSERT_EQ(input.dispatch->PendingOwnerTasks(), 2u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    auto evidence = fixture.VerifyAbortedRound();
    auto invalid = evidence;
    ++invalid.protocolSession;
    EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(invalid));
    invalid = evidence;
    ++invalid.originalCheck.request.epoch[1];
    EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(invalid));
    invalid = evidence;
    invalid.members[1] = invalid.members[0];
    EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(invalid));
    invalid = evidence;
    invalid.resourcesReusable = false;
    EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(invalid));
    EXPECT_FALSE(module->AcceptRadioDeviceResult(fixture.ReplyAt(1)));
    ASSERT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);

    ASSERT_TRUE(module->AcceptRadioC1RoundRecovery(evidence));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    EXPECT_TRUE(input.completion->results.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    input.dispatch->RunOwnerTasks();
    EXPECT_EQ(input.radio->history.size(), 2u);
    EXPECT_EQ(input.parameters->values.at(kPrimary), oldSlot);
    EXPECT_EQ(input.parameters->values.at(kIccid), oldIccid);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL});
    EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(evidence));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1StopBeforeFirstUpdatePermitRecoversTheOriginalCheck
// business: Primary 兼容入口与原请求完成 / Formal C1 Stop Before First Update Permit Recovers The Original Check
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery → SimModule::AcceptRadioDeviceResult
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(0))) | ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(1))) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1StopBeforeFirstUpdatePermitRecoversTheOriginalCheck)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto &module = fixture.module;
    const auto &input = fixture.input;
    const auto oldSlot = input.parameters->values.at(kPrimary);
    const auto oldIccid = input.parameters->values.at(kIccid);
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    ASSERT_TRUE(module->StartPrimarySwitch(Command(*binding)));
    ASSERT_EQ(input.radio->history.size(), 2u);
    const auto evidence = fixture.VerifyAbortedRound();
    bool paused = false;
    input.radio->beforeSendPermit = [&](const RadioSwitchRequest &request) {
        if (request.phase == 2) {
            paused = true;
            EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
            EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(evidence));
        }
    };
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(0)));
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(1)));
    ASSERT_TRUE(paused);
    ASSERT_EQ(input.radio->history.size(), 2u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    auto updateStep = evidence;
    ++updateStep.originalCheck.step;
    EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(updateStep));
    ASSERT_TRUE(module->AcceptRadioC1RoundRecovery(evidence));
    EXPECT_EQ(input.radio->history.size(), 2u);
    EXPECT_EQ(input.parameters->values.at(kPrimary), oldSlot);
    EXPECT_EQ(input.parameters->values.at(kIccid), oldIccid);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL});
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1PartialUpdateAfterStopRetainsWholeRoundAndRepublishesOriginalReceipt
// business: Primary 兼容入口与原请求完成 / Formal C1 Partial Update After Stop Retains Whole Round And Republishes Original Receipt
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery → SimModule::AcceptRadioDeviceResult
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_TRUE(input.completion->results.empty()) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL}) | EXPECT_FALSE(module->AcceptRadioDeviceResult(update))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1PartialUpdateAfterStopRetainsWholeRoundAndRepublishesOriginalReceipt)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto &module = fixture.module;
    const auto &input = fixture.input;
    const auto oldSlot = input.parameters->values.at(kPrimary);
    const auto oldIccid = input.parameters->values.at(kIccid);
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    ASSERT_TRUE(module->StartPrimarySwitch(Command(*binding)));
    ASSERT_EQ(input.radio->history.size(), 2u);
    const auto evidence = fixture.VerifyAbortedRound();
    bool paused = false;
    input.radio->beforeSendPermit = [&](const RadioSwitchRequest &request) {
        if (request.phase == 2 && request.target == SlotId {1}) {
            paused = true;
            EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
            EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(evidence));
        }
    };
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(0)));
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(1)));
    ASSERT_TRUE(paused);
    ASSERT_EQ(input.radio->history.size(), 3u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    auto update = fixture.ReplyAt(2, true);
    update.currentStateVerified = true;
    ASSERT_TRUE(module->AcceptRadioDeviceResult(update));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);

    input.dispatch->rejectOwnerPost = true;
    ASSERT_TRUE(module->AcceptRadioC1RoundRecovery(evidence));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    EXPECT_TRUE(input.completion->results.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    input.dispatch->rejectOwnerPost = false;
    ASSERT_TRUE(module->FlushRadioOwnerDeliveries());
    EXPECT_EQ(input.parameters->values.at(kPrimary), oldSlot);
    EXPECT_EQ(input.parameters->values.at(kIccid), oldIccid);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL});
    EXPECT_FALSE(module->AcceptRadioDeviceResult(update));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_EQ(input.radio->history.size(), 3u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1SynchronousFirstCheckTimeoutRetainsFrozenUnsentMembers
// business: Primary 兼容入口与原请求完成 / Formal C1 Synchronous First Check Timeout Retains Frozen Unsent Members
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptPrimarySwitchTimeout → SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioDeviceResult → SimModule::AcceptRadioC1RoundRecovery
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: ASSERT_TRUE(module->AcceptRadioDeviceResult(check)) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1SynchronousFirstCheckTimeoutRetainsFrozenUnsentMembers)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto &module = fixture.module;
    const auto &input = fixture.input;
    const auto oldSlot = input.parameters->values.at(kPrimary);
    const auto oldIccid = input.parameters->values.at(kIccid);
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    input.radio->beforeSubmitReturn = [&] {
        if (input.radio->history.size() == 1) {
            EXPECT_TRUE(module->AcceptPrimarySwitchTimeout(input.radio->history[0].first.step.request, 60000));
        }
    };
    ASSERT_TRUE(module->StartPrimarySwitch(Command(*binding)));
    ASSERT_EQ(input.radio->history.size(), 1u);
    ASSERT_EQ(input.radio->history[0].first.roundMembers.size(), 2u);
    ASSERT_EQ(input.completion->results.size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);

    auto check = fixture.ReplyAt(0);
    check.currentStateVerified = true;
    ASSERT_TRUE(module->AcceptRadioDeviceResult(check));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    auto evidence = fixture.VerifyAbortedRound();
    std::reverse(evidence.members.begin(), evidence.members.end());
    ASSERT_TRUE(module->AcceptRadioC1RoundRecovery(evidence));
    EXPECT_EQ(input.parameters->values.at(kPrimary), oldSlot);
    EXPECT_EQ(input.parameters->values.at(kIccid), oldIccid);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL});
    EXPECT_EQ(input.radio->history.size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1RecoveryProtectsOriginalStoreReceiptUntilCompletion
// business: Primary 兼容入口与原请求完成 / Formal C1 Recovery Protects Original Store Receipt Until Completion
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioDeviceResult → SimModule::ReconcilePrimaryParameter → SimModule::AcceptRadioC1RoundRecovery
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL}) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available) | EXPECT_EQ(input.completion->results.size(), 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1RecoveryProtectsOriginalStoreReceiptUntilCompletion)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto &module = fixture.module;
    const auto &input = fixture.input;
    auto &parameters = *input.parameters;
    const auto oldSlot = parameters.values.at(kPrimary);
    const auto oldIccid = parameters.values.at(kIccid);
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    ASSERT_TRUE(module->StartPrimarySwitch(Command(*binding)));
    input.radio->beforeSendPermit = [&](const RadioSwitchRequest &request) {
        if (request.phase == 2) {
            EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
        }
    };
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(0)));
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(1)));
    ASSERT_EQ(input.radio->history.size(), 2u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    parameters.writeResult = [](const std::string &key) {
        return key == kPrimary ? AssignmentParameterResult {-1, false} : AssignmentParameterResult {0, true};
    };
    std::optional<C0ParameterOperation> originalWrite;
    input.output->onPrimaryPhaseDone = [&] {
        const auto receipt = module->ReadC0Receipt();
        ASSERT_TRUE(receipt && receipt->writes[1]);
        originalWrite = receipt->writes[1]->operation;
        parameters.values[kPrimary] = oldSlot;
        parameters.evidence = C0ParameterEvidence {*originalWrite, {{0, true}, EffectKnowledge::ConfirmedApplied}};
        EXPECT_FALSE(module->ReconcilePrimaryParameter(*originalWrite));
        EXPECT_TRUE(input.completion->results.empty());
    };

    ASSERT_TRUE(module->AcceptRadioC1RoundRecovery(fixture.VerifyAbortedRound()));
    ASSERT_TRUE(originalWrite);
    EXPECT_EQ(parameters.evidenceReads, 0u);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL});
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    EXPECT_TRUE(module->ReconcilePrimaryParameter(*originalWrite));
    EXPECT_EQ(parameters.values.at(kPrimary), oldSlot);
    EXPECT_EQ(parameters.values.at(kIccid), oldIccid);
    EXPECT_EQ(input.completion->results.size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1LateFailedCompleteDoesNotConsumeWholeRoundRecovery
// business: Primary 兼容入口与原请求完成 / Formal C1 Late Failed Complete Does Not Consume Whole Round Recovery
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::AcceptPrimarySwitchTimeout → SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: ASSERT_EQ(sent.phase, 4u) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1LateFailedCompleteDoesNotConsumeWholeRoundRecovery)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto &module = fixture.module;
    const auto &input = fixture.input;
    const auto oldSlot = input.parameters->values.at(kPrimary);
    const auto oldIccid = input.parameters->values.at(kIccid);
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    const auto request = module->StartPrimarySwitch(Command(*binding));
    ASSERT_TRUE(request);
    for (size_t index = 0; index < 2; ++index) {
        auto response = fixture.ReplyAt(index);
        response.result.effect = EffectKnowledge::ConfirmedNotApplied;
        response.result.legacyResult = OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
        ASSERT_TRUE(module->AcceptRadioDeviceResult(response));
    }
    ASSERT_EQ(input.radio->history.size(), 4u);
    ASSERT_TRUE(module->AcceptPrimarySwitchTimeout(*request, 60000));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    for (size_t index = 2; index < 4; ++index) {
        const auto &sent = input.radio->history[index].first;
        ASSERT_EQ(sent.phase, 4u);
        ASSERT_TRUE(sent.payload);
        EXPECT_EQ(sent.payload->status, RadioProtocolStatus::Fail);
        auto response = fixture.ReplyAt(index);
        response.currentStateVerified = true;
        ASSERT_TRUE(module->AcceptRadioDeviceResult(response));
    }
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    ASSERT_TRUE(module->AcceptRadioC1RoundRecovery(fixture.VerifyAbortedRound()));
    EXPECT_EQ(input.parameters->values.at(kPrimary), oldSlot);
    EXPECT_EQ(input.parameters->values.at(kIccid), oldIccid);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL});
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}


// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1CompleteReceiptedBeforeTimeoutStillAcceptsOriginalWholeRoundProof
// business: Primary 兼容入口与原请求完成 / Formal C1 Complete Receipted Before Timeout Still Accepts Original Whole Round Proof
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::AcceptPrimarySwitchTimeout → SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioC1RoundRecovery
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_TRUE(pending.assignment.primary.front().deviceEnded) | EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL}) | EXPECT_TRUE(module->ReadCloseReceipt().radio.endedRounds.empty())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1CompleteReceiptedBeforeTimeoutStillAcceptsOriginalWholeRoundProof)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto &module = fixture.module;
    const auto &input = fixture.input;
    const auto oldSlot = input.parameters->values.at(kPrimary);
    const auto oldIccid = input.parameters->values.at(kIccid);
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    const auto request = module->StartPrimarySwitch(Command(*binding));
    ASSERT_TRUE(request);
    for (size_t index = 0; index < 2; ++index) {
        auto response = fixture.ReplyAt(index);
        response.result.effect = EffectKnowledge::ConfirmedNotApplied;
        response.result.legacyResult = OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
        ASSERT_TRUE(module->AcceptRadioDeviceResult(response));
    }
    ASSERT_EQ(input.radio->history.size(), 4u);
    input.dispatch->defer = true;
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(2)));
    ASSERT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(3)));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    const auto check = input.radio->history.front().first.step;
    const auto receipted = module->ReadCloseReceipt();
    EXPECT_TRUE(receipted.radio.device.empty());
    EXPECT_EQ(receipted.radio.endedRounds, std::vector<StepRef> {check});
    ASSERT_EQ(input.dispatch->PendingOwnerTasks(), 2u);
    ASSERT_TRUE(module->AcceptPrimarySwitchTimeout(*request, 60000));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    input.dispatch->RunOwnerTasks();

    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    const auto pending = module->ReadCloseReceipt();
    ASSERT_EQ(pending.assignment.primary.size(), 1u);
    EXPECT_TRUE(pending.assignment.primary.front().deviceEnded);
    auto incomplete = fixture.VerifyAbortedRound();
    incomplete.resourcesReusable = false;
    EXPECT_FALSE(module->AcceptRadioC1RoundRecovery(incomplete));
    ASSERT_TRUE(module->AcceptRadioC1RoundRecovery(fixture.VerifyAbortedRound()));
    input.dispatch->RunOwnerTasks();
    EXPECT_EQ(input.parameters->values.at(kPrimary), oldSlot);
    EXPECT_EQ(input.parameters->values.at(kIccid), oldIccid);
    EXPECT_EQ(input.completion->results, std::vector<int32_t> {OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL});
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_TRUE(module->ReadCloseReceipt().radio.endedRounds.empty());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalThreePhaseDeadlineAndLegacyWaitDenyAPausedOriginalSend
// business: Primary 兼容入口与原请求完成 / Formal Three Phase Deadline And Legacy Wait Deny A Paused Original Send
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptPrimarySwitchTimeout → SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(fixture.host->accountsChanged, 0u) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalThreePhaseDeadlineAndLegacyWaitDenyAPausedOriginalSend)
{
    for (const bool protocol : {true, false}) {
        SCOPED_TRACE(protocol);
        DedicatedPrimaryTestFixture fixture(true);
        const auto module = fixture.module;
        const auto previous = fixture.input.parameters->values;
        std::promise<RequestId> reached;
        auto original = reached.get_future();
        std::promise<void> release;
        auto permitCanRun = release.get_future();
        fixture.input.radio->beforeSendPermit = [&](const RadioSwitchRequest &request) {
            reached.set_value(request.step.request);
            permitCanRun.wait();
        };
        auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
        if (original.wait_for(std::chrono::seconds(3)) != std::future_status::ready) {
            release.set_value();
            FAIL() << "The first C1 CHECK never reached the original platform permission boundary";
        }
        const auto request = original.get();
        EXPECT_FALSE(module->AcceptPrimarySwitchTimeout(request, 45000));
        EXPECT_FALSE(module->AcceptPrimarySwitchTimeout(request, 59999));
        if (protocol) {
            fixture.input.dispatch->Advance(44999);
            EXPECT_EQ(fixture.input.dispatch->Audit().delivered, 0u);
            EXPECT_EQ(fixture.input.dispatch->Audit().pending, 1u);
            fixture.input.dispatch->Advance(1);
            EXPECT_EQ(fixture.input.dispatch->Audit().delivered, 1u);
        } else {
            EXPECT_TRUE(module->AcceptPrimarySwitchTimeout(request, 60000));
            EXPECT_EQ(fixture.input.dispatch->Audit().cancelled, 1u);
        }
        EXPECT_FALSE(module->AcceptPrimarySwitchTimeout(request, 60000));
        release.set_value();
        EXPECT_EQ(caller.get(), OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL);
        EXPECT_TRUE(fixture.input.radio->history.empty());
        EXPECT_EQ(fixture.input.parameters->values.at(kPrimary), previous.at(kPrimary));
        EXPECT_EQ(fixture.input.parameters->values.at(kIccid), previous.at(kIccid));
        EXPECT_EQ(fixture.input.parameters->values.at(kData), previous.at(kData));
        EXPECT_EQ(fixture.host->accountsChanged, 0u);
        EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    }
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1WaitFallbackKeepsOriginalCheckGroupUntilRecoveryAfterStop
// business: Primary 兼容入口与原请求完成 / Formal C1 Wait Fallback Keeps Original Check Group Until Recovery After Stop
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioDeviceResult
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_FALSE(module->AcceptRadioDeviceResult(reply)) | EXPECT_TRUE(module->AcceptRadioDeviceResult(reply)) | EXPECT_EQ(fixture.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1WaitFallbackKeepsOriginalCheckGroupUntilRecoveryAfterStop)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto module = fixture.module;
    const auto previous = fixture.input.parameters->values;
    auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
    if (!fixture.wait->WaitUntilCallerIsWaiting()) {
        fixture.wait->Expire();
        FAIL() << "The formal C1 caller did not enter its original wait";
    }
    ASSERT_EQ(fixture.input.radio->history.size(), 2u);
    fixture.wait->Expire();
    EXPECT_EQ(caller.get(), OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(fixture.input.dispatch->Audit().cancelled, 1u);
    EXPECT_EQ(fixture.input.dispatch->Audit().delivered, 0u);
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    for (size_t index = 0; index < 2; ++index) {
        auto reply = fixture.ReplyAt(index);
        reply.result.effect = EffectKnowledge::ConfirmedNotApplied;
        reply.result.legacyResult = OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
        EXPECT_FALSE(module->AcceptRadioDeviceResult(reply));
        reply.currentStateVerified = true;
        EXPECT_TRUE(module->AcceptRadioDeviceResult(reply));
        EXPECT_FALSE(module->AcceptRadioDeviceResult(reply));
        if (index == 0) {
            EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
            EXPECT_EQ(fixture.input.parameters->values.at(kPrimary), "1");
        }
    }
    EXPECT_EQ(fixture.input.parameters->values.at(kPrimary), previous.at(kPrimary));
    EXPECT_EQ(fixture.input.parameters->values.at(kIccid), previous.at(kIccid));
    EXPECT_EQ(fixture.input.radio->history.size(), 2u);
    EXPECT_EQ(fixture.host->accountsChanged, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1BackgroundSuccessNotifiesOnceAfterOriginalCallerFails
// business: Primary 兼容入口与原请求完成 / Formal C1 Background Success Notifies Once After Original Caller Fails
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(fixture.host->accountsChanged, 1u) | EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1BackgroundSuccessNotifiesOnceAfterOriginalCallerFails)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto module = fixture.module;
    auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
    if (!fixture.wait->WaitUntilCallerIsWaiting()) {
        fixture.wait->Expire();
        FAIL() << "The formal C1 caller did not enter its original wait";
    }
    ASSERT_NO_FATAL_FAILURE(fixture.FinishFailedCheck());
    EXPECT_EQ(caller.get(), OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(fixture.host->accountsChanged, 0u);
    EXPECT_EQ(fixture.input.dispatch->Audit().pending, 1u);
    fixture.input.radio->requiresDevice = true;
    fixture.input.dispatch->Advance(999);
    const auto &commands = fixture.input.radio->history;
    ASSERT_EQ(commands.size(), 4u);
    const auto initial = commands.front().first;
    fixture.input.dispatch->Advance(1);
    for (const uint32_t phase : {1u, 2u, 4u}) {
        const size_t first = phase == 1 ? 4u : phase == 2 ? 6u : 8u;
        ASSERT_EQ(commands.size(), first + 2);
        for (size_t member = 0; member < 2; ++member) {
            const auto request = commands[first + member].first;
            EXPECT_EQ(request.mode, PrimarySwitchMode::ThreePhaseProtocol);
            EXPECT_EQ(request.phase, phase);
            EXPECT_EQ(request.step.request, initial.step.request);
            EXPECT_EQ(request.step.attempt, 1u);
            EXPECT_NE(request.protocolSession, initial.protocolSession);
            EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(first + member, phase == 2)));
        }
    }
    EXPECT_EQ(fixture.host->accountsChanged, 1u);
    EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1});
    EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1});
    EXPECT_EQ(fixture.input.dispatch->Audit().pending, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1RejectedRetryLeavesConfirmedOriginalRoundDrained
// business: Primary 兼容入口与原请求完成 / Formal C1 Rejected Retry Leaves Confirmed Original Round Drained
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(fixture.input.dispatch->Audit().scheduled, 1u) | EXPECT_EQ(fixture.input.radio->history.size(), 4u) | EXPECT_EQ(fixture.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1RejectedRetryLeavesConfirmedOriginalRoundDrained)
{
    DedicatedPrimaryTestFixture fixture(true);
    fixture.input.dispatch->rejectRetryRegistration = true;
    const auto module = fixture.module;
    auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
    if (!fixture.wait->WaitUntilCallerIsWaiting()) {
        fixture.wait->Expire();
        FAIL() << "The formal C1 caller did not enter its original wait";
    }
    ASSERT_NO_FATAL_FAILURE(fixture.FinishFailedCheck());
    EXPECT_EQ(caller.get(), OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(fixture.input.dispatch->Audit().pending, 0u);
    EXPECT_EQ(fixture.input.dispatch->Audit().scheduled, 1u);
    fixture.input.dispatch->Advance(60000);
    EXPECT_EQ(fixture.input.radio->history.size(), 4u);
    EXPECT_EQ(fixture.host->accountsChanged, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalC1ProtocolDeadlineCannotConsumeTheOriginalStoreRestore
// business: Primary 兼容入口与原请求完成 / Formal C1 Protocol Deadline Cannot Consume The Original Store Restore
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_TRUE(module->AcceptRadioDeviceResult(reply)) | EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(6))) | EXPECT_EQ(fixture.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalC1ProtocolDeadlineCannotConsumeTheOriginalStoreRestore)
{
    DedicatedPrimaryTestFixture fixture(true);
    const auto module = fixture.module;
    auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
    if (!fixture.wait->WaitUntilCallerIsWaiting()) {
        fixture.wait->Expire();
        FAIL() << "The formal C1 caller did not enter its original wait";
    }
    ASSERT_NO_FATAL_FAILURE(fixture.FinishFailedCheck());
    EXPECT_EQ(caller.get(), OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL);
    fixture.input.dispatch->Advance(1000);
    ASSERT_EQ(fixture.input.radio->history.size(), 6u);
    for (size_t index = 4; index < 6; ++index) {
        auto reply = fixture.ReplyAt(index);
        reply.result.effect = EffectKnowledge::ConfirmedNotApplied;
        reply.result.legacyResult = OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
        EXPECT_TRUE(module->AcceptRadioDeviceResult(reply));
    }
    ASSERT_EQ(fixture.input.radio->history.size(), 8u);
    EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.ReplyAt(6)));

    std::promise<void> entered;
    auto restoring = entered.get_future();
    std::promise<void> release;
    auto writeCanReturn = release.get_future();
    bool blocked = false;
    fixture.input.parameters->writeResult = [&](const std::string &key) {
        if (key == kPrimary && !blocked) {
            blocked = true;
            entered.set_value();
            writeCanReturn.wait();
        }
        return AssignmentParameterResult {0, true};
    };
    const auto end = fixture.ReplyAt(7);
    auto response = std::async(std::launch::async, [&] { return module->AcceptRadioDeviceResult(end); });
    if (restoring.wait_for(std::chrono::seconds(3)) != std::future_status::ready) {
        release.set_value();
        FAIL() << "The final C1 response never reached the original Store restoration";
    }
    EXPECT_EQ(fixture.input.dispatch->Audit().pending, 0u);
    fixture.input.dispatch->Advance(45000);
    EXPECT_EQ(fixture.input.dispatch->Audit().delivered, 1u);
    release.set_value();
    EXPECT_TRUE(response.get());
    EXPECT_EQ(fixture.input.radio->history.size(), 8u);
    EXPECT_EQ(fixture.input.parameters->values.at(kPrimary), "0");
    EXPECT_EQ(fixture.input.dispatch->Audit().pending, 1u);
    EXPECT_EQ(fixture.host->accountsChanged, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.DedicatedSwitchAwaitsOriginalCompletionThroughFormalModule
// business: Primary 兼容入口与原请求完成 / Dedicated Switch Awaits Original Completion Through Formal Module
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch → PlanPrimarySwitch → AssignmentService::SubmitRadioOutsideCommit → ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → ResourceRadioRuntime::AcceptDeviceResult → AssignmentService::AcceptRadioStep
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1}) | EXPECT_FALSE(module->AcceptRadioDeviceResult(reply))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId | role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch | device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::SwitchPrimaryRadio | device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::AcceptDeviceResult | role_assignment/assignment_service.cpp#AssignmentService::AcceptRadioStep
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, DedicatedSwitchAwaitsOriginalCompletionThroughFormalModule)
{
    DedicatedPrimaryTestFixture fixture;
    const auto module = fixture.module;
    auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
    if (!fixture.wait->WaitUntilCallerIsWaiting()) {
        fixture.wait->Expire();
        FAIL() << "The formal compatible Primary entry never awaited its original device result";
    }
    ASSERT_TRUE(fixture.input.radio->sent);
    const auto &request = fixture.input.radio->sent->first;
    EXPECT_EQ(request.mode, PrimarySwitchMode::WithoutModemRestart);
    EXPECT_EQ(request.step.request.epoch, module->Epoch());
    ASSERT_TRUE(request.member);
    EXPECT_EQ(request.member->nativeMember, 200u);
    EXPECT_EQ(request.target, SlotId {1});
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::InFlight);
    EXPECT_FALSE(module->ReadAssignment().lastPrimary);
    EXPECT_EQ(module->SetDefaultCellularDataSlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_FAIL);
    EXPECT_EQ(module->SetDefaultVoiceSlotId(0, {7}), 0);
    EXPECT_EQ(module->ReadAssignment().defaultVoice, SubscriptionId {40});
    const auto reply = fixture.Reply(EffectKnowledge::ConfirmedApplied, 0);
    EXPECT_TRUE(module->AcceptRadioDeviceResult(reply));
    EXPECT_EQ(caller.get(), 0);

    EXPECT_EQ(fixture.host->accountsChanged, 2u);
    EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1});
    EXPECT_EQ(module->ReadAssignment().lastData, SlotId {1});
    EXPECT_EQ(fixture.input.parameters->writes, (std::vector<std::pair<std::string, std::string>> {
        {kPreference, "true"}, {kPrimary, "1"}, {kIccid, kEncoded1}, {kData, "1"}}));
    EXPECT_FALSE(module->AcceptRadioDeviceResult(reply));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalDedicatedSwitchRetainsStoreReceiptDiscoveredAfterStartReturns
// business: Primary 兼容入口与原请求完成 / Formal Dedicated Switch Retains Store Receipt Discovered After Start Returns
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain → SimModule::ReconcilePrimaryParameter
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(receipt->request, *original) | EXPECT_EQ(receipt->outstanding, AssignmentService::C0Stage::PrimaryParameters) | EXPECT_FALSE(module->StartPrimarySwitch(Command(*binding)))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalDedicatedSwitchRetainsStoreReceiptDiscoveredAfterStartReturns)
{
    DedicatedPrimaryTestFixture fixture;
    const auto module = fixture.module;
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    fixture.input.parameters->writeResult = [](const std::string &key) {
        return key == kIccid ? AssignmentParameterResult {-1, false} : AssignmentParameterResult {0, true};
    };
    const auto original = module->StartPrimarySwitch(Command(*binding));
    ASSERT_TRUE(original);
    EXPECT_FALSE(module->ReadC0Receipt());
    ASSERT_TRUE(fixture.input.radio->sent);
    EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.Reply(EffectKnowledge::ConfirmedApplied, 0)));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);

    const auto receipt = module->ReadC0Receipt();
    ASSERT_TRUE(receipt);
    EXPECT_EQ(receipt->request, *original);
    EXPECT_EQ(receipt->outstanding, AssignmentService::C0Stage::PrimaryParameters);
    const auto write = receipt->writes[static_cast<size_t>(C0ParameterKey::PrimaryIccid)];
    ASSERT_TRUE(write);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    EXPECT_FALSE(module->StartPrimarySwitch(Command(*binding)));
    EXPECT_FALSE(module->ReconcilePrimaryParameter(write->operation));

    fixture.input.parameters->values[kIccid] = kEncoded1;
    fixture.input.parameters->evidence = C0ParameterEvidence {write->operation,
        {{0, true}, EffectKnowledge::ConfirmedApplied}};
    EXPECT_TRUE(module->ReconcilePrimaryParameter(write->operation));
    EXPECT_FALSE(module->ReadC0Receipt());
    EXPECT_TRUE(fixture.input.output->events.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalDedicatedSwitchHandlesReplyBeforeSubmitReturns
// business: Primary 兼容入口与原请求完成 / Formal Dedicated Switch Handles Reply Before Submit Returns
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(fixture.host->accountsChanged, 1u) | EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1}) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalDedicatedSwitchHandlesReplyBeforeSubmitReturns)
{
    DedicatedPrimaryTestFixture fixture;
    const auto module = fixture.module;
    fixture.input.radio->beforeSubmitReturn = [&] {
        EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.Reply(EffectKnowledge::ConfirmedApplied, 0)));
        EXPECT_EQ(fixture.input.parameters->writes.size(), 1u);
        EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::InFlight);
    };

    EXPECT_EQ(module->SetPrimarySlotId(1, {7}), 0);
    EXPECT_EQ(fixture.host->accountsChanged, 1u);
    EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1});
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.FormalDedicatedTimeoutClosesOnlyAfterOriginalDeviceRecovery
// business: Primary 兼容入口与原请求完成 / Formal Dedicated Timeout Closes Only After Original Device Recovery
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptRadioDeviceResult
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；FakeAssignmentParameterPort → AssignmentParameterPort；FakeLegacyPrimaryWaitPort → LegacyPrimaryWaitPort（同步调用）
// assertions: EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available) | EXPECT_EQ(fixture.host->accountsChanged, 0u) | EXPECT_EQ(fixture.input.parameters->writes.size(), 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, FormalDedicatedTimeoutClosesOnlyAfterOriginalDeviceRecovery)
{
    DedicatedPrimaryTestFixture fixture;
    fixture.input.radio->disposition = RadioSubmitDisposition::HandoffUnknown;
    const auto module = fixture.module;
    auto caller = std::async(std::launch::async, [&] { return module->SetPrimarySlotId(1, {7}); });
    if (!fixture.wait->WaitUntilCallerIsWaiting()) {
        fixture.wait->Expire();
        FAIL() << "The formal Primary entry never awaited the still unclassified device effect";
    }
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    fixture.wait->Expire();
    EXPECT_EQ(caller.get(), OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);

    ASSERT_TRUE(fixture.input.radio->sent);
    const auto status = OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
    EXPECT_FALSE(module->AcceptRadioDeviceResult(fixture.Reply(EffectKnowledge::ConfirmedNotApplied, status)));
    EXPECT_TRUE(module->AcceptRadioDeviceResult(fixture.Reply(EffectKnowledge::ConfirmedNotApplied, status, true)));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_EQ(fixture.host->accountsChanged, 0u);
    EXPECT_EQ(fixture.input.parameters->writes.size(), 1u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.OriginalRadioDeliverySurvivesUnacknowledgedOwnerPost
// business: Primary 兼容入口与原请求完成 / Original Radio Delivery Survives Unacknowledged Owner Post
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::StartPrimarySwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StartPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::AcceptRadioDeviceResult → SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(fixture.input.completion->results.empty()) | EXPECT_EQ(fixture.input.completion->results, std::vector<int32_t> {0}) | EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StartPrimarySwitch
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, OriginalRadioDeliverySurvivesUnacknowledgedOwnerPost)
{
    for (const bool accepted : {false, true}) {
        SCOPED_TRACE(accepted);
        DedicatedPrimaryTestFixture fixture;
        const auto &module = fixture.module;
        const auto binding = module->FindBinding({1});
        ASSERT_TRUE(binding);
        ASSERT_TRUE(module->StartPrimarySwitch(Command(*binding)));
        auto &dispatch = *fixture.input.dispatch;
        dispatch.defer = true;
        dispatch.failNextOwnerPost = !accepted;
        dispatch.failNextOwnerPostAfterEnqueue = accepted;
        const auto original = fixture.Reply(EffectKnowledge::ConfirmedApplied, 0);

        EXPECT_FALSE(module->AcceptRadioDeviceResult(original)); // Owner post was not acknowledged.
        EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
        EXPECT_TRUE(fixture.input.completion->results.empty());
        EXPECT_EQ(module->FlushRadioOwnerDeliveries(), !accepted);
        EXPECT_EQ(dispatch.PendingOwnerTasks(), 1u);
        dispatch.RunOwnerTasks();
        EXPECT_TRUE(module->FlushRadioOwnerDeliveries());
        EXPECT_EQ(dispatch.PendingOwnerTasks(), 0u);
        EXPECT_EQ(fixture.input.completion->results, std::vector<int32_t> {0});
        EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {1});
        EXPECT_FALSE(module->AcceptRadioDeviceResult(original));
        dispatch.defer = false;
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    }
}

namespace {
class RecordingLegacyPinHostPort final : public LegacyPinHostPort {
public:
    struct Result {
        uint64_t callback;
        int32_t status;
        std::optional<int32_t> unlockResult;
        int32_t remaining;
    };
    std::optional<CompletionId> RetainPinCallback(LegacyCallbackRef callback) override
    {
        return callback.token == 0 ? std::nullopt : std::optional<CompletionId> {{callback.token}};
    }
    void ReleasePinCallback(CompletionId) override { ++released; }
    bool PostPinTask(std::function<void()> task) override
    {
        if (!acceptTasks) { return false; }
        tasks.push_back(std::move(task));
        return true;
    }
    int32_t PinError(LegacyPinError error) const override
    {
        using namespace OHOS::Telephony;
        switch (error) {
            case LegacyPinError::Unavailable: return TELEPHONY_ERR_LOCAL_PTR_NULL;
            case LegacyPinError::RilFailure: return TELEPHONY_ERR_RIL_CMD_FAIL;
            case LegacyPinError::WaitExpired: return CORE_ERR_SIM_CARD_UPDATE_FAILED;
            case LegacyPinError::NoCard: return TELEPHONY_ERR_NO_SIM_CARD;
        }
        return TELEPHONY_ERR_FAIL;
    }
    void TransferOriginalPinResult(CompletionId callback, int32_t status,
        std::optional<int32_t> unlockResult, int32_t remaining) override
    { results.push_back({callback.value, status, unlockResult, remaining}); }
    void CacheSuccessfulPinCredential(
        const SessionRef &session, PinCredentialKind kind, const std::u16string &credential) override
    { credentials.push_back({session, kind, credential}); }
    void NotifyPinStateChanged(const SessionRef &session) override { changed.push_back(session); }
    void RunNext()
    {
        ASSERT_FALSE(tasks.empty());
        auto task = std::move(tasks.front());
        tasks.erase(tasks.begin());
        task();
    }

    bool acceptTasks {true};
    size_t released {0};
    std::vector<std::function<void()>> tasks;
    std::vector<Result> results;
    std::vector<SessionRef> changed;
    struct Credential {
        SessionRef session;
        PinCredentialKind kind;
        std::u16string credential;
    };
    std::vector<Credential> credentials;
};

class FakePinIoPort final : public PinIoPort {
public:
    struct PukCommand {
        CardCommandTicket ticket;
        std::u16string puk;
        std::u16string newPin;
    };
    explicit FakePinIoPort(std::optional<ResourceKey> resource = std::nullopt) : resource_(std::move(resource)) {}
    std::vector<ResourceKey> InitialResources() const override
    {
        if (resource_) { return {*resource_}; }
        return {{"primary-shared"}, {"other-card-ef"}};
    }
    PinRouteResult ResolvePinRoute(SlotId slot) override
    {
        if (routeFailure) { return *routeFailure; }
        const auto resource = resource_.value_or(ResourceKey {
            slot == SlotId {1} ? "primary-shared" : "other-card-ef"});
        return PinIoRoute {{slot, "USIM"}, {resource}};
    }
    bool SubmitUnlockPin(const CardCommandTicket &ticket, const std::u16string &pin) override
    {
        commands.emplace_back(ticket, pin);
        if (onSubmit) { onSubmit(Reply(commands.size() - 1, PinReplyStatus::Unlocked, 3)); }
        return true;
    }
    bool SubmitUnlockPuk(const CardCommandTicket &ticket, const std::u16string &puk,
        const std::u16string &newPin) override
    {
        pukCommands.push_back({ticket, puk, newPin});
        return acceptPukCommands;
    }
    CardCommandEvidence Reply(size_t index, PinReplyStatus status, int32_t remaining) const
    {
        return ReplyFor(commands.at(index).first, status, remaining);
    }
    CardCommandEvidence PukReply(size_t index, PinReplyStatus status, int32_t remaining) const
    {
        return ReplyFor(pukCommands.at(index).ticket, status, remaining);
    }
    std::vector<std::pair<CardCommandTicket, std::u16string>> commands;
    std::vector<PukCommand> pukCommands;
    bool acceptPukCommands {true};
    std::optional<PinRouteFailure> routeFailure;
    std::function<void(const CardCommandEvidence &)> onSubmit;
private:
    static CardCommandEvidence ReplyFor(const CardCommandTicket &ticket, PinReplyStatus status, int32_t remaining)
    {
        auto effect = status == PinReplyStatus::Unlocked ? EffectKnowledge::ConfirmedApplied :
            status == PinReplyStatus::TimedOut ? EffectKnowledge::Unknown : EffectKnowledge::ConfirmedNotApplied;
        const bool ended = status != PinReplyStatus::TimedOut;
        return {ticket, effect, ended, ended, ended, false, PinReply {status, remaining}};
    }
    const std::optional<ResourceKey> resource_;
};

struct PinIoTestFixture {
    std::shared_ptr<RecordingLegacyPrimaryHostPort> permission = std::make_shared<RecordingLegacyPrimaryHostPort>();
    std::shared_ptr<RecordingLegacyPinHostPort> host = std::make_shared<RecordingLegacyPinHostPort>();
    std::shared_ptr<FakePinIoPort> io = std::make_shared<FakePinIoPort>();
    LiveCardDiscoveryTestFixture live;

    explicit PinIoTestFixture(std::shared_ptr<EfIoPort> iccid = {})
        : live(permission, {}, {}, {}, {}, {}, std::move(iccid), io, host) {}

    std::optional<SessionRef> ObserveLocked(SlotId slot, uint64_t generation = 1)
    {
        auto session = live.module->ObserveCardApplication({slot, "USIM"}, generation);
        EXPECT_TRUE(session && live.module->ObservePinLocked(*session));
        return session;
    }
};
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPin.WrongThenSuccessfulUsesOriginalApiContract
// business: PIN 解锁和兼容回执 / Wrong Then Successful Uses Original Api Contract
// preconditions: 受控会话、锁状态和 PIN 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(module->ReadLockState(*session), CardLockState::Locked) | EXPECT_EQ(module->ReadLockState(*session), CardLockState::NotReady)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实 SIM PIN 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPin, WrongThenSuccessfulUsesOriginalApiContract)
{
    using namespace SimGuard;
    PinIoTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = fixture.ObserveLocked({0});
    ASSERT_TRUE(session);
    size_t call = 0;
    ExerciseWrongThenSuccessfulPin([&](const char *pin) {
        const std::string value(pin);
        EXPECT_EQ(module->UnlockPin(0, std::u16string(value.begin(), value.end()), {7}, {40 + call}), 0);
        fixture.host->RunNext();
        const auto status = call == 0 ? PinReplyStatus::Incorrect : PinReplyStatus::Unlocked;
        EXPECT_TRUE(module->AcceptPinIoEvidence(fixture.io->Reply(call, status, call == 0 ? 2 : 3)));
        const auto &result = fixture.host->results.at(call++);
        const auto legacy = !result.unlockResult ? Unlock::Failure :
            *result.unlockResult == 0 ? Unlock::Ok : Unlock::Incorrect;
        return UnlockResult {result.status, legacy, result.remaining};
    }, [&] { EXPECT_EQ(module->ReadLockState(*session), CardLockState::Locked); });
    EXPECT_EQ(module->ReadLockState(*session), CardLockState::NotReady);
    ASSERT_EQ(fixture.host->credentials.size(), 1u);
    EXPECT_EQ(fixture.host->credentials.front().session, *session);
    EXPECT_EQ(fixture.host->credentials.front().kind, PinCredentialKind::PinEnable);
    EXPECT_EQ(fixture.host->credentials.front().credential, u"1234");
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPuk.WrongThenSuccessfulUsesOriginalApiContract
// business: PUK 解锁和原设备请求 / Wrong Then Successful Uses Original Api Contract
// preconditions: 受控会话、锁状态和 PUK 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPuk
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPuk → SimModule::QueuePinEntry → PinUnlockRuntime::UnlockPuk → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(fixture.host->results.size(), 2u) | EXPECT_TRUE(fixture.io->commands.empty()) | EXPECT_FALSE(module->FindBinding({0}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPuk
// coverage_boundary: 真实 SIM PUK 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPuk, WrongThenSuccessfulUsesOriginalApiContract)
{
    using namespace SimGuard;
    PinIoTestFixture fixture;
    const auto &module = fixture.live.module;
    const auto session = fixture.ObserveLocked({0});
    ASSERT_TRUE(session);
    ASSERT_FALSE(module->FindBinding({0}));
    size_t call = 0;

    ExerciseWrongThenSuccessfulPuk([&](const char *newPin, const char *puk) {
        const std::string pinValue(newPin);
        const std::string pukValue(puk);
        const std::u16string expectedPin(pinValue.begin(), pinValue.end());
        const std::u16string expectedPuk(pukValue.begin(), pukValue.end());
        EXPECT_EQ(module->UnlockPuk(0, expectedPin, expectedPuk, {7}, {40 + call}), 0);
        EXPECT_EQ(fixture.io->pukCommands.size(), call);
        fixture.host->RunNext();
        const auto &sent = fixture.io->pukCommands.at(call);
        EXPECT_EQ(sent.ticket.kind, CardCommandKind::UnlockPuk);
        EXPECT_EQ(sent.ticket.session, *session);
        EXPECT_EQ(sent.puk, expectedPuk);
        EXPECT_EQ(sent.newPin, expectedPin);
        const auto status = sent.puk == u"12345678" ? PinReplyStatus::Unlocked : PinReplyStatus::Incorrect;
        EXPECT_TRUE(module->AcceptPinIoEvidence(fixture.io->PukReply(call, status, 7)));
        const auto &result = fixture.host->results.at(call);
        EXPECT_EQ(result.callback, 40u + call);
        ++call;
        const auto legacy = result.unlockResult == 0 ? Unlock::Ok :
            result.unlockResult == -1 ? Unlock::Incorrect : Unlock::Failure;
        return UnlockResult {result.status, legacy, result.remaining};
    }, [&] {
        EXPECT_EQ(module->ReadLockState(*session), CardLockState::Locked);
        EXPECT_TRUE(fixture.host->changed.empty());
    });
    EXPECT_EQ(module->ReadLockState(*session), CardLockState::NotReady);
    EXPECT_EQ(fixture.host->changed, std::vector<SessionRef> {*session});
    EXPECT_EQ(fixture.host->results.size(), 2u);
    ASSERT_EQ(fixture.host->credentials.size(), 1u);
    EXPECT_EQ(fixture.host->credentials.front().session, *session);
    EXPECT_EQ(fixture.host->credentials.front().kind, PinCredentialKind::PinAlter);
    EXPECT_EQ(fixture.host->credentials.front().credential, u"2468");
    EXPECT_TRUE(fixture.io->commands.empty());
    EXPECT_FALSE(module->FindBinding({0}));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPuk.ConfirmsOnlyOriginalCommandAndRetainsSharedResourceUntilDeviceEnd
// business: PUK 解锁和原设备请求 / Confirms Only Original Command And Retains Shared Resource Until Device End
// preconditions: 受控会话、锁状态和 PUK 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPuk
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPuk → SimModule::QueuePinEntry → PinUnlockRuntime::UnlockPuk → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(fixture.host->results[2].status, TELEPHONY_ERR_RIL_CMD_FAIL) | EXPECT_EQ(module->ReadLockState(*session), CardLockState::Locked) | EXPECT_EQ(fixture.host->results.size(), 3u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPuk
// coverage_boundary: 真实 SIM PUK 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPuk, ConfirmsOnlyOriginalCommandAndRetainsSharedResourceUntilDeviceEnd)
{
    using namespace OHOS::Telephony;
    PinIoTestFixture fixture;
    const auto &module = fixture.live.module;
    const auto session = fixture.ObserveLocked({1});
    ASSERT_TRUE(session);
    ASSERT_EQ(module->UnlockPuk(1, u"2468", u"00000000", {7}, {31}), 0);
    fixture.host->RunNext();
    ASSERT_TRUE(module->AcceptPinIoEvidence(fixture.io->PukReply(0, PinReplyStatus::Failed, 7)));
    ASSERT_EQ(fixture.host->results.size(), 1u);
    EXPECT_EQ(fixture.host->results[0].callback, 31u);
    EXPECT_EQ(fixture.host->results[0].status, TELEPHONY_ERR_RIL_CMD_FAIL);
    EXPECT_FALSE(fixture.host->results[0].unlockResult);

    ASSERT_EQ(module->UnlockPuk(1, u"2468", u"12345678", {7}, {32}), 0);
    fixture.host->RunNext();
    ASSERT_EQ(fixture.io->pukCommands.size(), 2u);
    const auto timeout = fixture.io->PukReply(1, PinReplyStatus::TimedOut, 0);
    auto wrongKind = timeout;
    wrongKind.ticket.kind = CardCommandKind::UnlockPin;
    EXPECT_FALSE(module->AcceptPinIoEvidence(wrongKind));
    EXPECT_EQ(fixture.host->results.size(), 1u);
    ASSERT_TRUE(module->AcceptPinIoEvidence(timeout));
    ASSERT_EQ(fixture.host->results.size(), 2u);
    EXPECT_EQ(fixture.host->results[1].callback, 32u);
    EXPECT_EQ(fixture.host->results[1].status, CORE_ERR_SIM_CARD_UPDATE_FAILED);
    EXPECT_FALSE(fixture.host->results[1].unlockResult);

    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {33}), 0);
    fixture.host->RunNext();
    EXPECT_TRUE(fixture.io->commands.empty());
    ASSERT_EQ(fixture.host->results.size(), 3u);
    EXPECT_EQ(fixture.host->results[2].callback, 33u);
    EXPECT_EQ(fixture.host->results[2].status, TELEPHONY_ERR_RIL_CMD_FAIL);
    EXPECT_EQ(module->ReadLockState(*session), CardLockState::Locked);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    const auto close = module->ReadCloseReceipt();
    ASSERT_EQ(close.card.size(), 1u);
    EXPECT_EQ(close.card[0].original, timeout.ticket);
    EXPECT_TRUE(close.card[0].quarantined);

    auto late = fixture.io->PukReply(1, PinReplyStatus::Unlocked, 7);
    EXPECT_FALSE(module->AcceptPinIoEvidence(late));
    late.currentStateVerified = true;
    EXPECT_TRUE(module->AcceptPinIoEvidence(late));
    EXPECT_FALSE(module->AcceptPinIoEvidence(late));
    EXPECT_EQ(fixture.host->results.size(), 3u);
    EXPECT_TRUE(fixture.host->changed.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPuk.CharacterizesUnobservedRemovedAndUnavailableDevice
// business: PUK 解锁和原设备请求 / Characterizes Unobserved Removed And Unavailable Device
// preconditions: 受控会话、锁状态和 PUK 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPuk
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPuk → SimModule::QueuePinEntry → PinUnlockRuntime::UnlockPuk → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(fixture.io->pukCommands.front().ticket.session, *application) | EXPECT_FALSE(module->ReadLockState(*application)) | EXPECT_EQ(fixture.io->pukCommands.size(), 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPuk
// coverage_boundary: 真实 SIM PUK 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPuk, CharacterizesUnobservedRemovedAndUnavailableDevice)
{
    using namespace OHOS::Telephony;
    PinIoTestFixture fixture;
    const auto &module = fixture.live.module;
    const auto request = [&](uint64_t callback) {
        EXPECT_EQ(module->UnlockPuk(1, u"2468", u"12345678", {7}, {callback}), 0);
        fixture.host->RunNext();
        const auto &result = fixture.host->results.at(callback - 41);
        EXPECT_EQ(result.callback, callback);
        EXPECT_FALSE(result.unlockResult);
        return result.status;
    };

    fixture.io->routeFailure = PinRouteFailure::NoCard;
    const auto unobserved = request(41);
    EXPECT_EQ(unobserved, TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_TRUE(fixture.io->pukCommands.empty());
    fixture.io->routeFailure.reset();
    const auto application = fixture.ObserveLocked({1});
    ASSERT_TRUE(application);

    fixture.io->acceptPukCommands = false;
    const auto unavailable = request(42);
    EXPECT_EQ(unavailable, TELEPHONY_ERR_RIL_CMD_FAIL);
    ASSERT_EQ(fixture.io->pukCommands.size(), 1u);
    EXPECT_EQ(fixture.io->pukCommands.front().ticket.session, *application);

    ASSERT_TRUE(module->InvalidateVerifiedCard(*application));
    EXPECT_FALSE(module->ReadLockState(*application));
    const auto removed = request(43);
    EXPECT_EQ(removed, TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(fixture.io->pukCommands.size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    RecordProperty("unobserved", unobserved);
    RecordProperty("removed", removed);
    RecordProperty("device_unavailable", unavailable);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2CardComposition.PinAndEfUseSharedResourceAndOriginalRequestNamespace
// business: 卡侧跨操作资源与装配生命周期 / Pin And Ef Use Shared Resource And Original Request Namespace
// preconditions: 受控 Card/Radio/Store 边界的未结请求
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptIccidIoEvidence → SimModule::AcceptPinIoEvidence → SimModule::RefreshIccid → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->ReadLockState(*locked), CardLockState::NotReady) | ASSERT_EQ(iccid->commands.size(), 2u) | EXPECT_TRUE(module->FindBinding({1}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实共享硬件、Provider 与重建上层接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2CardComposition, PinAndEfUseSharedResourceAndOriginalRequestNamespace)
{
    auto iccid = std::make_shared<FakeEfIoPort>();
    PinIoTestFixture fixture(iccid);
    auto &module = fixture.live.module;
    const auto locked = fixture.ObserveLocked({1});
    const auto peer = module->ObserveCardApplication({{0}, "USIM"}, 1);
    ASSERT_TRUE(locked && peer);
    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {31}), 0);
    fixture.host->RunNext();
    ASSERT_EQ(fixture.io->commands.size(), 1u);
    const auto pinReply = fixture.io->Reply(0, PinReplyStatus::Unlocked, 3);
    ASSERT_TRUE(module->LoadIccid(*locked));
    EXPECT_TRUE(iccid->commands.empty());
    const auto peerRequest = module->LoadIccid(*peer);
    ASSERT_TRUE(peerRequest);
    ASSERT_EQ(iccid->commands.size(), 1u);
    EXPECT_NE(pinReply.ticket.step.request.value, peerRequest->value);
    EXPECT_FALSE(module->AcceptIccidIoEvidence(pinReply));
    EXPECT_FALSE(module->AcceptPinIoEvidence(iccid->Reply(0, kIccidMetadata)));

    EXPECT_TRUE(module->RefreshIccid(*peer));
    EXPECT_TRUE(module->AcceptIccidIoEvidence(iccid->Reply(0, kIccidMetadata)));
    EXPECT_EQ(iccid->commands.size(), 1u);
    EXPECT_TRUE(fixture.host->results.empty());
    EXPECT_TRUE(module->AcceptPinIoEvidence(pinReply));
    ASSERT_EQ(fixture.host->results.size(), 1u);
    EXPECT_EQ(module->ReadLockState(*locked), CardLockState::NotReady);

    ASSERT_TRUE(module->LoadIccid(*locked));
    ASSERT_EQ(iccid->commands.size(), 2u);
    ASSERT_TRUE(module->AcceptIccidIoEvidence(iccid->Reply(1, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(iccid->Reply(2, kFirstRawIccid)));
    EXPECT_TRUE(module->FindBinding({1}));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2CardComposition.StopSeparatesPinDeviceAndIccidStoreEffects
// business: 卡侧跨操作资源与装配生命周期 / Stop Separates Pin Device And Iccid Store Effects
// preconditions: 受控 Card/Radio/Store 边界的未结请求
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptIccidIoEvidence → SimModule::StopAcceptingAndDrain → SimModule::AcceptPinIoEvidence → SimModule::ReconcileDiscovery
// test_doubles: FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: ASSERT_EQ(fixture.io->commands.size(), 1u) | EXPECT_FALSE(module->FindBinding({0})) | EXPECT_EQ(fixture.host->results.size(), 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实共享硬件、Provider 与重建上层接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2CardComposition, StopSeparatesPinDeviceAndIccidStoreEffects)
{
    auto iccid = std::make_shared<FakeEfIoPort>();
    PinIoTestFixture fixture(iccid);
    auto &module = fixture.live.module;
    const auto locked = fixture.ObserveLocked({1});
    const auto peer = module->ObserveCardApplication({{0}, "USIM"}, 1);
    ASSERT_TRUE(locked && peer);
    fixture.live.store->stored = {-1, {}, false, true, EffectKnowledge::Unknown};

    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {31}), 0);
    fixture.host->RunNext();
    ASSERT_EQ(fixture.io->commands.size(), 1u);
    ASSERT_TRUE(module->LoadIccid(*peer));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(iccid->Reply(0, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(iccid->Reply(1, kFirstRawIccid)));
    ASSERT_TRUE(fixture.live.store->lastPlan);
    const auto original = *fixture.live.store->lastPlan;
    EXPECT_FALSE(module->FindBinding({0}));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);

    ASSERT_TRUE(module->AcceptPinIoEvidence(fixture.io->Reply(0, PinReplyStatus::Unlocked, 3)));
    EXPECT_EQ(fixture.host->results.size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    fixture.live.store->ProveApplied(original, {41});
    EXPECT_TRUE(module->ReconcileDiscovery(original.call));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2CardComposition.OriginalPinCompletionDuringCloseInvalidatesFirstReceipt
// business: 卡侧跨操作资源与装配生命周期 / Original Pin Completion During Close Invalidates First Receipt
// preconditions: 受控 Card/Radio/Store 边界的未结请求
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: ASSERT_EQ(fixture.host->results.size(), 1u) | EXPECT_EQ(fixture.host->results.front().callback, 31u) | EXPECT_EQ(fixture.host->results.size(), 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实共享硬件、Provider 与重建上层接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2CardComposition, OriginalPinCompletionDuringCloseInvalidatesFirstReceipt)
{
    PinIoTestFixture fixture;
    auto &module = fixture.live.module;
    const auto &dispatch = fixture.live.input.dispatch;
    ASSERT_TRUE(fixture.ObserveLocked({1}));
    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {31}), 0);
    fixture.host->RunNext();
    ASSERT_EQ(fixture.io->commands.size(), 1u);
    const auto reply = fixture.io->Reply(0, PinReplyStatus::Unlocked, 3);
    unsigned audits = 0;
    dispatch->afterAudit = [&] {
        if (++audits == 1) {
            EXPECT_TRUE(module->AcceptPinIoEvidence(reply));
            EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
        }
    };

    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_FALSE(module->AcceptPinIoEvidence(reply));
    ASSERT_EQ(fixture.host->results.size(), 1u);
    EXPECT_EQ(fixture.host->results.front().callback, 31u);
    const auto auditsBeforeSecondClose = audits;
    bool duplicateReachedSecondObservation = false;
    dispatch->afterAudit = [&] {
        if (++audits == auditsBeforeSecondClose + 2) {
            duplicateReachedSecondObservation = true;
            EXPECT_FALSE(module->AcceptPinIoEvidence(reply));
        }
    };
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_TRUE(duplicateReachedSecondObservation);
    EXPECT_EQ(fixture.host->results.size(), 1u);

    const auto auditsBeforeRetry = audits;
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_GE(audits - auditsBeforeRetry, 2u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    EXPECT_EQ(dispatch->seals, 1u);
    EXPECT_EQ(dispatch->cancels, 1u);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2CardComposition.RebuildRequiresPredecessorProofAndRejectsItsOldEfEvidence
// business: 卡侧跨操作资源与装配生命周期 / Rebuild Requires Predecessor Proof And Rejects Its Old Ef Evidence
// preconditions: 受控 Card/Radio/Store 边界的未结请求
// level: object_graph_integration
// entry_type: host_factory
// production_entry: CreateCoreSimModule
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: CreateCoreSimModule ⇢ 后续输入/回执：SimModule::AcceptIccidIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_FALSE(current->ReadIccidRecords(*currentSession)) | EXPECT_FALSE(current->FindBinding({1})) | EXPECT_TRUE(current->FindBinding({1}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#CreateCoreSimModule
// coverage_boundary: 真实共享硬件、Provider 与重建上层接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2CardComposition, RebuildRequiresPredecessorProofAndRejectsItsOldEfEvidence)
{
    IccidRecordsTestFixture previous;
    auto &old = previous.live.module;
    const auto oldSession = old->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(oldSession);
    ASSERT_TRUE(old->LoadIccid(*oldSession));
    ASSERT_TRUE(old->AcceptIccidIoEvidence(previous.io->Reply(0, kIccidMetadata)));
    const auto oldReply = previous.io->Reply(1, kFirstRawIccid);
    ASSERT_EQ(old->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);

    const auto io = std::make_shared<FakeEfIoPort>();
    const auto rebuild = [&] {
        auto ports = previous.live.input.Ports();
        ports.efIo = io;
        ports.initialEvidence = [&](const ResourceKey &, RuntimeEpoch epoch) {
            const bool predecessorEnded = old->StopAcceptingAndDrain() == SimModule::DrainResult::Drained;
            return InitialRecoveryEvidence {epoch, predecessorEnded, predecessorEnded};
        };
        return CreateCoreSimModule(std::move(ports), previous.live.input.catalog, {});
    };

    const auto blocked = rebuild();
    ASSERT_TRUE(std::holds_alternative<SimModuleInitFailure>(blocked));
    EXPECT_EQ(std::get<SimModuleInitFailure>(blocked).stage, SimModuleInitFailure::Stage::InitializeResources);
    EXPECT_TRUE(io->commands.empty());
    EXPECT_EQ(old->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    ASSERT_TRUE(old->AcceptIccidIoEvidence(oldReply));
    ASSERT_EQ(old->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);

    auto created = rebuild();
    ASSERT_TRUE(std::holds_alternative<CoreSimModuleHandle>(created));
    auto current = std::get<CoreSimModuleHandle>(std::move(created));
    ASSERT_NE(current->Epoch(), old->Epoch());
    const auto currentSession = current->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(currentSession);
    ASSERT_TRUE(current->LoadIccid(*currentSession));
    ASSERT_TRUE(current->AcceptIccidIoEvidence(io->Reply(0, kIccidMetadata)));
    const auto reply = io->Reply(1, "980000000000000000F2");
    EXPECT_EQ(reply.ticket.fence, oldReply.ticket.fence);
    EXPECT_EQ(reply.ticket.step.request.value, oldReply.ticket.step.request.value);
    EXPECT_FALSE(current->AcceptIccidIoEvidence(oldReply));
    EXPECT_EQ(current->ReadPrimaryResourceState(), ResourceState::InFlight);
    EXPECT_FALSE(current->ReadIccidRecords(*currentSession));
    EXPECT_FALSE(current->FindBinding({1}));

    ASSERT_TRUE(current->AcceptIccidIoEvidence(reply));
    const auto record = current->ReadIccidRecords(*currentSession);
    ASSERT_TRUE(record);
    EXPECT_EQ(record->decimal, "8900000000000000002");
    EXPECT_TRUE(current->FindBinding({1}));
    EXPECT_EQ(current->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPin.PreIdentityApplicationCompletesInlineAndMovesOnlyToNotReady
// business: PIN 解锁和兼容回执 / Pre Identity Application Completes Inline And Moves Only To Not Ready
// preconditions: 受控会话、锁状态和 PIN 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(fixture.host->results[0].remaining, 3) | EXPECT_EQ(module->ReadLockState(*session), CardLockState::NotReady) | EXPECT_FALSE(module->FindBinding({1}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实 SIM PIN 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPin, PreIdentityApplicationCompletesInlineAndMovesOnlyToNotReady)
{
    PinIoTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = fixture.ObserveLocked({1});
    ASSERT_TRUE(session);
    ASSERT_FALSE(module->FindBinding({1}));
    fixture.io->onSubmit = [&](const CardCommandEvidence &reply) {
        EXPECT_TRUE(module->AcceptPinIoEvidence(reply));
    };

    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {30}), 0);
    EXPECT_TRUE(fixture.io->commands.empty());
    fixture.host->RunNext();
    ASSERT_EQ(fixture.io->commands.size(), 1u);
    EXPECT_EQ(fixture.io->commands.front().first.session, *session);
    EXPECT_EQ(fixture.io->commands.front().first.kind, CardCommandKind::UnlockPin);
    EXPECT_EQ(fixture.io->commands.front().second, u"1234");

    ASSERT_EQ(fixture.host->results.size(), 1u);
    EXPECT_EQ(fixture.host->results[0].callback, 30u);
    EXPECT_EQ(fixture.host->results[0].status, 0);
    EXPECT_EQ(fixture.host->results[0].unlockResult, 0);
    EXPECT_EQ(fixture.host->results[0].remaining, 3);
    EXPECT_EQ(fixture.host->changed, std::vector<SessionRef> {*session});
    EXPECT_EQ(module->ReadLockState(*session), CardLockState::NotReady);
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_FALSE(module->AcceptPinIoEvidence(fixture.io->Reply(0, PinReplyStatus::Unlocked, 3)));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPin.WrongPasswordPreservesSuccessfulApiAndRemainingAttemptsAcrossTwoCards
// business: PIN 解锁和兼容回执 / Wrong Password Preserves Successful Api And Remaining Attempts Across Two Cards
// preconditions: 受控会话、锁状态和 PIN 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(wrong.unlockResult, -1) | EXPECT_EQ(module->ReadLockState(*first), CardLockState::Locked) | EXPECT_EQ(module->ReadLockState(*second), CardLockState::NotReady)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实 SIM PIN 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPin, WrongPasswordPreservesSuccessfulApiAndRemainingAttemptsAcrossTwoCards)
{
    PinIoTestFixture fixture;
    auto &module = fixture.live.module;
    const auto first = fixture.ObserveLocked({0});
    const auto second = fixture.ObserveLocked({1});
    ASSERT_TRUE(first && second);
    ASSERT_EQ(module->UnlockPin(0, u"5678", {7}, {31}), 0);
    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {32}), 0);
    fixture.host->RunNext();
    fixture.host->RunNext();
    ASSERT_EQ(fixture.io->commands.size(), 2u);

    ASSERT_TRUE(module->AcceptPinIoEvidence(fixture.io->Reply(1, PinReplyStatus::Unlocked, 3)));
    ASSERT_TRUE(module->AcceptPinIoEvidence(fixture.io->Reply(0, PinReplyStatus::Incorrect, 2)));
    ASSERT_EQ(fixture.host->results.size(), 2u);
    const auto wrong = fixture.host->results[1];
    EXPECT_EQ(wrong.callback, 31u);
    EXPECT_EQ(wrong.status, 0);
    EXPECT_EQ(wrong.unlockResult, -1);
    EXPECT_EQ(wrong.remaining, 2);
    EXPECT_EQ(module->ReadLockState(*first), CardLockState::Locked);
    EXPECT_EQ(module->ReadLockState(*second), CardLockState::NotReady);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPin.TransportFailureAndWaitExpirationUseDistinctOriginalErrors
// business: PIN 解锁和兼容回执 / Transport Failure And Wait Expiration Use Distinct Original Errors
// preconditions: 受控会话、锁状态和 PIN 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(fixture.host->results[1].status, CORE_ERR_SIM_CARD_UPDATE_FAILED) | EXPECT_FALSE(fixture.host->results[1].unlockResult) | EXPECT_EQ(fixture.host->results.size(), 2u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实 SIM PIN 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPin, TransportFailureAndWaitExpirationUseDistinctOriginalErrors)
{
    using namespace OHOS::Telephony;
    PinIoTestFixture fixture;
    auto &module = fixture.live.module;
    const auto session = fixture.ObserveLocked({1});
    ASSERT_TRUE(session);
    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {31}), 0);
    fixture.host->RunNext();
    ASSERT_TRUE(module->AcceptPinIoEvidence(fixture.io->Reply(0, PinReplyStatus::Failed, 0)));
    ASSERT_EQ(fixture.host->results.size(), 1u);
    EXPECT_EQ(fixture.host->results[0].status, TELEPHONY_ERR_RIL_CMD_FAIL);
    EXPECT_FALSE(fixture.host->results[0].unlockResult);

    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {32}), 0);
    fixture.host->RunNext();
    ASSERT_TRUE(module->AcceptPinIoEvidence(fixture.io->Reply(1, PinReplyStatus::TimedOut, 0)));
    ASSERT_EQ(fixture.host->results.size(), 2u);
    EXPECT_EQ(fixture.host->results[1].status, CORE_ERR_SIM_CARD_UPDATE_FAILED);
    EXPECT_FALSE(fixture.host->results[1].unlockResult);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    auto late = fixture.io->Reply(1, PinReplyStatus::Unlocked, 3);
    EXPECT_FALSE(module->AcceptPinIoEvidence(late));
    late.currentStateVerified = true;
    EXPECT_TRUE(module->AcceptPinIoEvidence(late));
    EXPECT_EQ(fixture.host->results.size(), 2u);
    EXPECT_TRUE(fixture.host->changed.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPin.ReplacedApplicationKeepsItsOwnLockedState
// business: PIN 解锁和兼容回执 / Replaced Application Keeps Its Own Locked State
// preconditions: 受控会话、锁状态和 PIN 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::AcceptPinIoEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: ASSERT_EQ(fixture.host->results.size(), 1u) | EXPECT_EQ(fixture.host->results[0].status, TELEPHONY_ERR_RIL_CMD_FAIL) | EXPECT_EQ(module->ReadLockState(*replacement), CardLockState::Locked)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实 SIM PIN 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPin, ReplacedApplicationKeepsItsOwnLockedState)
{
    using namespace OHOS::Telephony;
    PinIoTestFixture fixture;
    auto &module = fixture.live.module;
    ASSERT_TRUE(fixture.ObserveLocked({1}));
    ASSERT_EQ(module->UnlockPin(1, u"1234", {7}, {31}), 0);
    fixture.host->RunNext();
    const auto replacement = fixture.ObserveLocked({1}, 2);
    ASSERT_TRUE(replacement);

    ASSERT_TRUE(module->AcceptPinIoEvidence(fixture.io->Reply(0, PinReplyStatus::Unlocked, 3)));
    ASSERT_EQ(fixture.host->results.size(), 1u);
    EXPECT_EQ(fixture.host->results[0].status, TELEPHONY_ERR_RIL_CMD_FAIL);
    EXPECT_EQ(module->ReadLockState(*replacement), CardLockState::Locked);
    EXPECT_TRUE(fixture.host->changed.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T01.SameRawReplacementPublishesOnlyItsOwnPinCredential
// business: 物理卡状态及会话投影 / Same Raw Replacement Publishes Only Its Own Pin Credential
// preconditions: 独立装配 CardObservationRuntime、SessionRegistry 和 PinUnlockRuntime；USIM 同 raw PIN 状态换代
// level: component_integration
// entry_type: direct_component
// production_entry: PinUnlockRuntime::Unlock
// production_source: card/security/pin_unlock_runtime.cpp
// call_chain: PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard → CardCommandTransport::Submit ⇢ 原回执：CardCommandTransport::AcceptEvidence
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort
// assertions: 上一会话的迟到响应只完成原调用错误，替换会话仍 Locked；仅当前会话自己的成功回执进入 NotReady 并发布凭据
// breakpoints: card/security/pin_unlock_runtime.cpp#PinUnlockRuntime::Unlock
// coverage_boundary: 产品可信观察、查询/通知接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T01, SameRawReplacementPublishesOnlyItsOwnPinCredential)
{
    TopologyDiscoveryTestFixture fixture;
    constexpr RuntimeEpoch epoch {5, 9};
    constexpr SlotId slot {1};
    const CardApplicationTarget application {slot, "USIM"};
    SessionRegistry sessions(epoch);
    CardObservationRuntime card(fixture.catalog, sessions, fixture.topology, epoch);
    FakePinIoPort io;
    RecordingLegacyPinHostPort host;
    LegacyCompletion completion(fixture.completion, nullptr, nullptr, &host);
    ResourceBarrier resources(epoch);
    for (const auto &resource : io.InitialResources()) {
        ASSERT_TRUE(resources.RegisterForInitialCheck(resource));
        ASSERT_TRUE(resources.AcceptInitialRecoveryEvidence(resource, {epoch, true, true}));
    }
    CardCommandTransport transport(card, resources, epoch);
    PinUnlockRuntime pin(card, transport, io, completion);
    const auto original = card.ObserveCardApplication(application, 1);
    ASSERT_TRUE(original);
    ASSERT_TRUE(sessions.ObservePhysicalCard(slot, 1, PhysicalIccStatus::Pin, PhysicalCardType::Usim, original));
    pin.Unlock(slot, u"1234", {31});
    ASSERT_EQ(io.commands.size(), 1u);
    ASSERT_TRUE(transport.AcceptEvidence(io.Reply(0, PinReplyStatus::Unlocked, 3)));
    ASSERT_EQ(host.credentials.size(), 1u);
    EXPECT_EQ(host.credentials[0].session, *original);
    EXPECT_EQ(card.ReadLockState(*original), CardLockState::NotReady);

    pin.Unlock(slot, u"1234", {32});
    ASSERT_EQ(io.commands.size(), 2u);
    const auto late = io.Reply(1, PinReplyStatus::Unlocked, 3);
    EXPECT_EQ(late.ticket.session, *original);
    const auto replacement = card.ObserveCardApplication(application, 2);
    ASSERT_TRUE(replacement);
    ASSERT_TRUE(sessions.ObservePhysicalCard(slot, 2, PhysicalIccStatus::Pin, PhysicalCardType::Usim, replacement));
    ASSERT_TRUE(transport.AcceptEvidence(late));
    ASSERT_EQ(host.results.size(), 2u);
    EXPECT_EQ(host.results[1].callback, 32u);
    EXPECT_EQ(host.results[1].status, OHOS::Telephony::TELEPHONY_ERR_RIL_CMD_FAIL);
    EXPECT_EQ(host.changed, std::vector<SessionRef> {*original});
    EXPECT_EQ(host.credentials.size(), 1u);
    EXPECT_EQ(card.ReadLockState(*replacement), CardLockState::Locked);

    pin.Unlock(slot, u"5678", {33});
    ASSERT_EQ(io.commands.size(), 3u);
    const auto current = io.Reply(2, PinReplyStatus::Unlocked, 3);
    EXPECT_EQ(current.ticket.session, *replacement);
    ASSERT_TRUE(transport.AcceptEvidence(current));
    ASSERT_EQ(host.results.size(), 3u);
    EXPECT_EQ(host.results[2].callback, 33u);
    EXPECT_EQ(host.results[2].status, OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(host.results[2].unlockResult, 0);
    EXPECT_EQ(card.ReadLockState(*replacement), CardLockState::NotReady);
    EXPECT_FALSE(transport.AcceptEvidence(current));
    EXPECT_FALSE(transport.HasPending());
    EXPECT_EQ(host.changed, (std::vector<SessionRef> {*original, *replacement}));
    ASSERT_EQ(host.credentials.size(), 2u);
    EXPECT_EQ(host.credentials[1].session, *replacement);
    EXPECT_EQ(host.credentials[1].kind, PinCredentialKind::PinEnable);
    EXPECT_EQ(host.credentials[1].credential, u"5678");
}

// SIM_TEST_FLOW_BEGIN
// id: AF2UnlockPin.PermissionsAndQueueRejectionPrecedeTransport
// business: PIN 解锁和兼容回执 / Permissions And Queue Rejection Precede Transport
// preconditions: 受控会话、锁状态和 PIN 设备回执
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakePinIoPort → PinIoPort；RecordingLegacyPinHostPort → LegacyPinHostPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_TRUE(fixture.io->commands.empty()) | EXPECT_TRUE(fixture.host->results.empty())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实 SIM PIN 和产品回调传输
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2UnlockPin, PermissionsAndQueueRejectionPrecedeTransport)
{
    using namespace OHOS::Telephony;
    PinIoTestFixture fixture;
    auto &module = fixture.live.module;
    fixture.permission->system = false;
    EXPECT_EQ(module->UnlockPin(-1, u"1234", {7}, {0}), TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API);
    fixture.permission->system = true;
    fixture.permission->permitted = false;
    EXPECT_EQ(module->UnlockPin(-1, u"1234", {7}, {0}), TELEPHONY_ERR_PERMISSION_ERR);
    fixture.permission->permitted = true;
    EXPECT_EQ(module->UnlockPin(-1, u"1234", {7}, {0}), TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(module->UnlockPin(-1, u"1234", {7}, {31}), TELEPHONY_ERR_SLOTID_INVALID);
    fixture.host->acceptTasks = false;
    EXPECT_EQ(module->UnlockPin(1, u"1234", {7}, {31}), TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(fixture.host->released, 1u);
    EXPECT_TRUE(fixture.io->commands.empty());
    EXPECT_TRUE(fixture.host->results.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.LiveDualSimSetPrimaryThroughLegacyEntry
// business: Primary 兼容入口与原请求完成 / Live Dual Sim Set Primary Through Legacy Entry
// preconditions: 两张可信 USIM 已发现，槽 1 已映射到 Radio 已主卡端点，调用者可写
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch → PlanPrimarySwitch → AssignmentService::RunTrackedPrimaryParameters → AssignmentService::WriteTrackedParameter → AssignmentStoreAdapter::WriteC0Parameter → AssignmentService::CompleteOnce → LegacyCompletion::CompleteLegacyInt → LegacyCompletion::TakeRoleResult ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: 返回成功，Primary/Data 都是槽 1，四个参数写入，primary/data 在账户通知前发出，Radio 命令与外部异步结果均为零，Drain 后释放
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId | infrastructure/compatibility/api/legacy_primary_entry.cpp#LegacySimFacade::SetPrimarySlotId | account/topology_service.cpp#TopologyService::ReadPrimaryTarget | role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch | role_assignment/assignment_service.cpp#AssignmentService::RunTrackedPrimaryParameters
// coverage_boundary: C0 已主卡路径。B/C1 Radio 发送和回执、产品 IPC、系统参数和真实通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, LiveDualSimSetPrimaryThroughLegacyEntry)
{
    LivePrimaryTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    ASSERT_TRUE(f.live.module->ReadAccount({40}));
    ASSERT_TRUE(f.live.module->ReadAccount({41}));
    const auto binding = f.live.module->FindBinding({1});
    ASSERT_TRUE(binding);
    EXPECT_EQ(binding->subscription.legacySimId, 41);
    f.host->onAccountChanged = [&] {
        EXPECT_EQ(f.live.input.output->events, (std::vector<std::string> {"primary", "data"}));
    };
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(f.live.module->ReadAssignment().lastPrimary, SlotId {1});
    EXPECT_EQ(f.live.module->ReadAssignment().lastData, SlotId {1});
    EXPECT_EQ(f.live.input.parameters->writes, (std::vector<std::pair<std::string, std::string>> {
        {kPreference, "true"}, {kPrimary, "1"}, {kIccid, kEncoded1}, {kData, "1"}}));
    const std::vector<std::pair<SlotId, SubscriptionId>> change {{{1}, {41}}};
    EXPECT_EQ(f.live.input.output->mainChanges, change);
    EXPECT_EQ(f.live.input.output->dataChanges, change);
    EXPECT_EQ(f.host->accountsChanged, 1u);
    EXPECT_TRUE(f.live.input.completion->results.empty());
    EXPECT_EQ(f.live.input.radio->commands, 0u);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    std::weak_ptr<SimModule> weak = f.live.module;
    f.live.module.reset();
    EXPECT_TRUE(weak.expired());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.EntryPreservesPermissionSlotAndMissingBindingOrder
// business: Primary 兼容入口与原请求完成 / Entry Preserves Permission Slot And Missing Binding Order
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.live.input.parameters->writes.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u) | EXPECT_TRUE(f.host->calls.empty())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, EntryPreservesPermissionSlotAndMissingBindingOrder)
{
    using namespace OHOS::Telephony;
    LivePrimaryTestFixture f;
    f.host->system = false;
    f.host->permitted = false;
    f.host->slotSupported = false;
    EXPECT_EQ(f.live.module->SetPrimarySlotId(-1, {7}), TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API);
    EXPECT_EQ(f.host->calls, std::vector<std::string> {"system"});
    f.host->calls.clear();
    f.host->system = true;
    EXPECT_EQ(f.live.module->SetPrimarySlotId(-1, {7}), TELEPHONY_ERR_PERMISSION_ERR);
    EXPECT_EQ(f.host->calls, (std::vector<std::string> {"system", "permission"}));
    f.host->permitted = true;
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), TELEPHONY_ERR_SLOTID_INVALID);
    f.host->slotSupported = true;
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_TRUE(f.live.input.parameters->writes.empty());
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    f.host->calls.clear();
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_TRUE(f.host->calls.empty());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.ReplacementDuringPrimarySlotWriteRevokesRemainingKeys
// business: Primary 兼容入口与原请求完成 / Replacement During Primary Slot Write Revokes Remaining Keys
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.live.module->ReadAssignment().lastPrimary) | EXPECT_FALSE(f.live.module->ReadAssignment().lastData) | EXPECT_EQ(f.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, ReplacementDuringPrimarySlotWriteRevokesRemainingKeys)
{
    LivePrimaryTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    const auto old = f.live.module->FindBinding({1});
    ASSERT_TRUE(old);
    f.live.input.parameters->writeResult = [&](const std::string &key) {
        if (key == kPrimary) {
            f.live.store->produceStore = [](const AccountDiscoveryWritePlan &) { return Stored({56}); };
            EXPECT_TRUE(f.live.module->ObserveVerifiedCard({{1}, "USIM"}, 2, "89000000000000000056"));
        }
        return AssignmentParameterResult {0, true};
    };
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_FAIL);
    const auto replacement = f.live.module->FindBinding({1});
    ASSERT_TRUE(replacement);
    EXPECT_EQ(replacement->subscription.legacySimId, 56);
    EXPECT_NE(old->bindingRevision, replacement->bindingRevision);
    EXPECT_EQ(f.live.input.parameters->writes, (std::vector<std::pair<std::string, std::string>> {
        {kPreference, "true"}, {kPrimary, "1"}}));
    EXPECT_FALSE(f.live.module->ReadAssignment().lastPrimary);
    EXPECT_FALSE(f.live.module->ReadAssignment().lastData);
    EXPECT_TRUE(f.live.input.output->events.empty());
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.InterruptedIccidWriteRetainsPrefixAndOnlyAcceptsOriginalEvidenceAfterStop
// business: Primary 兼容入口与原请求完成 / Interrupted Iccid Write Retains Prefix And Only Accepts Original Evidence After Stop
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcilePrimaryParameter
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.live.module->ReadC0Receipt()) | EXPECT_EQ(parameters.writes.size(), 3u) | EXPECT_EQ(f.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, InterruptedIccidWriteRetainsPrefixAndOnlyAcceptsOriginalEvidenceAfterStop)
{
    LivePrimaryTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &parameters = *f.live.input.parameters;
    parameters.writeResult = [](const std::string &key) {
        return key == kIccid ? AssignmentParameterResult {-1, false} : AssignmentParameterResult {0, true};
    };
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_FAIL);
    const auto receipt = f.live.module->ReadC0Receipt();
    ASSERT_TRUE(receipt);
    ASSERT_TRUE(receipt->writes[0] && receipt->writes[1] && receipt->writes[2]);
    EXPECT_EQ(receipt->writes[0]->outcome.effect, EffectKnowledge::ConfirmedApplied);
    EXPECT_EQ(receipt->writes[1]->outcome.effect, EffectKnowledge::ConfirmedApplied);
    EXPECT_EQ(receipt->writes[2]->outcome.effect, EffectKnowledge::Unknown);
    EXPECT_FALSE(receipt->writes[2]->outcome.call.callFinished);
    EXPECT_FALSE(receipt->writes[3]);
    EXPECT_FALSE(f.live.module->ReadAssignment().lastPrimary);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    const auto original = receipt->writes[2]->operation;
    auto wrong = original;
    ++wrong.original.attempt;
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(wrong));
    EXPECT_EQ(parameters.evidenceReads, 0u);
    auto wrongEpoch = original;
    wrongEpoch.original.request.epoch = {0, 0};
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(wrongEpoch));
    auto wrongOwner = original;
    wrongOwner.original.request.owner = RequestOwner::LocalCard;
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(wrongOwner));
    parameters.values[kIccid] = kEncoded1;
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(original));
    parameters.evidence = C0ParameterEvidence {wrong, {{0, true}, EffectKnowledge::ConfirmedApplied}};
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(original));
    parameters.evidence = C0ParameterEvidence {original, {{0, true}, EffectKnowledge::ConfirmedApplied}};
    EXPECT_TRUE(f.live.module->ReconcilePrimaryParameter(original));
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(original));
    EXPECT_FALSE(f.live.module->ReadC0Receipt());
    EXPECT_EQ(parameters.writes.size(), 3u);
    EXPECT_TRUE(f.live.input.output->events.empty());
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.OriginalStoreReceiptCanBeReconciledDuringCloseObservation
// business: Primary 兼容入口与原请求完成 / Original Store Receipt Can Be Reconciled During Close Observation
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::ReconcilePrimaryParameter → SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_TRUE(receipt && receipt->writes[2]) | EXPECT_FALSE(module->ReadC0Receipt())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, OriginalStoreReceiptCanBeReconciledDuringCloseObservation)
{
    LivePrimaryTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    auto &parameters = *f.live.input.parameters;
    parameters.writeResult = [](const std::string &key) {
        return key == kIccid ? AssignmentParameterResult {-1, false} : AssignmentParameterResult {0, true};
    };
    EXPECT_EQ(module->SetPrimarySlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_FAIL);
    const auto receipt = module->ReadC0Receipt();
    ASSERT_TRUE(receipt && receipt->writes[2]);
    const auto original = receipt->writes[2]->operation;
    parameters.evidence = C0ParameterEvidence {original, {{0, true}, EffectKnowledge::ConfirmedApplied}};
    bool called = false;
    f.live.input.dispatch->afterAudit = [&] {
        if (!std::exchange(called, true)) { EXPECT_TRUE(module->ReconcilePrimaryParameter(original)); }
    };

    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_TRUE(called);
    EXPECT_FALSE(module->ReadC0Receipt());
    EXPECT_FALSE(module->ReconcilePrimaryParameter(original));
    EXPECT_TRUE(f.live.input.output->events.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.CompletedLegacyParameterErrorsReturnSuccessAndRetainOnlyIndeterminateEffects
// business: Primary 兼容入口与原请求完成 / Completed Legacy Parameter Errors Return Success And Retain Only Indeterminate Effects
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain → SimModule::ReconcilePrimaryParameter
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_FALSE(f.live.module->ReadC0Receipt()) | EXPECT_EQ(parameters.writes.size(), 4u) | EXPECT_EQ(f.host->accountsChanged, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, CompletedLegacyParameterErrorsReturnSuccessAndRetainOnlyIndeterminateEffects)
{
    LivePrimaryTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &parameters = *f.live.input.parameters;
    parameters.writeResult = [](const std::string &key) {
        return key == kPrimary || key == kIccid || key == kData ? AssignmentParameterResult {-1, true} :
            AssignmentParameterResult {0, true};
    };
    parameters.classify = [](const C0ParameterOperation &operation, AssignmentParameterResult call) {
        if (operation.key == C0ParameterKey::PrimarySlot) {
            return C0ParameterOutcome {call, EffectKnowledge::ConfirmedNotApplied};
        }
        return C0ParameterOutcome {call, call.parameterResult == 0 ?
            EffectKnowledge::ConfirmedApplied : EffectKnowledge::Unknown};
    };
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    const auto receipt = f.live.module->ReadC0Receipt();
    ASSERT_TRUE(receipt && receipt->writes[1] && receipt->writes[2] && receipt->writes[3]);
    EXPECT_TRUE(receipt->businessSucceeded);
    EXPECT_EQ(receipt->writes[1]->outcome.effect, EffectKnowledge::ConfirmedNotApplied);
    EXPECT_EQ(receipt->writes[2]->outcome.effect, EffectKnowledge::Unknown);
    EXPECT_TRUE(receipt->writes[2]->outcome.call.callFinished);
    EXPECT_EQ(f.live.module->ReadAssignment().lastPrimary, SlotId {1});
    EXPECT_EQ(f.live.module->ReadAssignment().lastData, SlotId {1});
    EXPECT_TRUE(f.live.module->InvalidateVerifiedCard({f.live.module->Epoch(), {{1}, "USIM"}, 1}));
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(receipt->writes[1]->operation));
    const auto iccid = receipt->writes[2]->operation;
    const auto data = receipt->writes[3]->operation;
    parameters.evidence = C0ParameterEvidence {data, {{-1, true}, EffectKnowledge::ConfirmedNotApplied}};
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(iccid));
    EXPECT_TRUE(f.live.module->ReconcilePrimaryParameter(data));
    EXPECT_FALSE(f.live.module->ReconcilePrimaryParameter(data));
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    parameters.evidence = C0ParameterEvidence {iccid, {{0, true}, EffectKnowledge::ConfirmedApplied}};
    EXPECT_TRUE(f.live.module->ReconcilePrimaryParameter(iccid));
    EXPECT_FALSE(f.live.module->ReadC0Receipt());
    EXPECT_EQ(parameters.writes.size(), 4u);
    EXPECT_EQ(f.live.input.output->events, (std::vector<std::string> {"primary", "data"}));
    EXPECT_EQ(f.host->accountsChanged, 1u);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.StopInFlightAndDuringOriginalNotificationRetainsCallUntilReturn
// business: Primary 兼容入口与原请求完成 / Stop In Flight And During Original Notification Retains Call Until Return
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(f.host->accountsChanged, 1u) | EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), Drain::Drained) | EXPECT_EQ(f.live.input.dispatch->seals, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, StopInFlightAndDuringOriginalNotificationRetainsCallUntilReturn)
{
    using Drain = SimModule::DrainResult;
    LivePrimaryTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    std::promise<void> inStore;
    std::promise<void> release;
    auto continueStore = release.get_future();
    f.live.input.parameters->writeResult = [&](const std::string &key) {
        if (key == kPrimary) {
            inStore.set_value();
            continueStore.wait();
        }
        return AssignmentParameterResult {0, true};
    };
    f.host->onAccountChanged = [&] {
        EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    };
    auto running = std::async(std::launch::async, [&] { return f.live.module->SetPrimarySlotId(1, {7}); });
    inStore.get_future().wait();
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL);
    release.set_value();
    EXPECT_EQ(running.get(), OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(f.host->accountsChanged, 1u);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), Drain::Drained);
    EXPECT_EQ(f.live.input.dispatch->seals, 1u);
}


// SIM_TEST_FLOW_BEGIN
// id: AF2Primary.IndependentRepeatedSelectionPreservesLegacyMainAnnouncementDeduplication
// business: Primary 兼容入口与原请求完成 / Independent Repeated Selection Preserves Legacy Main Announcement Deduplication
// preconditions: 双槽绑定和可控 Radio/参数/调用者条件
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetPrimarySlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetPrimarySlotId → LegacySimFacade::SetPrimarySlotId → TopologyService::ReadPrimaryTarget → StartLegacyPrimarySwitch → AssignmentService::StartPrimarySwitch ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；FakeDiscoveryAccountStore → AccountStore；FakeAssignmentParameterPort → AssignmentParameterPort；FakeRadioPlatformPort → RadioPlatformPort；FakeModuleOwnerScheduler → RetrySchedulerPort/RadioOwnerDispatchPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(f.live.input.parameters->writes.size(), 8u) | EXPECT_EQ(f.host->accountsChanged, 2u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetPrimarySlotId
// coverage_boundary: 产品 IPC/权限、真实 Radio/参数和系统通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Primary, IndependentRepeatedSelectionPreservesLegacyMainAnnouncementDeduplication)
{
    LivePrimaryTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(f.live.module->SetPrimarySlotId(1, {7}), OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(f.live.input.parameters->writes.size(), 8u);
    EXPECT_EQ(f.live.input.output->events, (std::vector<std::string> {"primary", "data", "data"}));
    EXPECT_EQ(f.host->accountsChanged, 2u);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

namespace {
std::shared_ptr<SlotCatalog> PrimaryZeroCatalog()
{
    return std::make_shared<SlotCatalog>(std::vector<SlotDescriptor> {
        {{0}, EndpointKind::Physical, 0, RadioDomainId {"m0"}, VisibilityClass::Ordinary, false},
        {{1}, EndpointKind::Physical, 1, RadioDomainId {"m1"}, VisibilityClass::Ordinary, false}},
        LegacyCapacityMeasures {2, 2, 2, 2, 2});
}
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: AF2Data.LiveDualSimSetDefaultDataThroughLegacyEntry
// business: 默认 Data 与共享写集 / Live Dual Sim Set Default Data Through Legacy Entry
// preconditions: 受控双槽拓扑及参数结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultCellularDataSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(f.host->accountsChanged, 2u) | EXPECT_TRUE(f.live.input.completion->results.empty()) | EXPECT_EQ(f.live.input.radio->commands, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultCellularDataSlotId
// coverage_boundary: 产品权限、系统参数及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Data, LiveDualSimSetDefaultDataThroughLegacyEntry)
{
    using namespace OHOS::Telephony;
    LivePrimaryTestFixture f(PrimaryZeroCatalog());
    f.live.input.radio->primaryEndpoint = {0};
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    ASSERT_TRUE(module->ReadAccount(binding->subscription));
    EXPECT_EQ(binding->subscription, SubscriptionId {41});
    ASSERT_EQ(module->SetPrimarySlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(module->ReadAssignment().defaultData, SubscriptionId {40});

    auto &parameters = *f.live.input.parameters;
    auto &output = *f.live.input.output;
    const auto previous = parameters.values;
    parameters.writes.clear();
    output.events.clear();
    output.dataChanges.clear();
    SimGuard::Primary::Observation observation;
    observation.Begin();
    parameters.writeResult = [&](const std::string &key) {
        observation.Add("parameter_write", {{"key", key}, {"value", parameters.writes.back().second}});
        return AssignmentParameterResult {0, true};
    };
    output.onDataChanged = [&](SubscriptionId subscription) {
        observation.Add("publication", {{"action", "usual.event.SIM.DEFAULT_DATA_SUBSCRIPTION_CHANGED"},
            {"sim", std::to_string(subscription.legacySimId)}});
    };
    output.onDataBehavior = [&](SlotId slot) {
        observation.Add("diagnostic", {{"name", "SET_DEFAULT_CELLULAR_DATA"},
            {"slot", std::to_string(slot.legacySlotId)}});
    };
    f.host->onAccountChanged = [&] {
        observation.Add("diagnostic", {{"name", "ACCOUNT_NOTIFY"}});
        EXPECT_EQ(output.events, (std::vector<std::string> {"data", "data-behavior"}));
        EXPECT_EQ(module->ReadAssignment().defaultData, binding->subscription);
    };
    int result = -1;
    int selectedSlot = -1;
    int selectedSim = -1;
    SimGuard::ExerciseIndependentDataSelection(
        [&](int slot) { return module->SetDefaultCellularDataSlotId(slot, {7}); },
        [&] { return module->ReadAssignment().lastData.value_or(SlotId {-1}).legacySlotId; },
        [&](int &sim) {
            const auto subscription = module->ReadAssignment().defaultData;
            if (!subscription) { return TELEPHONY_ERR_FAIL; }
            sim = subscription->legacySimId;
            return TELEPHONY_ERR_SUCCESS;
        }, binding->subscription.legacySimId, result, selectedSlot, selectedSim);
    EXPECT_EQ(module->ReadAssignment().lastPrimary, SlotId {0});
    EXPECT_EQ(parameters.writes, (std::vector<std::pair<std::string, std::string>> {{kData, "1"}}));
    auto expected = previous;
    expected[kData] = "1";
    EXPECT_EQ(parameters.values, expected);
    EXPECT_EQ(output.dataChanges, (std::vector<std::pair<SlotId, SubscriptionId>> {{{1}, {41}}}));
    EXPECT_EQ(output.dataBehavior, (std::vector<SlotId> {{1}}));
    EXPECT_EQ(output.mainChanges.size(), 1u);
    EXPECT_EQ(f.host->accountsChanged, 2u);
    observation.Add("api_return", {{"result", std::to_string(result)}});
    const auto view = module->ReadAssignment();
    ASSERT_TRUE(view.lastPrimary && view.lastData && view.defaultData);
    RecordProperty("default_data_observation", observation.Snapshot(parameters.values,
        {{"primary", std::to_string(view.lastPrimary->legacySlotId)}, {"data", std::to_string(selectedSlot)},
            {"subscription", std::to_string(selectedSim)}}));
    EXPECT_TRUE(f.live.input.completion->results.empty());
    EXPECT_EQ(f.live.input.radio->commands, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    std::weak_ptr<SimModule> weak = module;
    module.reset();
    EXPECT_TRUE(weak.expired());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Data.RepeatedSelectionAndMoveBackEachPublish
// business: 默认 Data 与共享写集 / Repeated Selection And Move Back Each Publish
// preconditions: 受控双槽拓扑及参数结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultCellularDataSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(input.parameters->writes, (std::vector<std::pair<std::string, std::string>> { {kData, "1"}, {kData, "1"}, {kData, "0"}})) | EXPECT_EQ(f.host->accountsChanged, 3u) | EXPECT_EQ(f.live.module->ReadAssignment().defaultData, SubscriptionId {40})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultCellularDataSlotId
// coverage_boundary: 产品权限、系统参数及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Data, RepeatedSelectionAndMoveBackEachPublish)
{
    using namespace OHOS::Telephony;
    LivePrimaryTestFixture f(PrimaryZeroCatalog());
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    for (const int slot : {1, 1, 0}) {
        EXPECT_EQ(f.live.module->SetDefaultCellularDataSlotId(slot, {7}), TELEPHONY_ERR_SUCCESS);
    }
    const auto &input = f.live.input;
    EXPECT_EQ(input.parameters->writes, (std::vector<std::pair<std::string, std::string>> {
        {kData, "1"}, {kData, "1"}, {kData, "0"}}));
    EXPECT_EQ(input.output->dataChanges, (std::vector<std::pair<SlotId, SubscriptionId>> {
        {{1}, {41}}, {{1}, {41}}, {{0}, {40}}}));
    EXPECT_EQ(input.output->dataBehavior, (std::vector<SlotId> {{1}, {1}, {0}}));
    EXPECT_EQ(f.host->accountsChanged, 3u);
    EXPECT_EQ(f.live.module->ReadAssignment().defaultData, SubscriptionId {40});
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Data.AuthorizationPrecedesMissingCardAndMissingBinding
// business: 默认 Data 与共享写集 / Authorization Precedes Missing Card And Missing Binding
// preconditions: 受控双槽拓扑及参数结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultCellularDataSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId ⇢ 后续输入/回执：SimModule::ReconcileDiscovery → SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_FALSE(f.live.module->FindBinding({1})) | EXPECT_TRUE(f.live.input.parameters->writes.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultCellularDataSlotId
// coverage_boundary: 产品权限、系统参数及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Data, AuthorizationPrecedesMissingCardAndMissingBinding)
{
    using namespace OHOS::Telephony;
    LivePrimaryTestFixture f;
    f.host->system = false;
    f.host->permitted = false;
    EXPECT_EQ(f.live.module->SetDefaultCellularDataSlotId(-1, {7}), TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API);
    EXPECT_EQ(f.host->calls, std::vector<std::string> {"system"});
    f.host->system = true;
    EXPECT_EQ(f.live.module->SetDefaultCellularDataSlotId(-1, {7}), TELEPHONY_ERR_PERMISSION_ERR);
    f.host->permitted = true;
    EXPECT_EQ(f.live.module->SetDefaultCellularDataSlotId(2, {7}), TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_EQ(f.live.module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_NO_SIM_CARD);
    f.live.store->stored = {-1, {}, false, true, EffectKnowledge::Unknown};
    ASSERT_TRUE(f.live.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    EXPECT_FALSE(f.live.module->FindBinding({1}));
    EXPECT_EQ(f.live.module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_SLOTID_INVALID);
    EXPECT_TRUE(f.live.input.parameters->writes.empty());
    EXPECT_TRUE(f.live.input.output->events.empty());
    EXPECT_EQ(f.host->accountsChanged, 0u);
    const auto plan = *f.live.store->lastPlan;
    f.live.store->ProveApplied(plan, {41});
    ASSERT_TRUE(f.live.module->ReconcileDiscovery(plan.call));
    ASSERT_TRUE(f.live.module->InvalidateVerifiedCard({f.live.module->Epoch(), {{1}, "USIM"}, 1}));
    EXPECT_EQ(f.live.module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_TRUE(f.live.input.parameters->writes.empty());
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Data.PrimaryAndDataRejectCompetingSharedWriteInBothOrders
// business: 默认 Data 与共享写集 / Primary And Data Reject Competing Shared Write In Both Orders
// preconditions: 受控双槽拓扑及参数结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultCellularDataSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->ReadAssignment().defaultData, SubscriptionId {primaryFirst ? 40 : 41}) | EXPECT_EQ(f.host->accountsChanged, 1u) | EXPECT_EQ(f.live.input.radio->commands, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultCellularDataSlotId
// coverage_boundary: 产品权限、系统参数及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Data, PrimaryAndDataRejectCompetingSharedWriteInBothOrders)
{
    using namespace OHOS::Telephony;
    for (const bool primaryFirst : {true, false}) {
        LivePrimaryTestFixture f(PrimaryZeroCatalog());
        f.live.input.radio->primaryEndpoint = {0};
        ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
        auto &module = f.live.module;
        auto &parameters = *f.live.input.parameters;
        std::promise<void> entered;
        std::promise<void> release;
        auto resume = release.get_future();
        parameters.writeResult = [&](const std::string &key) {
            if (key == (primaryFirst ? kPrimary : kData)) {
                entered.set_value();
                resume.wait();
            }
            return AssignmentParameterResult {0, true};
        };
        auto active = std::async(std::launch::async, [&] {
            return primaryFirst ? module->SetPrimarySlotId(0, {7}) : module->SetDefaultCellularDataSlotId(1, {7});
        });
        if (entered.get_future().wait_for(std::chrono::seconds(3)) != std::future_status::ready) {
            release.set_value();
            FAIL() << "Original parameter call did not start";
        }
        const auto writes = parameters.writes.size();
        const auto competing = primaryFirst ? module->SetDefaultCellularDataSlotId(1, {7}) :
            module->SetPrimarySlotId(0, {7});
        EXPECT_EQ(competing, TELEPHONY_ERR_FAIL);
        EXPECT_EQ(parameters.writes.size(), writes);
        release.set_value();
        EXPECT_EQ(active.get(), TELEPHONY_ERR_SUCCESS);
        EXPECT_EQ(module->ReadAssignment().defaultData, SubscriptionId {primaryFirst ? 40 : 41});
        EXPECT_EQ(f.host->accountsChanged, 1u);
        EXPECT_EQ(f.live.input.radio->commands, 0u);
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    }
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Data.CompletedParameterFailurePreservesLegacyResultAndKnownDisposition
// business: 默认 Data 与共享写集 / Completed Parameter Failure Preserves Legacy Result And Known Disposition
// preconditions: 受控双槽拓扑及参数结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultCellularDataSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(f.live.module->ReadAssignment().defaultData, SubscriptionId {41}) | EXPECT_FALSE(f.live.module->ReadDataParameterReceipt()) | EXPECT_EQ(f.host->accountsChanged, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultCellularDataSlotId
// coverage_boundary: 产品权限、系统参数及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Data, CompletedParameterFailurePreservesLegacyResultAndKnownDisposition)
{
    using namespace OHOS::Telephony;
    LivePrimaryTestFixture f(PrimaryZeroCatalog());
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &parameters = *f.live.input.parameters;
    parameters.writeResult = [](const std::string &) { return AssignmentParameterResult {-9, true}; };
    parameters.classify = [](const C0ParameterOperation &, AssignmentParameterResult call) {
        return C0ParameterOutcome {call, EffectKnowledge::ConfirmedNotApplied};
    };
    EXPECT_EQ(f.live.module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(parameters.values[kData], "0");
    EXPECT_EQ(f.live.module->ReadAssignment().defaultData, SubscriptionId {41});
    EXPECT_FALSE(f.live.module->ReadDataParameterReceipt());
    EXPECT_EQ(f.live.input.output->events, (std::vector<std::string> {"data", "data-behavior"}));
    EXPECT_EQ(f.host->accountsChanged, 1u);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Data.UnknownRetainsSharedWriteUntilOriginalEvidenceAfterStop
// business: 默认 Data 与共享写集 / Unknown Retains Shared Write Until Original Evidence After Stop
// preconditions: 受控双槽拓扑及参数结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultCellularDataSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain → SimModule::ReconcileDataParameter
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(parameters.writes.size(), 1u) | EXPECT_EQ(module->ReadAssignment().defaultData, returned ? std::optional<SubscriptionId>(SubscriptionId {41}) : std::nullopt) | EXPECT_EQ(f.host->accountsChanged, returned ? 1u : 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultCellularDataSlotId
// coverage_boundary: 产品权限、系统参数及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Data, UnknownRetainsSharedWriteUntilOriginalEvidenceAfterStop)
{
    using namespace OHOS::Telephony;
    using Drain = SimModule::DrainResult;
    for (const bool returned : {false, true}) {
        LivePrimaryTestFixture f(PrimaryZeroCatalog());
        ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
        auto &module = f.live.module;
        auto &parameters = *f.live.input.parameters;
        parameters.writeResult = [=](const std::string &) { return AssignmentParameterResult {-9, returned}; };
        EXPECT_EQ(module->SetDefaultCellularDataSlotId(1, {7}),
            returned ? TELEPHONY_ERR_SUCCESS : TELEPHONY_ERR_FAIL);
        const auto receipt = module->ReadDataParameterReceipt();
        ASSERT_TRUE(receipt);
        EXPECT_EQ(receipt->outcome.effect, EffectKnowledge::Unknown);
        EXPECT_EQ(receipt->outcome.call.callFinished, returned);
        EXPECT_EQ(module->SetPrimarySlotId(0, {7}), TELEPHONY_ERR_FAIL);
        EXPECT_EQ(module->SetDefaultCellularDataSlotId(0, {7}), TELEPHONY_ERR_FAIL);
        EXPECT_TRUE(module->InvalidateVerifiedCard({module->Epoch(), {{1}, "USIM"}, 1}));
        EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::BusinessEffectsUnresolved);
        EXPECT_EQ(module->SetDefaultCellularDataSlotId(0, {7}), TELEPHONY_ERR_LOCAL_PTR_NULL);
        const auto original = receipt->operation;
        auto wrong = original;
        ++wrong.original.attempt;
        EXPECT_FALSE(module->ReconcileDataParameter(wrong));
        EXPECT_EQ(parameters.evidenceReads, 0u);
        parameters.values[kData] = "1";
        EXPECT_FALSE(module->ReconcileDataParameter(original));
        parameters.evidence = C0ParameterEvidence {wrong, {{0, true}, EffectKnowledge::ConfirmedApplied}};
        EXPECT_FALSE(module->ReconcileDataParameter(original));
        parameters.evidence = C0ParameterEvidence {original, {{0, true}, EffectKnowledge::ConfirmedApplied}};
        EXPECT_TRUE(module->ReconcileDataParameter(original));
        EXPECT_FALSE(module->ReconcileDataParameter(original));
        EXPECT_FALSE(module->ReadDataParameterReceipt());
        EXPECT_EQ(parameters.writes.size(), 1u);
        EXPECT_EQ(module->ReadAssignment().defaultData, returned ? std::optional<SubscriptionId>(SubscriptionId {41}) : std::nullopt);
        EXPECT_EQ(f.live.input.output->events.size(), returned ? 2u : 0u);
        EXPECT_EQ(f.host->accountsChanged, returned ? 1u : 0u);
        EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    }
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Data.ReplacementDuringOriginalWritePreventsProjectionToNewBinding
// business: 默认 Data 与共享写集 / Replacement During Original Write Prevents Projection To New Binding
// preconditions: 受控双槽拓扑及参数结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultCellularDataSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(f.host->accountsChanged, 0u) | EXPECT_FALSE(module->ReadDataParameterReceipt()) | EXPECT_EQ(module->ReadAssignment().defaultData, replacement->subscription)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultCellularDataSlotId
// coverage_boundary: 产品权限、系统参数及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Data, ReplacementDuringOriginalWritePreventsProjectionToNewBinding)
{
    using namespace OHOS::Telephony;
    LivePrimaryTestFixture f(PrimaryZeroCatalog());
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    const auto old = module->FindBinding({1});
    ASSERT_TRUE(old);
    f.live.input.parameters->writeResult = [&](const std::string &) {
        f.live.store->produceStore = [](const AccountDiscoveryWritePlan &) { return Stored({56}); };
        EXPECT_TRUE(module->ObserveVerifiedCard({{1}, "USIM"}, 2, "89000000000000000056"));
        return AssignmentParameterResult {0, true};
    };
    EXPECT_EQ(module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_FAIL);
    const auto replacement = module->FindBinding({1});
    ASSERT_TRUE(replacement);
    EXPECT_NE(old->bindingRevision, replacement->bindingRevision);
    EXPECT_EQ(replacement->subscription, SubscriptionId {56});
    EXPECT_EQ(f.live.input.parameters->values[kData], "1");
    EXPECT_FALSE(module->ReadAssignment().defaultData);
    EXPECT_TRUE(f.live.input.output->events.empty());
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_FALSE(module->ReadDataParameterReceipt());
    f.live.input.parameters->writeResult = {};
    EXPECT_EQ(module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(module->ReadAssignment().defaultData, replacement->subscription);
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Data.StopWaitsForParameterAndAccountNotification
// business: 默认 Data 与共享写集 / Stop Waits For Parameter And Account Notification
// preconditions: 受控双槽拓扑及参数结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultCellularDataSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultCellularDataSlotId → LegacySimFacade::SetDefaultCellularDataSlotId → TopologyService::ReadPrimaryTarget → SetLegacyDefaultData → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileDataParameter
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_TRUE(receipt) | EXPECT_FALSE(module->ReconcileDataParameter(receipt->operation)) | EXPECT_EQ(f.host->accountsChanged, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultCellularDataSlotId
// coverage_boundary: 产品权限、系统参数及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Data, StopWaitsForParameterAndAccountNotification)
{
    using namespace OHOS::Telephony;
    using Drain = SimModule::DrainResult;
    LivePrimaryTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    std::promise<void> entered;
    std::promise<void> release;
    auto resume = release.get_future();
    f.live.input.parameters->writeResult = [&](const std::string &) {
        entered.set_value();
        resume.wait();
        return AssignmentParameterResult {0, true};
    };
    f.host->onAccountChanged = [&] { EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight); };
    auto active = std::async(std::launch::async, [&] { return module->SetDefaultCellularDataSlotId(1, {7}); });
    if (entered.get_future().wait_for(std::chrono::seconds(3)) != std::future_status::ready) {
        release.set_value();
        FAIL() << "Original parameter call did not start";
    }
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    EXPECT_EQ(module->SetDefaultCellularDataSlotId(0, {7}), TELEPHONY_ERR_LOCAL_PTR_NULL);
    const auto receipt = module->ReadDataParameterReceipt();
    EXPECT_TRUE(receipt);
    if (receipt) { EXPECT_FALSE(module->ReconcileDataParameter(receipt->operation)); }
    release.set_value();
    EXPECT_EQ(active.get(), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(f.host->accountsChanged, 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2VoiceSms.LiveDualSimSelectsFourRolesThroughLegacyEntries
// business: 默认 Voice/SMS 分配和回执 / Live Dual Sim Selects Four Roles Through Legacy Entries
// preconditions: 受控双槽拓扑及角色 Provider 事务结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultVoiceSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
// assertions: EXPECT_EQ(provider->persisted[DefaultRole::Sms], 40) | EXPECT_EQ(f.host->accountsChanged, 4u) | EXPECT_EQ(f.live.input.radio->commands, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultVoiceSlotId
// coverage_boundary: 真实 Provider、产品权限及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2VoiceSms, LiveDualSimSelectsFourRolesThroughLegacyEntries)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAssignmentRoleProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), provider);
    f.live.input.radio->primaryEndpoint = {0};
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    ASSERT_EQ(module->SetPrimarySlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
    const auto parameters = f.live.input.parameters->values;
    ASSERT_EQ(module->SetDefaultVoiceSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetDefaultSmsSlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    const auto first = module->FindBinding({0});
    const auto second = module->FindBinding({1});
    ASSERT_TRUE(first && second && module->ReadAccount(first->subscription) && module->ReadAccount(second->subscription));
    const auto roles = module->ReadAssignment();
    EXPECT_EQ(roles.lastPrimary, SlotId {0});
    EXPECT_EQ(roles.defaultData, second->subscription);
    EXPECT_EQ(roles.defaultVoice, second->subscription);
    EXPECT_EQ(roles.defaultSms, first->subscription);
    EXPECT_EQ(provider->persisted[DefaultRole::Voice], 41);
    EXPECT_EQ(provider->persisted[DefaultRole::Sms], 40);
    EXPECT_EQ(f.live.input.parameters->values, parameters);
    EXPECT_EQ(f.live.input.output->events,
        (std::vector<std::string> {"primary", "data", "data", "data-behavior", "voice", "sms"}));
    EXPECT_EQ(f.host->accountsChanged, 4u);
    EXPECT_EQ(f.live.input.radio->commands, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    const std::weak_ptr<SimModule> weak = module;
    module.reset();
    EXPECT_TRUE(weak.expired());
}

namespace {
void VerifyTargetCallMessageRole(DefaultRole role)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAssignmentRoleProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    const bool voice = role == DefaultRole::Voice;
    const auto setRole = [&](int slot) {
        return voice ? module->SetDefaultVoiceSlotId(slot, {7}) : module->SetDefaultSmsSlotId(slot, {7});
    };
    const auto getSlot = [&] {
        const auto assignment = module->ReadAssignment();
        const auto identity = voice ? assignment.defaultVoice : assignment.defaultSms;
        for (const int slot : {0, 1}) {
            const auto binding = module->FindBinding({slot});
            if (binding && identity == binding->subscription) { return slot; }
        }
        return -1;
    };
    const auto [selected, cleared, clearResult] = SimGuard::ExerciseDefaultCallMessage(setRole, getSlot,
        [&](bool fail) {
            if (fail) {
                provider->control = [](const auto &) {
                    return RoleProviderOutcome {-1, true, RoleProviderEffect::NotWritten};
                };
            } else {
                provider->control = {};
            }
        }, [&] { f.live.input.output->publishRole = false; }, voice ? -1 : 0);
    const auto assignment = module->ReadAssignment();
    EXPECT_FALSE(voice ? assignment.voicePreference : assignment.smsPreference);
    const auto &events = f.live.input.output->roleChanges;
    std::vector<std::pair<DefaultRole, int32_t>> expected;
    for (const auto simId : SimGuard::DefaultCallMessageWrites(41)) { expected.emplace_back(role, simId); }
    EXPECT_EQ(provider->writes, expected);
    EXPECT_EQ(provider->persisted[role], 0);
    EXPECT_EQ(events, (std::vector<std::pair<DefaultRole, std::optional<SubscriptionId>>> {
        {role, SubscriptionId {41}}, {role, std::nullopt}}));
    EXPECT_EQ(f.host->accountsChanged, 3u);
    EXPECT_TRUE(f.live.input.parameters->writes.empty());
    using SimGuard::Primary::Json;
    testing::Test::RecordProperty("default_call_message_observation", Json({
        {"selected", std::to_string(selected)}, {"cleared", std::to_string(cleared)},
        {"clearResult", std::to_string(clearResult)}, {"writes", std::to_string(provider->writes.size())},
        {"announcements", std::to_string(events.size())},
        {"accountNotifications", std::to_string(f.host->accountsChanged)},
        {"identity", provider->writes == expected ? "true" : "false"}
    }));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: AF2VoiceSms.DefaultVoiceProviderAndNotificationContract
// business: 默认 Voice/SMS 分配和回执 / Default Voice Provider And Notification Contract
// preconditions: 两张已发现卡；选择与清除角色，模拟一次 Provider 拒绝及通知失败
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultVoiceSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole
// test_doubles: FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
// assertions: 角色选择/清除返回值，按 simId 的 Provider 写入序列，最终清除偏好，角色及账户通知，参数写入为零
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultVoiceSlotId
// coverage_boundary: 真实 Provider、产品权限及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2VoiceSms, DefaultVoiceProviderAndNotificationContract)
{
    VerifyTargetCallMessageRole(DefaultRole::Voice);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2VoiceSms.DefaultSmsProviderAndNotificationContract
// business: 默认 Voice/SMS 分配和回执 / Default Sms Provider And Notification Contract
// preconditions: 两张已发现卡；选择与清除角色，模拟一次 Provider 拒绝及通知失败
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultSmsSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultSmsSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole
// test_doubles: FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
// assertions: 角色选择/清除返回值，按 simId 的 Provider 写入序列，最终清除偏好，角色及账户通知，参数写入为零
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultSmsSlotId
// coverage_boundary: 真实 Provider、产品权限及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2VoiceSms, DefaultSmsProviderAndNotificationContract)
{
    VerifyTargetCallMessageRole(DefaultRole::Sms);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2VoiceSms.InFlightVoiceOrdersOnlyIntersectingWriters
// business: 默认 Voice/SMS 分配和回执 / In Flight Voice Orders Only Intersecting Writers
// preconditions: 受控双槽拓扑及角色 Provider 事务结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultVoiceSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::ReconcileRoleProvider
// test_doubles: FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
// assertions: EXPECT_FALSE(module->ReconcileRoleProvider(pending->operation)) | EXPECT_EQ(provider->writes.size(), independent ? 2u : 1u) | EXPECT_EQ(module->ReadAssignment().defaultVoice, SubscriptionId {41})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultVoiceSlotId
// coverage_boundary: 真实 Provider、产品权限及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2VoiceSms, InFlightVoiceOrdersOnlyIntersectingWriters)
{
    using namespace OHOS::Telephony;
    for (const bool independent : {true, false}) {
        auto provider = std::make_shared<FakeAssignmentRoleProviderPort>();
        provider->independent = independent;
        LivePrimaryTestFixture f(PrimaryZeroCatalog(), provider);
        f.live.input.radio->primaryEndpoint = {0};
        ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
        auto &module = f.live.module;
        std::promise<void> entered;
        std::promise<void> release;
        auto resume = release.get_future();
        provider->control = [&](const RoleProviderOperation &operation) {
            if (operation.role == DefaultRole::Voice) { entered.set_value(); resume.wait(); }
            return RoleProviderOutcome {0, true, RoleProviderEffect::Applied};
        };
        auto voice = std::async(std::launch::async, [&] { return module->SetDefaultVoiceSlotId(1, {7}); });
        if (entered.get_future().wait_for(std::chrono::seconds(3)) != std::future_status::ready) {
            release.set_value();
            FAIL() << "Voice Provider call did not start";
        }
        EXPECT_EQ(module->SetDefaultVoiceSlotId(0, {7}), TELEPHONY_ERR_FAIL);
        EXPECT_EQ(module->SetDefaultSmsSlotId(0, {7}), independent ? TELEPHONY_ERR_SUCCESS : TELEPHONY_ERR_FAIL);
        EXPECT_EQ(module->SetPrimarySlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
        EXPECT_EQ(module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
        EXPECT_EQ(module->SetDefaultSmsSlotId(0, {7}), TELEPHONY_ERR_LOCAL_PTR_NULL);
        const auto pending = module->ReadRoleProviderReceipt(DefaultRole::Voice);
        EXPECT_TRUE(pending);
        if (pending) { EXPECT_FALSE(module->ReconcileRoleProvider(pending->operation)); }
        release.set_value();
        EXPECT_EQ(voice.get(), TELEPHONY_ERR_SUCCESS);
        EXPECT_EQ(provider->writes.size(), independent ? 2u : 1u);
        EXPECT_EQ(module->ReadAssignment().defaultVoice, SubscriptionId {41});
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    }
}

// SIM_TEST_FLOW_BEGIN
// id: AF2VoiceSms.StaleUnknownVoiceEffectRetainsOnlyItsOriginalWriteSet
// business: 默认 Voice/SMS 分配和回执 / Stale Unknown Voice Effect Retains Only Its Original Write Set
// preconditions: 受控双槽拓扑及角色 Provider 事务结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultVoiceSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::ReconcileRoleProvider → SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
// assertions: EXPECT_EQ(provider->writes.size(), 2u) | EXPECT_EQ(f.live.input.output->roleChanges.size(), 1u) | EXPECT_EQ(f.host->accountsChanged, 2u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultVoiceSlotId
// coverage_boundary: 真实 Provider、产品权限及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2VoiceSms, StaleUnknownVoiceEffectRetainsOnlyItsOriginalWriteSet)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAssignmentRoleProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    const auto prior = module->FindBinding({1});
    ASSERT_TRUE(prior);
    provider->control = [&](const RoleProviderOperation &operation) {
        if (operation.role == DefaultRole::Voice) {
            EXPECT_TRUE(module->InvalidateVerifiedCard({module->Epoch(), {{1}, "USIM"}, 1}));
            return RoleProviderOutcome {0, false, RoleProviderEffect::Unknown};
        }
        return RoleProviderOutcome {0, true, RoleProviderEffect::Applied};
    };
    EXPECT_EQ(module->SetDefaultVoiceSlotId(1, {7}), TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    const auto receipt = module->ReadRoleProviderReceipt(DefaultRole::Voice);
    ASSERT_TRUE(receipt);
    EXPECT_EQ(receipt->operation.subscription, prior->subscription);
    EXPECT_EQ(module->SetDefaultVoiceSlotId(0, {7}), TELEPHONY_ERR_FAIL);
    EXPECT_EQ(module->SetDefaultSmsSlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(module->SetDefaultCellularDataSlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    provider->persisted[DefaultRole::Voice] = prior->subscription.legacySimId;
    EXPECT_FALSE(module->ReconcileRoleProvider(receipt->operation)); // a plausible current value is not original evidence
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    auto wrong = receipt->operation;
    ++wrong.original.attempt;
    provider->originalEvidence = {wrong, {0, true, RoleProviderEffect::Applied}};
    EXPECT_FALSE(module->ReconcileRoleProvider(receipt->operation));
    provider->originalEvidence = {receipt->operation, {0, true, RoleProviderEffect::Applied}};
    EXPECT_TRUE(module->ReconcileRoleProvider(receipt->operation));
    EXPECT_FALSE(module->ReconcileRoleProvider(receipt->operation));
    EXPECT_FALSE(module->ReadAssignment().defaultVoice);
    EXPECT_EQ(provider->writes.size(), 2u);
    EXPECT_EQ(f.live.input.output->roleChanges.size(), 1u);
    EXPECT_EQ(f.host->accountsChanged, 2u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2VoiceSms.KnownPartialAndStaleAppliedNeverCommitCurrentRoles
// business: 默认 Voice/SMS 分配和回执 / Known Partial And Stale Applied Never Commit Current Roles
// preconditions: 受控双槽拓扑及角色 Provider 事务结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultSmsSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultSmsSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole → SetLegacyDefaultCallMessage → AssignmentService::SetDefaultRole ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
// assertions: EXPECT_FALSE(module->ReadAssignment().defaultVoice) | EXPECT_TRUE(f.live.input.output->roleChanges.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultSmsSlotId
// coverage_boundary: 真实 Provider、产品权限及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2VoiceSms, KnownPartialAndStaleAppliedNeverCommitCurrentRoles)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAssignmentRoleProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    provider->control = [](const auto &) { return RoleProviderOutcome {0, true, RoleProviderEffect::Partial}; };
    EXPECT_EQ(module->SetDefaultSmsSlotId(1, {7}), TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    EXPECT_FALSE(module->ReadRoleProviderReceipt(DefaultRole::Sms));
    EXPECT_FALSE(module->ReadAssignment().smsPreference);
    EXPECT_EQ(module->ReadAssignment().defaultSms, SubscriptionId {40});
    const auto old = module->FindBinding({1});
    ASSERT_TRUE(old);
    provider->control = [&](const auto &) {
        EXPECT_TRUE(module->ObserveVerifiedCard({{1}, "USIM"}, 2, kRaw0));
        return RoleProviderOutcome {0, true, RoleProviderEffect::Applied};
    };
    EXPECT_EQ(module->SetDefaultVoiceSlotId(1, {7}), TELEPHONY_ERR_FAIL);
    EXPECT_FALSE(module->ReadAssignment().defaultVoice);
    EXPECT_TRUE(f.live.input.output->roleChanges.empty());
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2VoiceSms.PermissionsAndBindingRejectBeforeProvider
// business: 默认 Voice/SMS 分配和回执 / Permissions And Binding Reject Before Provider
// preconditions: 受控双槽拓扑及角色 Provider 事务结果
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetDefaultVoiceSlotId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetDefaultVoiceSlotId → SimModule::SetDefaultCallMessageRole → LegacySimFacade::SetDefaultCallMessageRole ⇢ 后续输入/回执：SimModule::ReconcileDiscovery → SimModule::StopAcceptingAndDrain
// test_doubles: FakeAssignmentRoleProviderPort → AssignmentRoleProviderPort；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort；RecordingAssignmentOutputPort → AssignmentOutputPort
// assertions: EXPECT_EQ(f.live.module->SetDefaultSmsSlotId(-1, {7}), TELEPHONY_ERR_FAIL) | EXPECT_TRUE(provider->writes.empty()) | EXPECT_TRUE(f.live.module->ReconcileDiscovery(plan.call))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetDefaultVoiceSlotId
// coverage_boundary: 真实 Provider、产品权限及广播交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2VoiceSms, PermissionsAndBindingRejectBeforeProvider)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAssignmentRoleProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), provider);
    f.host->system = false;
    EXPECT_EQ(f.live.module->SetDefaultVoiceSlotId(-1, {7}), TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API);
    f.host->system = true;
    f.host->permitted = false;
    EXPECT_EQ(f.live.module->SetDefaultSmsSlotId(-1, {7}), TELEPHONY_ERR_PERMISSION_ERR);
    f.host->permitted = true;
    EXPECT_EQ(f.live.module->SetDefaultSmsSlotId(1, {7}), TELEPHONY_ERR_NO_SIM_CARD);
    f.live.store->stored = {-1, {}, false, true, EffectKnowledge::Unknown};
    ASSERT_TRUE(f.live.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    EXPECT_EQ(f.live.module->SetDefaultVoiceSlotId(1, {7}), CORE_SERVICE_SIM_CARD_IS_NOT_ACTIVE);
    EXPECT_EQ(f.live.module->SetDefaultSmsSlotId(-1, {7}), TELEPHONY_ERR_FAIL); // shared discovery columns
    EXPECT_TRUE(provider->writes.empty());
    const auto plan = *f.live.store->lastPlan;
    f.live.store->ProveApplied(plan, {41});
    EXPECT_TRUE(f.live.module->ReconcileDiscovery(plan.call));
    EXPECT_EQ(f.live.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2VoiceSms.CurrentRoleVersionRejectsPreMutationReload
// business: 默认 Voice/SMS 分配和回执 / Current Role Version Rejects Pre Mutation Reload
// preconditions: 受控双槽拓扑及角色 Provider 事务结果
// level: component_integration
// entry_type: direct_component
// production_entry: AccountRoleProtocol::AcceptReloadSet
// production_source: role_assignment/account_role_protocol.h
// call_chain: AccountRoleProtocol::AcceptReloadSet ⇢ 后续输入/回执：AccountRoleProtocol::NoteLocalRoleMutation
// test_doubles: 无
// assertions: EXPECT_FALSE(protocol.Projection(false).at({40}).voice) | EXPECT_TRUE(protocol.Projection(true).at({40}).voice)
// breakpoints: role_assignment/account_role_protocol.h#AccountRoleProtocol::AcceptReloadSet
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2VoiceSms, CurrentRoleVersionRejectsPreMutationReload)
{
    AccountRoleProtocol protocol;
    const StoredAccountRoleFragment old {{40}, true, false, false, false};
    ASSERT_TRUE(protocol.AcceptReloadSet({old}, 1, 0, false));
    ASSERT_TRUE(protocol.AcceptReloadSet({old}, 1, 0, true));
    const auto previousCurrent = protocol.Revision(false);
    const auto previousHistorical = protocol.Revision(true);
    protocol.NoteLocalRoleMutation(DefaultRole::Voice, std::nullopt);
    EXPECT_EQ(protocol.Revision(false), previousCurrent + 1);
    EXPECT_FALSE(protocol.AcceptReloadSet({old}, 2, previousCurrent, false));
    EXPECT_FALSE(protocol.Projection(false).at({40}).voice);
    EXPECT_EQ(protocol.Revision(true), previousHistorical);
    EXPECT_TRUE(protocol.Projection(true).at({40}).voice);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2AccountMetadata.LiveDualSimMetadataAndFourRoles
// business: 账户显示名称及标签 / Live Dual Sim Metadata And Four Roles
// preconditions: 受控账户和资料 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowName
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(historical->legacyLabel, account.legacyLabel) | EXPECT_EQ(f.host->accountsChanged, 8u) | EXPECT_EQ(f.live.input.radio->commands, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowName
// coverage_boundary: 真实产品数据库、权限和通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2AccountMetadata, LiveDualSimMetadataAndFourRoles)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    auto roleProvider = std::make_shared<FakeAssignmentRoleProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), roleProvider, provider);
    f.live.input.radio->primaryEndpoint = {0};
    auto &module = f.live.module;
    ASSERT_FALSE(module->FindBinding({0}));
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    const auto first = module->FindBinding({0});
    const auto second = module->FindBinding({1});
    ASSERT_TRUE(first && second);
    ASSERT_EQ(first->subscription.legacySimId, 40);
    ASSERT_EQ(second->subscription.legacySimId, 41);
    const auto before = module->ReadAssignment();
    ASSERT_EQ(module->SetShowName(0, u"个人", {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetShowName(1, u"Work", {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetSimLabelIndexByIccId(kRaw0, 3), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetSimLabelIndexByIccId(kRaw1, 4), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(module->ReadAssignment().lastPrimary, before.lastPrimary);
    EXPECT_EQ(module->ReadAssignment().defaultData, before.defaultData);
    EXPECT_EQ(module->ReadAssignment().defaultVoice, before.defaultVoice);
    EXPECT_EQ(module->ReadAssignment().defaultSms, before.defaultSms);
    const auto left = module->ReadAccount(first->subscription);
    const auto right = module->ReadAccount(second->subscription);
    ASSERT_TRUE(left && right);
    std::u16string name;
    EXPECT_EQ(module->GetShowName(0, name, {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(name, u"个人");
    EXPECT_EQ(module->GetShowName(1, name, {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(name, u"Work");
    EXPECT_EQ(left->legacyLabel, 3);
    EXPECT_EQ(right->legacyLabel, 4);
    const auto writes = provider->Writes();
    ASSERT_EQ(writes.size(), 4u);
    EXPECT_EQ(writes[0].selector, "sim_id");
    EXPECT_EQ(writes[0].predicate, "40");
    EXPECT_EQ(writes[0].field, "show_name");
    EXPECT_EQ(std::get<std::u16string>(writes[0].value), u"个人");
    EXPECT_EQ(writes[3].selector, "icc_id");
    EXPECT_EQ(writes[3].predicate, kRaw1);
    EXPECT_EQ(writes[3].field, "sim_label_index");
    EXPECT_EQ(std::get<int32_t>(writes[3].value), 4);
    ASSERT_EQ(module->SetPrimarySlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetDefaultVoiceSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetDefaultSmsSlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    const auto roles = module->ReadAssignment();
    EXPECT_EQ(roles.lastPrimary, SlotId {0});
    EXPECT_EQ(roles.defaultData, second->subscription);
    EXPECT_EQ(roles.defaultVoice, second->subscription);
    EXPECT_EQ(roles.defaultSms, first->subscription);
    for (const auto &account : {*left, *right}) {
        const auto after = module->ReadAccount(account.subscription);
        const auto historical = module->ReadAccount(account.subscription, AccountReadView::Historical);
        ASSERT_TRUE(after && historical);
        EXPECT_EQ(after->displayName, account.displayName);
        EXPECT_EQ(after->legacyLabel, account.legacyLabel);
        EXPECT_EQ(after->fields.name, account.fields.name);
        EXPECT_EQ(after->fields.label, account.fields.label);
        EXPECT_EQ(historical->displayName, account.displayName);
        EXPECT_EQ(historical->legacyLabel, account.legacyLabel);
    }
    EXPECT_EQ(f.host->accountsChanged, 8u);
    EXPECT_EQ(f.live.input.radio->commands, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    const std::weak_ptr<SimModule> weak = module;
    module.reset();
    EXPECT_TRUE(weak.expired());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2AccountMetadata.LegacyFieldContract
// business: 账户显示名称及标签 / Legacy Field Contract
// preconditions: 受控账户和资料 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowName
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(*account->legacyLabel, 3) | EXPECT_EQ(f.host->accountsChanged, 5u) | EXPECT_EQ(provider->Writes().size(), 7u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowName
// coverage_boundary: 真实产品数据库、权限和通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2AccountMetadata, LegacyFieldContract)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    std::optional<uint64_t> namedRevision;
    std::optional<uint64_t> labeledRevision;
    std::u16string observedName;
    SimGuard::ExerciseAccountMetadata(
        [&](const std::u16string &name) {
            const auto result = module->SetShowName(0, name, {7});
            if (name == u"Host account") {
                const auto account = module->ReadAccount({40});
                EXPECT_TRUE(account);
                if (account) {
                    if (namedRevision) { EXPECT_EQ(account->fields.name, namedRevision); }
                    else { namedRevision = account->fields.name; }
                }
            }
            return result;
        },
        [&](std::u16string &name) {
            const auto result = module->GetShowName(0, name, {7});
            observedName = name;
            return result;
        },
        [&](int32_t label) {
            const auto result = module->SetSimLabelIndexByIccId(kRaw0, label);
            if (label == 3) {
                const auto account = module->ReadAccount({40});
                EXPECT_TRUE(account);
                if (account) {
                    if (labeledRevision) { EXPECT_EQ(account->fields.label, labeledRevision); }
                    else { labeledRevision = account->fields.label; }
                }
            }
            return result;
        },
        [&] { provider->respond = [](const auto &) {
            return AccountMetadataOutcome {-1, true, EffectKnowledge::Rejected};
        }; });
    const auto account = module->ReadAccount({40});
    ASSERT_TRUE(account && account->legacyLabel);
    EXPECT_TRUE(observedName.empty());
    EXPECT_EQ(*account->legacyLabel, 3);
    EXPECT_EQ(f.host->accountsChanged, 5u);
    EXPECT_EQ(provider->Writes().size(), 7u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    const std::string observation = "{\"accountNotifications\":\"" + std::to_string(f.host->accountsChanged) +
        "\",\"emptyName\":\"" + (observedName.empty() ? "true" : "false") + "\",\"identity\":\"" +
        (account->subscription.legacySimId == 40 ? "true" : "false") + "\",\"label\":\"" +
        std::to_string(*account->legacyLabel) + "\",\"providerCalls\":\"" +
        std::to_string(provider->Writes().size()) + "\"}";
    RecordProperty("account_metadata_observation", observation);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2AccountMetadata.PermissionAndHistoricalIdentityWithoutBinding
// business: 账户显示名称及标签 / Permission And Historical Identity Without Binding
// preconditions: 受控账户和资料 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowName
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: ASSERT_EQ(provider->Writes().size(), 1u) | EXPECT_EQ(provider->Writes()[0].operation.subscription.legacySimId, 41) | EXPECT_EQ(f.host->accountsChanged, 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowName
// coverage_boundary: 真实产品数据库、权限和通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2AccountMetadata, PermissionAndHistoricalIdentityWithoutBinding)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    auto &module = f.live.module;
    auto session = module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1);
    ASSERT_TRUE(session);
    std::u16string name = u"unmodified";
    f.host->system = false;
    f.host->permitted = false;
    f.host->readable = false;
    EXPECT_EQ(module->SetShowName(-1, u"name", {7}), TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API);
    EXPECT_EQ(module->GetShowName(-1, name, {7}), TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API);
    f.host->system = true;
    EXPECT_EQ(module->GetShowName(1, name, {7}), TELEPHONY_ERR_PERMISSION_ERR);
    EXPECT_EQ(module->SetShowName(1, u"name", {7}), TELEPHONY_ERR_PERMISSION_ERR);
    f.host->readable = true;
    f.host->permitted = true;
    f.host->slotSupported = false;
    EXPECT_EQ(module->GetShowName(1, name, {7}), TELEPHONY_ERR_SLOTID_INVALID);
    f.host->slotSupported = true;
    EXPECT_EQ(module->SetShowName(3, u"name", {7}), TELEPHONY_ERR_LOCAL_PTR_NULL);
    ASSERT_TRUE(module->InvalidateVerifiedCard(*session));
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_EQ(module->SetShowName(1, u"name", {7}), TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_EQ(module->GetShowName(1, name, {7}), TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_EQ(name, u"unmodified");
    EXPECT_EQ(module->SetSimLabelIndexByIccId("", 3), TELEPHONY_ERR_ARGUMENT_INVALID);
    EXPECT_EQ(module->SetSimLabelIndexByIccId("unseen", 3), TELEPHONY_ERR_ARGUMENT_INVALID);
    EXPECT_EQ(module->SetSimLabelIndexByIccId(kRaw1, 8), TELEPHONY_ERR_SUCCESS);
    const auto old = module->ReadAccount({41}, AccountReadView::Historical);
    ASSERT_TRUE(old);
    EXPECT_EQ(old->legacyLabel, 8);
    EXPECT_TRUE(old->displayName.empty());
    ASSERT_EQ(provider->Writes().size(), 1u);
    EXPECT_EQ(provider->Writes()[0].operation.subscription.legacySimId, 41);
    EXPECT_EQ(f.host->accountsChanged, 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2AccountMetadata.FieldAndRowIsolationWhileOriginalWriteIsInFlight
// business: 账户显示名称及标签 / Field And Row Isolation While Original Write Is In Flight
// preconditions: 受控账户和资料 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowName
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(module->ReadAccount({41})->displayName, u"independent account") | EXPECT_EQ(module->ReadAccount({40})->legacyLabel, 8) | EXPECT_EQ(provider->Writes().size(), independent ? 3u : 2u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowName
// coverage_boundary: 真实产品数据库、权限和通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2AccountMetadata, FieldAndRowIsolationWhileOriginalWriteIsInFlight)
{
    using namespace OHOS::Telephony;
    for (const bool independent : {true, false}) {
        auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
        provider->independent = independent;
        LivePrimaryTestFixture f(PrimaryZeroCatalog(), std::make_shared<FakeAssignmentRoleProviderPort>(), provider);
        ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
        auto &module = f.live.module;
        std::promise<void> entered;
        std::promise<void> release;
        auto enteredWait = entered.get_future();
        auto releaseWait = release.get_future();
        provider->respond = [&](const auto &write) {
            if (write.value == AccountMetadataValue {u"first"}) {
                entered.set_value();
                releaseWait.wait();
            }
            return AccountMetadataOutcome {0, true, EffectKnowledge::ConfirmedApplied};
        };
        auto running = std::async(std::launch::async, [&] { return module->SetShowName(0, u"first", {7}); });
        enteredWait.wait();
        EXPECT_EQ(module->SetShowName(0, u"conflict", {7}), TELEPHONY_ERR_FAIL);
        EXPECT_EQ(module->SetShowName(1, u"independent account", {7}), TELEPHONY_ERR_SUCCESS);
        EXPECT_EQ(module->SetSimLabelIndexByIccId(kRaw0, 8), independent ? TELEPHONY_ERR_SUCCESS : TELEPHONY_ERR_FAIL);
        EXPECT_EQ(module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
        EXPECT_EQ(module->SetDefaultVoiceSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
        EXPECT_EQ(module->SetShowName(1, u"closed", {7}), TELEPHONY_ERR_LOCAL_PTR_NULL);
        release.set_value();
        EXPECT_EQ(running.get(), TELEPHONY_ERR_SUCCESS);
        EXPECT_EQ(module->ReadAccount({40})->displayName, u"first");
        EXPECT_EQ(module->ReadAccount({41})->displayName, u"independent account");
        if (independent) { EXPECT_EQ(module->ReadAccount({40})->legacyLabel, 8); }
        EXPECT_EQ(provider->Writes().size(), independent ? 3u : 2u);
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    }
}

// SIM_TEST_FLOW_BEGIN
// id: AF2AccountMetadata.UnknownRequiresExactOriginalEvidenceAfterStop
// business: 账户显示名称及标签 / Unknown Requires Exact Original Evidence After Stop
// preconditions: 受控账户和资料 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetSimLabelIndexByIccId
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetSimLabelIndexByIccId → LegacySimFacade::SetSimLabelIndexByIccId → TopologyService::SetSimLabel → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::ReconcileAccountMetadata → SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_EQ(module->ReadAccount({41})->displayName, u"independent") | EXPECT_EQ(f.host->accountsChanged, 1u) | EXPECT_EQ(provider->Writes().size(), 2u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetSimLabelIndexByIccId
// coverage_boundary: 真实产品数据库、权限和通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2AccountMetadata, UnknownRequiresExactOriginalEvidenceAfterStop)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    provider->respond = [](const auto &write) {
        return write.field == "sim_label_index" ? AccountMetadataOutcome {0, false, EffectKnowledge::Unknown} :
            AccountMetadataOutcome {0, true, EffectKnowledge::ConfirmedApplied};
    };
    EXPECT_EQ(module->SetSimLabelIndexByIccId(kRaw1, 8), TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    ASSERT_EQ(provider->Writes().size(), 1u);
    const auto original = provider->Writes()[0].operation;
    EXPECT_EQ(module->SetSimLabelIndexByIccId(kRaw1, 8), TELEPHONY_ERR_FAIL);
    EXPECT_EQ(module->SetShowName(1, u"independent", {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_FALSE(module->ReconcileAccountMetadata(original)); // Reading the same value supplies no original evidence.
    auto wrong = original;
    ++wrong.original.attempt;
    provider->evidence = AccountMetadataEvidence {wrong, {0, true, EffectKnowledge::ConfirmedApplied}};
    EXPECT_FALSE(module->ReconcileAccountMetadata(original));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    EXPECT_EQ(module->SetSimLabelIndexByIccId(kRaw1, 9), TELEPHONY_ERR_LOCAL_PTR_NULL);
    provider->evidence = AccountMetadataEvidence {original, {0, true, EffectKnowledge::ConfirmedApplied}};
    EXPECT_TRUE(module->ReconcileAccountMetadata(original));
    EXPECT_FALSE(module->ReconcileAccountMetadata(original));
    EXPECT_NE(module->ReadAccount({41})->legacyLabel, 8);
    EXPECT_EQ(module->ReadAccount({41})->displayName, u"independent");
    EXPECT_EQ(f.host->accountsChanged, 1u);
    EXPECT_EQ(provider->Writes().size(), 2u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2AccountMetadata.ReplacementDoesNotReceiveTheOriginalSlotWrite
// business: 账户显示名称及标签 / Replacement Does Not Receive The Original Slot Write
// preconditions: 受控账户和资料 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowName
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowName → LegacySimFacade::SetShowName → TopologyService::SetDisplayName → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore；RecordingLegacyPrimaryHostPort → LegacyPrimaryHostPort
// assertions: EXPECT_TRUE(module->ReadAccount({41}, AccountReadView::Historical)->displayName.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u) | EXPECT_EQ(provider->Writes().size(), 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowName
// coverage_boundary: 真实产品数据库、权限和通知交付
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2AccountMetadata, ReplacementDoesNotReceiveTheOriginalSlotWrite)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    provider->respond = [&](const auto &write) {
        EXPECT_EQ(write.operation.subscription.legacySimId, 41);
        EXPECT_EQ(write.predicate, "41");
        f.live.store->produceStore = [](const AccountDiscoveryWritePlan &) { return Stored({56}); };
        EXPECT_TRUE(module->ObserveVerifiedCard({{1}, "USIM"}, 2, "89000000000000000056"));
        return AccountMetadataOutcome {0, true, EffectKnowledge::ConfirmedApplied};
    };
    EXPECT_EQ(module->SetShowName(1, u"issued for old identity", {7}), TELEPHONY_ERR_FAIL);
    ASSERT_TRUE(module->FindBinding({1}));
    EXPECT_EQ(module->FindBinding({1})->subscription.legacySimId, 56);
    std::u16string name;
    EXPECT_EQ(module->GetShowName(1, name, {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_TRUE(name.empty());
    EXPECT_TRUE(module->ReadAccount({41}, AccountReadView::Historical)->displayName.empty());
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(provider->Writes().size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ImsPreference.LiveDualSimSavesAndQueriesProviderPreference
// business: IMS 偏好读写 / Live Dual Sim Saves And Queries Provider Preference
// preconditions: 受控账户绑定及 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SaveImsSwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_TRUE(f.host->calls.empty()) | EXPECT_EQ(f.host->accountsChanged, 0u) | EXPECT_EQ(f.live.input.radio->commands, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SaveImsSwitch
// coverage_boundary: IMS 服务和真实产品 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ImsPreference, LiveDualSimSavesAndQueriesProviderPreference)
{
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    const auto a = module->FindBinding({0});
    const auto b = module->FindBinding({1});
    ASSERT_TRUE(a && b);
    ASSERT_EQ(a->subscription.legacySimId, 40);
    ASSERT_EQ(b->subscription.legacySimId, 41);
    const auto before = module->ReadAccount(a->subscription);
    ASSERT_TRUE(before);
    f.host->system = false;
    f.host->permitted = false;
    f.host->readable = false;

    ASSERT_EQ(module->SaveImsSwitch(0, 21), 0);
    ASSERT_EQ(module->SaveImsSwitch(1, -7), 0);
    ASSERT_EQ(module->SaveImsSwitch(0, 21), 0);
    int32_t output = 99;
    ASSERT_EQ(module->QueryImsSwitch(0, output), 0);
    EXPECT_EQ(output, 21);
    ASSERT_EQ(module->QueryImsSwitch(1, output), 0);
    EXPECT_EQ(output, -7);
    EXPECT_EQ(provider->Reads(), (std::vector<std::string> {kRaw0, kRaw1}));
    const auto writes = provider->Writes();
    ASSERT_EQ(writes.size(), 3u);
    EXPECT_EQ(writes[0].operation.subscription, a->subscription);
    EXPECT_EQ(writes[1].operation.subscription, b->subscription);
    EXPECT_EQ(writes[0].operation.field, AccountMetadataField::ImsPreference);
    EXPECT_EQ(writes[0].field, "ims_switch");
    EXPECT_EQ(writes[0].selector, "icc_id");
    EXPECT_EQ(writes[0].predicate, kRaw0);
    EXPECT_EQ(writes[1].predicate, kRaw1);
    EXPECT_EQ(std::get<int32_t>(writes[1].value), -7);
    const auto after = module->ReadAccount(a->subscription);
    const auto historical = module->ReadAccount(a->subscription, AccountReadView::Historical);
    ASSERT_TRUE(after && historical);
    EXPECT_EQ(after->fields.imsPreference, before->fields.imsPreference + 2);
    EXPECT_EQ(historical->fields.imsPreference, after->fields.imsPreference);
    EXPECT_EQ(after->fields.name, before->fields.name);
    EXPECT_EQ(after->fields.label, before->fields.label);
    EXPECT_EQ(after->displayName, before->displayName);
    EXPECT_EQ(after->legacyLabel, before->legacyLabel);
    EXPECT_TRUE(f.host->calls.empty());
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(f.live.input.radio->commands, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    const std::weak_ptr<SimModule> weak = module;
    module.reset();
    EXPECT_TRUE(weak.expired());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ImsPreference.LegacyProviderContract
// business: IMS 偏好读写 / Legacy Provider Contract
// preconditions: 受控账户绑定及 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SaveImsSwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(std::get<int32_t>(writes[3].value), 123) | EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 3u) | EXPECT_EQ(f.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SaveImsSwitch
// coverage_boundary: IMS 服务和真实产品 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ImsPreference, LegacyProviderContract)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    int32_t rawWrite = 0;
    provider->respond = [&](const auto &write) {
        EXPECT_EQ(write.predicate, kRaw1);
        EXPECT_EQ(write.field, "ims_switch");
        return AccountMetadataOutcome {rawWrite, true,
            rawWrite >= 0 ? EffectKnowledge::ConfirmedApplied : EffectKnowledge::Rejected};
    };
    const auto [first, repeat, positive, failure, external, empty, failedRead, value] =
        SimGuard::ExerciseBoundImsPreference(
            [&](int slot, int setting) { return module->SaveImsSwitch(slot, setting); },
            [&](int slot, int &setting) { return module->QueryImsSwitch(slot, setting); },
            [&](int result) { rawWrite = result; },
            [&](int setting) { provider->SetImsValue(kRaw1, setting); },
            [&](SimGuard::ImsReadMode mode) {
                provider->readIms = [mode](const auto &) {
                    return mode == SimGuard::ImsReadMode::NoRow ?
                        ImsPreferenceRead {ImsPreferenceReadStatus::NoRow, 77} :
                        ImsPreferenceRead {ImsPreferenceReadStatus::Failed, 88};
                };
            });
    const auto writes = provider->Writes();
    const auto reads = provider->Reads();
    ASSERT_EQ(writes.size(), 4u);
    EXPECT_EQ(std::get<int32_t>(writes[0].value), 17);
    EXPECT_EQ(std::get<int32_t>(writes[1].value), 17);
    EXPECT_EQ(std::get<int32_t>(writes[2].value), -9);
    EXPECT_EQ(std::get<int32_t>(writes[3].value), 123);
    EXPECT_EQ(reads, std::vector<std::string>(6, kRaw1));
    EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 3u);
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    RecordProperty("ims_preference_observation", SimGuard::Primary::Json({
        {"first", std::to_string(first)}, {"repeat", std::to_string(repeat)},
        {"positive", std::to_string(positive)}, {"failure", std::to_string(failure)},
        {"externalValue", std::to_string(external)}, {"noRow", std::to_string(empty)},
        {"failedRead", std::to_string(failedRead)}, {"unknown", std::to_string(value)},
        {"writes", std::to_string(writes.size())}, {"reads", std::to_string(reads.size())},
        {"notifications", std::to_string(f.host->accountsChanged)}
    }));
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ImsPreference.MissingBindingDoesNotAddressEmptyIccid
// business: IMS 偏好读写 / Missing Binding Does Not Address Empty Iccid
// preconditions: 受控账户绑定及 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SaveImsSwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
// assertions: ASSERT_FALSE(module->FindBinding({0})) | EXPECT_TRUE(provider->Writes().empty())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SaveImsSwitch
// coverage_boundary: IMS 服务和真实产品 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ImsPreference, MissingBindingDoesNotAddressEmptyIccid)
{
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    auto &module = f.live.module;
    ASSERT_TRUE(module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    ASSERT_FALSE(module->FindBinding({0}));
    int32_t output = 99;
    const auto save = module->SaveImsSwitch(0, 7);
    const auto read = module->QueryImsSwitch(0, output);
    EXPECT_EQ(save, -1);
    EXPECT_EQ(read, -1);
    EXPECT_EQ(output, -1);
    EXPECT_TRUE(provider->Writes().empty());
    EXPECT_TRUE(provider->Reads().empty());
    RecordProperty("ims_preference_empty_binding", SimGuard::Primary::Json({
        {"save", std::to_string(save)}, {"read", std::to_string(read)}, {"output", std::to_string(output)},
        {"writes", std::to_string(provider->Writes().size())}, {"reads", std::to_string(provider->Reads().size())}
    }));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ImsPreference.FieldIsolationAndStopDuringOriginalWrite
// business: IMS 偏好读写 / Field Isolation And Stop During Original Write
// preconditions: 受控账户绑定及 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SaveImsSwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(provider->Writes().size(), independent ? 4u : 2u) | EXPECT_EQ(f.host->accountsChanged, independent ? 2u : 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SaveImsSwitch
// coverage_boundary: IMS 服务和真实产品 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ImsPreference, FieldIsolationAndStopDuringOriginalWrite)
{
    using namespace OHOS::Telephony;
    for (const bool independent : {true, false}) {
        auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
        provider->independent = independent;
        LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
        ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
        auto &module = f.live.module;
        std::promise<void> entered;
        std::promise<void> release;
        auto enteredWait = entered.get_future();
        auto releaseWait = release.get_future();
        provider->respond = [&](const auto &write) {
            if (write.field == "ims_switch" && write.predicate == kRaw0) {
                entered.set_value();
                releaseWait.wait();
            }
            return AccountMetadataOutcome {0, true, EffectKnowledge::ConfirmedApplied};
        };
        auto running = std::async(std::launch::async, [&] { return module->SaveImsSwitch(0, 23); });
        enteredWait.wait();
        EXPECT_EQ(module->SaveImsSwitch(0, 24), -1);
        EXPECT_EQ(module->SaveImsSwitch(1, 25), 0);
        EXPECT_EQ(module->SetShowName(0, u"same row", {7}), independent ? TELEPHONY_ERR_SUCCESS : TELEPHONY_ERR_FAIL);
        EXPECT_EQ(module->SetSimLabelIndexByIccId(kRaw0, 8), independent ? TELEPHONY_ERR_SUCCESS : TELEPHONY_ERR_FAIL);
        int32_t output = 99;
        EXPECT_EQ(module->QueryImsSwitch(0, output), 0);
        EXPECT_EQ(output, -1);
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
        EXPECT_EQ(module->SaveImsSwitch(0, 26), TELEPHONY_ERR_LOCAL_PTR_NULL);
        release.set_value();
        EXPECT_EQ(running.get(), 0);
        EXPECT_EQ(provider->StoredImsValue(kRaw0).value, 23);
        EXPECT_EQ(provider->StoredImsValue(kRaw1).value, 25);
        EXPECT_EQ(provider->Writes().size(), independent ? 4u : 2u);
        EXPECT_EQ(f.host->accountsChanged, independent ? 2u : 0u);
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    }
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ImsPreference.ReplacementDuringQueryKeepsOriginalIccidAndOpenCall
// business: IMS 偏好读写 / Replacement During Query Keeps Original Iccid And Open Call
// preconditions: 受控账户绑定及 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SaveImsSwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(running.get(), std::make_pair(0, 23)) | EXPECT_EQ(provider->Reads(), (std::vector<std::string> {kRaw1, replacementIccid})) | EXPECT_EQ(f.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SaveImsSwitch
// coverage_boundary: IMS 服务和真实产品 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ImsPreference, ReplacementDuringQueryKeepsOriginalIccidAndOpenCall)
{
    using namespace OHOS::Telephony;
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    ASSERT_EQ(module->SaveImsSwitch(1, 23), 0);
    constexpr auto replacementIccid = "89000000000000000056";
    std::promise<void> entered;
    std::promise<void> release;
    auto enteredWait = entered.get_future();
    auto releaseWait = release.get_future();
    provider->readIms = [&](const auto &iccid) {
        const auto value = provider->StoredImsValue(iccid);
        if (iccid == kRaw1) {
            entered.set_value();
            releaseWait.wait();
        }
        return value;
    };
    auto running = std::async(std::launch::async, [&] {
        int32_t output = 99;
        const auto result = module->QueryImsSwitch(1, output);
        return std::make_pair(result, output);
    });
    enteredWait.wait();
    f.live.store->produceStore = [](const AccountDiscoveryWritePlan &) { return Stored({56}); };
    EXPECT_TRUE(module->ObserveVerifiedCard({{1}, "USIM"}, 2, replacementIccid));
    EXPECT_EQ(module->SaveImsSwitch(1, 24), 0);
    int32_t output = 99;
    EXPECT_EQ(module->QueryImsSwitch(1, output), 0);
    EXPECT_EQ(output, 24);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_EQ(module->QueryImsSwitch(1, output), TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(output, 24);
    release.set_value();
    EXPECT_EQ(running.get(), std::make_pair(0, 23));
    EXPECT_EQ(provider->Reads(), (std::vector<std::string> {kRaw1, replacementIccid}));
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ImsPreference.UnknownKeepsTheExactOriginalWriteUntilEvidenceAfterStop
// business: IMS 偏好读写 / Unknown Keeps The Exact Original Write Until Evidence After Stop
// preconditions: 受控账户绑定及 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SaveImsSwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::ReconcileAccountMetadata → SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 0u) | EXPECT_EQ(module->ReadAccount({56})->fields.imsPreference, 0u) | EXPECT_EQ(f.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SaveImsSwitch
// coverage_boundary: IMS 服务和真实产品 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ImsPreference, UnknownKeepsTheExactOriginalWriteUntilEvidenceAfterStop)
{
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    provider->respond = [](const auto &) { return AccountMetadataOutcome {6, true, EffectKnowledge::Unknown}; };
    EXPECT_EQ(module->SaveImsSwitch(1, 29), 6);
    ASSERT_EQ(provider->Writes().size(), 1u);
    const auto original = provider->Writes()[0].operation;
    provider->SetImsValue(kRaw1, 29);
    int32_t output = 99;
    EXPECT_EQ(module->QueryImsSwitch(1, output), 0);
    EXPECT_EQ(output, 29);
    EXPECT_FALSE(module->ReconcileAccountMetadata(original));
    EXPECT_EQ(module->SaveImsSwitch(1, 29), -1);
    f.live.store->produceStore = [](const AccountDiscoveryWritePlan &) { return Stored({56}); };
    EXPECT_TRUE(module->ObserveVerifiedCard({{1}, "USIM"}, 2, "89000000000000000056"));
    EXPECT_EQ(module->QueryImsSwitch(1, output), 0);
    EXPECT_EQ(output, -1);
    auto other = original;
    ++other.original.attempt;
    provider->evidence = AccountMetadataEvidence {other, {6, true, EffectKnowledge::ConfirmedApplied}};
    EXPECT_FALSE(module->ReconcileAccountMetadata(original));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    provider->evidence = AccountMetadataEvidence {original, {6, true, EffectKnowledge::ConfirmedApplied}};
    EXPECT_TRUE(module->ReconcileAccountMetadata(original));
    EXPECT_FALSE(module->ReconcileAccountMetadata(original));
    EXPECT_EQ(provider->Writes().size(), 1u);
    EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 0u);
    EXPECT_EQ(module->ReadAccount({56})->fields.imsPreference, 0u);
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ImsPreference.ConfirmedWriteAfterReplacementKeepsRawReturnWithoutAdvancingVersions
// business: IMS 偏好读写 / Confirmed Write After Replacement Keeps Raw Return Without Advancing Versions
// preconditions: 受控账户绑定及 Provider 反馈
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SaveImsSwitch
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SaveImsSwitch → LegacySimFacade::SaveImsSwitch → TopologyService::SaveImsPreference → TopologyService::UpdateMetadata ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeAccountMetadataProviderPort → AccountMetadataProviderPort；FakeDiscoveryAccountStore → AccountStore
// assertions: EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 0u) | EXPECT_EQ(module->ReadAccount({56})->fields.imsPreference, 0u) | EXPECT_EQ(f.host->accountsChanged, 0u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SaveImsSwitch
// coverage_boundary: IMS 服务和真实产品 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ImsPreference, ConfirmedWriteAfterReplacementKeepsRawReturnWithoutAdvancingVersions)
{
    auto provider = std::make_shared<FakeAccountMetadataProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), {}, provider);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    provider->respond = [&](const auto &write) {
        EXPECT_EQ(write.operation.subscription.legacySimId, 41);
        EXPECT_EQ(write.predicate, kRaw1);
        f.live.store->produceStore = [](const AccountDiscoveryWritePlan &) { return Stored({56}); };
        EXPECT_TRUE(module->ObserveVerifiedCard({{1}, "USIM"}, 2, "89000000000000000056"));
        return AccountMetadataOutcome {2, true, EffectKnowledge::ConfirmedApplied};
    };
    EXPECT_EQ(module->SaveImsSwitch(1, 31), 2);
    EXPECT_EQ(module->ReadAccount({41})->fields.imsPreference, 0u);
    EXPECT_EQ(module->ReadAccount({56})->fields.imsPreference, 0u);
    EXPECT_EQ(provider->StoredImsValue(kRaw1).value, 31);
    EXPECT_EQ(f.host->accountsChanged, 0u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

namespace {
class FakeLegacyNumberHostPort final : public LegacyNumberHostPort {
public:
    std::vector<std::function<void()>> queue;
    std::set<uint64_t> retained;
    std::vector<std::pair<uint64_t, int32_t>> writes;
    std::vector<std::pair<uint64_t, ShowNumberRead>> reads;
    std::vector<std::string> events;
    ImpuNumberResult impu {0, {}};
    bool acceptingTasks {true};
    unsigned impuReads {};

    std::optional<CompletionId> RetainNumberCallback(LegacyCallbackRef callback) override
    {
        if (!retained.insert(callback.token).second) { return std::nullopt; }
        return CompletionId {callback.token};
    }
    void ReleaseNumberCallback(CompletionId callback) override { EXPECT_EQ(retained.erase(callback.value), 1u); }
    bool PostNumberTask(std::function<void()> task) override
    {
        if (!acceptingTasks) { return false; }
        queue.push_back(std::move(task));
        return true;
    }
    void RunNext()
    {
        ASSERT_FALSE(queue.empty());
        auto task = std::move(queue.front());
        queue.erase(queue.begin());
        task();
    }
    ImpuNumberResult ReadImpuNumber(SlotId) override { ++impuReads; return impu; }
    void NotifyOriginalAccountChanged() override { events.push_back("notify"); }
    void TransferOriginalShowNumberResult(CompletionId completion, int32_t result) override
    {
        ReleaseNumberCallback(completion);
        writes.emplace_back(completion.value, result);
        events.push_back("callback");
    }
    void TransferOriginalNumberRead(CompletionId completion, const ShowNumberRead &result) override
    {
        ReleaseNumberCallback(completion);
        reads.emplace_back(completion.value, result);
    }
    void DeliverOriginalInt(const CompletionRoute &, int32_t) override { ADD_FAILURE(); }
};

class FakeMsisdnPlatformPort final : public MsisdnPlatformPort {
public:
    explicit FakeMsisdnPlatformPort(std::string resource = "primary-shared") : resource_(std::move(resource)) {}
    struct Command {
        MsisdnTransportTicket ticket;
        std::u16string tag;
        std::u16string number;
    };
    std::function<void(SlotId)> onRouteLookup;
    std::optional<ResourceKey> ResourceFor(SlotId slot) const override
    {
        if (onRouteLookup) { onRouteLookup(slot); }
        return ResourceKey {resource_};
    }
    std::optional<CardNumberView> ReadCachedNumber(const SessionRef &session) const override
    {
        auto it = std::find_if(records.begin(), records.end(), [&](const auto &view) { return view.session == session; });
        return it != records.end() ? *it : CardNumberView {session, {}, u"line"};
    }
    void AcceptWrittenNumber(const CardNumberView &view) override
    {
        auto it = std::find_if(records.begin(), records.end(), [&](const auto &item) { return item.session == view.session; });
        if (it == records.end()) { records.push_back(view); }
        else { *it = view; }
    }
    bool SubmitNumberWrite(const MsisdnTransportTicket &ticket, const std::u16string &alphaTag,
        const std::u16string &number) override
    {
        commands.push_back({ticket, alphaTag, number});
        if (onSubmit) { onSubmit(commands.back()); }
        return true;
    }
    MsisdnTransportEvidence Applied(size_t index)
    {
        const auto &command = commands.at(index);
        return {command.ticket, EffectKnowledge::ConfirmedApplied, true, true, true, true};
    }

    std::vector<CardNumberView> records;
    std::vector<Command> commands;
    std::function<void(const Command &)> onSubmit;
private:
    const std::string resource_;
};

struct ShowNumberTestFixture {
    std::shared_ptr<FakeLegacyNumberHostPort> host = std::make_shared<FakeLegacyNumberHostPort>();
    std::shared_ptr<RecordingLegacyPrimaryHostPort> permissions = std::make_shared<RecordingLegacyPrimaryHostPort>();
    std::shared_ptr<FakeMsisdnPlatformPort> device = std::make_shared<FakeMsisdnPlatformPort>();
    std::shared_ptr<FakeAccountMetadataProviderPort> db = std::make_shared<FakeAccountMetadataProviderPort>();
    LiveCardDiscoveryTestFixture live {permissions, PrimaryZeroCatalog(), {}, db, host, device};

    void DiscoverBoth()
    {
        live.store->produceStore = [](const AccountDiscoveryWritePlan &plan) {
            return Stored({plan.accountFields.legacyPosition.legacySlotId == 0 ? 40 : 41});
        };
        ASSERT_TRUE(live.module->ObserveVerifiedCard({{0}, "USIM"}, 1, kRaw0));
        ASSERT_TRUE(live.module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1));
    }
    void ReplaceSecond()
    {
        live.store->produceStore = [](const AccountDiscoveryWritePlan &) { return Stored({56}); };
        EXPECT_TRUE(live.module->ObserveVerifiedCard({{1}, "USIM"}, 2, "89000000000000000056"));
    }
};
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.ReplacementBeforeCardSendPermissionDoesNotIssueOriginalCommand
// business: 卡号码 EF 与账户更新/查询 / Replacement Before Card Send Permission Does Not Issue Original Command
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_EQ(fixture.device->commands.front().ticket.session.bindingGeneration, 2u) | ASSERT_EQ(fixture.db->Writes().size(), 1u) | EXPECT_EQ(fixture.db->Writes().front().operation.subscription, SubscriptionId {56})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, ReplacementBeforeCardSendPermissionDoesNotIssueOriginalCommand)
{
    using namespace OHOS::Telephony;
    ShowNumberTestFixture fixture;
    ASSERT_NO_FATAL_FAILURE(fixture.DiscoverBoth());
    auto &module = fixture.live.module;
    fixture.device->onRouteLookup = [&](SlotId slot) {
        EXPECT_EQ(slot, SlotId {1});
        fixture.ReplaceSecond();
    };

    ASSERT_EQ(module->SetShowNumber(1, u"111", {7}, {31}), TELEPHONY_ERR_SUCCESS);
    fixture.host->RunNext();
    if (!fixture.device->commands.empty()) {
        ADD_FAILURE() << "Revoked application issued an MSISDN command";
        EXPECT_TRUE(module->AcceptMsisdnEvidence(fixture.device->Applied(0)));
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
        return;
    }
    EXPECT_TRUE(fixture.db->Writes().empty());
    EXPECT_EQ(fixture.host->writes,
        (std::vector<std::pair<uint64_t, int32_t>> {{31, TELEPHONY_ERR_FAIL}}));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    const auto replacement = module->FindBinding({1});
    ASSERT_TRUE(replacement);
    EXPECT_EQ(replacement->subscription, SubscriptionId {56});

    fixture.device->onRouteLookup = {};
    ASSERT_EQ(module->SetShowNumber(1, u"222", {7}, {32}), TELEPHONY_ERR_SUCCESS);
    fixture.host->RunNext();
    ASSERT_EQ(fixture.device->commands.size(), 1u);
    EXPECT_EQ(fixture.device->commands.front().ticket.session.bindingGeneration, 2u);
    EXPECT_TRUE(module->AcceptMsisdnEvidence(fixture.device->Applied(0)));
    ASSERT_EQ(fixture.db->Writes().size(), 1u);
    EXPECT_EQ(fixture.db->Writes().front().operation.subscription, SubscriptionId {56});
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.LiveCardNumberWriteUpdatesAccountAndCompletes
// business: 卡号码 EF 与账户更新/查询 / Live Card Number Write Updates Account And Completes
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_EQ(f.host->events, (std::vector<std::string> {"notify", "callback"})) | EXPECT_EQ(f.host->writes, (std::vector<std::pair<uint64_t, int32_t>> {{31, 0}})) | EXPECT_TRUE(f.host->retained.empty())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, LiveCardNumberWriteUpdatesAccountAndCompletes)
{
    ShowNumberTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    ASSERT_EQ(module->SetShowNumber(1, u"123+456", {7}, {31}), 0);
    EXPECT_TRUE(f.device->commands.empty());
    EXPECT_TRUE(f.host->writes.empty());
    f.host->RunNext();
    ASSERT_EQ(f.device->commands.size(), 1u);
    const auto &command = f.device->commands.front();
    EXPECT_EQ(command.tag, u"line");
    EXPECT_EQ(command.number, u"123+456");
    EXPECT_EQ(command.ticket.session.application.slot, SlotId {1});
    EXPECT_EQ(command.ticket.step.request.owner, RequestOwner::ShowNumber);
    EXPECT_GT(command.ticket.fence, 0u);
    EXPECT_TRUE(f.db->Writes().empty());
    const auto reply = f.device->Applied(0);
    auto wrongFence = reply;
    ++wrongFence.ticket.fence;
    EXPECT_FALSE(module->AcceptMsisdnEvidence(wrongFence));
    auto wrongApplication = reply;
    ++wrongApplication.ticket.session.bindingGeneration;
    EXPECT_FALSE(module->AcceptMsisdnEvidence(wrongApplication));
    EXPECT_TRUE(f.host->writes.empty());
    EXPECT_TRUE(f.db->Writes().empty());
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::InFlight);
    EXPECT_TRUE(module->AcceptMsisdnEvidence(reply));
    EXPECT_FALSE(module->AcceptMsisdnEvidence(reply));
    ASSERT_EQ(f.db->Writes().size(), 1u);
    const auto write = f.db->Writes().front();
    EXPECT_EQ(write.operation.subscription.legacySimId, 41);
    EXPECT_EQ(write.selector, "sim_id");
    EXPECT_EQ(write.predicate, "41");
    EXPECT_EQ(write.field, "phone_number");
    EXPECT_EQ(std::get<std::u16string>(write.value), u"123+456");
    EXPECT_EQ(module->ReadAccount({41})->displayNumber, u"123+456");
    EXPECT_EQ(module->ReadAccount({41}, AccountReadView::Historical)->displayNumber, u"123+456");
    EXPECT_EQ(f.host->events, (std::vector<std::string> {"notify", "callback"}));
    EXPECT_EQ(f.host->writes, (std::vector<std::pair<uint64_t, int32_t>> {{31, 0}}));
    ASSERT_EQ(module->GetShowNumber(1, {7}, {32}), 0);
    f.host->RunNext();
    ASSERT_EQ(f.host->reads.size(), 1u);
    EXPECT_EQ(f.host->reads.front().second.number, u"123+456");
    EXPECT_EQ(f.host->reads.front().second.source, NumberSource::CardMsisdnCache);
    EXPECT_TRUE(f.host->queue.empty());
    EXPECT_TRUE(f.host->retained.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    std::weak_ptr<SimModule> weak = module;
    module.reset();
    EXPECT_TRUE(weak.expired());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.QueryUsesRealSourcesAndBackwritePinsOriginalAccount
// business: 卡号码 EF 与账户更新/查询 / Query Uses Real Sources And Backwrite Pins Original Account
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::GetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::GetShowNumber → LegacySimFacade::CheckNumberEntry → ShowNumberQuery::ReadAtLegacyExecutionPoint ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_EQ(f.db->Writes().size(), 1u) | EXPECT_TRUE(module->ReadAccount({56})->displayNumber.empty()) | EXPECT_TRUE(f.device->commands.empty())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::GetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, QueryUsesRealSourcesAndBackwritePinsOriginalAccount)
{
    ShowNumberTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    f.host->impu = {0, u"555123"};
    ASSERT_EQ(module->GetShowNumber(1, {7}, {31}), 0);
    f.host->RunNext();
    EXPECT_TRUE(f.db->Writes().empty());
    ASSERT_EQ(f.host->reads.size(), 1u);
    EXPECT_EQ(f.host->reads[0].second.source, NumberSource::ImsImpu);
    EXPECT_EQ(f.host->reads[0].second.number, u"555123");
    ASSERT_EQ(f.host->queue.size(), 1u);
    f.host->RunNext();
    ASSERT_EQ(f.db->Writes().size(), 1u);
    ASSERT_EQ(module->GetShowNumber(1, {7}, {32}), 0);
    f.host->RunNext();
    EXPECT_EQ(f.host->impuReads, 1u);
    ASSERT_EQ(f.host->reads.size(), 2u);
    EXPECT_EQ(f.host->reads[1].second.source, NumberSource::AccountDisplay);
    EXPECT_EQ(f.host->reads[1].second.number, u"555123");
    const auto old = f.live.store->lastPlan->observation.session;
    f.device->records.push_back({old, u"666", u"line"});
    ASSERT_EQ(module->GetShowNumber(1, {7}, {33}), 0);
    f.host->RunNext();
    ASSERT_EQ(f.host->reads.size(), 3u);
    EXPECT_EQ(f.host->reads[2].second.source, NumberSource::CardMsisdnCache);
    EXPECT_EQ(f.host->reads[2].second.number, u"666");
    ASSERT_EQ(f.host->queue.size(), 1u);
    f.ReplaceSecond();
    f.host->RunNext();
    EXPECT_EQ(f.db->Writes().size(), 1u);
    EXPECT_TRUE(module->ReadAccount({56})->displayNumber.empty());
    EXPECT_TRUE(f.device->commands.empty());
    EXPECT_TRUE(f.host->events.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.EarlyReplyAndStoreFailurePreserveSeparateEffects
// business: 卡号码 EF 与账户更新/查询 / Early Reply And Store Failure Preserve Separate Effects
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_EQ(f.device->records.back().number, u"555") | EXPECT_EQ(f.device->commands.size(), 1u) | EXPECT_EQ(f.db->Writes().size(), 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, EarlyReplyAndStoreFailurePreserveSeparateEffects)
{
    using namespace OHOS::Telephony;
    ShowNumberTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    f.db->respond = [](const auto &) {
        return AccountMetadataOutcome {-1, true, EffectKnowledge::ConfirmedNotApplied};
    };
    f.device->onSubmit = [&](const auto &) {
        EXPECT_TRUE(module->AcceptMsisdnEvidence(f.device->Applied(0)));
        EXPECT_TRUE(f.host->writes.empty());
        EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::InFlight);
    };
    ASSERT_EQ(module->SetShowNumber(1, u"555", {7}, {31}), 0);
    f.host->RunNext();
    ASSERT_EQ(f.host->writes.size(), 1u);
    EXPECT_EQ(f.host->writes[0].second, TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    EXPECT_EQ(f.host->events, std::vector<std::string> {"callback"});
    EXPECT_TRUE(module->ReadAccount({41})->displayNumber.empty());
    EXPECT_EQ(f.device->records.back().number, u"555");
    EXPECT_EQ(f.device->commands.size(), 1u);
    EXPECT_EQ(f.db->Writes().size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.TimeoutQuarantinesOriginalResourcesUntilCorrelatedProofAfterStop
// business: 卡号码 EF 与账户更新/查询 / Timeout Quarantines Original Resources Until Correlated Proof After Stop
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain → SimModule::AcceptMsisdnEvidence
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_EQ(f.host->writes.size(), 1u) | EXPECT_TRUE(f.db->Writes().empty()) | EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, TimeoutQuarantinesOriginalResourcesUntilCorrelatedProofAfterStop)
{
    using namespace OHOS::Telephony;
    ShowNumberTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    ASSERT_EQ(module->SetShowNumber(1, u"777", {7}, {31}), 0);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    f.host->RunNext();
    ASSERT_EQ(f.device->commands.size(), 1u);
    const auto ticket = f.device->commands[0].ticket;
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    EXPECT_EQ(module->SetShowNumber(0, u"8", {7}, {32}), TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_TRUE(module->AcceptMsisdnEvidence({ticket, EffectKnowledge::Unknown, false, false, false}));
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Quarantined);
    EXPECT_EQ(f.host->writes, (std::vector<std::pair<uint64_t, int32_t>> {{31, TELEPHONY_ERR_FAIL}}));
    auto proof = f.device->Applied(0);
    ++proof.ticket.fence;
    EXPECT_FALSE(module->AcceptMsisdnEvidence(proof));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    --proof.ticket.fence;
    proof.currentStateVerified = false;
    EXPECT_FALSE(module->AcceptMsisdnEvidence(proof));
    proof.currentStateVerified = true;
    EXPECT_TRUE(module->AcceptMsisdnEvidence(proof));
    EXPECT_FALSE(module->AcceptMsisdnEvidence(proof));
    EXPECT_EQ(f.host->writes.size(), 1u);
    EXPECT_TRUE(f.db->Writes().empty());
    EXPECT_EQ(module->ReadPrimaryResourceState(), ResourceState::Available);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.CardFailureAndReplacementDoNotPersist
// business: 卡号码 EF 与账户更新/查询 / Card Failure And Replacement Do Not Persist
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_TRUE(module->ReadAccount({56})->displayNumber.empty()) | EXPECT_TRUE(module->ReadAccount({41})->displayNumber.empty()) | EXPECT_EQ(f.host->writes, (std::vector<std::pair<uint64_t, int32_t>> {{31, TELEPHONY_ERR_FAIL}, {32, TELEPHONY_ERR_FAIL}}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, CardFailureAndReplacementDoNotPersist)
{
    using namespace OHOS::Telephony;
    ShowNumberTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    ASSERT_EQ(module->SetShowNumber(1, u"7", {7}, {31}), 0);
    f.host->RunNext();
    ASSERT_EQ(f.device->commands.size(), 1u);
    ASSERT_TRUE(module->AcceptMsisdnEvidence({f.device->commands[0].ticket,
        EffectKnowledge::ConfirmedNotApplied, true, true, false}));
    ASSERT_EQ(module->SetShowNumber(1, u"8", {7}, {32}), 0);
    f.host->RunNext();
    ASSERT_EQ(f.device->commands.size(), 2u);
    f.ReplaceSecond();
    EXPECT_TRUE(module->AcceptMsisdnEvidence(f.device->Applied(1)));
    EXPECT_TRUE(f.db->Writes().empty());
    EXPECT_TRUE(module->ReadAccount({56})->displayNumber.empty());
    EXPECT_TRUE(module->ReadAccount({41})->displayNumber.empty());
    EXPECT_EQ(f.host->writes, (std::vector<std::pair<uint64_t, int32_t>> {{31, TELEPHONY_ERR_FAIL},
        {32, TELEPHONY_ERR_FAIL}}));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.UnresolvedStoreRetainsNumberFieldAndUsesOriginalEvidence
// business: 卡号码 EF 与账户更新/查询 / Unresolved Store Retains Number Field And Uses Original Evidence
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::ReconcileAccountMetadata → SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_TRUE(module->ReconcileAccountMetadata(original)) | EXPECT_EQ(f.host->writes.size(), 1u) | EXPECT_TRUE(module->ReadAccount({41})->displayNumber.empty())
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, UnresolvedStoreRetainsNumberFieldAndUsesOriginalEvidence)
{
    using namespace OHOS::Telephony;
    ShowNumberTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    f.db->respond = [](const auto &write) {
        return write.field == "phone_number" ? AccountMetadataOutcome {-1, true, EffectKnowledge::Unknown} :
            AccountMetadataOutcome {0, true, EffectKnowledge::ConfirmedApplied};
    };
    ASSERT_EQ(module->SetShowNumber(1, u"333", {7}, {31}), 0);
    f.host->RunNext();
    ASSERT_TRUE(module->AcceptMsisdnEvidence(f.device->Applied(0)));
    ASSERT_EQ(f.db->Writes().size(), 1u);
    EXPECT_EQ(f.host->writes[0].second, TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    const auto original = f.db->Writes()[0].operation;
    ASSERT_EQ(module->GetShowNumber(1, {7}, {32}), 0);
    f.host->RunNext();
    EXPECT_EQ(f.host->reads[0].second.number, u"333");
    f.host->RunNext();
    EXPECT_EQ(f.db->Writes().size(), 1u);
    EXPECT_FALSE(module->ReconcileAccountMetadata(original));
    EXPECT_EQ(module->SetShowName(1, u"disjoint", {7}), 0);
    EXPECT_EQ(f.db->Writes().size(), 2u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::BusinessEffectsUnresolved);
    f.db->evidence = AccountMetadataEvidence {original, {0, true, EffectKnowledge::ConfirmedApplied}};
    EXPECT_TRUE(module->ReconcileAccountMetadata(original));
    EXPECT_FALSE(module->ReconcileAccountMetadata(original));
    EXPECT_EQ(f.host->writes.size(), 1u);
    EXPECT_TRUE(module->ReadAccount({41})->displayNumber.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.QueueAdmissionAndExecutionPointUseLegacyOrder
// business: 卡号码 EF 与账户更新/查询 / Queue Admission And Execution Point Use Legacy Order
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_EQ(f.device->commands[0].ticket.session.bindingGeneration, 2u) | ASSERT_EQ(f.db->Writes().size(), 1u) | EXPECT_EQ(f.db->Writes()[0].operation.subscription.legacySimId, 56)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, QueueAdmissionAndExecutionPointUseLegacyOrder)
{
    using namespace OHOS::Telephony;
    ShowNumberTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    f.permissions->system = false;
    EXPECT_EQ(module->SetShowNumber(-1, u"111", {7}, {0}), TELEPHONY_ERR_ILLEGAL_USE_OF_SYSTEM_API);
    f.permissions->system = true;
    f.permissions->permitted = false;
    EXPECT_EQ(module->SetShowNumber(-1, u"111", {7}, {0}), TELEPHONY_ERR_PERMISSION_ERR);
    f.permissions->permitted = true;
    f.host->acceptingTasks = false;
    EXPECT_EQ(module->SetShowNumber(1, u"111", {7}, {31}), TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_TRUE(f.host->retained.empty());
    f.host->acceptingTasks = true;
    ASSERT_EQ(module->SetShowNumber(1, u"111", {7}, {31}), 0);
    f.ReplaceSecond();
    f.host->RunNext();
    ASSERT_EQ(f.device->commands.size(), 1u);
    EXPECT_EQ(f.device->commands[0].ticket.session.bindingGeneration, 2u);
    EXPECT_TRUE(module->AcceptMsisdnEvidence(f.device->Applied(0)));
    ASSERT_EQ(f.db->Writes().size(), 1u);
    EXPECT_EQ(f.db->Writes()[0].operation.subscription.legacySimId, 56);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.ProviderAccountFallbackAfterOriginalCardFailure
// business: 卡号码 EF 与账户更新/查询 / Provider Account Fallback After Original Card Failure
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::SetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::SetShowNumber → LegacySimFacade::CheckNumberEntry → SetShowNumberUseCase::StartAtExecutionPoint ⇢ 后续输入/回执：SimModule::AcceptMsisdnEvidence → SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: ASSERT_EQ(f.host->writes.size(), 1u) | EXPECT_TRUE(f.db->Writes().empty()) | EXPECT_EQ(read.source, NumberSource::AccountDisplay)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::SetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, ProviderAccountFallbackAfterOriginalCardFailure)
{
    using namespace OHOS::Telephony;
    ShowNumberTestFixture f;
    f.live.store->rows.emplace(kRaw1, AccountStorageRow {{41}, kRaw1, SlotId {1}, {}, SimGuard::kStoredDisplayNumber, true, {}, {}});
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    SimGuard::FailedShowNumberResult observed {};
    ASSERT_NO_FATAL_FAILURE(SimGuard::ExerciseFailedShowNumber(
        [&](int slot, const auto &number, int &result) {
            ASSERT_EQ(module->SetShowNumber(slot, number, {7}, {31}), 0);
            f.host->RunNext();
            ASSERT_EQ(f.device->commands.size(), 1u);
            ASSERT_TRUE(module->AcceptMsisdnEvidence({f.device->commands[0].ticket,
                EffectKnowledge::ConfirmedNotApplied, true, true, false}));
            ASSERT_EQ(f.host->writes.size(), 1u);
            result = f.host->writes[0].second;
            EXPECT_TRUE(f.db->Writes().empty());
        },
        [&](int slot, auto &number, int &result) {
            ASSERT_EQ(module->GetShowNumber(slot, {7}, {32}), 0);
            f.host->RunNext();
            ASSERT_EQ(f.host->reads.size(), 1u);
            const auto &read = f.host->reads[0].second;
            EXPECT_EQ(read.source, NumberSource::AccountDisplay);
            number = read.number;
            result = read.legacyResult;
        }, [&] { return f.device->commands.size(); }, observed));
    RecordProperty("show_number_observation", SimGuard::Primary::Json({
        {"cachedNumber", observed.number == SimGuard::kStoredDisplayNumber ?
            SimGuard::kStoredPhoneNumber : "unexpected"},
        {"readResult", std::to_string(observed.readResult)},
        {"failed", observed.writeResult == TELEPHONY_ERR_FAIL ? "true" : "false"},
        {"commands", std::to_string(observed.commands)}
    }));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2ShowNumber.BackwriteRejectsStaleNumberRevisionOnSameBinding
// business: 卡号码 EF 与账户更新/查询 / Backwrite Rejects Stale Number Revision On Same Binding
// preconditions: 受控号码回调、账户及 MSISDN 设备状态
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::GetShowNumber
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::GetShowNumber → LegacySimFacade::CheckNumberEntry → ShowNumberQuery::ReadAtLegacyExecutionPoint ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeLegacyNumberHostPort → LegacyNumberHostPort；FakeMsisdnPlatformPort → MsisdnPlatformPort；FakeAccountMetadataProviderPort → AccountMetadataProviderPort
// assertions: EXPECT_EQ(current->bindingRevision, binding->bindingRevision) | EXPECT_EQ(module->ReadAccount({41})->displayNumber, u"111") | EXPECT_EQ(module->ReadAccount({41}, AccountReadView::Historical)->displayNumber, u"111")
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::GetShowNumber
// coverage_boundary: 产品调用权限、真实号码 EF 及 Provider
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2ShowNumber, BackwriteRejectsStaleNumberRevisionOnSameBinding)
{
    ShowNumberTestFixture f;
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    const auto session = f.live.store->lastPlan->observation.session;
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    f.device->records.push_back({session, u"111", u"line"});
    ASSERT_EQ(module->GetShowNumber(1, {7}, {31}), 0);
    ASSERT_EQ(module->GetShowNumber(1, {7}, {32}), 0);
    f.host->RunNext();
    f.device->records.front().number = u"222";
    f.host->RunNext();
    ASSERT_EQ(f.host->reads.size(), 2u);
    EXPECT_EQ(f.host->reads[0].second.number, u"111");
    EXPECT_EQ(f.host->reads[1].second.number, u"222");
    ASSERT_EQ(f.host->queue.size(), 2u);
    ASSERT_TRUE(f.db->Writes().empty());

    f.host->RunNext();
    f.host->RunNext();
    ASSERT_EQ(f.db->Writes().size(), 1u);
    EXPECT_EQ(std::get<std::u16string>(f.db->Writes().front().value), u"111");
    const auto current = module->FindBinding({1});
    ASSERT_TRUE(current);
    EXPECT_EQ(current->bindingRevision, binding->bindingRevision);
    EXPECT_EQ(module->ReadAccount({41})->displayNumber, u"111");
    EXPECT_EQ(module->ReadAccount({41}, AccountReadView::Historical)->displayNumber, u"111");
    EXPECT_TRUE(f.host->events.empty());
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

namespace {
AccountStorageRow ReloadRow(SubscriptionId id, const std::string &iccid, int32_t position, std::u16string name)
{
    return {id, iccid, SlotId {position}, std::move(name), u"100", true, 2, 0};
}

AccountLoadResult ReloadImage(const AccountLoadRequest &request, uint64_t position,
    std::vector<AccountStorageRow> rows, std::vector<StoredAccountRoleFragment> roles,
    uint8_t fields = ReloadAllFields, bool membership = true, bool roleColumns = true)
{
    return {request, 0, true, true, std::move(rows), std::move(roles),
        AccountLoadImage {request, {8, position}, fields, membership, roleColumns}};
}
} // namespace

namespace {
void CheckAccountReload(bool sparse)
{
    using namespace SimGuard;
    LiveCardDiscoveryTestFixture f;
    std::u16string currentName;
    std::u16string historicalName;
    bool reverse = false;
    bool includeHistorical = true;
    const int currentId = sparse ? kSparseCurrentAccount : kCurrentAccount;
    const int historicalId = sparse ? kSparseHistoricalAccount : kHistoricalAccount;
    uint64_t readPosition = 0;
    f.store->load = [&](const AccountLoadRequest &request) {
        std::vector<AccountStorageRow> rows {
            ReloadRow({currentId}, kCurrentReloadIccid, 1, currentName)};
        std::vector<StoredAccountRoleFragment> roles {{{currentId}, false, false, false, false}};
        if (request.view == AccountReadView::Historical && includeHistorical) {
            auto older = ReloadRow({historicalId}, kHistoricalReloadIccid, -1, historicalName);
            older.active = false;
            rows.push_back(older);
            roles.push_back({{historicalId}, false, false, false, false});
        }
        if (reverse) {
            std::reverse(rows.begin(), rows.end());
            std::reverse(roles.begin(), roles.end());
        }
        return ReloadImage(request, ++readPosition, std::move(rows), std::move(roles));
    };
    const auto viewFor = [](ReloadView view) {
        return view == ReloadView::Current ? AccountReadView::Current : AccountReadView::Historical;
    };
    const auto setStorage = [&](const char16_t *current, const char16_t *historical) {
        currentName = current;
        historicalName = historical;
    };
    const auto reload = [&](ReloadView view) {
        return f.module->ReloadAccounts(viewFor(view)).accounts.acceptedAttempt;
    };
    const auto readName = [&](ReloadView view, int id) {
        const auto account = f.module->ReadAccount({id}, viewFor(view));
        return account ? account->displayName : std::u16string{};
    };
    if (sparse) {
        ExerciseSparseAccountReload(
            [&](const char16_t *current, const char16_t *historical, bool order, bool include) {
                reverse = order;
                includeHistorical = include;
                setStorage(current, historical);
            }, reload, readName, true);
    } else {
        ExerciseFreshAccountReload(setStorage, reload, readName);
    }
    EXPECT_FALSE(f.module->FindBinding({1}));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.FreshAccountReloadKeepsViewsIndependent
// business: 账户与角色重载 / Fresh Account Reload Keeps Views Independent
// preconditions: 独立视图及可控加载回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ReloadAccounts
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → AccountStore（有装配时）
// assertions: 共享场景核对当前/历史视图独立及最终名称；稀疏场景另检查重排行和缺行仍按原订阅识别。重载未建 Binding，Drain 完成
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ReloadAccounts
// coverage_boundary: 真实产品 Provider、后台触发及启动接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, FreshAccountReloadKeepsViewsIndependent)
{
    CheckAccountReload(false);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.SparseAccountReloadKeepsPersistedIdentity
// business: 账户与角色重载 / Sparse Account Reload Keeps Persisted Identity
// preconditions: 独立视图及可控加载回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ReloadAccounts
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload
// test_doubles: FakeDiscoveryAccountStore → AccountStore（有装配时）
// assertions: 共享场景核对当前/历史视图独立及最终名称；稀疏场景另检查重排行和缺行仍按原订阅识别。重载未建 Binding，Drain 完成
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ReloadAccounts
// coverage_boundary: 真实产品 Provider、后台触发及启动接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, SparseAccountReloadKeepsPersistedIdentity)
{
    CheckAccountReload(true);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.SparseAccountsRebindToTheObservedApplications
// business: 账户与角色重载 / Sparse Accounts Rebind To The Observed Applications
// preconditions: 独立视图及可控加载回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ReloadAccounts
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore（有装配时）
// assertions: EXPECT_EQ(store.rows.at(kHistoricalReloadIccid).subscription, SubscriptionId {49}) | EXPECT_EQ(store.rows.at(kCurrentReloadIccid).legacyPosition, SlotId {1}) | EXPECT_EQ(store.rows.at(kHistoricalReloadIccid).legacyPosition, SlotId {0})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ReloadAccounts
// coverage_boundary: 真实产品 Provider、后台触发及启动接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, SparseAccountsRebindToTheObservedApplications)
{
    using namespace SimGuard;
    LiveCardDiscoveryTestFixture fixture;
    const auto &module = fixture.module;
    auto &store = *fixture.store;
    store.produceStore = [](const AccountDiscoveryWritePlan &plan) {
        EXPECT_TRUE(plan.existingSubscription);
        return plan.existingSubscription ? Stored(*plan.existingSubscription) :
            AccountDiscoveryStoreResult {-1, {}, false, true, EffectKnowledge::Rejected};
    };
    std::vector<std::string> providerOrder;
    std::vector<SessionRef> applications;
    uint64_t generation = 0;
    const auto setPlacement = [&](const std::array<SparseCardPlacement, 2> &placement) {
        for (const auto &session : applications) {
            if (!module->InvalidateVerifiedCard(session)) { return false; }
        }
        applications.clear();
        providerOrder.clear();
        ++generation;
        for (const auto &card : placement) {
            store.rows.try_emplace(card.iccid, ReloadRow({card.simId}, card.iccid, -1, card.name));
            providerOrder.emplace_back(card.iccid);
            const auto session = module->ObserveVerifiedCard({{card.slot}, "USIM"}, generation, card.iccid);
            if (!session) { return false; }
            applications.push_back(*session);
        }
        return true;
    };
    uint64_t readPosition = 0;
    store.load = [&](const AccountLoadRequest &request) {
        std::vector<AccountStorageRow> rows;
        std::vector<StoredAccountRoleFragment> roles;
        for (const auto &iccid : providerOrder) {
            const auto &row = store.rows.at(iccid);
            rows.push_back(row);
            roles.push_back({row.subscription, false, false, false, false});
        }
        return ReloadImage(request, ++readPosition, std::move(rows), std::move(roles));
    };
    const auto viewFor = [](ReloadView view) {
        return view == ReloadView::Current ? AccountReadView::Current : AccountReadView::Historical;
    };
    ExerciseSparseCardRebind(setPlacement, [&](ReloadView view) {
        return module->ReloadAccounts(viewFor(view)).accounts.acceptedAttempt;
    }, [&](int id) {
        for (const auto &entry : module->Catalog().Slots()) {
            const auto binding = module->FindBinding(entry.slot);
            if (binding && binding->subscription == SubscriptionId {id}) { return entry.slot.legacySlotId; }
        }
        return -1;
    }, [&](ReloadView view, int id) {
        const auto account = module->ReadAccount({id}, viewFor(view));
        return account ? account->displayName : std::u16string {};
    }, true);
    EXPECT_EQ(store.rows.size(), 2u);
    EXPECT_EQ(store.inserts, 0u);
    EXPECT_EQ(store.rows.at(kCurrentReloadIccid).subscription, SubscriptionId {41});
    EXPECT_EQ(store.rows.at(kHistoricalReloadIccid).subscription, SubscriptionId {49});
    EXPECT_EQ(store.rows.at(kCurrentReloadIccid).legacyPosition, SlotId {1});
    EXPECT_EQ(store.rows.at(kHistoricalReloadIccid).legacyPosition, SlotId {0});
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.LiveAccountsAndRolesSurviveStaleReload
// business: 账户与角色重载 / Live Accounts And Roles Survive Stale Reload
// preconditions: 独立视图及可控加载回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ReloadAccounts
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::InvalidateVerifiedCard → SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore（有装配时）
// assertions: EXPECT_EQ(module->FindBinding({0})->subscription, binding->subscription) | EXPECT_EQ(module->ReadAssignment().lastPrimary, assignment.lastPrimary) | EXPECT_EQ(module->ReadAssignment().defaultData, assignment.defaultData)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ReloadAccounts
// coverage_boundary: 真实产品 Provider、后台触发及启动接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, LiveAccountsAndRolesSurviveStaleReload)
{
    using namespace OHOS::Telephony;
    const auto metadata = std::make_shared<FakeAccountMetadataProviderPort>();
    const auto provider = std::make_shared<FakeAssignmentRoleProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), provider, metadata);
    f.live.input.radio->primaryEndpoint = {0};
    auto &module = f.live.module;
    auto first = ReloadRow({40}, kRaw0, 0, u"Stored A");
    auto second = ReloadRow({41}, kRaw1, 1, u"Stored B");
    uint64_t visibleThrough = 5;
    std::vector<StoredAccountRoleFragment> roles {{{40}, false, true, false, true},
        {{41}, true, false, true, false}};
    f.live.store->load = [&](const auto &request) { return ReloadImage(request, visibleThrough, {first, second}, roles); };
    for (const auto view : {AccountReadView::Current, AccountReadView::Historical}) {
        const auto loaded = module->ReloadAccounts(view);
        EXPECT_TRUE(loaded.admitted);
        EXPECT_TRUE(loaded.accounts.acceptedAttempt);
        EXPECT_EQ(loaded.roles, RoleReloadDisposition::Accepted);
        EXPECT_EQ(module->ReadAccount({40}, view)->displayName, u"Stored A");
    }
    EXPECT_FALSE(module->FindBinding({0}));
    EXPECT_FALSE(module->FindBinding({1}));
    f.live.store->rows.emplace(kRaw0, first);
    f.live.store->rows.emplace(kRaw1, second);
    f.live.store->produceStore = [](const AccountDiscoveryWritePlan &plan) {
        auto stored = Stored({plan.accountFields.legacyPosition.legacySlotId == 0 ? 40 : 41});
        stored.position = StorePosition {8, 7};
        return stored;
    };
    const auto sessionA = module->ObserveVerifiedCard({{0}, "USIM"}, 1, kRaw0);
    const auto sessionB = module->ObserveVerifiedCard({{1}, "USIM"}, 1, kRaw1);
    ASSERT_TRUE(sessionA && sessionB);
    const auto binding = module->FindBinding({0});
    ASSERT_TRUE(binding);
    metadata->respond = [](const auto &) {
        return AccountMetadataOutcome {0, true, EffectKnowledge::ConfirmedApplied, StorePosition {8, 11}};
    };
    unsigned roleReadsDuringWrite = 0;
    provider->control = [&](const auto &operation) {
        const auto during = module->ReloadAccounts(AccountReadView::Current);
        EXPECT_TRUE(during.accounts.roleMembershipEligible);
        EXPECT_EQ(during.roles, RoleReloadDisposition::Rejected);
        ++roleReadsDuringWrite;
        const uint64_t committedAt = operation.role == DefaultRole::Voice ? 12 : 13;
        return RoleProviderOutcome {0, true, RoleProviderEffect::Applied, StorePosition {8, committedAt}};
    };
    ASSERT_EQ(module->SetShowName(0, u"New A", {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetPrimarySlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetDefaultCellularDataSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
    visibleThrough = 8;
    ASSERT_EQ(module->SetDefaultVoiceSlotId(0, {7}), TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(module->SetDefaultSmsSlotId(1, {7}), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(roleReadsDuringWrite, 2u);
    const auto assignment = module->ReadAssignment();
    const auto parameters = f.live.input.parameters->values;
    ASSERT_EQ(assignment.lastPrimary, SlotId {0});
    ASSERT_EQ(assignment.defaultData, SubscriptionId {41});

    visibleThrough = 10;
    first.number = u"200";
    for (const auto view : {AccountReadView::Current, AccountReadView::Historical}) {
        const auto stale = module->ReloadAccounts(view);
        EXPECT_TRUE(stale.accounts.acceptedAttempt);
        EXPECT_NE(stale.accounts.conflictedFields, 0u);
        ASSERT_EQ(stale.accounts.rows.count({40}), 1u);
        EXPECT_EQ(stale.accounts.rows.at({40}).uncovered & ReloadName, ReloadName);
        EXPECT_EQ(stale.accounts.rows.at({40}).accepted & ReloadNumber, ReloadNumber);
        EXPECT_EQ(stale.roles, RoleReloadDisposition::InsufficientCoverage);
        EXPECT_EQ(module->ReadAccount({40}, view)->displayName, u"New A");
        EXPECT_EQ(module->ReadAccount({40}, view)->displayNumber, u"200");
    }
    EXPECT_TRUE(module->ReadStoredAccountRoles({40}, AccountReadView::Current)->voice);
    visibleThrough = 14;
    first.name = u"Later A";
    roles[0].voice = true;
    roles[0].sms = false;
    roles[1].voice = false;
    roles[1].sms = true;
    for (const auto view : {AccountReadView::Current, AccountReadView::Historical}) {
        const auto fresh = module->ReloadAccounts(view);
        EXPECT_EQ(fresh.roles, RoleReloadDisposition::Accepted);
        EXPECT_EQ(module->ReadAccount({40}, view)->displayName, u"Later A");
        EXPECT_TRUE(module->ReadStoredAccountRoles({40}, view)->voice);
        EXPECT_TRUE(module->ReadStoredAccountRoles({41}, view)->sms);
    }
    visibleThrough = 13; // Covers the setters but not the already accepted later image.
    first.name = u"New A";
    EXPECT_EQ(module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Rejected);
    EXPECT_EQ(module->ReadAccount({40})->displayName, u"Later A");
    EXPECT_EQ(module->FindBinding({0})->bindingRevision, binding->bindingRevision);
    EXPECT_EQ(module->FindBinding({0})->subscription, binding->subscription);
    EXPECT_EQ(module->ReadAssignment().lastPrimary, assignment.lastPrimary);
    EXPECT_EQ(module->ReadAssignment().defaultData, assignment.defaultData);
    EXPECT_EQ(f.live.input.parameters->values, parameters);
    EXPECT_TRUE(module->InvalidateVerifiedCard(*sessionA));
    EXPECT_TRUE(module->InvalidateVerifiedCard(*sessionB));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    const std::weak_ptr<SimModule> weak = module;
    module.reset();
    EXPECT_TRUE(weak.expired());
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.IndependentViewsValidateCompleteMembershipAndExactRoleIdentity
// business: 账户与角色重载 / Independent Views Validate Complete Membership And Exact Role Identity
// preconditions: 独立视图及可控加载回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ReloadAccounts
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore（有装配时）
// assertions: EXPECT_FALSE(f.module->ReloadAccounts(AccountReadView::Current).accounts.acceptedAttempt) | EXPECT_TRUE(f.module->ReadAccount({40})) | EXPECT_FALSE(f.module->FindBinding({0}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ReloadAccounts
// coverage_boundary: 真实产品 Provider、后台触发及启动接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, IndependentViewsValidateCompleteMembershipAndExactRoleIdentity)
{
    LiveCardDiscoveryTestFixture f;
    const auto row = ReloadRow({40}, kRaw0, 0, u"Account");
    const std::vector<StoredAccountRoleFragment> roles {{{40}, true, true, true, true}};
    f.store->load = [&](const auto &request) {
        if (request.view == AccountReadView::Current) {
            return AccountLoadResult {request, -2, false, true, {row}, roles};
        }
        return ReloadImage(request, 1, {row}, roles);
    };
    const auto current = f.module->ReloadAccounts(AccountReadView::Current);
    EXPECT_EQ(current.legacyResult, -2);
    EXPECT_TRUE(current.legacyReturn);
    EXPECT_FALSE(current.accounts.acceptedAttempt);
    EXPECT_FALSE(f.module->ReadAccount({40}));
    EXPECT_EQ(f.module->ReloadAccounts(AccountReadView::Historical).roles, RoleReloadDisposition::Accepted);
    ASSERT_TRUE(f.module->ReadAccount({40}, AccountReadView::Historical));
    f.store->load = [&](const auto &request) { return ReloadImage(request, 2, {row}, roles); };
    ASSERT_EQ(f.module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Accepted);
    f.store->load = [&](const auto &request) {
        return ReloadImage(request, 3, {row}, {{{41}, false, false, false, false}});
    };
    EXPECT_EQ(f.module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Rejected);
    EXPECT_TRUE(f.module->ReadStoredAccountRoles({40}, AccountReadView::Current)->voice);
    EXPECT_FALSE(f.module->ReadStoredAccountRoles({41}, AccountReadView::Current));
    f.store->load = [&](const auto &request) { return ReloadImage(request, 4, {row}, roles, ReloadAllFields, true, false); };
    EXPECT_EQ(f.module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::InsufficientCoverage);
    f.store->load = [&](const auto &request) {
        auto image = ReloadImage(request, 5, {row}, roles);
        image.image->sample.view = AccountReadView::Historical;
        return image;
    };
    EXPECT_FALSE(f.module->ReloadAccounts(AccountReadView::Current).accounts.acceptedAttempt);
    EXPECT_TRUE(f.module->ReadAccount({40}));
    EXPECT_FALSE(f.module->FindBinding({0}));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.AbsentMembershipRequiresCoverageAndTombstoneRejectsReappearance
// business: 账户与角色重载 / Absent Membership Requires Coverage And Tombstone Rejects Reappearance
// preconditions: 独立视图及可控加载回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ReloadAccounts
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore（有装配时）
// assertions: EXPECT_TRUE(f.module->ReadAccount({40}, AccountReadView::Historical)) | EXPECT_GT(f.module->ReadAccount({40})->fields.number, original.number) | EXPECT_FALSE(f.module->FindBinding({0}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ReloadAccounts
// coverage_boundary: 真实产品 Provider、后台触发及启动接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, AbsentMembershipRequiresCoverageAndTombstoneRejectsReappearance)
{
    LiveCardDiscoveryTestFixture f;
    const auto row = ReloadRow({40}, kRaw0, 0, u"Original");
    const std::vector<StoredAccountRoleFragment> roles {{{40}, true, true, true, true}};
    uint64_t visibleThrough = 10;
    bool present = true;
    f.store->load = [&](const auto &request) {
        return present ? ReloadImage(request, visibleThrough, {row}, roles) :
            ReloadImage(request, visibleThrough, {}, {});
    };
    ASSERT_EQ(f.module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Accepted);
    ASSERT_EQ(f.module->ReloadAccounts(AccountReadView::Historical).roles, RoleReloadDisposition::Accepted);
    present = false;
    visibleThrough = 9;
    EXPECT_EQ(f.module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Rejected);
    ASSERT_TRUE(f.module->ReadAccount({40}));
    const auto original = f.module->ReadAccount({40})->fields;
    visibleThrough = 11;
    EXPECT_EQ(f.module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Accepted);
    EXPECT_FALSE(f.module->ReadAccount({40}));
    EXPECT_FALSE(f.module->ReadStoredAccountRoles({40}, AccountReadView::Current));
    EXPECT_TRUE(f.module->ReadAccount({40}, AccountReadView::Historical));
    present = true;
    visibleThrough = 10;
    EXPECT_EQ(f.module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Rejected);
    EXPECT_FALSE(f.module->ReadAccount({40}));
    visibleThrough = 12;
    EXPECT_EQ(f.module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Accepted);
    ASSERT_TRUE(f.module->ReadAccount({40}));
    EXPECT_GT(f.module->ReadAccount({40})->fields.number, original.number);
    EXPECT_FALSE(f.module->FindBinding({0}));
    EXPECT_EQ(f.module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.LaterAttemptAndStopPreventAnInFlightReadFromPublishing
// business: 账户与角色重载 / Later Attempt And Stop Prevent An In Flight Read From Publishing
// preconditions: 独立视图及可控加载回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ReloadAccounts
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore（有装配时）
// assertions: EXPECT_FALSE(module->ReloadAccounts(AccountReadView::Historical).admitted) | EXPECT_EQ(inFlight.get().roles, RoleReloadDisposition::Revoked) | EXPECT_TRUE(module->ReadAccount({40}))
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ReloadAccounts
// coverage_boundary: 真实产品 Provider、后台触发及启动接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, LaterAttemptAndStopPreventAnInFlightReadFromPublishing)
{
    LiveCardDiscoveryTestFixture f;
    auto &module = f.module;
    std::promise<void> entered, release;
    auto ready = entered.get_future();
    auto resume = release.get_future().share();
    f.store->load = [&](const auto &request) {
        if (request.loadAttempt == 1) { entered.set_value(); resume.wait(); }
        const auto name = request.loadAttempt == 1 ? u"Old" : u"New";
        return ReloadImage(request, request.loadAttempt, {ReloadRow({40}, kRaw0, 0, name)},
            {{{40}, true, false, false, true}});
    };
    auto old = std::async(std::launch::async, [&] { return module->ReloadAccounts(AccountReadView::Current); });
    ready.wait();
    EXPECT_EQ(module->ReloadAccounts(AccountReadView::Current).roles, RoleReloadDisposition::Accepted);
    release.set_value();
    EXPECT_FALSE(old.get().accounts.acceptedAttempt);
    ASSERT_EQ(module->ReadAccount({40})->displayName, u"New");

    std::promise<void> enteredStop, releaseStop;
    auto stopReady = enteredStop.get_future();
    auto stopResume = releaseStop.get_future().share();
    f.store->load = [&](const auto &request) {
        enteredStop.set_value();
        stopResume.wait();
        return ReloadImage(request, 12, {}, {});
    };
    auto inFlight = std::async(std::launch::async, [&] { return module->ReloadAccounts(AccountReadView::Current); });
    stopReady.wait();
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::CallbacksStillInFlight);
    EXPECT_FALSE(module->ReloadAccounts(AccountReadView::Historical).admitted);
    releaseStop.set_value();
    EXPECT_EQ(inFlight.get().roles, RoleReloadDisposition::Revoked);
    EXPECT_TRUE(module->ReadAccount({40}));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.RoleReceiptCanBeReadAgainWithoutReapplying
// business: 账户与角色重载 / Role Receipt Can Be Read Again Without Reapplying
// preconditions: 独立视图及可控加载回执
// level: component_integration
// entry_type: direct_component
// production_entry: AccountRoleProtocol::AcceptReloadSet
// production_source: role_assignment/account_role_protocol.h
// call_chain: AccountRoleProtocol::AcceptReloadSet
// test_doubles: 无
// assertions: EXPECT_EQ(batch.receipt.load(), RoleReloadDisposition::Accepted) | EXPECT_EQ(revoked.receipt.load(), RoleReloadDisposition::Revoked) | EXPECT_TRUE(owner.Projection(false).at({40}).sms)
// breakpoints: role_assignment/account_role_protocol.h#AccountRoleProtocol::AcceptReloadSet
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, RoleReceiptCanBeReadAgainWithoutReapplying)
{
    AccountRoleProtocol owner;
    const RoleReloadDelivery batch {{1, 2}, 1, 0, false, StorePosition {8, 4},
        {{{40}, false, true, false, true}}};
    owner.AcceptReloadSet(batch);
    ASSERT_EQ(batch.receipt.load(), RoleReloadDisposition::Accepted);
    const auto revision = owner.Revision(false);
    owner.AcceptReloadSet(batch);
    EXPECT_EQ(batch.receipt.load(), RoleReloadDisposition::Accepted);
    EXPECT_EQ(owner.Revision(false), revision);

    const RoleReloadDelivery revoked {{1, 2}, 2, revision, false, StorePosition {8, 5}, {}};
    revoked.Revoke();
    owner.AcceptReloadSet(revoked);
    EXPECT_EQ(revoked.receipt.load(), RoleReloadDisposition::Revoked);
    EXPECT_EQ(owner.Revision(false), revision);
    EXPECT_TRUE(owner.Projection(false).at({40}).sms);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2Reload.ReadWhileMetadataWriteIsUnresolved
// business: 账户与角色重载 / Read While Metadata Write Is Unresolved
// preconditions: 独立视图及可控加载回执
// level: object_graph_integration
// entry_type: module
// production_entry: SimModule::ReloadAccounts
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::ReloadAccounts → TopologyService::ReloadAccounts → TopologyService::PrepareAccountReload → TopologyService::AcceptAccountReload ⇢ 后续输入/回执：SimModule::ReconcileAccountMetadata → SimModule::StopAcceptingAndDrain
// test_doubles: FakeDiscoveryAccountStore → AccountStore（有装配时）
// assertions: EXPECT_FALSE(module->ReconcileAccountMetadata(operation)) | EXPECT_TRUE(module->ReloadAccounts(AccountReadView::Current).accounts.acceptedAttempt) | EXPECT_EQ(metadata->Writes().size(), 1u)
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::ReloadAccounts
// coverage_boundary: 真实产品 Provider、后台触发及启动接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2Reload, ReadWhileMetadataWriteIsUnresolved)
{
    const auto metadata = std::make_shared<FakeAccountMetadataProviderPort>();
    const auto provider = std::make_shared<FakeAssignmentRoleProviderPort>();
    LivePrimaryTestFixture f(PrimaryZeroCatalog(), provider, metadata);
    ASSERT_NO_FATAL_FAILURE(f.DiscoverBoth());
    auto &module = f.live.module;
    auto first = ReloadRow({40}, kRaw0, 0, u"Stored");
    auto second = ReloadRow({41}, kRaw1, 1, u"Other");
    f.live.store->load = [&](const auto &request) {
        // The discovery port provides no comparable membership evidence in this fixture.
        return ReloadImage(request, 9, {first, second},
            {{{40}, true, false, false, false}, {{41}, false, true, false, false}});
    };
    metadata->respond = [](const auto &) {
        return AccountMetadataOutcome {0, true, EffectKnowledge::Unknown};
    };
    const auto before = module->ReadAccount({40})->displayName;
    (void)module->SetShowName(0, u"Unconfirmed", {7});
    ASSERT_EQ(metadata->Writes().size(), 1u);
    const auto operation = metadata->Writes().front().operation;
    const auto read = module->ReloadAccounts(AccountReadView::Current);
    EXPECT_TRUE(read.accounts.acceptedAttempt);
    ASSERT_EQ(read.accounts.rows.count({40}), 1u);
    EXPECT_EQ(read.accounts.rows.at({40}).unresolved & ReloadName, ReloadName);
    EXPECT_EQ(module->ReadAccount({40})->displayName, before);
    EXPECT_EQ(module->ReadAccount({40})->displayNumber, u"100");

    metadata->evidence = AccountMetadataEvidence {operation,
        {0, true, EffectKnowledge::ConfirmedApplied, StorePosition {8, 10}}};
    EXPECT_TRUE(module->ReconcileAccountMetadata(operation));
    EXPECT_FALSE(module->ReconcileAccountMetadata(operation));
    EXPECT_TRUE(module->ReloadAccounts(AccountReadView::Current).accounts.acceptedAttempt);
    EXPECT_EQ(module->ReadAccount({40})->displayName, before);
    EXPECT_EQ(metadata->Writes().size(), 1u);
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
}

// SIM_TEST_FLOW_BEGIN
// id: AF2CardComposition.MixedGraphDrainsOriginalOwnersBeforeConflictingRebuild
// business: 卡侧跨操作资源与装配生命周期 / Mixed Graph Drains Original Owners Before Conflicting Rebuild
// preconditions: 受控 Card/Radio/Store 边界的未结请求
// level: object_graph_integration
// entry_type: formal_host_entry
// production_entry: SimModule::UnlockPin
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::UnlockPin → SimModule::QueuePinEntry → PinUnlockRuntime::Unlock → PinUnlockRuntime::UnlockCard ⇢ 后续输入/回执：SimModule::ReloadAccounts → SimModule::StartPrimarySwitch → SimModule::AcceptIccidIoEvidence → SimModule::RefreshIccid
// test_doubles: FakePinIoPort → PinIoPort；FakeEfIoPort → EfIoPort；FakeDiscoveryAccountStore → AccountStore
// assertions: ASSERT_TRUE(newRecords) | EXPECT_EQ(newRecords->decimal, kRaw0) | EXPECT_EQ(current->ReadAssignment().lastPrimary, SlotId {0})
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::UnlockPin
// coverage_boundary: 真实共享硬件、Provider 与重建上层接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(AF2CardComposition, MixedGraphDrainsOriginalOwnersBeforeConflictingRebuild)
{
    using Drain = SimModule::DrainResult;
    const auto store = std::make_shared<FakeDiscoveryAccountStore>();
    const auto ef = std::make_shared<FakeEfIoPort>();
    const auto pin = std::make_shared<FakePinIoPort>(ResourceKey {"pin-domain"});
    const auto pinHost = std::make_shared<RecordingLegacyPinHostPort>();
    const auto number = std::make_shared<FakeMsisdnPlatformPort>("number-domain");
    const auto numberHost = std::make_shared<FakeLegacyNumberHostPort>();
    DedicatedPrimaryTestFixture original(true, ef, [&](CoreSimModulePorts &ports) {
        ports.accountStore = store;
        ports.pinIo = pin;
        ports.pinHost = pinHost;
        ports.msisdn = number;
        ports.numberHost = numberHost;
        ports.initialEvidence = [](const ResourceKey &, RuntimeEpoch epoch) {
            return InitialRecoveryEvidence {epoch, true, true};
        };
    });
    auto &module = original.module;
    const auto primary = module->FindBinding({1});
    const auto efSession = module->ObserveCardApplication({{0}, "USIM"}, 1);
    const auto pinSession = module->ObserveCardApplication({{2}, "USIM"}, 1);
    ASSERT_TRUE(primary && efSession && pinSession);
    ASSERT_TRUE(module->ObservePinLocked(*pinSession));

    store->stored = {-1, {}, false, true, EffectKnowledge::Unknown};
    ASSERT_TRUE(module->ObserveVerifiedCard({{3}, "USIM"}, 1, "89000000000000000043"));
    ASSERT_TRUE(store->lastPlan);
    const auto originalWrite = *store->lastPlan;
    ASSERT_TRUE(module->ReadDiscoveryReceipt(originalWrite.call));
    store->load = [&](const auto &request) {
        return ReloadImage(request, 1, {ReloadRow({40}, kRaw0, 0, u"History"),
            ReloadRow({41}, kRaw1, 1, u"Target")}, {});
    };
    EXPECT_TRUE(module->ReloadAccounts(AccountReadView::Historical).accounts.acceptedAttempt);
    EXPECT_TRUE(module->ReadAccount({40}, AccountReadView::Historical));

    std::optional<uint64_t> primaryFrame;
    original.input.radio->beforeSubmitReturn = [&] {
        const auto observed = module->ReadCloseReceipt();
        ASSERT_TRUE(observed.primaryFrame);
        if (primaryFrame) { EXPECT_EQ(observed.primaryFrame, primaryFrame); }
        primaryFrame = observed.primaryFrame;
    };
    ASSERT_TRUE(module->StartPrimarySwitch(Command(*primary)));
    ASSERT_TRUE(primaryFrame);
    EXPECT_FALSE(module->ReadCloseReceipt().primaryFrame);
    ASSERT_EQ(original.input.radio->history.size(), 2u);
    ASSERT_EQ(module->UnlockPin(2, u"1234", {7}, {29}), 0);
    ASSERT_EQ(module->ReadCloseReceipt().moduleFrames.size(), 1u);
    pinHost->RunNext();
    EXPECT_TRUE(module->ReadCloseReceipt().moduleFrames.empty());
    ASSERT_EQ(pin->commands.size(), 1u);
    ASSERT_EQ(module->SetShowNumber(1, u"111", {7}, {30}), 0);
    numberHost->RunNext();
    ASSERT_EQ(number->commands.size(), 1u);
    ASSERT_TRUE(module->LoadIccid(*efSession));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(ef->Reply(0, kIccidMetadata)));
    ASSERT_EQ(ef->commands.size(), 2u);
    const auto oldEf = ef->Reply(1, kFirstRawIccid);
    const auto oldPin = pin->Reply(0, PinReplyStatus::Unlocked, 3);
    const auto oldNumber = number->Applied(0);
    const auto inFlight = module->ReadCloseReceipt();
    EXPECT_EQ(inFlight.epoch, module->Epoch());
    EXPECT_FALSE(inFlight.sealed);
    ASSERT_EQ(inFlight.radio.device.size(), 1u);
    ASSERT_EQ(inFlight.assignment.primary.size(), 1u);
    const auto &check = original.input.radio->history.front().first;
    EXPECT_EQ(inFlight.radio.device.front().lease.holder, check.step);
    EXPECT_EQ(inFlight.radio.device.front().members, check.roundMembers);
    EXPECT_EQ(inFlight.radio.device.front().transmissions.size(), 2u);
    EXPECT_EQ(inFlight.assignment.primary.front().originalCheck, check.step);
    EXPECT_TRUE(inFlight.assignment.primary.front().protocolDeadline);
    ASSERT_EQ(inFlight.card.size(), 3u);
    for (const auto &ticket : {oldEf.ticket, oldPin.ticket, oldNumber.ticket}) {
        EXPECT_TRUE(std::any_of(inFlight.card.begin(), inFlight.card.end(), [&](const auto &entry) {
            return entry.original == ticket && entry.resources.size() == 1 && !entry.businessResultOffered;
        }));
    }
    ASSERT_TRUE(module->RefreshIccid(*efSession));
    ASSERT_TRUE(module->ObserveCardApplication({{2}, "USIM"}, 2));
    ASSERT_TRUE(module->ObserveCardApplication({{3}, "USIM"}, 2));

    ModuleTestPorts successor;
    successor.radio->requiresDevice = false;
    successor.radio->primaryEndpoint = {1};
    successor.radio->routing = original.input.radio->routing;
    successor.radio->routing->targetMember = 100;
    successor.radio->routing->members[0].capability->modemId = 1;
    successor.radio->routing->members[1].capability->modemId = 0;
    auto nextEf = std::make_shared<FakeEfIoPort>();
    const auto createSuccessor = [&] {
        auto ports = successor.Ports();
        ports.primaryHost = std::make_shared<RecordingLegacyPrimaryHostPort>();
        ports.primaryWait = std::make_shared<FakeLegacyPrimaryWaitPort>();
        ports.efIo = nextEf;
        ports.initialEvidence = [&](const ResourceKey &, RuntimeEpoch epoch) {
            const bool ended = module->StopAcceptingAndDrain() == Drain::Drained;
            return InitialRecoveryEvidence {epoch, ended, ended};
        };
        return CreateCoreSimModule(std::move(ports), original.input.catalog, successor.accounts);
    };
    original.input.dispatch->defer = true;
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    EXPECT_TRUE(std::holds_alternative<SimModuleInitFailure>(createSuccessor()));
    ASSERT_TRUE(module->AcceptRadioDeviceResult(original.ReplyAt(0)));
    ASSERT_TRUE(module->AcceptRadioDeviceResult(original.ReplyAt(1)));
    original.input.dispatch->RunOwnerTasks();
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::DeviceEffectsUnresolved);
    EXPECT_FALSE(module->LoadIccid(*efSession));
    EXPECT_FALSE(module->ReloadAccounts(AccountReadView::Historical).admitted);
    EXPECT_FALSE(module->ObserveCardApplication({{2}, "USIM"}, 3));

    ASSERT_TRUE(module->AcceptIccidIoEvidence(oldEf));
    EXPECT_FALSE(module->AcceptIccidIoEvidence(oldEf));
    ASSERT_TRUE(module->AcceptPinIoEvidence(oldPin));
    ASSERT_EQ(pinHost->results.size(), 1u);
    EXPECT_NE(pinHost->results[0].status, 0);
    ASSERT_TRUE(module->AcceptMsisdnEvidence(oldNumber));
    ASSERT_EQ(numberHost->writes.size(), 1u);
    EXPECT_EQ(numberHost->writes[0].first, 30u);
    EXPECT_EQ(numberHost->writes[0].second, OHOS::Telephony::TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::DeviceEffectsUnresolved);
    ASSERT_TRUE(module->AcceptRadioC1RoundRecovery(original.VerifyAbortedRound()));
    const auto ownerPending = module->ReadCloseReceipt();
    EXPECT_TRUE(ownerPending.sealed);
    EXPECT_TRUE(ownerPending.radio.device.empty());
    ASSERT_EQ(ownerPending.radio.owner.size(), 1u);
    EXPECT_EQ(ownerPending.radio.owner.front().original, check.step);
    EXPECT_EQ(ownerPending.radio.owner.front().protocolSession, check.protocolSession);
    EXPECT_FALSE(ownerPending.radio.owner.front().member);
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::CallbacksStillInFlight);
    original.input.dispatch->RunOwnerTasks();
    EXPECT_EQ(module->StopAcceptingAndDrain(), Drain::BusinessEffectsUnresolved);
    const auto storePending = module->ReadCloseReceipt();
    ASSERT_EQ(storePending.discoveries.size(), 1u);
    EXPECT_EQ(storePending.discoveries.front().call, originalWrite.call);
    EXPECT_TRUE(storePending.radio.owner.empty());
    EXPECT_TRUE(storePending.card.empty());
    ASSERT_EQ(storePending.assignment.discoveryRoles.size(), 1u);
    EXPECT_EQ(storePending.assignment.discoveryRoles.front().discoveryCall, originalWrite.call);
    EXPECT_TRUE(std::holds_alternative<SimModuleInitFailure>(createSuccessor()));

    store->ProveApplied(originalWrite, {43});
    ASSERT_TRUE(module->ReconcileDiscovery(originalWrite.call));
    EXPECT_FALSE(module->FindBinding({3}));
    ASSERT_EQ(module->StopAcceptingAndDrain(), Drain::Drained);
    const auto drained = module->ReadCloseReceipt();
    EXPECT_TRUE(drained.drained);
    EXPECT_EQ(drained.epoch, inFlight.epoch);
    EXPECT_TRUE(drained.discoveries.empty());
    EXPECT_TRUE(drained.assignment.discoveryRoles.empty());
    EXPECT_EQ(original.input.completion->results.size(), 1u);

    auto created = createSuccessor();
    ASSERT_TRUE(std::holds_alternative<CoreSimModuleHandle>(created));
    auto current = std::get<CoreSimModuleHandle>(std::move(created));
    ASSERT_NE(current->Epoch(), module->Epoch());
    const auto nextBinding = current->FindBinding({0});
    const auto nextSession = current->ObserveCardApplication({{0}, "USIM"}, 1);
    ASSERT_TRUE(nextBinding && nextSession);
    ASSERT_TRUE(current->StartPrimarySwitch(Command(*nextBinding)));
    ASSERT_EQ(successor.radio->history.size(), 2u);
    ASSERT_TRUE(current->LoadIccid(*nextSession));
    ASSERT_TRUE(current->AcceptIccidIoEvidence(nextEf->Reply(0, kIccidMetadata)));
    const auto assignmentBeforeOldEvidence = current->ReadAssignment();
    EXPECT_FALSE(current->AcceptRadioDeviceResult(original.ReplyAt(1)));
    EXPECT_FALSE(current->AcceptRadioC1RoundRecovery(original.VerifyAbortedRound()));
    EXPECT_FALSE(current->AcceptIccidIoEvidence(oldEf));
    EXPECT_FALSE(current->ReadIccidRecords(*nextSession));
    EXPECT_EQ(current->ReadPrimaryResourceState(), ResourceState::InFlight);
    EXPECT_EQ(current->ReadAssignment().lastPrimary, assignmentBeforeOldEvidence.lastPrimary);
    EXPECT_EQ(current->ReadAssignment().lastData, assignmentBeforeOldEvidence.lastData);
    ASSERT_TRUE(current->AcceptIccidIoEvidence(nextEf->Reply(1, "980000000000000000F0")));
    const auto newRecords = current->ReadIccidRecords(*nextSession);
    ASSERT_TRUE(newRecords);
    EXPECT_EQ(newRecords->decimal, kRaw0);
    for (size_t index = 0; index < 6; ++index) {
        ASSERT_LT(index, successor.radio->history.size());
        const auto [request, token] = successor.radio->history[index];
        ASSERT_TRUE(current->AcceptRadioDeviceResult({token,
            {request.step, request.target, request.expectedBinding, request.protocolSession, request.phase,
                request.phase == 2, EffectKnowledge::ConfirmedApplied, 0}, true, true, false,
            static_cast<int32_t>(token)}));
    }
    EXPECT_EQ(current->ReadAssignment().lastPrimary, SlotId {0});
    EXPECT_EQ(current->StopAcceptingAndDrain(), Drain::Drained);
}
} // namespace OHOS::Telephony::MultiSim::Test
