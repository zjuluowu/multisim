#include "sim_protocol_test.h"
#include "shared/unlock_puk_scenario.h"
#include <future>
namespace SimGuard {
/**
 * @brief Fixture for protocol-driven session, callback, and recreation scenarios.
 *
 * Teardown may control retained replies, so each test must finish or explicitly
 * stop pending protocol work before returning to the ordinary SimTest cleanup.
 */
class SessionLifecycle : public SimTest {
protected:
    StateProtocol simProtocol_{*this};
    void ObservePending(int slots)
    {
        auto actual = simProtocol_.Observe();
        ASSERT_EQ(actual.simCards_.size(), static_cast<size_t>(slots));
        RecordProperty("pending_state_policy", "C observation only; no initial/restart state policy frozen");
    }
    void RespondFor(int slot)
    {
        ASSERT_GT(simProtocol_.RespondMatching([slot](int target, const DeviceCard &) { return target == slot; }), 0u);
        simProtocol_.Settle();
    }
    int RefreshToLocked()
    {
        simProtocol_.Start(1); simProtocol_.Change(0, {State::Ready, CardKind::Usim, "refresh-A"});
        simProtocol_.DeviceChange(0, {State::Locked, CardKind::Usim, "refresh-A", Lock::Puk}); simProtocol_.Settle();
        auto revision = simProtocol_.StatusRevision();
        auto refreshed = std::async(std::launch::async, [&] { return simProtocol_.Refresh(0); });
        EXPECT_TRUE(simProtocol_.AwaitStatusAfter(revision));
        simProtocol_.Complete();
        const auto result = refreshed.get();
        RecordProperty("raw_refresh_return", result);
        simProtocol_.Observe("explicit-refresh-completed");
        return result;
    }
};
struct FinishHeldPin {
    StateProtocol &simProtocol_;
    ~FinishHeldPin() { simProtocol_.ReleasePin(); }
};
TEST_F(SessionLifecycle, INIT_001_SingleEnumeration)
{
    simProtocol_.Start(1); ObservePending(1); simProtocol_.Observe("initialized-without-card-response");
    simProtocol_.Change(0, {State::Ready, CardKind::Usim, "init-A"});
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Ready, CardKind::Usim);
}
TEST_F(SessionLifecycle, INIT_002_MissingRilThenRecreate)
{
    simProtocol_.StartWithRil(1, false); ObservePending(1); simProtocol_.Observe("ril-unavailable");
    simProtocol_.Recreate(true); ObservePending(1);
    simProtocol_.Change(0, {State::Locked, CardKind::Sim, "init-B", Lock::Pin});
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Locked, CardKind::Sim);
}
TEST_F(SessionLifecycle, INIT_DUAL_002_ReversedEnumeration)
{
    simProtocol_.Start(2); ObservePending(2);
    simProtocol_.DeviceChange(0, {State::Ready, CardKind::Usim, "dual-A"});
    simProtocol_.DeviceChange(1, {State::Locked, CardKind::Sim, "dual-B", Lock::Puk});
    simProtocol_.Settle(); RespondFor(1); simProtocol_.Observe("second-slot-response-first");
    auto partial = simProtocol_.Observe();
    ExpectCard(partial.simCards_.at(1), 1, State::Locked, CardKind::Sim);
    simProtocol_.Complete(); simProtocol_.Observe("both-enumerated");
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Ready, CardKind::Usim);
}
TEST_F(SessionLifecycle, CALLBACK_002_MalformedThenRecovery)
{
    simProtocol_.Start(1); simProtocol_.NextStatus(StatusFault::Malformed);
    simProtocol_.DeviceChange(0, {State::Ready, CardKind::Usim, "callback-A"});
    simProtocol_.Complete(); ObservePending(1); simProtocol_.Observe("malformed-status");
    RecordProperty("injected_fault", "wrong typed RIL response payload");
    simProtocol_.Notify(0); simProtocol_.Complete(); simProtocol_.Observe("valid-status-recovery");
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Ready, CardKind::Usim);
}
TEST_F(SessionLifecycle, CALLBACK_003_DroppedThenRecovery)
{
    simProtocol_.Start(1); simProtocol_.NextStatus(StatusFault::Drop);
    simProtocol_.DeviceChange(0, {State::Locked, CardKind::Usim, "callback-B", Lock::Puk});
    simProtocol_.Complete(); ObservePending(1); simProtocol_.Observe("status-response-not-delivered");
    RecordProperty("injected_fault", "RIL response dropped; no timeout-policy assertion");
    simProtocol_.Notify(0); simProtocol_.Complete(); simProtocol_.Observe("new-status-response");
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Locked, CardKind::Usim);
}
TEST_F(SessionLifecycle, PUK_002_WrongThenSuccessfulUnlock)
{
    simProtocol_.Start(1); simProtocol_.Change(0, {State::Locked, CardKind::Usim, "puk-A", Lock::Puk});
    simProtocol_.SetPukRemaining(7);
    ExerciseWrongThenSuccessfulPuk([&](const char *newPin, const char *puk) {
        return simProtocol_.UnlockPuk(0, newPin, puk);
    }, [&] { ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Locked, CardKind::Usim); });
    simProtocol_.Change(0, {State::Ready, CardKind::Usim, "puk-A"});
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Ready, CardKind::Usim);
}
TEST_F(SessionLifecycle, REFRESH_001_ExplicitStatusQuery)
{
    RefreshToLocked(); // The return-code contract is checked separately in DEFECT_005.
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Locked, CardKind::Usim);
}
TEST_F(SessionLifecycle, RECREATE_001_DualCardReenumeration)
{
    simProtocol_.Start(2);
    simProtocol_.Change(0, {State::Ready, CardKind::Usim, "restart-A"});
    simProtocol_.Change(1, {State::Locked, CardKind::Sim, "restart-B", Lock::Pin});
    simProtocol_.Recreate(); ObservePending(2); simProtocol_.Observe("new-real-SUT-before-enumeration");
    // Observe the first request before notifying the other slot. Both replies
    // remain pending until Complete, while the fixture fixes the request order.
    simProtocol_.Notify(1);
    simProtocol_.Settle();
    ASSERT_EQ(simProtocol_.Pending(), 1u);
    simProtocol_.Notify(0);
    simProtocol_.Complete(); simProtocol_.Observe("reenumerated-device-facts");
    auto actual = simProtocol_.Observe();
    ExpectCard(actual.simCards_.at(0), 0, State::Ready, CardKind::Usim);
    ExpectCard(actual.simCards_.at(1), 1, State::Locked, CardKind::Sim);
    RecordProperty("persistence_scope", "external card facts; no Provider/DB recovery claim");
}
TEST_F(SessionLifecycle, RECREATE_002_ReplacementWhileStopped)
{
    simProtocol_.Start(1); simProtocol_.Change(0, {State::Ready, CardKind::Usim, "old-card"}); simProtocol_.Stop();
    // Hardware changes while the host is down; no delivery to a dead receiver.
    simProtocol_.ChangeWhileStopped(0, {State::Locked, CardKind::Sim, "new-card", Lock::Puk});
    simProtocol_.Recreate(); ObservePending(1);
    simProtocol_.Notify(0); simProtocol_.Complete(); simProtocol_.Observe("new-card-after-real-recreation");
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Locked, CardKind::Sim);
}
TEST_F(SessionLifecycle, DUAL_002_PinWhileOtherCardRemoved)
{
    simProtocol_.Start(2);
    simProtocol_.Change(0, {State::Locked, CardKind::Usim, "async-A", Lock::Pin});
    simProtocol_.Change(1, {State::Ready, CardKind::Sim, "async-B"});
    simProtocol_.NextPin(PinFault::Hold);
    auto unlocked = std::async(std::launch::async, [&] { return simProtocol_.UnlockPin(0, "1234"); });
    FinishHeldPin release{simProtocol_}; ASSERT_TRUE(simProtocol_.AwaitHeldPin());
    simProtocol_.Change(1, {}); simProtocol_.ReleasePin(); EXPECT_EQ(unlocked.get().simResult_, Unlock::Ok);
    simProtocol_.Notify(0); simProtocol_.Complete(); simProtocol_.Observe("unlock-and-other-removal-completed");
    auto actual = simProtocol_.Observe();
    ExpectCard(actual.simCards_.at(0), 0, State::Ready, CardKind::Usim);
    ExpectCard(actual.simCards_.at(1), 1, State::Absent, CardKind::Unknown);
}
TEST_F(SessionLifecycle, DEFECT_002_ReadyReplyFromReplacedCard)
{
    simProtocol_.Start(1); simProtocol_.Change(0, {State::Ready, CardKind::Usim, "old-card"});
    simProtocol_.Notify(0); simProtocol_.Settle(); ASSERT_GT(simProtocol_.Pending(), 0u);
    simProtocol_.DeviceChange(0, {}); simProtocol_.Settle();
    ASSERT_GT(simProtocol_.RespondMatching([](int slot, const DeviceCard &c) { return slot == 0 && c.simState_ == State::Absent; }), 0u);
    simProtocol_.Settle();
    simProtocol_.DeviceChange(0, {State::Locked, CardKind::Sim, "new-card", Lock::Pin}); simProtocol_.Settle();
    ASSERT_GT(simProtocol_.RespondMatching([](int slot, const DeviceCard &c) { return slot == 0 && c.simIccid_ == "new-card"; }), 0u);
    simProtocol_.Settle(); simProtocol_.Observe("replacement-card-locked");
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Locked, CardKind::Sim);
    ASSERT_GT(simProtocol_.RespondAll(), 0u); simProtocol_.Complete(); simProtocol_.Observe("old-card-ready-response");
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Locked, CardKind::Sim);
}
TEST_F(SessionLifecycle, DEFECT_003_GenericRilErrorIsNotWrongPassword)
{
    simProtocol_.Start(1); simProtocol_.Change(0, {State::Locked, CardKind::Usim, "error-A", Lock::Pin});
    simProtocol_.NextPin(PinFault::GenericTransportError);
    auto actual = simProtocol_.UnlockPin(0, "1234");
    RecordProperty("observed_error", actual.simError_);
    RecordProperty("observed_unlock_result", static_cast<int>(actual.simResult_));
    EXPECT_NE(actual.simError_, 0); EXPECT_EQ(actual.simResult_, Unlock::Failure);
    simProtocol_.Observe("generic-error-without-password-decision");
}
TEST_F(SessionLifecycle, DEFECT_004_PinReplyFromReplacedCard)
{
    simProtocol_.Start(1); simProtocol_.Change(0, {State::Locked, CardKind::Usim, "old-card", Lock::Pin});
    simProtocol_.NextPin(PinFault::Hold);
    auto unlocked = std::async(std::launch::async, [&] { return simProtocol_.UnlockPin(0, "1234"); });
    FinishHeldPin release{simProtocol_}; ASSERT_TRUE(simProtocol_.AwaitHeldPin());
    simProtocol_.Change(0, {}); simProtocol_.Change(0, {State::Locked, CardKind::Sim, "new-card", Lock::Pin});
    simProtocol_.ReleasePin(); auto oldResult = unlocked.get();
    RecordProperty("old_request_result", static_cast<int>(oldResult.simResult_));
    simProtocol_.Observe("old-pin-result-after-card-replacement");
    ExpectCard(simProtocol_.Observe().simCards_.at(0), 0, State::Locked, CardKind::Sim);
}
TEST_F(SessionLifecycle, DEFECT_005_RefreshReturnContractConflict)
{
    // Client header promises TELEPHONY_SUCCESS; real delegate returns a SimState integer.
    // Regression: refresh returns the documented success code, not a state enum.
    EXPECT_EQ(RefreshToLocked(), 0) << "core_service_client.h RefreshSimState @return contract";
}
}
