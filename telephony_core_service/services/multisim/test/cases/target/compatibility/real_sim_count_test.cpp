// SPDX-License-Identifier: Apache-2.0
#include "infrastructure/compatibility/api/real_sim_count_query.h"
#include "../../shared/real_sim_count_scenario.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
using OHOS::Telephony::MultiSim::RealSimCountHostPort;
using OHOS::Telephony::MultiSim::RealSimCountQuery;

class RecordingRealSimCountHostPort final : public RealSimCountHostPort {
public:
    int32_t ReadLegacyRealSimCount() override
    {
        ++reads;
        return count;
    }

    int32_t count = 0;
    unsigned reads = 0;
};

TEST(TargetRealSimCount, ThirdSlotVisibilityFollowsCaller)
{
    RecordingRealSimCountHostPort source;
    RealSimCountQuery query(source);
    SimGuard::ExerciseRealSimCountForCaller([&](int32_t count, bool mayAccessThirdSlot) {
        source.count = count;
        const auto before = source.reads;
        const auto visibleCount = query.ReadForCaller(mayAccessThirdSlot);
        EXPECT_EQ(source.reads, before + 1);
        return visibleCount;
    });
}
}
} // namespace OHOS::Telephony::MultiSim::Test
