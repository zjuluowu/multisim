// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "internal/common/observations.h"
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <stdexcept>
namespace SimGuard {
/**
 * @brief Thread-safe delivery faults for controlled RIL status and PIN replies.
 *
 * These controls affect wire scheduling only; they neither read nor repair SUT
 * observations. A held PIN closure must be released before fixture teardown.
 */
class RilFaultControls {
public:
    void NextStatus(StatusFault value) { std::lock_guard<std::mutex> g(simRuntimeMutex_); simStatusFault_ = value; }
    StatusFault TakeStatusFault()
    {
        std::lock_guard<std::mutex> g(simRuntimeMutex_);
        auto result = simStatusFault_; simStatusFault_ = StatusFault::None;
        return result;
    }
    void StatusRequested()
    {
        std::lock_guard<std::mutex> g(simRuntimeMutex_); ++simStatusRequests_; simChanged_.notify_all();
    }
    unsigned StatusRevision() { std::lock_guard<std::mutex> g(simRuntimeMutex_); return simStatusRequests_; }
    bool AwaitStatusAfter(unsigned revision)
    {
        std::unique_lock<std::mutex> g(simRuntimeMutex_);
        return simChanged_.wait_for(g, std::chrono::seconds(2), [&] { return simStatusRequests_ > revision; });
    }
    void NextPin(PinFault value) { std::lock_guard<std::mutex> g(simRuntimeMutex_); simPinFault_ = value; }
    PinFault TakePinFault()
    {
        std::lock_guard<std::mutex> g(simRuntimeMutex_); auto result = simPinFault_; simPinFault_ = PinFault::None; return result;
    }
    void HoldPin(std::function<void()> response)
    {
        std::lock_guard<std::mutex> g(simRuntimeMutex_);
        if (simHeldPin_) throw std::logic_error("PIN response already held");
        simHeldPin_ = std::move(response); simChanged_.notify_all();
    }
    bool AwaitHeldPin()
    {
        std::unique_lock<std::mutex> g(simRuntimeMutex_);
        return simChanged_.wait_for(g, std::chrono::seconds(2), [&] { return static_cast<bool>(simHeldPin_); });
    }
    void ReleasePin()
    {
        std::function<void()> response;
        { std::lock_guard<std::mutex> g(simRuntimeMutex_); response = std::move(simHeldPin_); }
        if (response) response();
    }
    void SetPukRemaining(int remaining)
    {
        std::lock_guard<std::mutex> g(simRuntimeMutex_); simPukRemaining_ = remaining;
    }
    UnlockResult PukReply(const std::string &puk, const std::string &newPin)
    {
        std::lock_guard<std::mutex> g(simRuntimeMutex_);
        if (newPin.size() != 4 || newPin.find_first_not_of("0123456789") != std::string::npos)
            return {-1, Unlock::Failure, simPukRemaining_};
        return {0, puk == "12345678" ? Unlock::Ok : Unlock::Incorrect, simPukRemaining_};
    }
private:
    std::mutex simRuntimeMutex_;
    std::condition_variable simChanged_;
    StatusFault simStatusFault_ = StatusFault::None;
    PinFault simPinFault_ = PinFault::None;
    std::function<void()> simHeldPin_;
    unsigned simStatusRequests_ = 0;
    int simPukRemaining_ = 7; // fixture-supplied device data, not a product attempt limit
};
}
