// SPDX-License-Identifier: Apache-2.0
#include "infrastructure/compatibility/api/real_sim_count_query.h"
#include "../../shared/real_sim_count_scenario.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
using OHOS::Telephony::MultiSim::SimRealCountHostPort;
using OHOS::Telephony::MultiSim::SimRealCountQuery;

/** @brief Counts Legacy Host reads while returning a test-controlled raw SIM count. */
class RecordingRealSimCountHostPort final : public SimRealCountHostPort {
public:
    int32_t ReadLegacyRealSimCount() override
    {
        ++simReads_;
        return simCount_;
    }

    int32_t simCount_ = 0;
    unsigned simReads_ = 0;
};

// SIM_TEST_FLOW_BEGIN
// id: TargetRealSimCount.ThirdSlotVisibilityFollowsCaller
// business: 第三槽可见性投影 / Third Slot Visibility Follows Caller
// preconditions: 分别传入有无第三槽可见性的调用者和不同原始槽数
// level: component_integration
// entry_type: direct_component
// production_entry: SimRealCountQuery::ReadForCaller
// production_source: infrastructure/compatibility/api/real_sim_count_query.cpp
// call_chain: SimRealCountQuery::ReadForCaller
// test_doubles: RecordingRealSimCountHostPort → SimRealCountHostPort
// assertions: 读取次数逐次加一，参数化约定验证第三槽对普通调用者的裁剪及特权调用者的完整槽数
// breakpoints: infrastructure/compatibility/api/real_sim_count_query.cpp#SimRealCountQuery::ReadForCaller
// coverage_boundary: 调用者鉴权来源、Core/EXT 原始槽数、产品入口
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetRealSimCount, ThirdSlotVisibilityFollowsCaller)
{
    RecordingRealSimCountHostPort source;
    SimRealCountQuery query(source);
    SimGuard::ExerciseRealSimCountForCaller([&](int32_t count, bool mayAccessThirdSlot) {
        source.simCount_ = count;
        const auto before = source.simReads_;
        const auto visibleCount = query.ReadForCaller(mayAccessThirdSlot);
        EXPECT_EQ(source.simReads_, before + 1);
        return visibleCount;
    });
}
}
} // namespace OHOS::Telephony::MultiSim::Test
