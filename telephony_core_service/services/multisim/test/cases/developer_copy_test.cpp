// SPDX-License-Identifier: Apache-2.0
#include "sim_test.h"
namespace SimGuard {
TEST_F(SimTest, DualSimPinUnlockAfterWrongPin)
{
    auto a = AddCard("A", CardKind::Sim, State::Ready);
    auto b = AddCard("B", CardKind::Usim, State::Locked, Lock::Pin);
    Start();
    EXPECT_EQ(UnlockPin(b, "0000").simResult_, Unlock::Incorrect);
    ExpectCardState(b, State::Locked);
    EXPECT_EQ(UnlockPin(b, "1234").simResult_, Unlock::Ok);
    ExpectCardState(a, State::Ready);
    ExpectCardState(b, State::Ready);
    ExpectStateNotification(b, State::Ready);
}
}
