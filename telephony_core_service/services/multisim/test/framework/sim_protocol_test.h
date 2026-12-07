// SPDX-License-Identifier: Apache-2.0
#ifndef OHOS_TELEPHONY_MULTISIM_TEST_FRAMEWORK_SIM_PROTOCOL_TEST_H
#define OHOS_TELEPHONY_MULTISIM_TEST_FRAMEWORK_SIM_PROTOCOL_TEST_H
#include "sim_test.h"
#include "internal/common/observations.h"
#include "internal/common/state_assertions.h"
#include <chrono>
#include <functional>
namespace SimGuard
{
/**
 * @brief Correlates one controlled Primary protocol request.
 *
 * Values are test observations, not production transport-owner pointers.
 */
struct PrimaryRequest
{
    size_t simToken_;
    int simSlot_;
    int simSession_;
    int simPhase_;
    int simModem_;
    int simTechnology_;
};
/** @brief Reply modes that the controlled Primary transport may emit. */
enum class PrimaryReply
{
    Success,
    GenericError,
    Notify,
    Hold
};
/** @brief Selects the native direct or three-phase Primary protocol. */
enum class PrimaryPath
{
    Direct,
    ThreePhase
};
/**
 * @brief Driver for deterministic asynchronous Primary protocol tests.
 *
 * It controls request and reply scheduling through the fixture while leaving
 * production service/resource decisions intact. Callers must finish or reject
 * every retained request before teardown.
 */
class PrimaryProtocol
{
  public:
    explicit PrimaryProtocol(SimTest &test) : simTest_(test) {}
    void AutoReply(std::function<PrimaryReply(const PrimaryRequest &)> policy);
    void Configure(PrimaryPath path, unsigned expectedRequests = 6);
    void ExpectPreviousPrimary(int previous, const std::string &identity = "");
    void ExpectNotifications(bool committed, unsigned requests, bool direct);
    void SetPreviousPrimary(int slot, const std::string &identity = "");
    void ExpectUncommitted(const Card &card);
    void Begin(const Card &card);
    std::vector<PrimaryRequest> WaitRequests(size_t count, std::chrono::milliseconds timeout = std::chrono::seconds(3));
    void ExpectPending(std::chrono::milliseconds duration);
    void Reply(const PrimaryRequest &request, int sessionDelta = 0);
    void Notify(const PrimaryRequest &request);
    void Reject(const PrimaryRequest &request);
    void Finish(std::chrono::milliseconds timeout = std::chrono::seconds(3));
    void ExpectRoute(const Card &card);

  private:
    SimTest &simTest_;
};

/**
 * @brief Raw ICC state exposed at the exact device/state boundary.
 */
enum class ObservedIccState { Unknown = -1, Absent = 0, Ready = 1, Pin = 2, Puk = 3 };

/** @brief Observable state/projection values at one controlled checkpoint. */
struct StateCheckpoint {
    CardObservation simCard_;
    int simAcceptedIccStatus_;
    bool simModemReady_;
    std::vector<StateNotification> simRegistry_;
    unsigned simStateObserverCalls_;
    unsigned simCardTypeObserverCalls_;
    unsigned simCommonEvents_;
    int64_t simLastStatusRequest_;
};
/**
 * @brief Driver for exact card-state and reply ordering tests.
 *
 * It prevents tests from depending on Host scheduler types and owns deterministic
 * completion of retained device replies. Teardown must release held PIN work and
 * drain the underlying fixture before its environment is destroyed.
 */
class StateProtocol {
public:
    explicit StateProtocol(SimTest &test):simTest_(test) {}
    void Start(int slots);
    void StartWithRil(int slots,bool available);
    void Stop();
    void Recreate(bool available=true);
    StateSnapshot Observe();
    void Observe(const char *step);
    void Settle();
    void Complete();
    void Change(int slot,DeviceCard fact);
    void DeviceChange(int slot,DeviceCard fact);
    void ChangeWhileStopped(int slot,DeviceCard fact);
    UnlockResult UnlockPin(int slot,const std::string &pin);
    UnlockResult UnlockPuk(int slot,const std::string &newPin,const std::string &puk);
    int Refresh(int slot);
    void Notify(int slot);
    size_t Pending();
    size_t RespondAll(bool error=false);
    size_t RespondMatching(const std::function<bool(int,const DeviceCard &)> &match,bool error=false);
    void ReplayLast();
    void FailPin(bool fail);
    void NextStatus(StatusFault fault);
    void NextPin(PinFault fault);
    unsigned StatusRevision();
    bool AwaitStatusAfter(unsigned revision);
    bool AwaitHeldPin();
    void ReleasePin();
    void SetPukRemaining(int remaining);
    StateCheckpoint Checkpoint(int slot);
    int NotifyMapping(int slot);
    void SetSenseSwitch(int slot, bool active);
    void SpecifyIccid(int slot, std::string iccid);
    void FailNextRegistryUpdate();
    void RadioUnavailable(int slot);
private:
    SimTest &simTest_;
    std::string simTrace_;
};
} // namespace SimGuard

#endif // OHOS_TELEPHONY_MULTISIM_TEST_FRAMEWORK_SIM_PROTOCOL_TEST_H
