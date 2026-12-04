#pragma once
#include "telephony_ext_wrapper.h"
#include <gtest/gtest.h>
#include <atomic>
#include <mutex>
namespace SimGuard {
namespace {
using OHOS::Telephony::PinOperationType;
using OHOS::Telephony::TelephonyExtWrapper;
using Hook = OHOS::Telephony::TelephonyExtWrapper::CacheAssetPinForUpgrade;

// Expected credentials are synthetic and remain in memory. Only boolean comparison
// results and call counts reach GoogleTest; never print either actual or expected PIN.
class PinMemorySpy {
public:
    PinMemorySpy() : simPrevious_(TELEPHONY_EXT_WRAPPER.cacheAssetPinForUpgrade_)
    {
        PinMemorySpy *empty = nullptr;
        if (!simIsActive_.compare_exchange_strong(empty, this))
            throw std::logic_error("PIN memory observer already installed");
        TELEPHONY_EXT_WRAPPER.cacheAssetPinForUpgrade_ = Receive;
    }
    ~PinMemorySpy()
    {
        TELEPHONY_EXT_WRAPPER.cacheAssetPinForUpgrade_ = simPrevious_;
        simIsActive_.store(nullptr);
    }
    void Expect(int slot, std::string identity, PinOperationType operation, std::string credential)
    {
        std::lock_guard<std::mutex> guard(simRuntimeMutex_);
        simExpectedSlot_ = slot;
        simExpectedIdentity_ = std::move(identity);
        simExpectedOperation_ = operation;
        simExpectedCredential_ = std::move(credential);
        simArmed_ = true;
        simMatched_ = true;
        simCalls_ = 0;
    }
    void Assert(unsigned calls)
    {
        std::lock_guard<std::mutex> guard(simRuntimeMutex_);
        EXPECT_EQ(simCalls_, calls);
        EXPECT_TRUE(simMatched_) << "PIN memory hook contract mismatch (payload suppressed)";
    }
private:
    static void Receive(int32_t slot, const std::string &identity,
        PinOperationType operation, const std::string &credential)
    {
        auto *self = simIsActive_.load();
        if (!self) throw std::logic_error("PIN memory observer unavailable");
        std::lock_guard<std::mutex> guard(self->simRuntimeMutex_);
        ++self->simCalls_;
        self->simMatched_ = self->simMatched_ && self->simArmed_ && slot == self->simExpectedSlot_ &&
            identity == self->simExpectedIdentity_ && operation == self->simExpectedOperation_ &&
            credential == self->simExpectedCredential_;
    }
    static std::atomic<PinMemorySpy *> simIsActive_;
    Hook simPrevious_;
    std::mutex simRuntimeMutex_;
    int simExpectedSlot_ = -1;
    std::string simExpectedIdentity_;
    PinOperationType simExpectedOperation_ = PinOperationType::SIM_ABSENT;
    std::string simExpectedCredential_;
    bool simArmed_ = false;
    bool simMatched_ = true;
    unsigned simCalls_ = 0;
};
std::atomic<PinMemorySpy *> PinMemorySpy::simIsActive_{nullptr};
}

}
