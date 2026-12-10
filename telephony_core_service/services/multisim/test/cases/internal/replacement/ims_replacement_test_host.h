// SPDX-License-Identifier: Apache-2.0
#ifndef OHOS_TELEPHONY_MULTISIM_IMS_REPLACEMENT_TEST_HOST_H
#define OHOS_TELEPHONY_MULTISIM_IMS_REPLACEMENT_TEST_HOST_H

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "i_sim_manager.h"
#include "../../shared/ims_preference_scenario.h"

namespace OHOS::Telephony::MultiSim::Test {
/** @brief Controls the external Provider and lifetime of one real CMI consumer configuration. */
class ImsReplacementTestHost {
public:
    virtual ~ImsReplacementTestHost() = default;
    /** @brief Creates one selected backend and publishes its Manager to the real CMI. */
    virtual void Start() = 0;
    /**
     * @brief Selects the next external Provider response.
     * @param[in] mode Row, missing row or Provider failure.
     * @param[in] value Raw value returned in Row mode.
     */
    void SetProviderResponse(SimGuard::ImsReadMode mode, int32_t value)
    {
        std::lock_guard<std::mutex> lock(simProviderMutex_);
        simReadMode_ = mode;
        simProviderValue_ = value;
    }
    /** @brief Stops the selected backend while retaining it for a retry or closed-entry probe. */
    virtual bool Stop() = 0;
    /** @brief Releases a fully drained and revoked instance, leaving shared Host ports intact. */
    virtual bool Release() = 0;
    /** @return A weak observation of the active Manager without extending its lifetime. */
    virtual std::weak_ptr<ISimManager> ManagerLifetime() const = 0;
    /** @return The monotonic Host instance generation. */
    virtual uint64_t InstanceGeneration() const = 0;
    /** @return True when the previous graph has fully released its Manager control block. */
    virtual bool PreviousInstanceExpired() const = 0;
    /** @return True when the Target Host can hold one real asynchronous module responsibility. */
    virtual bool BeginOutstandingDrainRequest() { return false; }
    /** @brief Completes the responsibility admitted by BeginOutstandingDrainRequest. */
    virtual bool CompleteOutstandingDrainRequest() { return false; }
    /** @return True while the Host's shared external device/radio resource remains owned by the Host. */
    virtual bool SharedExternalResourceAlive() const = 0;
    /** @return Stable Host resource identity across SIM graph replacement. */
    virtual uintptr_t SharedExternalResourceIdentity() const = 0;
    /** @brief Creates the production graph but pauses before Core/CMI publication where supported. */
    virtual bool PrepareWithoutPublication() { return false; }
    /** @brief Publishes the graph prepared by PrepareWithoutPublication. */
    virtual bool PublishPrepared() { return false; }
    /** @return True when a supported backend reports and safely contains a real factory failure. */
    virtual bool ProbeStartupFailure() { return false; }
    /** @brief Waits until the active CMI generation has closed new IMS query admission. */
    virtual bool WaitForAdmissionClosed(std::chrono::milliseconds timeout) = 0;
    /** @return The replacement-only CMI publication readiness, independent of legacy OnInit readiness. */
    virtual bool ConsumerReady() const = 0;
    /** @brief Checks query-only behavior against the recorded external effects. */
    virtual void ExpectReadOnly() = 0;
    /** @brief Returns whether this configuration uses the approved Target CD-02 behavior. */
    virtual bool UsesTargetBindingPolicy() const = 0;
    /** @brief Arms deterministic blocking at the next external Provider read. */
    void BlockNextRead() { BlockNextProviderRead(); }
    /** @brief Waits until a blocked Provider read has entered the original external boundary. */
    bool WaitForBlockedRead(std::chrono::milliseconds timeout) { return WaitForBlockedProviderRead(timeout); }
    /** @brief Allows the original blocked Provider read to complete. */
    void ReleaseBlockedRead() { ReleaseBlockedProviderRead(); }
    /** @return Whether a ticket captured by the prior Target instance was rejected by the current instance. */
    virtual bool PreviousEvidenceRejectedByCurrent() { return false; }
    /** @return True when the prior Host generation cannot revoke the current Manager publication. */
    virtual bool PreviousGenerationCannotRevoke() const = 0;

    // Each entry is the actual value of the Provider's ICCID predicate, in call order.
    std::vector<std::string> simProviderReads_;
protected:
    /** @brief Blocks the next Provider read until the test explicitly releases its original request. */
    void BlockNextProviderRead()
    {
        std::lock_guard<std::mutex> lock(simProviderMutex_);
        simBlockNextProviderRead_ = true;
        simProviderReadEntered_ = false;
    }
    /** @brief Waits for the blocked Provider call to enter its external boundary. */
    bool WaitForBlockedProviderRead(std::chrono::milliseconds timeout)
    {
        std::unique_lock<std::mutex> lock(simProviderMutex_);
        return simProviderChanged_.wait_for(lock, timeout, [this] { return simProviderReadEntered_; });
    }
    /** @brief Releases the blocked original Provider call without changing instance publication. */
    void ReleaseBlockedProviderRead()
    {
        std::lock_guard<std::mutex> lock(simProviderMutex_);
        simReleaseProviderRead_ = true;
        simProviderChanged_.notify_all();
    }
    /**
     * @brief Records one Provider read and optionally waits for a deterministic in-flight stop race.
     * @return Response mode/value captured for this original read.
     */
    std::pair<SimGuard::ImsReadMode, int32_t> AcceptProviderRead(const std::string &iccid)
    {
        std::unique_lock<std::mutex> lock(simProviderMutex_);
        simProviderReads_.push_back(iccid);
        if (simBlockNextProviderRead_) {
            simBlockNextProviderRead_ = false;
            simProviderReadEntered_ = true;
            simReleaseProviderRead_ = false;
            simProviderChanged_.notify_all();
            simProviderChanged_.wait(lock, [this] { return simReleaseProviderRead_; });
        }
        return {simReadMode_, simProviderValue_};
    }

    SimGuard::ImsReadMode simReadMode_ {SimGuard::ImsReadMode::Row};
    int32_t simProviderValue_ {0};
private:
    mutable std::mutex simProviderMutex_;
    std::condition_variable simProviderChanged_;
    bool simBlockNextProviderRead_ {false};
    bool simProviderReadEntered_ {false};
    bool simReleaseProviderRead_ {false};
};

/** @brief Creates the test Host binding selected by the executable's link configuration. */
std::unique_ptr<ImsReplacementTestHost> MakeImsReplacementTestHost();
}
#endif
