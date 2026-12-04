/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef SIM_TEST_UNLOCK_PUK_SCENARIO_H
#define SIM_TEST_UNLOCK_PUK_SCENARIO_H

#include <gtest/gtest.h>

namespace SimGuard {
template<class UnlockPuk, class VerifyLocked>
void ExerciseWrongThenSuccessfulPuk(UnlockPuk unlockPuk, VerifyLocked verifyLocked)
{
    const auto wrong = unlockPuk("2468", "00000000");
    using UnlockDecision = decltype(wrong.simResult_);
    EXPECT_EQ(wrong.simError_, 0);
    EXPECT_EQ(wrong.simResult_, UnlockDecision::Incorrect);
    EXPECT_EQ(wrong.simRemaining_, 7);
    verifyLocked();

    const auto accepted = unlockPuk("2468", "12345678");
    EXPECT_EQ(accepted.simError_, 0);
    EXPECT_EQ(accepted.simResult_, UnlockDecision::Ok);
    EXPECT_EQ(accepted.simRemaining_, 7);
}
} // namespace SimGuard
#endif
