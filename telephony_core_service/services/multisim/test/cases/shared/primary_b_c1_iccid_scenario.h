/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef SIM_TEST_PRIMARY_B_C1_ICCID_SCENARIO_H
#define SIM_TEST_PRIMARY_B_C1_ICCID_SCENARIO_H

#include <cstdint>

namespace SimGuard {
/** @brief Raw ICCID EF and the two required projections of the same identity. */
struct IccidEfContract {
    const char *simRawEf_;
    const char *simFull_;
    const char *simDecimal_;
};

inline constexpr IccidEfContract kIccidEfContracts[] {
    {"980000000000000000F1", "8900000000000000001F", "8900000000000000001"},
    {"980000000000000000F2", "8900000000000000002F", "8900000000000000002"},
};

/**
 * @brief Exercises every approved raw/full/decimal ICCID contract example.
 *
 * @param[in] exercise Checks one raw/full/decimal ICCID tuple.
 */
template<class Exercise>
void ExerciseIccidEfContract(Exercise exercise)
{
    for (const auto &contract : kIccidEfContracts) {
        exercise(contract.simRawEf_, contract.simFull_, contract.simDecimal_);
    }
}

/**
 * @brief Checks that an asynchronous Primary result is invisible before receipt.
 *
 * @param[in] verify Checks receipt and visible-role states at one gate.
 */
template<class Verify>
void ExercisePrimaryAsyncReplyGate(Verify verify)
{
    verify(false, false); // device reply not yet accepted
    verify(true, true);   // original receipt and visible role commit together
}

/**
 * @brief Checks the native C1 CHECK, UPDATE, and COMPLETE order.
 *
 * @param[in] verify Checks one phase-set bitmask in execution order.
 */
template<class Verify>
void ExerciseC1PhaseOrder(Verify verify)
{
    verify(1u);
    verify(2u);
    verify(4u);
}
} // namespace SimGuard

#endif // SIM_TEST_PRIMARY_B_C1_ICCID_SCENARIO_H
