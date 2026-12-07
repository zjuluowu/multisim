/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef SIM_TEST_CELLULAR_SELECTION_SCENARIO_H
#define SIM_TEST_CELLULAR_SELECTION_SCENARIO_H

#include <gtest/gtest.h>
#include "telephony_errors.h"

namespace SimGuard {
inline constexpr int kRequestedCellularSlot = 1;
inline constexpr char kPrimarySlotOnePersistedIdentity[] =
    "AB2FA72FFEABDAB4E56CB9230C9A119AB236ECE269144D4E335A36E2D26558F2";

/**
 * @brief Applies the shared C0 primary-selection Oracle to both backends.
 *
 * The callbacks execute backend-specific entry points; assertions here own the
 * required result, idle state, persisted identity, and notification behavior.
 *
 * @param[in] select Executes the Primary selection.
 * @param[in] primary Checks the visible and persisted Primary identity.
 * @param[in] idle Checks that no Primary request remains active.
 * @param[in] notified Checks the original selected-slot notification.
 */
template<class Select, class CheckPrimary, class CheckIdle, class CheckNotification>
void ExerciseC0Selection(Select select, CheckPrimary primary, CheckIdle idle, CheckNotification notified)
{
    EXPECT_EQ(select(kRequestedCellularSlot), OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    idle();
    primary(kRequestedCellularSlot, kPrimarySlotOnePersistedIdentity);
    notified(kRequestedCellularSlot);
}

/**
 * @brief Verifies independent default-data selection and persisted subscription.
 *
 * This scenario intentionally checks data-role effects without coupling them
 * to the primary-role route used by each backend.
 *
 * @param[in] select Executes data-role selection.
 * @param[in] readSlot Reads the selected default-data slot.
 * @param[in] readSubscription Reads the selected subscription identity.
 * @param[in] targetSubscription Expected persisted subscription identity.
 * @param[out] result Selection result returned to the test wrapper.
 * @param[out] slot Observed selected slot.
 * @param[out] subscription Observed selected subscription.
 */
template<class Select, class ReadSlot, class ReadSubscription>
void ExerciseIndependentDataSelection(Select select, ReadSlot readSlot, ReadSubscription readSubscription,
    int targetSubscription, int &result, int &slot, int &subscription)
{
    result = select(kRequestedCellularSlot);
    EXPECT_EQ(result, OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    slot = readSlot();
    EXPECT_EQ(slot, kRequestedCellularSlot);
    EXPECT_EQ(readSubscription(subscription), OHOS::Telephony::TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(subscription, targetSubscription);
}
} // namespace SimGuard

#endif // SIM_TEST_CELLULAR_SELECTION_SCENARIO_H
