// SPDX-License-Identifier: Apache-2.0
#ifndef OHOS_TELEPHONY_MULTISIM_SIM_MANAGER_IMS_QUERY_H
#define OHOS_TELEPHONY_MULTISIM_SIM_MANAGER_IMS_QUERY_H

#include <utility>

#include "infrastructure/assembly/exports/sim_service_module.h"

namespace OHOS::Telephony::MultiSim {
/** @brief Retains the original library handle and forwards the Manager's synchronous IMS query. */
class SimManagerImsQuery final {
public:
    /**
     * @brief Takes ownership of the library instance used by this Manager.
     * @param[in] module Non-null handle from a successful factory result.
     * @note The host must keep the library loaded through destruction of the last handle.
     */
    explicit SimManagerImsQuery(SimServiceModuleHandle module) : simModule_(std::move(module)) {}

    /**
     * @brief Forwards a Manager call to the original library instance.
     * @param[in] slotId Legacy slot identifier, validated by the library.
     * @param[in,out] preference Original caller output, updated only as specified by the library.
     * @return Original compatibility result from the module.
     */
    int32_t QueryImsSwitch(int32_t slotId, int32_t &preference) const
    {
        const auto module = simModule_;
        return module->QueryImsSwitch(slotId, preference);
    }

private:
    const SimServiceModuleHandle simModule_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_SIM_MANAGER_IMS_QUERY_H
