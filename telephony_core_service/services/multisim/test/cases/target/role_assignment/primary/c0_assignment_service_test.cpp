#include "../../../shared/cellular_selection_scenario.h"
#include <gtest/gtest.h>

#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "role_assignment/assignment_service.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr auto kRawIccid = "8900000000000000001";
constexpr auto kEncodedIccid = "AB2FA72FFEABDAB4E56CB9230C9A119AB236ECE269144D4E335A36E2D26558F2";
// Component-only sentinels used to prove exact Store error propagation; not Legacy compatibility codes.
constexpr auto kUserWriteFailure = 41;
constexpr auto kPrimaryWriteFailure = 42;
constexpr auto kDataWriteFailure = 43;

struct AssignmentTestTimeline {
    std::vector<std::string> events;
};

class RecordingAssignmentStore final : public AssignmentStore {
public:
    explicit RecordingAssignmentStore(AssignmentTestTimeline &timeline) : timeline_(timeline) {}
    int userResult {0};
    int primaryResult {0};
    int dataResult {0};
    bool userFinished {true};
    bool primaryFinished {true};
    bool dataFinished {true};
    bool userPreference {false};
    int primarySlot {0};
    int dataSlot {0};
    std::string primaryIccid {"previous"};
    std::string receivedRawIccid;
    unsigned userWrites {0};
    unsigned primaryWrites {0};
    unsigned dataWrites {0};
    unsigned roleWrites {0};
    std::function<void()> onFirstUserWrite;
    AssignmentParameterResult WriteUserPrimaryPreference(bool userSet) override
    {
        ++userWrites;
        timeline_.events.emplace_back("write:user");
        if (userResult == 0) { userPreference = userSet; }
        if (onFirstUserWrite && userWrites == 1) { auto action = std::move(onFirstUserWrite); action(); }
        return {userResult, userFinished};
    }
    AssignmentParameterResult WritePrimaryParameters(SlotId slot, const std::string &rawIccid) override
    {
        ++primaryWrites;
        receivedRawIccid = rawIccid;
        timeline_.events.emplace_back("write:primary");
        if (primaryResult == 0) {
            primarySlot = slot.legacySlotId;
            // Persistence adapter boundary: SHA-256/raw encoding belongs here, not AssignmentService.
            primaryIccid = rawIccid == kRawIccid ? kEncodedIccid : "";
        }
        return {primaryResult, primaryFinished};
    }
    AssignmentParameterResult WriteDefaultData(SlotId slot) override
    {
        ++dataWrites;
        timeline_.events.emplace_back("write:data");
        if (dataResult == 0) { dataSlot = slot.legacySlotId; }
        return {dataResult, dataFinished};
    }
    RoleStoreResult WriteDefaultRole(const SetRoleCommand &) override
    { ++roleWrites; return {-1, false, true}; }
    PrimaryParameterSnapshot ReadPrimaryParameters() override
    { return {std::to_string(primarySlot), primaryIccid}; }
    AssignmentParameterResult RestorePrimaryIfLegacyValid(const PrimaryParameterSnapshot &) override
    { return {-1, true}; }
private:
    AssignmentTestTimeline &timeline_;
};

class RecordingAssignmentOutputPort final : public AssignmentOutputPort {
public:
    explicit RecordingAssignmentOutputPort(AssignmentTestTimeline &timeline) : timeline_(timeline) {}
    std::vector<std::string> notifications;
    void PublishPrimaryPhase(PrimaryPhaseNotification, bool) override { notifications.emplace_back("phase"); }
    void PublishMainCardChanged(SlotId slot) override
    {
        timeline_.events.emplace_back("notify:primary");
        notifications.emplace_back("primary:" + std::to_string(slot.legacySlotId));
    }
    void ReportDefaultDataSelection(SlotId) override {}
    void PublishDefaultDataChanged(SlotId slot, SubscriptionId subscription) override
    {
        timeline_.events.emplace_back("notify:data");
        notifications.emplace_back("data:" + std::to_string(slot.legacySlotId) + ":" +
            std::to_string(subscription.legacySimId));
    }
private:
    AssignmentTestTimeline &timeline_;
};

class StubPrimaryTopologyPort final : public PrimaryTopologyPort {
public:
    bool present {true};
    bool active {true};
    BindingRef binding {{1}, {1}, 4};
    std::string rawIccid {kRawIccid};
    std::optional<PrimaryTargetFacts> ReadPrimaryTarget(SlotId slot) const override
    {
        if (!present || !(slot == SlotId {1})) { return std::nullopt; }
        return PrimaryTargetFacts {binding, rawIccid, active};
    }
    std::optional<RequestId> BeginRouteMapping(const StepRef &, SlotTarget) override
    { ADD_FAILURE() << "C0 must not route-map"; return {}; }
};

class RecordingRadioExecutionPort final : public RadioExecutionPort {
public:
    bool known {true};
    bool stale {false};
    int modem {0};
    unsigned reads {0};
    unsigned switches {0};
    unsigned retries {0};
    PrimaryRadioObservation ReadPrimaryRadioObservation(SlotId slot) const override
    {
        ++const_cast<RecordingRadioExecutionPort *>(this)->reads;
        return {slot, known ? std::optional<int32_t>{modem} : std::nullopt, false, false,
            stale ? 0u : 9u};
    }
    RadioSubmitDisposition SwitchPrimaryRadio(const RadioSwitchRequest &, const RadioSendQualification &) override
    { ++switches; return RadioSubmitDisposition::HandoffAccepted; }
    void EndLegacySenseSwitch(const StepRef &, const RadioDomainId &) override { ++switches; }
};

class RecordingLegacyIntCompletionPort final : public LegacyIntCompletionPort {
public:
    explicit RecordingLegacyIntCompletionPort(AssignmentTestTimeline &timeline) : timeline_(timeline) {}
    std::vector<int32_t> results;
    void CompleteLegacyInt(const CompletionPlan &, int32_t legacyResult) override
    {
        timeline_.events.emplace_back("complete");
        results.push_back(legacyResult);
    }
private:
    AssignmentTestTimeline &timeline_;
};

const SlotCatalog &Catalog()
{
    static const SlotCatalog catalog({
        {SlotId {0}, EndpointKind::Physical, 1, RadioDomainId {"modem-1"}, VisibilityClass::Ordinary, false},
        {SlotId {1}, EndpointKind::Physical, 0, RadioDomainId {"modem-0"}, VisibilityClass::Ordinary, false}},
        {2, 2, 2, 2, 2});
    return catalog;
}

SwitchPrimaryCommand C0Command(BindingRef binding = {{1}, {1}, 4})
{
    return {SlotTarget {SlotId {1}}, true,
        {SynchronousCompletionRoute {SynchronousWaitRef {17}}, false}, std::nullopt, binding};
}

std::string JsonInt(int value) { return std::to_string(value); }
std::string Observation(const RecordingAssignmentStore &store, const RecordingAssignmentOutputPort &output,
    const RecordingRadioExecutionPort &radio, const RecordingLegacyIntCompletionPort &completion, const AssignmentView &view)
{
    const int primaryRole = view.lastPrimary ? view.lastPrimary->legacySlotId : store.primarySlot;
    const int dataRole = view.lastData ? view.lastData->legacySlotId : store.dataSlot;
    std::string notifications = "[";
    for (size_t i = 0; i < output.notifications.size(); ++i) {
        const auto &notification = output.notifications[i];
        notifications += (i ? "," : "") + std::string(notification.compare(0, 7, "primary") == 0 ?
            "\"primary\"" : notification.compare(0, 4, "data") == 0 ? "\"data\"" : "\"phase\"");
    }
    notifications += "]";
    return std::string("{\"api_result\":") + JsonInt(completion.results.empty() ? -99 : completion.results.back()) +
        ",\"primary_role\":" + JsonInt(primaryRole) + ",\"default_data_role\":" + JsonInt(dataRole) +
        ",\"parameters\":{\"user_preference\":" + (store.userPreference ? "true" : "false") +
        ",\"primary_slot\":" + JsonInt(store.primarySlot) + ",\"primary_iccid\":\"" + store.primaryIccid +
        "\",\"default_data_slot\":" + JsonInt(store.dataSlot) + "},\"notifications\":" + notifications +
        ",\"device_switch_commands\":" + JsonInt(radio.switches) +
        ",\"retry_count\":" + JsonInt(radio.retries) + ",\"switching\":" +
        (view.primarySwitchInProgress ? "true" : "false") + "}";
}

struct PrimaryAssignmentTestFixture {
    AssignmentTestTimeline timeline;
    RecordingAssignmentStore store {timeline};
    RecordingAssignmentOutputPort output {timeline};
    StubPrimaryTopologyPort topology;
    RecordingRadioExecutionPort radio;
    RecordingLegacyIntCompletionPort completion {timeline};
    AssignmentService service {Catalog(), store, radio, output, topology, completion, RuntimeEpoch {8, 3}};
};
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0AssignmentServiceAlreadyPrimary
// business: Primary C0 操作 / C0 Assignment Service Already Primary
// preconditions: 显式槽、绑定和完成路由
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(request.owner, RequestOwner::Assignment) | EXPECT_EQ(f.completion.results.size(), 1u) | EXPECT_FALSE(f.service.ReadLegacyAssignment().primarySwitchInProgress)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Topology 和持久化/Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0AssignmentServiceAlreadyPrimary)
{
    PrimaryAssignmentTestFixture f;
    SimGuard::ExerciseC0Selection(
        [&](int target) {
            auto command = C0Command();
            command.target.slot = SlotId {target};
            const auto request = f.service.StartPrimarySwitch(command);
            EXPECT_EQ(request.epoch, RuntimeEpoch ({8, 3}));
            EXPECT_EQ(request.owner, RequestOwner::Assignment);
            EXPECT_EQ(f.completion.results.size(), 1u);
            return f.completion.results.empty() ? -1 : f.completion.results.front();
        },
        [&](int target, const char *identity) {
            const auto view = f.service.ReadLegacyAssignment();
            ASSERT_TRUE(view.lastPrimary.has_value());
            ASSERT_TRUE(view.lastData.has_value());
            EXPECT_EQ(view.lastPrimary->legacySlotId, target);
            EXPECT_EQ(view.lastData->legacySlotId, target);
            EXPECT_EQ(f.store.primaryIccid, identity);
        },
        [&] { EXPECT_FALSE(f.service.ReadLegacyAssignment().primarySwitchInProgress); },
        [&](int target) {
            EXPECT_EQ(f.output.notifications, (std::vector<std::string> {
                "primary:" + std::to_string(target), "data:" + std::to_string(target) + ":1"}));
        });
    const auto view = f.service.ReadLegacyAssignment();
    EXPECT_EQ(f.store.receivedRawIccid, kRawIccid);
    EXPECT_EQ(f.timeline.events, (std::vector<std::string> {
        "write:user", "write:primary", "notify:primary", "write:data", "notify:data", "complete"}));
    EXPECT_EQ(f.radio.reads, 1u);
    EXPECT_EQ(f.radio.switches, 0u);
    RecordProperty("scenario_id", "SIM028-LEGACY-C0-DUAL-PRIMARY0");
    RecordProperty("primary_observation", Observation(f.store, f.output, f.radio, f.completion, view));
    RecordProperty("target_business_path", "AssignmentService/PlanPrimarySwitch/AssignmentAggregate");
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0RejectsMissingInactiveOrChangedTopologyFacts
// business: Primary C0 操作 / C0 Rejects Missing Inactive Or Changed Topology Facts
// preconditions: 显式槽、绑定和完成路由
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(omitted.store.userWrites, 0u) | ASSERT_EQ(omitted.completion.results.size(), 1u) | EXPECT_NE(omitted.completion.results[0], 0)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Topology 和持久化/Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0RejectsMissingInactiveOrChangedTopologyFacts)
{
    PrimaryAssignmentTestFixture missing;
    missing.topology.present = false;
    missing.service.StartPrimarySwitch(C0Command());
    EXPECT_EQ(missing.store.userWrites, 0u);
    ASSERT_EQ(missing.completion.results.size(), 1u);
    EXPECT_NE(missing.completion.results[0], 0);

    PrimaryAssignmentTestFixture inactive;
    inactive.topology.active = false;
    inactive.service.StartPrimarySwitch(C0Command());
    EXPECT_EQ(inactive.store.userWrites, 0u);
    ASSERT_EQ(inactive.completion.results.size(), 1u);
    EXPECT_NE(inactive.completion.results[0], 0);

    PrimaryAssignmentTestFixture changed;
    changed.topology.binding.bindingRevision = 3; // Identity revision no longer matches the C0 request.
    changed.service.StartPrimarySwitch(C0Command({{1}, {1}, 4}));
    EXPECT_EQ(changed.store.userWrites, 0u);
    EXPECT_TRUE(changed.output.notifications.empty());
    ASSERT_EQ(changed.completion.results.size(), 1u);
    EXPECT_NE(changed.completion.results[0], 0);
    EXPECT_EQ(changed.radio.switches, 0u);

    PrimaryAssignmentTestFixture omitted;
    auto command = C0Command();
    command.expectedBinding.reset();
    omitted.service.StartPrimarySwitch(command);
    EXPECT_EQ(omitted.store.userWrites, 0u);
    ASSERT_EQ(omitted.completion.results.size(), 1u);
    EXPECT_NE(omitted.completion.results[0], 0);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0RejectsUnknownStaleOrDifferentRadioObservation
// business: Primary C0 操作 / C0 Rejects Unknown Stale Or Different Radio Observation
// preconditions: 显式槽、绑定和完成路由
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(f.output.notifications.empty()) | ASSERT_EQ(f.completion.results.size(), 1u) | EXPECT_NE(f.completion.results[0], 0)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Topology 和持久化/Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0RejectsUnknownStaleOrDifferentRadioObservation)
{
    for (int mode = 0; mode < 2; ++mode) {
        PrimaryAssignmentTestFixture f;
        f.radio.known = mode != 0;
        f.radio.stale = mode == 1;
        f.radio.modem = 0;
        f.service.StartPrimarySwitch(C0Command());
        EXPECT_EQ(f.store.userWrites, 0u);
        EXPECT_TRUE(f.output.notifications.empty());
        EXPECT_EQ(f.radio.switches, 0u);
        ASSERT_EQ(f.completion.results.size(), 1u);
        EXPECT_NE(f.completion.results[0], 0);
    }
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0PreservesPartialEffectsWhenStoreWriteFails
// business: Primary C0 操作 / C0 Preserves Partial Effects When Store Write Fails
// preconditions: 显式槽、绑定和完成路由
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(primary.service.ReadLegacyAssignment().lastData.has_value()) | EXPECT_EQ(data.completion.results, (std::vector<int32_t> {0})) | EXPECT_EQ(data.output.notifications, (std::vector<std::string> {"primary:1", "data:1:1"}))
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Topology 和持久化/Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0PreservesPartialEffectsWhenStoreWriteFails)
{
    PrimaryAssignmentTestFixture preference;
    preference.store.userResult = kUserWriteFailure;
    preference.service.StartPrimarySwitch(C0Command());
    EXPECT_EQ(preference.completion.results, (std::vector<int32_t> {0}));
    EXPECT_FALSE(preference.store.userPreference);
    EXPECT_EQ(preference.store.primaryWrites, 1u);
    EXPECT_TRUE(preference.service.ReadLegacyAssignment().lastPrimary.has_value());
    EXPECT_TRUE(preference.service.ReadLegacyAssignment().lastData.has_value());

    PrimaryAssignmentTestFixture primary;
    primary.store.primaryResult = kPrimaryWriteFailure;
    primary.service.StartPrimarySwitch(C0Command());
    EXPECT_EQ(primary.completion.results, (std::vector<int32_t> {0}));
    EXPECT_TRUE(primary.store.userPreference);
    EXPECT_EQ(primary.store.primarySlot, 0); // completed system-parameter failure is ignored by Legacy C0
    EXPECT_EQ(primary.output.notifications, (std::vector<std::string> {"primary:1", "data:1:1"}));
    EXPECT_EQ(primary.store.dataWrites, 1u);
    EXPECT_TRUE(primary.service.ReadLegacyAssignment().lastPrimary.has_value());
    EXPECT_TRUE(primary.service.ReadLegacyAssignment().lastData.has_value());

    PrimaryAssignmentTestFixture data;
    data.store.dataResult = kDataWriteFailure;
    data.service.StartPrimarySwitch(C0Command());
    EXPECT_EQ(data.completion.results, (std::vector<int32_t> {0}));
    EXPECT_EQ(data.store.primarySlot, 1);
    EXPECT_EQ(data.store.primaryIccid, kEncodedIccid);
    EXPECT_EQ(data.output.notifications, (std::vector<std::string> {"primary:1", "data:1:1"}));
    EXPECT_EQ(data.store.dataSlot, 0); // Legacy in-memory role still advances after void parameter write.
    const auto view = data.service.ReadLegacyAssignment();
    ASSERT_TRUE(view.lastPrimary.has_value());
    EXPECT_TRUE(view.lastData.has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0RejectsConflictingRequestAndCanRestartAfterFailure
// business: Primary C0 操作 / C0 Rejects Conflicting Request And Can Restart After Failure
// preconditions: 显式槽、绑定和完成路由
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_EQ(retry.completion.results.size(), 2u) | EXPECT_NE(retry.completion.results[0], 0) | EXPECT_EQ(retry.completion.results[1], 0)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Topology 和持久化/Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0RejectsConflictingRequestAndCanRestartAfterFailure)
{
    PrimaryAssignmentTestFixture f;
    std::vector<int32_t> nestedResults;
    f.store.onFirstUserWrite = [&f, &nestedResults] {
        f.service.StartPrimarySwitch(C0Command());
        nestedResults = f.completion.results;
    };
    const RequestId first = f.service.StartPrimarySwitch(C0Command());
    ASSERT_EQ(f.completion.results.size(), 2u);
    EXPECT_NE(f.completion.results[0], 0); // Same-domain conflict cannot inherit outer success.
    EXPECT_EQ(f.completion.results[1], 0);
    EXPECT_EQ(first.value, 1u);
    EXPECT_EQ(f.store.primaryWrites, 1u);
    EXPECT_EQ(f.output.notifications, (std::vector<std::string> {"primary:1", "data:1:1"}));

    PrimaryAssignmentTestFixture retry;
    retry.radio.known = false;
    retry.service.StartPrimarySwitch(C0Command());
    retry.radio.known = true;
    const RequestId second = retry.service.StartPrimarySwitch(C0Command());
    EXPECT_GT(second.value, 1u);
    ASSERT_EQ(retry.completion.results.size(), 2u);
    EXPECT_NE(retry.completion.results[0], 0);
    EXPECT_EQ(retry.completion.results[1], 0);
    EXPECT_EQ(retry.store.primarySlot, 1);
    EXPECT_EQ(retry.store.dataSlot, 1);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0DifferentDomainsRejectNestedSharedRoleWrite
// business: Primary C0 操作 / C0 Different Domains Reject Nested Shared Role Write
// preconditions: 显式槽、绑定和完成路由
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(completion.results, (std::vector<int32_t> {-1, 0})) | EXPECT_EQ(store.roleWrites, 2u) | EXPECT_EQ(output.notifications, (std::vector<std::string> {"primary:0", "data:0:1"}))
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Topology 和持久化/Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0DifferentDomainsRejectNestedSharedRoleWrite)
{
    class StubDualSlotPrimaryTopologyPort final : public PrimaryTopologyPort {
    public:
        std::optional<PrimaryTargetFacts> ReadPrimaryTarget(SlotId slot) const override
        {
            if (slot.legacySlotId > 1) { return std::nullopt; }
            return PrimaryTargetFacts {BindingRef {{slot.legacySlotId + 1}, slot, 4}, kRawIccid, true};
        }
        std::optional<RequestId> BeginRouteMapping(const StepRef &, SlotTarget) override
        { return std::nullopt; }
    };
    AssignmentTestTimeline timeline;
    RecordingAssignmentStore store {timeline};
    RecordingAssignmentOutputPort output {timeline};
    RecordingRadioExecutionPort radio;
    RecordingLegacyIntCompletionPort completion {timeline};
    StubDualSlotPrimaryTopologyPort topology;
    const SlotCatalog catalog({
        {SlotId {0}, EndpointKind::Physical, 0, RadioDomainId {"c0-0"}, VisibilityClass::Ordinary, false},
        {SlotId {1}, EndpointKind::Physical, 0, RadioDomainId {"c0-1"}, VisibilityClass::Ordinary, false}},
        {2, 2, 2, 2, 2});
    AssignmentService service(catalog, store, radio, output, topology, completion, RuntimeEpoch {8, 3});
    int nestedData {-99}; int nestedVoice {-99}; int nestedSms {-99};
    store.onFirstUserWrite = [&] {
        service.StartPrimarySwitch(C0Command(BindingRef {{2}, {1}, 4}));
        nestedData = service.SetDefaultRole({DefaultRole::Data, SubscriptionId {2}, SlotId {1}});
        nestedVoice = service.SetDefaultRole({DefaultRole::Voice, SubscriptionId {2}, SlotId {1}});
        nestedSms = service.SetDefaultRole({DefaultRole::Sms, SubscriptionId {2}, SlotId {1}});
    };
    service.StartPrimarySwitch({SlotTarget {SlotId {0}}, true,
        {SynchronousCompletionRoute {SynchronousWaitRef {16}}, false}, std::nullopt,
        BindingRef {{1}, {0}, 4}});
    EXPECT_EQ(completion.results, (std::vector<int32_t> {-1, 0}));
    EXPECT_EQ(nestedData, -1);
    EXPECT_EQ(nestedVoice, -1);
    EXPECT_EQ(nestedSms, -1);
    EXPECT_EQ(store.roleWrites, 2u);
    EXPECT_EQ(store.primarySlot, 0);
    EXPECT_EQ(store.dataSlot, 0);
    EXPECT_EQ(radio.switches, 0u);
    EXPECT_EQ(output.notifications, (std::vector<std::string> {"primary:0", "data:0:1"}));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0KeepsUnfinishedWritesUncommittedAndQualified
// business: Primary C0 操作 / C0 Keeps Unfinished Writes Uncommitted And Qualified
// preconditions: 显式槽、绑定和完成路由
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: RecordingAssignmentStore → AssignmentStore；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value()) | EXPECT_FALSE(data.service.ReadLegacyAssignment().lastData.has_value()) | EXPECT_TRUE(data.service.ReadLegacyAssignment().primarySwitchInProgress)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实 Topology 和持久化/Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0KeepsUnfinishedWritesUncommittedAndQualified)
{
    PrimaryAssignmentTestFixture preference;
    preference.store.userFinished = false;
    preference.service.StartPrimarySwitch(C0Command());
    EXPECT_TRUE(preference.completion.results.empty());
    EXPECT_TRUE(preference.store.userPreference);
    EXPECT_EQ(preference.store.primaryWrites, 0u);
    EXPECT_TRUE(preference.service.ReadLegacyAssignment().primarySwitchInProgress);
    preference.service.StartPrimarySwitch(C0Command());
    EXPECT_EQ(preference.completion.results, (std::vector<int32_t> {-1}));
    EXPECT_EQ(preference.store.userWrites, 1u);

    PrimaryAssignmentTestFixture primary;
    primary.store.primaryFinished = false;
    primary.service.StartPrimarySwitch(C0Command());
    EXPECT_TRUE(primary.completion.results.empty());
    EXPECT_EQ(primary.store.primarySlot, 1);
    EXPECT_TRUE(primary.output.notifications.empty());
    EXPECT_FALSE(primary.service.ReadLegacyAssignment().lastPrimary.has_value());
    EXPECT_TRUE(primary.service.ReadLegacyAssignment().primarySwitchInProgress);

    PrimaryAssignmentTestFixture data;
    data.store.dataFinished = false;
    data.service.StartPrimarySwitch(C0Command());
    EXPECT_TRUE(data.completion.results.empty());
    EXPECT_EQ(data.output.notifications, (std::vector<std::string> {"primary:1"}));
    EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value());
    EXPECT_FALSE(data.service.ReadLegacyAssignment().lastData.has_value());
    EXPECT_TRUE(data.service.ReadLegacyAssignment().primarySwitchInProgress);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0OperationAdmissionRejectsOldEpochStepAndDuplicateCompletion
// business: Primary C0 操作 / C0 Operation Admission Rejects Old Epoch Step And Duplicate Completion
// preconditions: 显式槽、绑定和完成路由
// level: component_integration
// entry_type: direct_component
// production_entry: RuntimeOperationStore::Begin
// production_source: infrastructure/request/runtime_operation_store.h
// call_chain: RuntimeOperationStore::Begin ⇢ 后续输入/回执：RuntimeOperationStore::AcceptResult → RuntimeOperationStore::AcceptLateEvidence
// test_doubles: 无
// assertions: EXPECT_TRUE(store.ClaimCompletion(request)) | EXPECT_FALSE(store.ClaimCompletion(request)) | EXPECT_EQ(operation->terminal, TerminalState::Succeeded)
// breakpoints: infrastructure/request/runtime_operation_store.h#RuntimeOperationStore::Begin
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0OperationAdmissionRejectsOldEpochStepAndDuplicateCompletion)
{
    RuntimeOperationStore store({8, 3}, RequestOwner::Assignment);
    const auto plan = CompletionPlan {SynchronousCompletionRoute {SynchronousWaitRef {1}}, false};
    const RequestId request = store.Begin(SlotTarget {SlotId {1}}, plan);
    ASSERT_TRUE(store.AdvanceStep({request, 0, 0}, 1, 0, std::nullopt));
    EXPECT_EQ(store.AcceptResult({request, 0, 0}, EffectKnowledge::ConfirmedApplied),
        RuntimeOperationStore::ResultAdmission::WrongStep);
    const StepRef oldEpoch {{request.value, {8, 2}, RequestOwner::Assignment}, 1, 0};
    EXPECT_EQ(store.AcceptResult(oldEpoch, EffectKnowledge::ConfirmedApplied),
        RuntimeOperationStore::ResultAdmission::UnknownRequest);
    EXPECT_EQ(store.AcceptResult({request, 1, 0}, EffectKnowledge::ConfirmedApplied),
        RuntimeOperationStore::ResultAdmission::Accepted);
    EXPECT_EQ(store.AcceptResult({request, 1, 0}, EffectKnowledge::ConfirmedApplied),
        RuntimeOperationStore::ResultAdmission::Duplicate);
    store.MarkTerminal(request, TerminalState::Succeeded);
    EXPECT_EQ(store.AcceptResult({request, 1, 0}, EffectKnowledge::ConfirmedApplied),
        RuntimeOperationStore::ResultAdmission::AlreadyTerminal);
    EXPECT_FALSE(store.TryMarkTerminal(request, TerminalState::Failed));
    EXPECT_TRUE(store.ClaimCompletion(request));
    EXPECT_FALSE(store.ClaimCompletion(request));
    EXPECT_FALSE(store.AcceptLateEvidence({request, 1, 0}, EffectKnowledge::ConfirmedNotApplied));
    const auto operation = store.Read(request);
    ASSERT_TRUE(operation.has_value());
    EXPECT_EQ(operation->terminal, TerminalState::Succeeded);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.RadioStepRegistrationDoesNotRequireACardApplication
// business: Primary C0 操作 / Radio Step Registration Does Not Require A Card Application
// preconditions: 显式槽、绑定和完成路由
// level: component_integration
// entry_type: direct_component
// production_entry: RuntimeOperationStore::Begin
// production_source: infrastructure/request/runtime_operation_store.h
// call_chain: RuntimeOperationStore::Begin
// test_doubles: 无
// assertions: EXPECT_FALSE(record->context.sentSession) | ASSERT_TRUE(store.AdvanceStep(original, 2, 0, std::nullopt)) | EXPECT_TRUE(store.RecordRadioStep({request, 2, 0}))
// breakpoints: infrastructure/request/runtime_operation_store.h#RuntimeOperationStore::Begin
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, RadioStepRegistrationDoesNotRequireACardApplication)
{
    RuntimeOperationStore store({8, 3}, RequestOwner::Assignment);
    const auto request = store.Begin(SlotTarget {{1}},
        {SynchronousCompletionRoute {SynchronousWaitRef {1}}, false});
    const StepRef original {request, 1, 0};
    ASSERT_TRUE(store.AdvanceStep({request, 0, 0}, 1, 0, std::nullopt));
    ASSERT_TRUE(store.RecordRadioStep(original));
    EXPECT_FALSE(store.RecordRadioStep(original));
    const auto record = store.Read(request);
    ASSERT_TRUE(record);
    EXPECT_TRUE(record->context.deviceStepRegistered);
    EXPECT_FALSE(record->context.sentSession);
    ASSERT_TRUE(store.AdvanceStep(original, 2, 0, std::nullopt));
    EXPECT_FALSE(store.RecordRadioStep(original));
    EXPECT_TRUE(store.RecordRadioStep({request, 2, 0}));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.C0OperationConsumesNotSentAndKeepsLateEvidenceSeparate
// business: Primary C0 操作 / C0 Operation Consumes Not Sent And Keeps Late Evidence Separate
// preconditions: 显式槽、绑定和完成路由
// level: component_integration
// entry_type: direct_component
// production_entry: RuntimeOperationStore::Begin
// production_source: infrastructure/request/runtime_operation_store.h
// call_chain: RuntimeOperationStore::Begin ⇢ 后续输入/回执：RuntimeOperationStore::AcceptResult → RuntimeOperationStore::AcceptLateEvidence
// test_doubles: 无
// assertions: ASSERT_TRUE(store.TryMarkTerminal(request, TerminalState::NeedsReconciliation)) | EXPECT_FALSE(store.TryMarkTerminal(request, TerminalState::Succeeded)) | EXPECT_TRUE(store.ClaimCompletion(request))
// breakpoints: infrastructure/request/runtime_operation_store.h#RuntimeOperationStore::Begin
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, C0OperationConsumesNotSentAndKeepsLateEvidenceSeparate)
{
    RuntimeOperationStore store({8, 3}, RequestOwner::Assignment);
    const auto plan = CompletionPlan {SynchronousCompletionRoute {SynchronousWaitRef {2}}, false};
    const RequestId request = store.Begin(SlotTarget {SlotId {1}}, plan);
    ASSERT_TRUE(store.AdvanceStep({request, 0, 0}, 1, 0, std::nullopt));
    EXPECT_EQ(store.AcceptResult({request, 1, 0}, EffectKnowledge::NotSent),
        RuntimeOperationStore::ResultAdmission::Accepted);
    EXPECT_EQ(store.AcceptResult({request, 1, 0}, EffectKnowledge::ConfirmedApplied),
        RuntimeOperationStore::ResultAdmission::Duplicate);
    ASSERT_TRUE(store.AdvanceStep({request, 1, 0}, 2, 0, std::nullopt));
    EXPECT_EQ(store.AcceptResult({request, 2, 0}, EffectKnowledge::ConfirmedNotApplied),
        RuntimeOperationStore::ResultAdmission::Accepted);
    EXPECT_FALSE(store.ClaimCompletion(request));
    ASSERT_TRUE(store.TryMarkTerminal(request, TerminalState::NeedsReconciliation));
    EXPECT_FALSE(store.TryMarkTerminal(request, TerminalState::Succeeded));
    EXPECT_FALSE(store.AcceptLateEvidence({request, 2, 0}, EffectKnowledge::Unknown));
    EXPECT_TRUE(store.AcceptLateEvidence({request, 2, 0}, EffectKnowledge::ConfirmedApplied));
    EXPECT_EQ(store.ReadLateEvidence(request), EffectKnowledge::ConfirmedApplied);
    EXPECT_FALSE(store.AcceptLateEvidence({request, 2, 0}, EffectKnowledge::ConfirmedApplied));
    EXPECT_FALSE(store.AcceptLateEvidence({request, 2, 0}, EffectKnowledge::ConfirmedNotApplied));
    EXPECT_EQ(store.ReadLateEvidence(request), EffectKnowledge::ConfirmedApplied);
    EXPECT_TRUE(store.ClaimCompletion(request));
    EXPECT_FALSE(store.ClaimCompletion(request));
    store.RetireAfterEvidenceRetention(request);
    EXPECT_FALSE(store.Read(request).has_value());
    EXPECT_FALSE(store.ReadLateEvidence(request).has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetPrimary.SharedWriteSetRejectsDifferentDomainButDisjointRoleAdvances
// business: Primary C0 操作 / Shared Write Set Rejects Different Domain But Disjoint Role Advances
// preconditions: 显式槽、绑定和完成路由
// level: component_integration
// entry_type: direct_component
// production_entry: AssignmentAggregate::AdmitRoleWriteSet
// production_source: role_assignment/assignment_aggregate.cpp
// call_chain: AssignmentAggregate::AdmitRoleWriteSet
// test_doubles: 无
// assertions: EXPECT_TRUE(assignment.ReleaseRoleWriteSet(12, kVoiceParameters | kSmsParameters)) | EXPECT_TRUE(assignment.ReleaseRoleWriteSet(10, kPrimaryRoleWriteSet)) | EXPECT_TRUE(assignment.AdmitRoleWriteSet(11, kDefaultDataWriteSet))
// breakpoints: role_assignment/assignment_aggregate.cpp#AssignmentAggregate::AdmitRoleWriteSet
// coverage_boundary: 独立生产组件规则；完整 SimModule 与真实宿主调用
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetPrimary, SharedWriteSetRejectsDifferentDomainButDisjointRoleAdvances)
{
    AssignmentAggregate assignment;
    const auto &slots = Catalog().Slots();
    ASSERT_TRUE(assignment.AdmitRoleWriteSet(10, kPrimaryRoleWriteSet));
    ASSERT_EQ(assignment.AdmitTransition(slots[0], 10), TransitionAdmission::Admitted);
    EXPECT_FALSE(assignment.AdmitRoleWriteSet(11, kDefaultDataWriteSet));
    EXPECT_TRUE(assignment.AdmitRoleWriteSet(12, kVoiceParameters | kSmsParameters));
    EXPECT_EQ(assignment.AdmitTransition(slots[1], 12), TransitionAdmission::Admitted);
    EXPECT_TRUE(assignment.ReleaseRoleWriteSet(12, kVoiceParameters | kSmsParameters));
    EXPECT_TRUE(assignment.ReleaseRoleWriteSet(10, kPrimaryRoleWriteSet));
    EXPECT_TRUE(assignment.AdmitRoleWriteSet(11, kDefaultDataWriteSet));
}
} // namespace OHOS::Telephony::MultiSim::Test
