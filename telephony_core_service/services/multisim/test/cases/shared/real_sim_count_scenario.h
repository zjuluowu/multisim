// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>
#include <gtest/gtest.h>
#include <string>

namespace SimGuard {
template<typename Read>
void ExerciseRealSimCountForCaller(Read read)
{
    std::string observed;
    const auto expect = [&](int32_t count, bool mayAccessThirdSlot, int32_t expected) {
        const auto visible = read(count, mayAccessThirdSlot);
        EXPECT_EQ(visible, expected);
        if (!observed.empty()) { observed += ','; }
        observed += std::to_string(visible);
    };
    expect(3, false, 2);
    expect(3, true, 3);
    expect(3, false, 2);  // Consecutive callers must each see their own capability.
    expect(0, false, 0);
    expect(2, false, 2);
    expect(-31, false, -31);
    expect(5, false, 5);  // Vendor values outside the exact three-slot case pass through.
    testing::Test::RecordProperty("real_sim_count_observation", "{\"visible_counts\":[" + observed + "]}");
}
}
