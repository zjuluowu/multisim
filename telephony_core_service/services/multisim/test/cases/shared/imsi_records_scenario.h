/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_TEST_IMSI_RECORDS_SCENARIO_H
#define OHOS_TELEPHONY_MULTISIM_TEST_IMSI_RECORDS_SCENARIO_H

#include <gtest/gtest.h>

namespace SimGuard {
/** @brief One EF/IMSI decode case recorded by the shared Oracle. */
struct ImsiRecordsInput {
    const char *simProperty_;
    const char *simDigits_;
    const char *simRawEf_;
};

constexpr ImsiRecordsInput IMSI_RECORDS_INPUTS[] {
    {"imsi_before_load", "", nullptr},
    {"imsi_odd", "001011234567890", "080910102143658709"},
    {"imsi_even", "00101123456789", "0801101021436587F9"},
    {"imsi_short", "001012", "04011010F2FFFFFFFF"},
};

/**
 * @brief Exercises the same IMSI record decoding cases on Legacy and Target.
 *
 * @p load installs a raw EF at the backend boundary; @p read returns the
 * production-observed digits. The scenario owns expected decoding cases.
 *
 * @param[in] load Installs one raw EF observation for the selected backend.
 * @param[in] read Returns the production-observed IMSI digits.
 */
template<typename Load, typename Read>
void ExerciseImsiRecords(Load load, Read read)
{
    for (const auto &input : IMSI_RECORDS_INPUTS) {
        SCOPED_TRACE(input.simProperty_);
        if (input.simRawEf_) { load(input); }
        const auto observed = read();
        EXPECT_EQ(observed, input.simDigits_);
        testing::Test::RecordProperty(input.simProperty_, observed);
    }
}
} // namespace SimGuard
#endif
