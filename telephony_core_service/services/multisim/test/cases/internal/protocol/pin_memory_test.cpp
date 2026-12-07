#include "sim_protocol_test.h"
#include "internal/host/pin_memory_spy.h"
namespace SimGuard {
/**
 * @brief Characterizes the Legacy PIN credential hook without changing it.
 *
 * Teardown drains/destroys the production object graph before restoring the
 * external callback pointer, preventing callbacks from crossing fixture lifetime.
 */
class PinMemoryContract : public SimTest {
protected:
    StateProtocol simProtocol_{*this};
    std::unique_ptr<PinMemorySpy> simSpy_;
    void SetUp() override
    {
        SimTest::SetUp();
        simSpy_ = std::make_unique<PinMemorySpy>();
    }
    void TearDown() override
    {
        // Drain/destroy the real SUT before restoring its external callback pointer.
        SimTest::TearDown();
        simSpy_.reset();
    }
};

TEST_F(PinMemoryContract, PinSuccessUsesOriginalSlotIdentityAndCredential)
{
    simProtocol_.Start(2);
    simProtocol_.Change(0, {State::Ready, CardKind::Sim, "synthetic-other-card"});
    simProtocol_.Change(1, {State::Locked, CardKind::Usim, "synthetic-pin-card", Lock::Pin});
    simSpy_->Expect(1, "synthetic-pin-card", PinOperationType::PIN_ENABLE, "1234");
    const auto wrong = simProtocol_.UnlockPin(1, "0000");
    EXPECT_EQ(wrong.simResult_, Unlock::Incorrect);
    simSpy_->Assert(0);
    const auto correct = simProtocol_.UnlockPin(1, "1234");
    EXPECT_EQ(correct.simError_, 0);
    EXPECT_EQ(correct.simResult_, Unlock::Ok);
    simSpy_->Assert(1);
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Ready, CardKind::Sim);
}

TEST_F(PinMemoryContract, PukSuccessUsesNewPinAndPinAlterOperation)
{
    simProtocol_.Start(1);
    simProtocol_.Change(0, {State::Locked, CardKind::Usim, "synthetic-puk-card", Lock::Puk});
    simSpy_->Expect(0, "synthetic-puk-card", PinOperationType::PIN_ALTER, "2468");
    const auto wrong = simProtocol_.UnlockPuk(0, "2468", "00000000");
    EXPECT_EQ(wrong.simResult_, Unlock::Incorrect);
    simSpy_->Assert(0);
    const auto correct = simProtocol_.UnlockPuk(0, "2468", "12345678");
    EXPECT_EQ(correct.simError_, 0);
    EXPECT_EQ(correct.simResult_, Unlock::Ok);
    simSpy_->Assert(1); // Neither the PUK nor a prior PIN may be forwarded as the new PIN.
}

TEST_F(PinMemoryContract, FailedPinDoesNotPublishMemoryHook)
{
    simProtocol_.Start(1);
    simProtocol_.Change(0, {State::Locked, CardKind::Usim, "synthetic-failed-card", Lock::Pin});
    simSpy_->Expect(0, "synthetic-failed-card", PinOperationType::PIN_ENABLE, "1234");
    simProtocol_.FailPin(true);
    const auto failed = simProtocol_.UnlockPin(0, "1234");
    EXPECT_NE(failed.simError_, 0);
    EXPECT_EQ(failed.simResult_, Unlock::Failure);
    simSpy_->Assert(0);
}

TEST_F(PinMemoryContract, RemovalUsesAbsentResponseIdentityWithoutCredential)
{
    simProtocol_.Start(2);
    simProtocol_.Change(1, {State::Locked, CardKind::Usim, "synthetic-removed-card", Lock::Pin});
    // Current production updates iccid_ from the absent RIL response before the
    // hook. This characterizes its empty identity; it does not approve an asset
    // cleanup policy or claim the previous card identity survives removal.
    simSpy_->Expect(1, "", PinOperationType::SIM_ABSENT, "");
    simProtocol_.Change(1, {});
    simSpy_->Assert(1);
    EXPECT_TRUE(simProtocol_.Observe().simCards_.at(1).simIccid_.empty());
    ExpectCard(simProtocol_.Observe().simCards_.at(1), 1, State::Absent, CardKind::Unknown);
}
}
