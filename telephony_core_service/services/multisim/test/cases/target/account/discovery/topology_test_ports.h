// SPDX-License-Identifier: Apache-2.0
#ifndef OHOS_TELEPHONY_MULTISIM_TEST_TOPOLOGY_TEST_PORTS_H
#define OHOS_TELEPHONY_MULTISIM_TEST_TOPOLOGY_TEST_PORTS_H

#include <gtest/gtest.h>

#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "account/topology_service.h"
#include "role_assignment/assignment_service.h"
#include "role_assignment/assignment_store_adapter.h"

namespace OHOS::Telephony::MultiSim::Test {
inline constexpr auto kRaw0 = "8900000000000000000";
inline constexpr auto kRaw1 = "8900000000000000001";
inline constexpr auto kEncoded1 = "AB2FA72FFEABDAB4E56CB9230C9A119AB236ECE269144D4E335A36E2D26558F2";
inline constexpr auto kPrimary = "persist.telephony.MainSlotId";
inline constexpr auto kIccid = "persist.telephony.MainCard.Iccid";
inline constexpr auto kData = "persist.telephony.MainCellularDataSlotId";
inline constexpr auto kPreference = "persist.telephony.userPreferPrimarySlot";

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
    void PublishPrimaryPhase(PrimaryPhaseNotification phase, bool) override
    {
        if (phase == PrimaryPhaseNotification::FINISHED && onPrimaryPhaseDone) { onPrimaryPhaseDone(); }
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

inline AccountRecord Account(SubscriptionId subscription, const std::string &iccid, bool active = true)
{
    AccountProjection current;
    current.active = active;
    current.legacyPosition = SlotId {subscription.legacySimId};
    AccountProjection historical = current;
    return {subscription, iccid, 1, current, historical};
}
inline CardDiscoveryObservation Discovery(int slot, uint64_t generation, const std::string &iccid)
{ return {{RuntimeEpoch {5, 9}, CardApplicationTarget {SlotId {slot}, "USIM"}, generation},
          generation + 10, iccid}; }
inline AccountDiscoveryStoreResult Stored(SubscriptionId subscription)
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

inline SwitchPrimaryCommand Command(const BindingRef &binding, bool withBinding = true)
{
    return {SlotTarget {binding.slot}, true,
        {SynchronousCompletionRoute {SynchronousWaitRef {31}}, false}, std::nullopt,
        withBinding ? std::optional<BindingRef>{binding} : std::nullopt};
}
} // namespace OHOS::Telephony::MultiSim::Test
#endif
