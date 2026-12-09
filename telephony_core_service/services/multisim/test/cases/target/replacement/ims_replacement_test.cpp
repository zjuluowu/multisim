// SPDX-License-Identifier: Apache-2.0
/** @file Common read-only IMS replacement scenario linked to each real Host configuration. */

#include <gtest/gtest.h>
#include <sstream>

#include "core_manager_inner.h"
#include "telephony_errors.h"
#include "../../internal/replacement/ims_replacement_test_host.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr int32_t INITIAL_OUTPUT = 907;
constexpr auto BOUND_ICCID = "8900000000000000001";

/**
 * @brief Calls the common production consumer and appends the observed result and Provider read delta.
 * @param[in] slotId Legacy slot identifier passed to CMI.
 * @param[in] host Host retaining Provider observations.
 * @param[in,out] trace Ordered JSON tuples of slot, initial out, result, final out and query count.
 * @param[in] expected Legacy result and output after the call.
 * @param[in] expectedReads Exact Provider ICCID predicates expected in this call.
 */
void CheckQuery(int32_t slotId, const ImsReplacementTestHost &host, std::ostringstream &trace,
    std::pair<int32_t, int32_t> expected, const std::vector<std::string> &expectedReads)
{
    const auto before = host.simProviderReads_.size();
    int32_t preference = INITIAL_OUTPUT;
    const auto result = CoreManagerInner::GetInstance().QueryImsSwitch(slotId, preference);
    EXPECT_EQ(result, expected.first);
    EXPECT_EQ(preference, expected.second);
    const auto &reads = host.simProviderReads_;
    ASSERT_GE(reads.size(), before);
    EXPECT_EQ((std::vector<std::string>(reads.begin() + before, reads.end())), expectedReads);
    trace << '[' << slotId << ',' << INITIAL_OUTPUT << ',' << result << ',' << preference << ','
          << reads.size() - before << ']';
}

// SIM_TEST_FLOW_BEGIN
// id: ImsReplacement.QueryThroughCoreManagerInner
// business: Real CMI consumer replacement for IMS preference reads
// preconditions: One authoritative SIM graph per ELF, slot 1 bound and slot 0 unbound
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::QueryImsSwitch
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::QueryImsSwitch → ISimManager::QueryImsSwitch ⇢ SimTopologyService::QueryImsPreference
// test_doubles: External Provider, account startup facts, Radio, scheduler and system parameters
// assertions: Per-call result/out, Provider ICCID and query count, exact CD-02 delta, no write side effects
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::QueryImsSwitch
// coverage_boundary: L3 Linux IMS preference read with eSIM off and serial CMI calls
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(ImsReplacement, QueryThroughCoreManagerInner)
{
    auto host = MakeImsReplacementTestHost();
    std::ostringstream common;
    CheckQuery(1, *host, common, {TELEPHONY_ERROR, INITIAL_OUTPUT}, {});
    ASSERT_NO_FATAL_FAILURE(host->Start());

    using Mode = SimGuard::ImsReadMode;
    for (const auto &[mode, value] : {std::pair {Mode::Row, 17}, {Mode::Row, -9}, {Mode::Row, -1},
        {Mode::NoRow, -1}, {Mode::Failure, -1}, {Mode::Row, 22}}) {
        host->SetProviderResponse(mode, value);
        common << ',';
        CheckQuery(1, *host, common, {TELEPHONY_ERR_SUCCESS, value}, {BOUND_ICCID});
    }
    for (int32_t invalid : {-1, 3}) {
        common << ',';
        CheckQuery(invalid, *host, common, {TELEPHONY_ERR_ARGUMENT_INVALID, INITIAL_OUTPUT}, {});
    }

    std::ostringstream unbound;
    host->SetProviderResponse(Mode::NoRow, -1);
    if (host->UsesTargetBindingPolicy()) {
        CheckQuery(0, *host, unbound, {TELEPHONY_ERROR, -1}, {});
    } else {
        CheckQuery(0, *host, unbound, {TELEPHONY_ERR_SUCCESS, -1}, {""});
    }
    ASSERT_NO_FATAL_FAILURE(host->Stop());
    common << ',';
    CheckQuery(1, *host, common, {TELEPHONY_ERR_LOCAL_PTR_NULL, INITIAL_OUTPUT}, {});
    host->ExpectReadOnly();
    RecordProperty("ims_replacement_observation",
        "{\"common\":[" + common.str() + "],\"unbound\":" + unbound.str() + "}");
}
}
}
