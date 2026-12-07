// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <gtest/gtest.h>
#include <cstdlib>
namespace SimHost {
/** @brief Parameterized environment inputs for read-only G2A query tests. */
struct QueryInput { const char *simName_; const char *simConfigured_; const char *simVendor_; };
/**
 * @brief Installs and cleans Host query environment variables per parameter.
 *
 * The fixture isolates test-process state and does not exercise or configure
 * a real product ParameterService.
 */
class QueryTest : public testing::TestWithParam<QueryInput> {
protected:
    void SetUp() override
    {
        setenv("SIM_G2A_SLOT_PARAMETER", GetParam().simConfigured_, 1);
        if (GetParam().simVendor_) setenv("SIM_G2A_VENDOR_RESULT", GetParam().simVendor_, 1);
        else unsetenv("SIM_G2A_VENDOR_RESULT");
    }
    void TearDown() override
    {
        unsetenv("SIM_G2A_SLOT_PARAMETER"); unsetenv("SIM_G2A_VENDOR_RESULT");
    }
};
}
