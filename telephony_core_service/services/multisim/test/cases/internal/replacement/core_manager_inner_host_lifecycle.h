// SPDX-License-Identifier: Apache-2.0
/** @file Host-only CoreManagerInner publication gate for the Linux replacement executables. */
#ifndef OHOS_TELEPHONY_MULTISIM_TEST_CORE_MANAGER_INNER_HOST_LIFECYCLE_H
#define OHOS_TELEPHONY_MULTISIM_TEST_CORE_MANAGER_INNER_HOST_LIFECYCLE_H

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>

namespace OHOS::Telephony {
class CoreManagerInner;
class ISimManager;
class ITelRilManager;
}

namespace OHOS::Telephony::MultiSim::Test {
/**
 * @brief Owns Linux replacement publication/admission state outside the production CMI implementation.
 *
 * The replacement executables link this type through a Host-only symbol wrapper. Production CoreManagerInner
 * retains its original direct delegation and does not include, reference or allocate this state.
 */
class CoreManagerInnerHostLifecycle final {
public:
    /** @brief Publishes the exact Manager and shared RIL control blocks through the original CMI entry. */
    static uint64_t Publish(const std::shared_ptr<ISimManager> &manager,
        const std::shared_ptr<ITelRilManager> &ril);
    /** @brief Closes only the exact publication generation against new IMS query admission. */
    static bool Close(uint64_t publication, const std::shared_ptr<ISimManager> &manager);
    /** @brief Waits until the exact generation is closed or superseded. */
    static bool WaitForClose(uint64_t publication, std::chrono::milliseconds timeout);
    /** @brief Waits for all accepted calls from the exact generation to return to this boundary. */
    static bool WaitForDrain(uint64_t publication, std::chrono::milliseconds timeout);
    /** @return True while the Host CMI publication accepts new business queries. */
    static bool IsReady();
    /**
     * @brief Calls the original production CMI IMS consumer through the replacement Host admission frame.
     * @return Original CMI/Manager result, or the closed-entry result after Host admission seals.
     */
    static int32_t QueryImsSwitch(int32_t slotId, int32_t &preference);
    /**
     * @brief Holds the existing Host admission frame through one production CMI role operation.
     * @param[in] invoke Synchronous call of the selected production CMI method.
     * @return The CMI result or the closed-entry result if no call was admitted.
     */
    static int32_t InvokeDefaultRole(const std::function<int32_t(CoreManagerInner &)> &invoke);
    /**
     * @brief Installs a one-shot suspension point after a query classifies its Host publication state.
     * @note Used only by the deterministic publish-race regression; never linked into production CMI.
     */
    static void SetQueryBoundaryHookForTest(std::function<void()> hook);
    /** @brief Revokes the exact closed and drained Manager publication through the original CMI entry. */
    static bool Revoke(uint64_t publication, const std::shared_ptr<ISimManager> &manager);
};
}
#endif
