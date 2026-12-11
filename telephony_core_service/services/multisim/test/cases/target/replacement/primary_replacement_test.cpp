// SPDX-License-Identifier: Apache-2.0
/** @file Exercises the real Core Primary setter against the two existing Host replacement configurations. */

#include <iomanip>
#include <sstream>
#include <gtest/gtest.h>

#include "core_service_errors.h"
#include "core_manager_inner.h"
#include "../../internal/replacement/ims_replacement_test_host.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {

/**
 * @brief Captures one complete synchronous Primary operation and its external effects.
 * @param[in,out] host Published fixture exposing the real Core consumer.
 * @param[in,out] trace Ordered Oracle events shared by both replacement executables.
 * @param[in] slot Original slot given to Core.
 * @param[in] expected Expected synchronous public result.
 */
void ObservePrimary(ImsReplacementTestHost &host, std::vector<std::string> &trace, int32_t slot, int32_t expected)
{
    auto &platform = host.RolePlatform();
    trace.push_back("entry:" + std::to_string(slot));
    const auto result = host.SetPrimaryThroughCore(slot);
    EXPECT_EQ(result, expected);
    const auto effects = platform.TakeEffects();
    trace.insert(trace.end(), effects.begin(), effects.end());
    trace.push_back("return:" + std::to_string(result));
    const auto dataSlot = host.InvokeDefaultRole([](auto &cmi) { return cmi.GetDefaultCellularDataSlotId(); });
    trace.push_back("projection:" + std::to_string(host.ReadPrimarySlot()) + ":" + std::to_string(dataSlot));
    trace.push_back("stored:" + platform.simStoredPreference_ + ":" + platform.simStoredPrimary_ + ":" +
        platform.simStoredPrimaryIccid_ + ":" + platform.simStoredData_);
}

/**
 * @brief Records the ordered transcript in the existing GTest XML result stream.
 * @param[in] trace Effects and return values from the completed scenario.
 */
void RecordPrimaryTrace(const std::vector<std::string> &trace)
{
    std::ostringstream json;
    json << "{\"trace\":[";
    const char *separator = "";
    for (const auto &event : trace) {
        json << separator << std::quoted(event);
        separator = ",";
    }
    json << "]}";
    testing::Test::RecordProperty("primary_replacement_observation", json.str());
}
}

// SIM_TEST_FLOW_BEGIN
// id: PrimaryReplacement.ParameterOnlyThroughCore
// business: Parameter-only Primary switching through the real Core consumer
// preconditions: Two active subscriptions and slot 0 routed to the primary modem
// level: service_integration
// entry_type: direct_service
// production_entry: CoreServiceSim::SetPrimarySlotId
// production_source: ../../services/core/src/core_service_sim.cpp
// call_chain: CoreServiceSim::SetPrimarySlotId → ISimManager ⇢ SimModule::SetManagerPrimarySlotId → SimAssignmentService::StartPrimarySwitch
// test_doubles: RIL observations, system identity and parameters, and platform notifications
// assertions: Automatic setup, parameter error continuation, repeated selection, invalid position and ordered effects
// breakpoints: ../../services/core/src/core_service_sim.cpp#CoreServiceSim::SetPrimarySlotId | infrastructure/assembly/sim_module_factory.cpp#SimModule::SetManagerPrimarySlotId | role_assignment/assignment_service.cpp#SimAssignmentService::StartPrimarySwitch
// coverage_boundary: Linux replacement Host with controlled platform responses, no native IPC or physical device
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(PrimaryReplacement, ParameterOnlyThroughCore)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->StartPrimary(PrimaryRadioTestMode::PARAMETER_ONLY));
    auto &platform = host->RolePlatform();
    EXPECT_EQ(host->SetAutomaticPrimary(0), TELEPHONY_ERR_SUCCESS);
    const auto baseline = platform.TakeEffects();
    EXPECT_EQ(platform.simStoredPreference_, "false");
    for (const auto &effect : baseline) {
        EXPECT_EQ(effect.find(DefaultRoleTestPlatform::PREFERENCE_PARAMETER), std::string::npos);
        EXPECT_NE(effect.find("radio:"), 0u);
    }

    std::vector<std::string> trace;
    platform.simPreferenceResult_ = -1;
    ObservePrimary(*host, trace, 0, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(platform.simStoredPreference_, "false");
    platform.simPreferenceResult_ = 0;
    ObservePrimary(*host, trace, 0, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(platform.simStoredPreference_, "true");
    ObservePrimary(*host, trace, -1, TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_EQ(platform.simStoredPrimary_, "0");
    EXPECT_EQ(platform.simStoredData_, "0");
    RecordPrimaryTrace(trace);
    EXPECT_TRUE(host->Stop());
    EXPECT_TRUE(host->Release());
}

// SIM_TEST_FLOW_BEGIN
// id: PrimaryReplacement.DedicatedRadioThroughCore
// business: User-selected radio switching through the real Core consumer
// preconditions: Two active subscriptions, primary modem on slot 0 and dedicated device support
// level: service_integration
// entry_type: direct_service
// production_entry: CoreServiceSim::SetPrimarySlotId
// production_source: ../../services/core/src/core_service_sim.cpp
// call_chain: CoreServiceSim::SetPrimarySlotId → ISimManager ⇢ SimModule::SetManagerPrimarySlotId → SimAssignmentService::StartPrimarySwitch → SimResourceRadioRuntime::SwitchPrimaryRadio
// test_doubles: Dedicated RIL response, system identity and parameters, and platform notifications
// assertions: Failed device result preserves projection; successful device result commits after the reply
// breakpoints: ../../services/core/src/core_service_sim.cpp#CoreServiceSim::SetPrimarySlotId | infrastructure/assembly/sim_module_factory.cpp#SimModule::SetManagerPrimarySlotId | role_assignment/assignment_service.cpp#SimAssignmentService::StartPrimarySwitch
// coverage_boundary: Linux replacement Host with controlled platform responses, no native IPC or physical device
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(PrimaryReplacement, DedicatedRadioThroughCore)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->StartPrimary(PrimaryRadioTestMode::DEDICATED));
    auto &platform = host->RolePlatform();
    ASSERT_EQ(host->SetAutomaticPrimary(0), TELEPHONY_ERR_SUCCESS);
    platform.TakeEffects();

    std::vector<std::string> trace;
    platform.simRejectPrimaryRadio_ = true;
    ObservePrimary(*host, trace, 1, TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(platform.simStoredPrimary_, "0");
    EXPECT_EQ(platform.simStoredData_, "0");
    platform.simRejectPrimaryRadio_ = false;
    ObservePrimary(*host, trace, 1, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(platform.simStoredPrimary_, "1");
    EXPECT_EQ(platform.simStoredData_, "1");
    RecordPrimaryTrace(trace);
    EXPECT_TRUE(host->Stop());
    EXPECT_TRUE(host->Release());
}
// SIM_TEST_FLOW_BEGIN
// id: PrimaryReplacement.ProtocolThroughCore
// business: Ordinary CHECK, UPDATE and COMPLETE through the real Core consumer
// preconditions: Two active subscriptions, primary modem on slot 0 and ordinary protocol support
// level: service_integration
// entry_type: direct_service
// production_entry: CoreServiceSim::SetPrimarySlotId
// production_source: ../../services/core/src/core_service_sim.cpp
// call_chain: CoreServiceSim::SetPrimarySlotId → ISimManager ⇢ SimModule::SetManagerPrimarySlotId → SimAssignmentService::StartPrimarySwitch → SimResourceRadioRuntime::SwitchPrimaryRadio
// test_doubles: Correlated modem-member replies, system identity and parameters, and platform notifications
// assertions: Six correlated commands with frozen capabilities and prewrite/commit ordering
// breakpoints: ../../services/core/src/core_service_sim.cpp#CoreServiceSim::SetPrimarySlotId | infrastructure/assembly/sim_module_factory.cpp#SimModule::SetManagerPrimarySlotId | role_assignment/assignment_service.cpp#SimAssignmentService::StartPrimarySwitch
// coverage_boundary: Linux replacement Host with controlled platform responses, no native IPC or physical device
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(PrimaryReplacement, ProtocolThroughCore)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->StartPrimary(PrimaryRadioTestMode::PROTOCOL));
    auto &platform = host->RolePlatform();
    ASSERT_EQ(host->SetAutomaticPrimary(0), TELEPHONY_ERR_SUCCESS);
    platform.TakeEffects();

    std::vector<std::string> trace;
    ObservePrimary(*host, trace, 1, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(platform.simStoredPreference_, "true");
    EXPECT_EQ(platform.simStoredPrimary_, "1");
    EXPECT_EQ(platform.simStoredData_, "1");
    RecordPrimaryTrace(trace);
    EXPECT_TRUE(host->Stop());
    EXPECT_TRUE(host->Release());
}

// SIM_TEST_FLOW_BEGIN
// id: PrimaryReplacement.AbsentPhysicalCardThroughCore
// business: Core rejection for a configured slot with no physical card
// preconditions: Only slot 1 has a verified application and active account
// level: service_integration
// entry_type: direct_service
// production_entry: CoreServiceSim::SetPrimarySlotId
// production_source: ../../services/core/src/core_service_sim.cpp
// call_chain: CoreServiceSim::SetPrimarySlotId → ISimManager ⇢ SimModule::HasManagerSimCard
// test_doubles: Card and account startup evidence and platform permission and parameter boundaries
// assertions: The vacant physical slot cannot cause a preference write or a Primary Radio handoff
// breakpoints: ../../services/core/src/core_service_sim.cpp#CoreServiceSim::SetPrimarySlotId | infrastructure/assembly/sim_module_factory.cpp#SimModule::HasManagerSimCard
// coverage_boundary: Linux replacement Host, no real card or product adapter
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(PrimaryReplacement, AbsentPhysicalCardThroughCore)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->StartPrimary(PrimaryRadioTestMode::PARAMETER_ONLY,
        PrimaryCardsTestMode::SLOT_ONE_PRESENT));
    auto &platform = host->RolePlatform();
    platform.TakeEffects();
    std::vector<std::string> trace;
    ObservePrimary(*host, trace, 0, TELEPHONY_ERR_NO_SIM_CARD);
    EXPECT_EQ(platform.simStoredPreference_, "false");
    RecordPrimaryTrace(trace);
    EXPECT_TRUE(host->Stop());
    EXPECT_TRUE(host->Release());
}

}
