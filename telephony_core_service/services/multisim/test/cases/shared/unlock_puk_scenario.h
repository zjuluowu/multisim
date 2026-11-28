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
    using UnlockDecision = decltype(wrong.result);
    EXPECT_EQ(wrong.error, 0);
    EXPECT_EQ(wrong.result, UnlockDecision::Incorrect);
    EXPECT_EQ(wrong.remaining, 7);
    verifyLocked();

    const auto accepted = unlockPuk("2468", "12345678");
    EXPECT_EQ(accepted.error, 0);
    EXPECT_EQ(accepted.result, UnlockDecision::Ok);
    EXPECT_EQ(accepted.remaining, 7);
}
} // namespace SimGuard
#endif
