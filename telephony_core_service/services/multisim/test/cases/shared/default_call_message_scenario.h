/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef SIM_TEST_DEFAULT_CALL_MESSAGE_SCENARIO_H
#define SIM_TEST_DEFAULT_CALL_MESSAGE_SCENARIO_H

#include <vector>
#include <gtest/gtest.h>
#include "telephony_errors.h"

namespace SimGuard {
/** @brief Captures results that a backend-specific wrapper returns to its test. */
struct DefaultCallMessageResult {
    int simSelected_;
    int simCleared_;
    int simClearResult_;
};

/**
 * @brief Runs the shared default voice/SMS selection Oracle.
 *
 * Callbacks isolate provider and publication controls. The scenario fixes
 * failure ordering, unchanged-slot behavior, and the Legacy/Target clear result.
 *
 * @param[in] setRole Executes role selection or clearing.
 * @param[in] getSlot Reads the visible role slot.
 * @param[in] providerFailure Controls the next Provider failure.
 * @param[in] rejectPublication Controls publication rejection.
 * @param[in] clearedSlot Backend-specific slot observed after publication failure.
 * @return Selected, cleared, and clear-result observations for the caller.
 */
template<class SetRole, class GetSlot, class SetProviderFailure, class RejectPublication>
DefaultCallMessageResult ExerciseDefaultCallMessage(SetRole setRole, GetSlot getSlot,
    SetProviderFailure providerFailure, RejectPublication rejectPublication, int clearedSlot)
{
    using OHOS::Telephony::TELEPHONY_ERR_DATABASE_WRITE_FAIL;
    using OHOS::Telephony::TELEPHONY_ERR_PUBLISH_BROADCAST_FAIL;
    using OHOS::Telephony::TELEPHONY_ERR_SLOTID_INVALID;
    using OHOS::Telephony::TELEPHONY_ERR_SUCCESS;
    EXPECT_EQ(setRole(100), TELEPHONY_ERR_SLOTID_INVALID);
    EXPECT_EQ(setRole(1), TELEPHONY_ERR_SUCCESS);
    const int selected = getSlot();
    EXPECT_EQ(selected, 1);
    EXPECT_EQ(setRole(1), TELEPHONY_ERR_SUCCESS);
    providerFailure(true);
    EXPECT_EQ(setRole(-1), TELEPHONY_ERR_DATABASE_WRITE_FAIL);
    EXPECT_EQ(getSlot(), 1);
    providerFailure(false);
    rejectPublication();
    const int clearResult = setRole(-1);
    EXPECT_EQ(clearResult, TELEPHONY_ERR_PUBLISH_BROADCAST_FAIL);
    const int cleared = getSlot();
    EXPECT_EQ(cleared, clearedSlot);
    EXPECT_EQ(setRole(-1), TELEPHONY_ERR_SUCCESS);
    return {selected, cleared, clearResult};
}

/**
 * @brief Returns the expected Provider write sequence for a selected SIM.
 *
 * @param[in] selectedSim Persisted identity written for a selected role.
 * @return Ordered Provider integer writes expected by the scenario.
 */
inline std::vector<int> DefaultCallMessageWrites(int selectedSim)
{
    return {selectedSim, selectedSim, 0, 0, 0};
}
} // namespace SimGuard

#endif // SIM_TEST_DEFAULT_CALL_MESSAGE_SCENARIO_H
