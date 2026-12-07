// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "internal/common/observations.h"
#include <functional>
#include <mutex>
#include <stdexcept>
#include <utility>

namespace SimGuard {
/**
 * @brief Controlled RIL fact and reply scheduler for business/protocol tests.
 *
 * It snapshots device facts at request admission and delivers only test-triggered
 * replies. It does not generate production observations, validate modem state,
 * or stand in for real device completion.
 *
 * @note The mutex protects cards, pending requests, PIN state, and notification
 *       binding. Callbacks execute after releasing that mutex.
 */
class FakeRil {
public:
    using Reply = std::function<void(const DeviceCard &, bool)>;
    struct Request { int simSlot_; DeviceCard simAtRequest_; Reply simReply_; };
    void Configure(int slots)
    {
        std::lock_guard<std::mutex> guard(simLock_);
        simCards_.assign(slots, {}); simAttempts_.assign(slots, 3); simPins_.assign(slots,"1234"); simPinFailure_ = false;
    }
    void BindNotify(std::function<void(int)> callback)
    {
        std::lock_guard<std::mutex> guard(simLock_);
        simNotify_ = std::move(callback);
    }
    void Change(int slot, DeviceCard fact)
    {
        { std::lock_guard<std::mutex> guard(simLock_); if(simCards_.at(slot).simIccid_!=fact.simIccid_)simPins_.at(slot)="1234"; simCards_.at(slot) = std::move(fact); }
        Notify(slot);
    }
    void Notify(int slot)
    {
        std::function<void(int)> callback;
        { std::lock_guard<std::mutex> guard(simLock_); callback = simNotify_; }
        if (!callback) throw std::logic_error("RIL notification boundary not bound");
        callback(slot);
    }
    void RequestStatus(int slot, Reply reply)
    {
        std::lock_guard<std::mutex> guard(simLock_);
        simPending_.push_back({slot, simCards_.at(slot), std::move(reply)});
        simCalls_.push_back("status:" + std::to_string(slot));
    }
    size_t Pending() { std::lock_guard<std::mutex> guard(simLock_); return simPending_.size(); }
    void Respond(size_t index = 0, bool error = false)
    {
        Request request;
        {
            std::lock_guard<std::mutex> guard(simLock_);
            request = simPending_.at(index);
            simPending_.erase(simPending_.begin() + index);
            simLast_ = request;
        }
        request.simReply_(request.simAtRequest_, error);
    }
    size_t RespondMatching(const std::function<bool(int, const DeviceCard &)> &matches, bool error = false)
    {
        std::vector<Request> batch;
        {
            std::lock_guard<std::mutex> guard(simLock_);
            for (auto it = simPending_.begin(); it != simPending_.end();) {
                if (matches(it->simSlot_, it->simAtRequest_)) { batch.push_back(*it); it = simPending_.erase(it); }
                else ++it;
            }
            if (!batch.empty()) simLast_ = batch.back();
        }
        for (const auto &request : batch) request.simReply_(request.simAtRequest_, error);
        return batch.size();
    }
    size_t RespondAll(bool error = false)
    {
        return RespondMatching([](int, const DeviceCard &) { return true; }, error);
    }
    void ReplayLast()
    {
        Request request;
        { std::lock_guard<std::mutex> guard(simLock_); request = simLast_; }
        request.simReply_(request.simAtRequest_, false);
    }
    UnlockResult Pin(int slot, const std::string &pin)
    {
        std::lock_guard<std::mutex> guard(simLock_);
        simCalls_.push_back("pin:" + std::to_string(slot)); // never record credentials
        if (simPinFailure_) return {-1, Unlock::Failure, simAttempts_.at(slot)};
        if (pin != simPins_.at(slot)) return {0, Unlock::Incorrect, --simAttempts_.at(slot)};
        simCards_.at(slot).simState_ = State::Ready;
        return {0, Unlock::Ok, simAttempts_.at(slot)};
    }
    // External card credentials/facts only; the SUT still processes the RIL
    // response and an independent status query before any READY assertion.
    void AcceptPuk(int slot,const std::string &newPin,const UnlockResult &reply) {
        if(reply.simResult_!=Unlock::Ok)return;
        std::lock_guard<std::mutex> guard(simLock_);
        simPins_.at(slot)=newPin;simAttempts_.at(slot)=3;simCards_.at(slot).simState_=State::Ready;
    }
    void FailPin(bool fail) { std::lock_guard<std::mutex> guard(simLock_); simPinFailure_ = fail; }
    std::vector<std::string> Calls() { std::lock_guard<std::mutex> guard(simLock_); return simCalls_; }
    void ClearTransport()
    {
        std::lock_guard<std::mutex> guard(simLock_);
        simPending_.clear(); simLast_ = {}; simNotify_ = {}; simCalls_.clear();
    }
private:
    std::function<void(int)> simNotify_;
    bool simPinFailure_ = false;
    std::vector<std::string> simCalls_;
    std::mutex simLock_;
    std::vector<DeviceCard> simCards_;
    std::vector<int> simAttempts_;
    std::vector<std::string> simPins_;
    std::vector<Request> simPending_;
    Request simLast_{};
};
}
