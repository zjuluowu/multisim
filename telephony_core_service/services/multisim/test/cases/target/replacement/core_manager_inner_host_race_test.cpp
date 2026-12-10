// SPDX-License-Identifier: Apache-2.0
/** @file Verifies that a missing Host CMI publication cannot race into a later generation. */

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <future>
#include <memory>

#include "core_manager_inner.h"
#include "../../internal/replacement/core_manager_inner_host_lifecycle.h"
#include "../../../framework/internal/host/replacement/unmigrated_sim_manager.h"
#include "telephony_errors.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr int32_t INITIAL_OUTPUT = 907;

/** @brief Counts any unexpected delegation into a concurrently published Manager. */
class RecordingCmiRaceManager final : public UnmigratedSimManager {
public:
    /** @brief Changes the output only if CMI incorrectly delegates this suspended old call. */
    int32_t QueryImsSwitch(int32_t, int32_t &preference) override
    {
        simCalls_.fetch_add(1, std::memory_order_relaxed);
        preference = 41;
        return TELEPHONY_ERR_SUCCESS;
    }

    /** @return Number of delegated CMI query calls. */
    unsigned Calls() const { return simCalls_.load(std::memory_order_relaxed); }

private:
    std::atomic<unsigned> simCalls_ {0};
};
}

// SIM_TEST_FLOW_BEGIN
// id: CoreManagerInnerCompatibility.UnpublishedQueryCannotEnterConcurrentPublication
// business: CMI Host pre-publication query isolation
// preconditions: One query classified before publication and deterministically suspended at the Host boundary
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::QueryImsSwitch
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::QueryImsSwitch
// test_doubles: deterministic Query-only Manager and one-shot Host boundary hook
// assertions: Missing publication returns the original error/out without touching CMI or the concurrently published Manager
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::QueryImsSwitch
// coverage_boundary: replacement Host publication race; default CMI code remains direct
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(CoreManagerInnerCompatibility, UnpublishedQueryCannotEnterConcurrentPublication)
{
    std::promise<void> entered;
    std::promise<void> release;
    CoreManagerInnerHostLifecycle::SetQueryBoundaryHookForTest([&entered, &release] {
        entered.set_value();
        release.get_future().wait();
    });
    int32_t preference = INITIAL_OUTPUT;
    auto query = std::async(std::launch::async, [&preference] {
        return CoreManagerInnerHostLifecycle::QueryImsSwitch(1, preference);
    });
    if (entered.get_future().wait_for(std::chrono::seconds(3)) != std::future_status::ready) {
        release.set_value();
        query.wait();
        FAIL() << "Query did not reach the deterministic pre-publication boundary";
        return;
    }

    auto manager = std::make_shared<RecordingCmiRaceManager>();
    const auto publication = CoreManagerInnerHostLifecycle::Publish(manager, nullptr);
    release.set_value();
    const auto result = query.get();
    ASSERT_NE(publication, 0u);
    EXPECT_EQ(result, TELEPHONY_ERROR);
    EXPECT_EQ(preference, INITIAL_OUTPUT);
    EXPECT_EQ(manager->Calls(), 0u);
    EXPECT_TRUE(CoreManagerInnerHostLifecycle::Close(publication, manager));
    EXPECT_TRUE(CoreManagerInnerHostLifecycle::WaitForDrain(
        publication, std::chrono::seconds(3)));
    EXPECT_TRUE(CoreManagerInnerHostLifecycle::Revoke(publication, manager));
}
}
