/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef SIM_TEST_SHOW_NUMBER_SCENARIO_H
#define SIM_TEST_SHOW_NUMBER_SCENARIO_H

#include <cstddef>
#include <string>
#include <gtest/gtest.h>
#include "telephony_errors.h"

namespace SimGuard {
inline constexpr char kStoredPhoneNumber[] = "555123";
inline constexpr char16_t kStoredDisplayNumber[] = u"555123";

/** @brief Observations retained after the failed-write show-number Oracle. */
struct FailedShowNumberResult {
    int simWriteResult_;
    int simReadResult_;
    std::size_t simCommands_;
    std::u16string simNumber_;
};

/**
 * @brief Checks that a failed show-number write neither repeats nor loses data.
 *
 * @p set and @p get use backend entry points; @p count observes the device
 * command count. The shared scenario owns the error, fallback, and command
 * ordering expectations.
 *
 * @param[in] set Executes the failing show-number write.
 * @param[in] get Executes the fallback account read.
 * @param[in] count Returns the number of issued device commands.
 * @param[out] result Retains write/read results, command count, and fallback data.
 */
template<class Set, class Get, class CountCommands>
void ExerciseFailedShowNumber(Set set, Get get, CountCommands count, FailedShowNumberResult &result)
{
    ASSERT_NO_FATAL_FAILURE(set(1, u"555999", result.simWriteResult_));
    EXPECT_EQ(result.simWriteResult_, OHOS::Telephony::TELEPHONY_ERR_FAIL);
    result.simCommands_ = count();
    EXPECT_EQ(result.simCommands_, 1u);
    ASSERT_NO_FATAL_FAILURE(get(1, result.simNumber_, result.simReadResult_));
    EXPECT_EQ(result.simReadResult_, OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(result.simNumber_, kStoredDisplayNumber);
}
} // namespace SimGuard

#endif // SIM_TEST_SHOW_NUMBER_SCENARIO_H
