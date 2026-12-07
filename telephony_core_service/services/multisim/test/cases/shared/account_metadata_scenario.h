/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef SIM_TEST_ACCOUNT_METADATA_SCENARIO_H
#define SIM_TEST_ACCOUNT_METADATA_SCENARIO_H

#include <string>
#include <gtest/gtest.h>
#include "telephony_errors.h"

namespace SimGuard {
/**
 * @brief Runs the shared account metadata Oracle on either backend.
 *
 * The callbacks adapt Legacy and Target entry points while this scenario owns
 * the input sequence and expected return, cache, and provider-failure effects.
 *
 * @param[in] setName Backend operation that writes an account name.
 * @param[in] getName Backend operation that reads an account name.
 * @param[in] setLabel Backend operation that writes an account label.
 * @param[in] rejectWrites Control that makes subsequent Provider writes fail.
 */
template<typename SetName, typename GetName, typename SetLabel, typename RejectWrites>
void ExerciseAccountMetadata(SetName setName, GetName getName, SetLabel setLabel, RejectWrites rejectWrites)
{
    using OHOS::Telephony::TELEPHONY_ERR_ARGUMENT_INVALID;
    using OHOS::Telephony::TELEPHONY_ERR_DATABASE_WRITE_FAIL;
    using OHOS::Telephony::TELEPHONY_ERR_SUCCESS;
    EXPECT_EQ(setName(u"Host account"), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(setName(u"Host account"), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(setName(u""), TELEPHONY_ERR_SUCCESS);
    std::u16string name = u"not the cache";
    EXPECT_EQ(getName(name), TELEPHONY_ERR_SUCCESS);
    EXPECT_TRUE(name.empty());
    EXPECT_EQ(setLabel(11), TELEPHONY_ERR_ARGUMENT_INVALID);
    EXPECT_EQ(setLabel(3), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(setLabel(3), TELEPHONY_ERR_SUCCESS);
    rejectWrites();
    EXPECT_EQ(setName(u"failed"), TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    EXPECT_EQ(setLabel(4), TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    name = u"not the cache";
    EXPECT_EQ(getName(name), TELEPHONY_ERR_SUCCESS);
    EXPECT_TRUE(name.empty());
}
} // namespace SimGuard

#endif
