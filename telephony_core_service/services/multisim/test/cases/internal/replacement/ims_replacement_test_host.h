// SPDX-License-Identifier: Apache-2.0
#ifndef OHOS_TELEPHONY_MULTISIM_IMS_REPLACEMENT_TEST_HOST_H
#define OHOS_TELEPHONY_MULTISIM_IMS_REPLACEMENT_TEST_HOST_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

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
        simReadMode_ = mode;
        simProviderValue_ = value;
    }
    /** @brief Stops the selected backend while its Manager remains available for a closed-entry probe. */
    virtual void Stop() = 0;
    /** @brief Checks query-only behavior against the recorded external effects. */
    virtual void ExpectReadOnly() = 0;
    /** @brief Returns whether this configuration uses the approved Target CD-02 behavior. */
    virtual bool UsesTargetBindingPolicy() const = 0;

    // Each entry is the actual value of the Provider's ICCID predicate, in call order.
    std::vector<std::string> simProviderReads_;
protected:
    SimGuard::ImsReadMode simReadMode_ {SimGuard::ImsReadMode::Row};
    int32_t simProviderValue_ {0};
};

/** @brief Creates the test Host binding selected by the executable's link configuration. */
std::unique_ptr<ImsReplacementTestHost> MakeImsReplacementTestHost();
}
#endif
