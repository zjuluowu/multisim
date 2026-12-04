#include <algorithm>
#include <gtest/gtest.h>

#include "role_assignment/primary/primary_switch_plan.h"

using namespace OHOS::Telephony::MultiSim;

// SIM_TEST_FLOW_BEGIN
// id: TargetArchitecture.C0PrimaryPlanUsesNoDeviceSwitch
// business: Primary C0 计划 / C0 Primary Plan Uses No Device Switch
// preconditions: 无设备切换的已主卡观察
// level: production_function_unit
// entry_type: direct_function
// production_entry: PlanPrimarySwitch
// production_source: role_assignment/primary/primary_switch_plan.cpp
// call_chain: PlanPrimarySwitch
// test_doubles: 无
// assertions: EXPECT_EQ(plan->onDeviceSuccess.back(), SimPrimaryAction::ReturnOriginalResult) | EXPECT_EQ(std::count(plan->onDeviceSuccess.begin(), plan->onDeviceSuccess.end(), SimPrimaryAction::ExecuteThreePhase), 0)
// breakpoints: role_assignment/primary/primary_switch_plan.cpp#PlanPrimarySwitch
// coverage_boundary: 计划纯函数，不运行 Assignment 或设备
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetArchitecture, C0PrimaryPlanUsesNoDeviceSwitch)
{
    const SimSlotDescriptor target {SimSlotId {1}, SimEndpointKind::Physical, 0,
        SimRadioDomainId {"modem-0"}, SimVisibilityClass::Ordinary, false};
    const auto plan = PlanPrimarySwitch({target, true, false, true, false});
    ASSERT_TRUE(plan.has_value());
    EXPECT_EQ(plan->simMode_, SimPrimarySwitchMode::AlreadyPrimary);
    EXPECT_EQ(plan->simParameterWrite_, SimParameterWritePosition::WithoutDevice);
    EXPECT_TRUE(plan->simFollowWithDefaultData_);
    EXPECT_EQ(plan->simBeforeDevice_,
        (std::vector<SimPrimaryAction> {SimPrimaryAction::ValidateOrdinaryGuards}));
    EXPECT_EQ(plan->simOnDeviceSuccess_.front(), SimPrimaryAction::WritePrimaryParameters);
    EXPECT_EQ(plan->simOnDeviceSuccess_.back(), SimPrimaryAction::ReturnOriginalResult);
    EXPECT_EQ(std::count(plan->simOnDeviceSuccess_.begin(), plan->simOnDeviceSuccess_.end(),
        SimPrimaryAction::ExecuteThreePhase), 0);
}
