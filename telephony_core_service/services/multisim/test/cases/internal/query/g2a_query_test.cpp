#include "query_inputs.h"
#include <cstdlib>
#include <string>
#include <gmock/gmock.h>
#include "g2a_query_probe.h"
#include "parameter_mock.h"

/** @brief Parameterized fixture for the copied Legacy G2A query implementation. */
class G2aReadOnlyQuery : public SimHost::QueryTest {};
TEST_P(G2aReadOnlyQuery, OriginalManagerAttachment)
{
    const char *configured = std::getenv("SIM_G2A_SLOT_PARAMETER");
    ASSERT_NE(configured, nullptr);
    const int expectedConfiguration = std::atoi(configured); // exact old GetRealMaxSlotCount rule; not GetMaxSlotCount.
    const bool vendor = std::getenv("SIM_G2A_VENDOR_RESULT") != nullptr;
    const int expectedManager = vendor ? std::atoi(std::getenv("SIM_G2A_VENDOR_RESULT")) : expectedConfiguration;
    testing::StrictMock<SimHost::MockParameterService> parameters;
    EXPECT_CALL(parameters, Read(testing::StrEq("const.telephony.slotCount"), testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly([configured](const char *, const char *, char *value, unsigned int length) {
            return SimHost::CopyParameterValue(configured, value, length);
        });
    SimHost::ScopedParameterService installed(parameters);
    const auto seen = SimHost::ObserveReadOnlyAttachment(vendor);
    EXPECT_EQ(seen.simEmptyManagerCount_, expectedConfiguration);
    EXPECT_EQ(seen.simResetCount_, expectedConfiguration);
    EXPECT_EQ(seen.simOriginalCoreCount_, expectedManager);
    EXPECT_EQ(seen.simDirectManagerCount_, expectedManager);
    EXPECT_EQ(seen.simBindingCount_, expectedManager);
    EXPECT_EQ(seen.simAttachedCoreCount_, expectedManager);
    EXPECT_TRUE(seen.simNullBindingRejected_);
    EXPECT_TRUE(seen.simAttached_);
    EXPECT_TRUE(seen.simFailedAttach_);
    EXPECT_TRUE(seen.simManagerIdentityPreserved_);
    EXPECT_TRUE(seen.simRilIdentityPreserved_);
    EXPECT_TRUE(seen.simManagerConstructorRetainedRil_);
    EXPECT_TRUE(seen.simSameAddressDifferentControlBlockRejected_);
    EXPECT_TRUE(seen.simResetReleasedOriginalManager_);
    EXPECT_TRUE(seen.simFailedReattachClearedBinding_);
    EXPECT_TRUE(seen.simRepeatedAttachStable_);
    EXPECT_TRUE(seen.simNonNullReplacementReleasedOldManager_);
    EXPECT_TRUE(seen.simReplacementRilReleased_);
    RecordProperty("replacement_lifecycle", "null_reattach_repeat_nonnull_replace_and_release");
    if (expectedConfiguration == 0) { EXPECT_TRUE(seen.simZeroConfigurationWasReRead_); }
    if (vendor) {
        EXPECT_EQ(seen.simVendorInput_, expectedConfiguration);
        EXPECT_EQ(seen.simAttachedQueryVendorCalls_, 1); // one attached request has exactly one legacy executor.
        EXPECT_GT(seen.simVendorCalls_, 0); // execution evidence, not an exact call-count business oracle.
    }
    RecordProperty("case_id", "SIM-G2A-READ-001");
    RecordProperty("manager_kind", "production_SimManager");
    RecordProperty("manager_on_init_executed", "false");
    RecordProperty("core_init_executed", "false");
    RecordProperty("card_presence", "not_observed_or_required");
    RecordProperty("parameter", configured);
    RecordProperty("original_configuration", expectedConfiguration);
    RecordProperty("manager_result", seen.simAttachedCoreCount_);
    RecordProperty("host_attachment_initialized", "true");
    RecordProperty("original_manager_control_block", "preserved");
    RecordProperty("original_ril_control_block", "preserved");
    RecordProperty("attached_query_vendor_calls", seen.simAttachedQueryVendorCalls_);
    RecordProperty("vendor_boundary", vendor ? "explicit_test_ABI" : "not_loaded");
}

INSTANTIATE_TEST_SUITE_P(Configurations, G2aReadOnlyQuery, testing::ValuesIn(QUERY_INPUTS),
    [](const auto &info) { return info.param.simName_; });
