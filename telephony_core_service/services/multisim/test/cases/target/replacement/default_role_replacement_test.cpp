// SPDX-License-Identifier: Apache-2.0
/** @file Exercises the nine real Core Manager role operations in both replacement executables. */

#include <array>
#include <future>
#include <iomanip>
#include <sstream>
#include <gtest/gtest.h>

#include "core_manager_inner.h"
#include "telephony_errors.h"
#include "../../internal/replacement/ims_replacement_test_host.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr int32_t INITIAL_OUT = 907;
using SlotSetter = int32_t (CoreManagerInner::*)(int32_t);
using SlotGetter = int32_t (CoreManagerInner::*)();
using SimGetter = int32_t (CoreManagerInner::*)(int32_t &);

/** @brief Binds one role to its three original CMI member functions. */
struct DefaultRoleTestRecord {
    const char *simName_;
    SlotSetter simSet_;
    SlotGetter simGetSlot_;
    SimGetter simGetId_;
};

constexpr DefaultRoleTestRecord DATA {"data", &CoreManagerInner::SetDefaultCellularDataSlotId,
    &CoreManagerInner::GetDefaultCellularDataSlotId, &CoreManagerInner::GetDefaultCellularDataSimId};
constexpr DefaultRoleTestRecord VOICE {"voice", &CoreManagerInner::SetDefaultVoiceSlotId,
    &CoreManagerInner::GetDefaultVoiceSlotId, &CoreManagerInner::GetDefaultVoiceSimId};
constexpr DefaultRoleTestRecord SMS {"sms", &CoreManagerInner::SetDefaultSmsSlotId,
    &CoreManagerInner::GetDefaultSmsSlotId, &CoreManagerInner::GetDefaultSmsSimId};
constexpr int32_t FIRST_SIM = DefaultRoleTestPlatform::FIRST_SIM;
constexpr int32_t SECOND_SIM = DefaultRoleTestPlatform::SECOND_SIM;
using RoleTrace = std::vector<std::string>;

/** @brief Runs the actual CMI setter inside the shared Host publication frame. */
int32_t SetRole(ImsReplacementTestHost &host, const DefaultRoleTestRecord &role, int32_t slot)
{
    return host.InvokeDefaultRole([&role, slot](auto &cmi) { return (cmi.*role.simSet_)(slot); });
}

/** @brief Captures the slot and the return/out pair through both original CMI getters. */
std::array<int32_t, 3> ReadRole(ImsReplacementTestHost &host, const DefaultRoleTestRecord &role)
{
    int32_t simId = INITIAL_OUT;
    const auto slot = host.InvokeDefaultRole([&role](auto &cmi) { return (cmi.*role.simGetSlot_)(); });
    const auto result = host.InvokeDefaultRole([&role, &simId](auto &cmi) { return (cmi.*role.simGetId_)(simId); });
    return {slot, result, simId};
}

/** @brief Verifies the original CMI's missing-Manager contract before publication or after revoke. */
void CheckUnpublished(RoleTrace &trace)
{
    auto &cmi = CoreManagerInner::GetInstance();
    for (const auto &role : {DATA, VOICE, SMS}) {
        int32_t simId = INITIAL_OUT;
        const auto slot = (cmi.*role.simGetSlot_)();
        const auto getResult = (cmi.*role.simGetId_)(simId);
        const auto setResult = (cmi.*role.simSet_)(1);
        EXPECT_EQ(slot, TELEPHONY_ERROR);
        EXPECT_EQ(getResult, TELEPHONY_ERR_LOCAL_PTR_NULL);
        EXPECT_EQ(setResult, TELEPHONY_ERR_LOCAL_PTR_NULL);
        EXPECT_EQ(simId, INITIAL_OUT);
        trace.push_back(std::string("unpublished:") + role.simName_ + ":" + std::to_string(slot) + ":" +
            std::to_string(getResult) + ":" + std::to_string(simId) + ":" + std::to_string(setResult));
    }
}

/** @brief Captures all assignments after one operation, including roles the operation did not select. */
void RecordRoles(ImsReplacementTestHost &host, RoleTrace &trace, std::array<int32_t, 3> slots,
    std::array<int32_t, 3> subscriptions)
{
    int index = 0;
    for (const auto &role : {DATA, VOICE, SMS}) {
        const auto observed = ReadRole(host, role);
        EXPECT_EQ(observed, (std::array<int32_t, 3> {slots[index], TELEPHONY_ERR_SUCCESS, subscriptions[index]}));
        trace.push_back(std::string(role.simName_) + ":" + std::to_string(observed[0]) + ":" +
            std::to_string(observed[1]) + ":" + std::to_string(observed[2]));
        ++index;
    }
}

/** @brief Transfers the ordered calls and current persisted values to the cross-backend transcript. */
void RecordEffects(DefaultRoleTestPlatform &platform, RoleTrace &trace)
{
    const auto effects = platform.TakeEffects();
    trace.insert(trace.end(), effects.begin(), effects.end());
    trace.push_back("stored:" + platform.simStoredData_ + ":" + std::to_string(platform.simStoredVoice_) + ":" +
        std::to_string(platform.simStoredSms_));
}

/** @brief Runs and records one original setter without reading or altering role state in the test. */
void RecordSet(ImsReplacementTestHost &host, RoleTrace &trace, const DefaultRoleTestRecord &role,
    int32_t slot, int32_t expected)
{
    trace.push_back(std::string(role.simName_) + ".set:" + std::to_string(slot));
    const auto result = SetRole(host, role, slot);
    EXPECT_EQ(result, expected) << role.simName_ << " slot=" << slot;
    RecordEffects(host.RolePlatform(), trace);
    trace.push_back("return:" + std::to_string(result));
}

/**
 * @brief Writes an ordered trace to GTest XML.
 * @param[in] trace Recorded effects and return values in order.
 * @param[in] property Oracle input for approved behavior or a separate property for pending observations.
 */
void RecordOracleTrace(const RoleTrace &trace, const char *property = "default_role_replacement_observation")
{
    std::ostringstream json;
    json << "{\"trace\":[";
    const char *separator = "";
    for (const auto &entry : trace) {
        json << separator << std::quoted(entry);
        separator = ",";
    }
    json << "]}";
    testing::Test::RecordProperty(property, json.str());
}

/** @brief Verifies failed writes, failed publication, and removal independently for Voice and SMS. */
void CheckCallMessageFailures(ImsReplacementTestHost &host, RoleTrace &trace)
{
    auto &platform = host.RolePlatform();
    platform.simProviderResult_ = -1;
    RecordSet(host, trace, VOICE, -1, TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    RecordRoles(host, trace, {1, 0, 1}, {SECOND_SIM, FIRST_SIM, SECOND_SIM});
    RecordSet(host, trace, SMS, -1, TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    RecordRoles(host, trace, {1, 0, 1}, {SECOND_SIM, FIRST_SIM, SECOND_SIM});
    platform.simProviderResult_ = 0;
    platform.simPublish_ = false;
    RecordSet(host, trace, VOICE, -1, TELEPHONY_ERR_PUBLISH_BROADCAST_FAIL);
    RecordRoles(host, trace, {1, -1, 1}, {SECOND_SIM, -1, SECOND_SIM});
    RecordSet(host, trace, SMS, -1, TELEPHONY_ERR_PUBLISH_BROADCAST_FAIL);
    RecordRoles(host, trace, {1, -1, 0}, {SECOND_SIM, -1, FIRST_SIM});
    platform.simPublish_ = true;
    RecordSet(host, trace, VOICE, -1, TELEPHONY_ERR_SUCCESS);
    RecordSet(host, trace, SMS, -1, TELEPHONY_ERR_SUCCESS);
}
}

// SIM_TEST_FLOW_BEGIN
// id: DefaultRoleReplacement.AssignThroughCoreManagerInner
// business: Default Data Voice and SMS assignment through the real CMI consumer
// preconditions: Two active subscriptions with sparse SIM identities and one authoritative graph per ELF
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::SetDefaultCellularDataSlotId
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::SetDefaultCellularDataSlotId → ISimManager ⇢ SimModule::SetManagerDefaultRole → SimAssignmentService::SetDefaultRole
// test_doubles: RIL bootstrap, system parameters, DataShare role provider and notifications
// assertions: Slot and SIM getters, distinct role owners, ordered persistence and notifications, repeat and clear, failures
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::SetDefaultCellularDataSlotId | role_assignment/assignment_service.cpp#SimAssignmentService::SetDefaultRole
// coverage_boundary: Linux eSIM-off two bound accounts; undefined Legacy empty-cache-row Data broadcast excluded
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(DefaultRoleReplacement, AssignThroughCoreManagerInner)
{
    auto host = MakeImsReplacementTestHost();
    RoleTrace trace;
    CheckUnpublished(trace);
    ASSERT_NO_FATAL_FAILURE(host->StartDefaultRoles());
    RecordEffects(host->RolePlatform(), trace);
    RecordRoles(*host, trace, {0, -1, 0}, {FIRST_SIM, -1, FIRST_SIM});
    for (const auto &role : {DATA, VOICE, SMS}) {
        RecordSet(*host, trace, role, 3, TELEPHONY_ERR_SLOTID_INVALID);
    }
    RecordSet(*host, trace, DATA, -1, TELEPHONY_ERR_SLOTID_INVALID);
    RecordSet(*host, trace, VOICE, 2, TELEPHONY_ERR_NO_SIM_CARD);
    RecordSet(*host, trace, SMS, 2, TELEPHONY_ERR_NO_SIM_CARD);
    RecordSet(*host, trace, DATA, 1, TELEPHONY_ERR_SUCCESS);
    RecordRoles(*host, trace, {1, -1, 0}, {SECOND_SIM, -1, FIRST_SIM});
    RecordSet(*host, trace, VOICE, 0, TELEPHONY_ERR_SUCCESS);
    RecordRoles(*host, trace, {1, 0, 0}, {SECOND_SIM, FIRST_SIM, FIRST_SIM});
    RecordSet(*host, trace, SMS, 1, TELEPHONY_ERR_SUCCESS);
    RecordRoles(*host, trace, {1, 0, 1}, {SECOND_SIM, FIRST_SIM, SECOND_SIM});

    RecordSet(*host, trace, DATA, 1, TELEPHONY_ERR_SUCCESS);
    RecordSet(*host, trace, VOICE, 0, TELEPHONY_ERR_SUCCESS);
    RecordSet(*host, trace, SMS, 1, TELEPHONY_ERR_SUCCESS);
    CheckCallMessageFailures(*host, trace);

    auto &platform = host->RolePlatform();
    platform.simParameterResult_ = -1;
    platform.simPublish_ = false;
    RecordSet(*host, trace, DATA, 0, TELEPHONY_ERR_SUCCESS);
    RecordRoles(*host, trace, {0, -1, 0}, {FIRST_SIM, -1, FIRST_SIM});
    EXPECT_EQ(platform.simStoredData_, "1");
    EXPECT_TRUE(platform.TakeEffects().empty());

    ASSERT_TRUE(host->Stop());
    ASSERT_TRUE(host->Release());
    CheckUnpublished(trace);
    RecordOracleTrace(trace);
}

// SIM_TEST_FLOW_BEGIN
// id: DefaultRoleReplacement.DrainsAcceptedRoleWrite
// business: Role publication and completion during coordinated CMI Stop
// preconditions: Two active accounts, failed startup parameter read and one externally blocked Provider write
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::SetDefaultVoiceSlotId
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::SetDefaultVoiceSlotId → ISimManager ⇢ SimAssignmentService::SetDefaultRole
// test_doubles: Controlled role Provider, RIL bootstrap and notification port
// assertions: Concurrent reads observe previous roles, Stop seals admission, admitted write finishes before release
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::SetDefaultVoiceSlotId | role_assignment/assignment_service.cpp#SimAssignmentService::SetDefaultRole
// coverage_boundary: In-process replacement and synchronous role Provider completion
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(DefaultRoleReplacement, DrainsAcceptedRoleWrite)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->StartDefaultRoles(-1));
    auto &platform = host->RolePlatform();
    EXPECT_EQ(platform.TakeEffects(),
        (RoleTrace {"parameter_read:" + std::string(DefaultRoleTestPlatform::DATA_PARAMETER)}));
    platform.BlockNextProvider();
    using namespace std::chrono_literals;
    auto write = std::async(std::launch::async, [&] { return SetRole(*host, VOICE, 1); });
    const bool providerEntered = platform.WaitForProvider(5s);
    EXPECT_TRUE(providerEntered);
    if (!providerEntered) {
        platform.ReleaseProvider();
        return;
    }
    auto voiceRead = std::async(std::launch::async, [&] { return ReadRole(*host, VOICE); });
    auto dataRead = std::async(std::launch::async, [&] { return ReadRole(*host, DATA); });
    const bool readsFinished = voiceRead.wait_for(5s) == std::future_status::ready &&
        dataRead.wait_for(5s) == std::future_status::ready;
    EXPECT_TRUE(readsFinished);
    if (!readsFinished) {
        platform.ReleaseProvider();
        return;
    }
    EXPECT_EQ(dataRead.get(), (std::array<int32_t, 3> {0, TELEPHONY_ERR_SUCCESS, FIRST_SIM}));
    EXPECT_EQ(voiceRead.get(), (std::array<int32_t, 3> {-1, TELEPHONY_ERR_SUCCESS, -1}));
    auto stop = std::async(std::launch::async, [&] { return host->Stop(); });
    EXPECT_TRUE(host->WaitForAdmissionClosed(5s));
    EXPECT_EQ(stop.wait_for(0s), std::future_status::timeout);
    EXPECT_EQ(SetRole(*host, SMS, 0), TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(ReadRole(*host, VOICE),
        (std::array<int32_t, 3> {TELEPHONY_ERR_LOCAL_PTR_NULL, TELEPHONY_ERR_LOCAL_PTR_NULL, INITIAL_OUT}));
    platform.ReleaseProvider();
    EXPECT_EQ(write.get(), TELEPHONY_ERR_SUCCESS);
    EXPECT_TRUE(stop.get());
    EXPECT_EQ(platform.simStoredVoice_, SECOND_SIM);
    const auto effects = platform.TakeEffects();
    ASSERT_EQ(effects.size(), 3u) << testing::PrintToString(effects);
    EXPECT_EQ(effects.back(), "ACCOUNT_NOTIFY");
    ASSERT_TRUE(host->Release());
    EXPECT_TRUE(host->PreviousInstanceExpired());
}

namespace {
/** @brief Records a CMI read's slot, status and out without interpreting a pending compatibility rule. */
void ObserveRole(ImsReplacementTestHost &host, RoleTrace &trace, const DefaultRoleTestRecord &role)
{
    const auto [slot, result, simId] = ReadRole(host, role);
    trace.push_back(std::string(role.simName_) + ":" + std::to_string(slot) + ":" +
        std::to_string(result) + ":" + std::to_string(simId));
}

/**
 * @brief Verifies a legal empty-slot selection independently of its subscription event.
 * @param[in] host Published role test backend.
 * @param[in,out] trace Ordered audit observations for the controlled process.
 * @param[in] slot Valid slot with no account.
 */
void ObserveEmptyDataSelection(ImsReplacementTestHost &host, RoleTrace &trace, int32_t slot)
{
    auto &platform = host.RolePlatform();
    trace.push_back("data.set:" + std::to_string(slot) + ":parameter=" + std::to_string(platform.simParameterResult_) +
        ":publication=" + (platform.simPublish_ ? "accept" : "reject"));
    const auto result = SetRole(host, DATA, slot);
    EXPECT_EQ(result, TELEPHONY_ERR_SUCCESS);
    RecordEffects(platform, trace);
    trace.push_back("return:" + std::to_string(result));
    const auto data = ReadRole(host, DATA);
    EXPECT_EQ(data, (std::array<int32_t, 3> {slot, TELEPHONY_ERR_FAIL, INITIAL_OUT}));
    trace.push_back("data:" + std::to_string(data[0]) + ":" + std::to_string(data[1]) + ":" +
        std::to_string(data[2]));
    EXPECT_TRUE(platform.TakeEffects().empty());
}
}

// SIM_TEST_FLOW_BEGIN
// id: DefaultRoleReplacement.ObservesEmptyCacheWithoutAccounts
// business: Observe the actual CMI Data behavior with no current account and no Legacy cache row
// preconditions: All cards absent, empty Provider, multi-slot Manager published in both ELFs
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::SetDefaultCellularDataSlotId
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::SetDefaultCellularDataSlotId → ISimManager
// test_doubles: Absent card replies, empty Provider and controlled parameter and notification ports
// assertions: Invalid slots leave the parameter untouched; legal empty slots commit memory after parameter success and failure
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::SetDefaultCellularDataSlotId
// coverage_boundary: CD-ROLE-01 and CD-ROLE-02, including no Data subscription publication from an empty cache
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(DefaultRoleReplacement, ObservesEmptyCacheWithoutAccounts)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->StartDefaultRolesWithoutAccounts());
    auto &platform = host->RolePlatform();
    RoleTrace trace;
    RecordEffects(platform, trace);
    for (const auto &role : {VOICE, SMS}) {
        EXPECT_EQ(ReadRole(*host, role), (std::array<int32_t, 3> {-1, TELEPHONY_ERR_SUCCESS, -1}));
        RecordSet(*host, trace, role, -1, TELEPHONY_ERR_NO_SIM_CARD);
    }
    EXPECT_TRUE(platform.TakeEffects().empty());
    RecordSet(*host, trace, DATA, 3, TELEPHONY_ERR_SLOTID_INVALID);
    EXPECT_EQ(platform.simStoredData_, "0");
    ObserveEmptyDataSelection(*host, trace, 1);
    EXPECT_EQ(platform.simStoredData_, "1");
    platform.simParameterResult_ = -1;
    ObserveEmptyDataSelection(*host, trace, 2);
    EXPECT_EQ(platform.simStoredData_, "1");
    ASSERT_TRUE(host->Stop());
    ASSERT_TRUE(host->Release());
    RecordOracleTrace(trace, "empty_cache_role_observation");
}

// SIM_TEST_FLOW_BEGIN
// id: DefaultRoleReplacement.ObservesEmptySlotBesideCurrentAccounts
// business: Observe Data selection and Voice/SMS defaults beside an unbound slot
// preconditions: Two current accounts and a third legal slot with no card or account
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::SetDefaultCellularDataSlotId
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::SetDefaultCellularDataSlotId → ISimManager
// test_doubles: Two synthetic cards, controlled Provider, parameter, and notification ports
// assertions: Observe Data write success/failure and announcement envelope; check Voice clear and SMS active fallback
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::SetDefaultCellularDataSlotId
// coverage_boundary: CD-ROLE-02 permits only the two Legacy undefined-identity publication envelopes
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(DefaultRoleReplacement, ObservesEmptySlotBesideCurrentAccounts)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->StartDefaultRoles());
    auto &platform = host->RolePlatform();
    RoleTrace trace;
    RecordEffects(platform, trace);
    RecordRoles(*host, trace, {0, -1, 0}, {FIRST_SIM, -1, FIRST_SIM});
    platform.simObservePlaceholderPublication_ = true;
    ObserveEmptyDataSelection(*host, trace, 2);
    EXPECT_EQ(platform.simStoredData_, "2");
    platform.simObservePlaceholderPublication_ = false;
    RecordSet(*host, trace, DATA, 1, TELEPHONY_ERR_SUCCESS);
    platform.simObservePlaceholderPublication_ = true;
    platform.simPublish_ = false;
    platform.simParameterResult_ = -1;
    ObserveEmptyDataSelection(*host, trace, 2);
    EXPECT_EQ(platform.simStoredData_, "1");
    platform.simPublish_ = true;
    for (const auto &role : {VOICE, SMS}) {
        RecordSet(*host, trace, role, 2, TELEPHONY_ERR_NO_SIM_CARD);
        RecordSet(*host, trace, role, 1, TELEPHONY_ERR_SUCCESS);
        ObserveRole(*host, trace, role);
        RecordSet(*host, trace, role, -1, TELEPHONY_ERR_SUCCESS);
        ObserveRole(*host, trace, role);
    }
    EXPECT_EQ(ReadRole(*host, VOICE), (std::array<int32_t, 3> {-1, TELEPHONY_ERR_SUCCESS, -1}));
    EXPECT_EQ(ReadRole(*host, SMS), (std::array<int32_t, 3> {0, TELEPHONY_ERR_SUCCESS, FIRST_SIM}));
    ASSERT_TRUE(host->Stop());
    ASSERT_TRUE(host->Release());
    RecordOracleTrace(trace, "placeholder_role_observation");
}

// SIM_TEST_FLOW_BEGIN
// id: DefaultRoleReplacement.ReloadsIndependentPersistedRoles
// business: Voice and SMS persist independently, and clear survives a new CMI graph over the same Provider
// preconditions: Two active account rows and an empty slot, followed by startup with no current rows
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::SetDefaultVoiceSlotId
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::SetDefaultVoiceSlotId → ISimManager ⇢ SimAssignmentService::InitializeManagerRoleProjection
// test_doubles: Retained Provider data, RIL, parameters and event outputs
// assertions: Independent writes and clears; reload preserves selected Voice and SMS, then Voice unset and SMS fallback
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::SetDefaultVoiceSlotId
// coverage_boundary: Reopened CMI graphs and the same external Provider state; in-place Target reload is tested separately
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(DefaultRoleReplacement, ReloadsIndependentPersistedRoles)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->StartDefaultRoles());
    auto &platform = host->RolePlatform();
    RoleTrace trace;
    RecordEffects(platform, trace);
    RecordRoles(*host, trace, {0, -1, 0}, {FIRST_SIM, -1, FIRST_SIM});
    RecordSet(*host, trace, VOICE, 0, TELEPHONY_ERR_SUCCESS);
    RecordSet(*host, trace, SMS, 1, TELEPHONY_ERR_SUCCESS);
    ASSERT_TRUE(host->Stop());
    ASSERT_TRUE(host->Release());
    ASSERT_NO_FATAL_FAILURE(host->Start());
    RecordEffects(platform, trace);
    RecordRoles(*host, trace, {0, 0, 1}, {FIRST_SIM, FIRST_SIM, SECOND_SIM});

    RecordSet(*host, trace, VOICE, -1, TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(ReadRole(*host, SMS), (std::array<int32_t, 3> {1, TELEPHONY_ERR_SUCCESS, SECOND_SIM}));
    RecordSet(*host, trace, SMS, -1, TELEPHONY_ERR_SUCCESS);
    ASSERT_TRUE(host->Stop());
    ASSERT_TRUE(host->Release());
    ASSERT_NO_FATAL_FAILURE(host->Start());
    RecordEffects(platform, trace);
    RecordRoles(*host, trace, {0, -1, 0}, {FIRST_SIM, -1, FIRST_SIM});

    ASSERT_TRUE(host->Stop());
    ASSERT_TRUE(host->Release());
    platform.simStartWithoutAccounts_ = true;
    ASSERT_NO_FATAL_FAILURE(host->Start());
    RecordEffects(platform, trace);
    for (const auto &role : {VOICE, SMS}) {
        EXPECT_EQ(ReadRole(*host, role), (std::array<int32_t, 3> {-1, TELEPHONY_ERR_SUCCESS, -1}));
        ObserveRole(*host, trace, role);
    }
    ASSERT_TRUE(host->Stop());
    ASSERT_TRUE(host->Release());
    RecordOracleTrace(trace, "role_provider_reload_observation");
}
}
