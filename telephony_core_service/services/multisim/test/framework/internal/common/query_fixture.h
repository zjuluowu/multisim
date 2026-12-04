// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <gtest/gtest.h>
#include <cstdlib>
namespace SimHost {
struct QueryInput { const char *simName_; const char *simConfigured_; const char *simVendor_; };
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
