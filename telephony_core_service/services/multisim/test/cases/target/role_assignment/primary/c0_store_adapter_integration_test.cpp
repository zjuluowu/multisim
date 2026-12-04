#include <gtest/gtest.h>

#include <map>
#include <optional>
#include <string>
#include <vector>
#include "role_assignment/assignment_service.h"
#include "role_assignment/assignment_store_adapter.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr auto kRawIccid = "8900000000000000001";
constexpr auto kEncodedIccid = "AB2FA72FFEABDAB4E56CB9230C9A119AB236ECE269144D4E335A36E2D26558F2";
constexpr auto kPrimary = "persist.telephony.MainSlotId";
constexpr auto kIccid = "persist.telephony.MainCard.Iccid";
constexpr auto kData = "persist.telephony.MainCellularDataSlotId";
constexpr auto kPreference = "persist.telephony.userPreferPrimarySlot";

struct ParameterWriteTestRecord { std::string key; std::string value; AssignmentParameterResult result; };
class FakeAssignmentParameterPort final : public AssignmentParameterPort {
public:
    std::map<std::string, std::string> values {{kPrimary, "0"}, {kIccid, "previous"},
        {kData, "0"}, {kPreference, "false"}};
    std::vector<ParameterWriteTestRecord> calls;
    std::map<std::string, AssignmentParameterResult> next;
    std::map<std::string, bool> applyWhenUnfinished;
    AssignmentParameterResult Read(const std::string &key, const std::string &fallback,
        std::string &value) override
    {
        value = values.count(key) ? values[key] : fallback;
        return {0, true};
    }
    AssignmentParameterResult Write(const std::string &key, const std::string &value) override
    {
        AssignmentParameterResult result = next.count(key) ? next[key] : AssignmentParameterResult {0, true};
        calls.push_back({key, value, result});
        if (result.callFinished && result.parameterResult == 0 || applyWhenUnfinished[key]) {
            values[key] = value;
        }
        next.erase(key);
        applyWhenUnfinished.erase(key);
        return result;
    }
};
class StubPrimaryTopologyPort final : public PrimaryTopologyPort {
public:
    std::optional<PrimaryTargetFacts> ReadPrimaryTarget(SlotId slot) const override
    { return PrimaryTargetFacts {{SubscriptionId {1}, slot, 4}, kRawIccid, true}; }
    std::optional<RequestId> BeginRouteMapping(const StepRef &, SlotTarget) override
    { ADD_FAILURE(); return {}; }
};
class RecordingRadioExecutionPort final : public RadioExecutionPort {
public:
    unsigned switches {0};
    PrimaryRadioObservation ReadPrimaryRadioObservation(SlotId slot) const override
    { return {slot, 0, false, false, 9}; }
    RadioSubmitDisposition SwitchPrimaryRadio(const RadioSwitchRequest &, const RadioSendQualification &) override
    { ++switches; return RadioSubmitDisposition::HandoffAccepted; }
    void EndLegacySenseSwitch(const StepRef &, const RadioDomainId &) override { ++switches; }
};
class RecordingAssignmentOutputPort final : public AssignmentOutputPort {
public:
    std::vector<std::string> events;
    void PublishPrimaryPhase(PrimaryPhaseNotification, bool) override {}
    void PublishMainCardChanged(SlotId) override { events.emplace_back("primary"); }
    void ReportDefaultDataSelection(SlotId) override {}
    void PublishDefaultDataChanged(SlotId, SubscriptionId) override { events.emplace_back("data"); }
};
class RecordingLegacyIntCompletionPort final : public LegacyIntCompletionPort {
public:
    std::vector<int32_t> results;
    void CompleteLegacyInt(const CompletionPlan &, int32_t result) override { results.push_back(result); }
};
const SlotCatalog &Catalog()
{
    static const SlotCatalog catalog({
        {SlotId {1}, EndpointKind::Physical, 0, RadioDomainId {"modem-0"}, VisibilityClass::Ordinary, false}},
        {1, 1, 1, 1, 1});
    return catalog;
}
SwitchPrimaryCommand Command()
{
    return {SlotTarget {SlotId {1}}, true,
        {SynchronousCompletionRoute {SynchronousWaitRef {7}}, false}, std::nullopt,
        BindingRef {{1}, {1}, 4}};
}
struct PrimaryStoreAdapterTestFixture {
    FakeAssignmentParameterPort parameters;
    AssignmentStoreAdapter store {parameters};
    RecordingRadioExecutionPort radio;
    RecordingAssignmentOutputPort output;
    StubPrimaryTopologyPort topology;
    RecordingLegacyIntCompletionPort completion;
    AssignmentService service {Catalog(), store, radio, output, topology, completion, RuntimeEpoch {11, 2}};
};
void ExpectCommonSuccess(const PrimaryStoreAdapterTestFixture &f)
{
    ASSERT_EQ(f.parameters.calls.size(), 4u);
    EXPECT_EQ(f.parameters.calls[0].key, kPreference);
    EXPECT_EQ(f.parameters.calls[0].value, "true");
    EXPECT_EQ(f.parameters.calls[1].key, kPrimary);
    EXPECT_EQ(f.parameters.calls[1].value, "1");
    EXPECT_EQ(f.parameters.calls[2].key, kIccid);
    EXPECT_EQ(f.parameters.calls[2].value, kEncodedIccid);
    EXPECT_EQ(f.parameters.calls[3].key, kData);
    EXPECT_EQ(f.parameters.calls[3].value, "1");
    EXPECT_EQ(f.output.events, (std::vector<std::string> {"primary", "data"}));
    EXPECT_EQ(f.radio.switches, 0u);
    EXPECT_EQ(f.completion.results, (std::vector<int32_t> {0}));
}
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: TargetAdapterIntegration.C0UsesRealAssignmentStoreAdapter
// business: Primary C0 参数适配 / C0 Uses Real Assignment Store Adapter
// preconditions: 受控参数读写结果和完成证据
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(view.lastPrimary->legacySlotId, 1) | EXPECT_EQ(view.lastData->legacySlotId, 1) | EXPECT_FALSE(view.primarySwitchInProgress)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实系统参数和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetAdapterIntegration, C0UsesRealAssignmentStoreAdapter)
{
    PrimaryStoreAdapterTestFixture f;
    f.service.StartPrimarySwitch(Command());
    ExpectCommonSuccess(f);
    EXPECT_EQ(f.parameters.values[kPreference], "true");
    EXPECT_EQ(f.parameters.values[kPrimary], "1");
    EXPECT_EQ(f.parameters.values[kIccid], kEncodedIccid);
    EXPECT_EQ(f.parameters.values[kData], "1");
    const auto view = f.service.ReadLegacyAssignment();
    ASSERT_TRUE(view.lastPrimary.has_value());
    ASSERT_TRUE(view.lastData.has_value());
    EXPECT_EQ(view.lastPrimary->legacySlotId, 1);
    EXPECT_EQ(view.lastData->legacySlotId, 1);
    EXPECT_FALSE(view.primarySwitchInProgress);
    RecordProperty("validation_level", "adapter_integration");
    RecordProperty("adapter_implementation", "AssignmentStoreAdapter");
    RecordProperty("encoded_iccid", f.parameters.values[kIccid]);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetAdapterIntegration.C0PreservesLegacySuccessForCompletedParameterFailures
// business: Primary C0 参数适配 / C0 Preserves Legacy Success For Completed Parameter Failures
// preconditions: 受控参数读写结果和完成证据
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_EQ(data.completion.results, (std::vector<int32_t> {0})) | EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value()) | EXPECT_TRUE(data.service.ReadLegacyAssignment().lastData.has_value())
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实系统参数和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetAdapterIntegration, C0PreservesLegacySuccessForCompletedParameterFailures)
{
    PrimaryStoreAdapterTestFixture f;
    f.parameters.next[kIccid] = {73, true};
    f.service.StartPrimarySwitch(Command());
    EXPECT_EQ(f.completion.results, (std::vector<int32_t> {0}));
    EXPECT_EQ(f.parameters.values[kPreference], "true");
    EXPECT_EQ(f.parameters.values[kPrimary], "1");
    EXPECT_EQ(f.parameters.values[kIccid], "previous");
    EXPECT_EQ(f.output.events, (std::vector<std::string> {"primary", "data"}));
    EXPECT_EQ(f.parameters.values[kData], "1");

    PrimaryStoreAdapterTestFixture data;
    data.parameters.next[kData] = {74, true};
    data.service.StartPrimarySwitch(Command());
    EXPECT_EQ(data.completion.results, (std::vector<int32_t> {0}));
    EXPECT_EQ(data.output.events, (std::vector<std::string> {"primary", "data"}));
    EXPECT_EQ(data.parameters.values[kPrimary], "1");
    EXPECT_EQ(data.parameters.values[kIccid], kEncodedIccid);
    EXPECT_EQ(data.parameters.values[kData], "0");
    EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value());
    EXPECT_TRUE(data.service.ReadLegacyAssignment().lastData.has_value());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetAdapterIntegration.C0DoesNotCompleteUnconfirmedWrites
// business: Primary C0 参数适配 / C0 Does Not Complete Unconfirmed Writes
// preconditions: 受控参数读写结果和完成证据
// level: service_integration
// entry_type: direct_service
// production_entry: AssignmentService::StartPrimarySwitch
// production_source: role_assignment/assignment_service.cpp
// call_chain: AssignmentService::StartPrimarySwitch
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value()) | EXPECT_FALSE(data.service.ReadLegacyAssignment().lastData.has_value()) | EXPECT_TRUE(data.service.ReadLegacyAssignment().primarySwitchInProgress)
// breakpoints: role_assignment/assignment_service.cpp#AssignmentService::StartPrimarySwitch
// coverage_boundary: 完整 SimModule、真实系统参数和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetAdapterIntegration, C0DoesNotCompleteUnconfirmedWrites)
{
    PrimaryStoreAdapterTestFixture f;
    f.parameters.next[kIccid] = {0, false};
    f.parameters.applyWhenUnfinished[kIccid] = true;
    f.service.StartPrimarySwitch(Command());
    EXPECT_TRUE(f.completion.results.empty());
    EXPECT_EQ(f.parameters.values[kPrimary], "1");
    EXPECT_EQ(f.parameters.values[kIccid], kEncodedIccid);
    EXPECT_TRUE(f.output.events.empty());
    EXPECT_TRUE(f.service.ReadLegacyAssignment().primarySwitchInProgress);
    EXPECT_FALSE(f.service.ReadLegacyAssignment().lastPrimary.has_value());

    PrimaryStoreAdapterTestFixture data;
    data.parameters.next[kData] = {0, false};
    data.parameters.applyWhenUnfinished[kData] = true;
    data.service.StartPrimarySwitch(Command());
    EXPECT_TRUE(data.completion.results.empty());
    EXPECT_EQ(data.output.events, (std::vector<std::string> {"primary"}));
    EXPECT_EQ(data.parameters.values[kData], "1");
    EXPECT_TRUE(data.service.ReadLegacyAssignment().lastPrimary.has_value());
    EXPECT_FALSE(data.service.ReadLegacyAssignment().lastData.has_value());
    EXPECT_TRUE(data.service.ReadLegacyAssignment().primarySwitchInProgress);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetAdapterIntegration.RestoreKeepsLegacyValidSlotAndConditionalIccidRules
// business: Primary C0 参数适配 / Restore Keeps Legacy Valid Slot And Conditional Iccid Rules
// preconditions: 受控参数读写结果和完成证据
// level: component_integration
// entry_type: direct_component
// production_entry: AssignmentStoreAdapter::RestorePrimaryIfLegacyValid
// production_source: role_assignment/assignment_store_adapter.cpp
// call_chain: AssignmentStoreAdapter::RestorePrimaryIfLegacyValid
// test_doubles: FakeAssignmentParameterPort → AssignmentParameterPort；StubPrimaryTopologyPort → PrimaryTopologyPort；RecordingRadioExecutionPort → RadioExecutionPort；RecordingAssignmentOutputPort / RecordingLegacyIntCompletionPort → 输出/完成端口
// assertions: ASSERT_EQ(adapter.WritePrimaryParameters(SlotId {1}, "").parameterResult, 0) | ASSERT_EQ(parameters.calls.size(), writesBefore + 1u) | EXPECT_EQ(parameters.calls.back().key, kPrimary)
// breakpoints: role_assignment/assignment_store_adapter.cpp#AssignmentStoreAdapter::RestorePrimaryIfLegacyValid
// coverage_boundary: 完整 SimModule、真实系统参数和 Radio
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetAdapterIntegration, RestoreKeepsLegacyValidSlotAndConditionalIccidRules)
{
    FakeAssignmentParameterPort parameters;
    AssignmentStoreAdapter adapter(parameters);
    const auto snapshot = adapter.ReadPrimaryParameters();
    EXPECT_EQ(snapshot.slotText, "0");
    EXPECT_EQ(snapshot.mainIccidText, "previous");
    ASSERT_EQ(adapter.RestorePrimaryIfLegacyValid({"0", "old-encoded"}).parameterResult, 0);
    EXPECT_EQ(parameters.values[kPrimary], "0");
    EXPECT_EQ(parameters.values[kIccid], "old-encoded");
    const auto invalid = adapter.RestorePrimaryIfLegacyValid({"invalid", "ignored"});
    EXPECT_EQ(invalid.parameterResult, 0);
    EXPECT_TRUE(invalid.callFinished);
    EXPECT_EQ(parameters.values[kIccid], "old-encoded");
    const auto writesBefore = parameters.calls.size();
    ASSERT_EQ(adapter.WritePrimaryParameters(SlotId {1}, "").parameterResult, 0);
    ASSERT_EQ(parameters.calls.size(), writesBefore + 1u);
    EXPECT_EQ(parameters.calls.back().key, kPrimary);
    EXPECT_EQ(parameters.values[kIccid], "old-encoded");
}
} // namespace OHOS::Telephony::MultiSim::Test
