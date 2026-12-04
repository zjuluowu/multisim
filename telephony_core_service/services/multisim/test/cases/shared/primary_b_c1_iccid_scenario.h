/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef SIM_TEST_PRIMARY_B_C1_ICCID_SCENARIO_H
#define SIM_TEST_PRIMARY_B_C1_ICCID_SCENARIO_H

#include <cstdint>

namespace SimGuard {
struct IccidEfContract {
    const char *simRawEf_;
    const char *simFull_;
    const char *simDecimal_;
};

inline constexpr IccidEfContract kIccidEfContracts[] {
    {"980000000000000000F1", "8900000000000000001F", "8900000000000000001"},
    {"980000000000000000F2", "8900000000000000002F", "8900000000000000002"},
};

template<class Exercise>
void ExerciseIccidEfContract(Exercise exercise)
{
    for (const auto &contract : kIccidEfContracts) {
        exercise(contract.simRawEf_, contract.simFull_, contract.simDecimal_);
    }
}

template<class Verify>
void ExercisePrimaryAsyncReplyGate(Verify verify)
{
    verify(false, false); // device reply not yet accepted
    verify(true, true);   // original receipt and visible role commit together
}

template<class Verify>
void ExerciseC1PhaseOrder(Verify verify)
{
    verify(1u);
    verify(2u);
    verify(4u);
}
} // namespace SimGuard

#endif // SIM_TEST_PRIMARY_B_C1_ICCID_SCENARIO_H
