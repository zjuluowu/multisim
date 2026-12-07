/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// TARGET ARCHITECTURE SKELETON / PROPOSED: 仅接入 testonly 骨架构建，尚未接入生产，未转移写权。
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §9.3、§14.4、§15。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_OUTPUT_LEGACY_OUTPUT_ADAPTER_H
#define OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_OUTPUT_LEGACY_OUTPUT_ADAPTER_H

#include "infrastructure/compatibility/api/legacy_boundary_ports.h"

namespace OHOS::Telephony { class MultiSimMonitor; }
namespace OHOS::Telephony::MultiSim {
/**
 * @brief Bridges legacy compatibility output to the original monitor and callback host.
 *
 * It holds borrowed host objects and no business cache. Output errors do not trigger Target business/device retries.
 */
class SimLegacyOutputAdapter final : public SimLegacyOutputPort {
public:
    /** @brief Borrows the original monitor and callback host for this adapter's lifetime. */
    SimLegacyOutputAdapter(MultiSimMonitor &monitor, SimCallbackHostPort &callbacks)
        : simMonitor_(monitor), simCallbacks_(callbacks) {}
    /** @brief Requests the original account-changed monitor notification. */
    void NotifyOriginalAccountChanged() override;
    /** @brief Transfers a show-number result through the original retained callback route. */
    void TransferOriginalShowNumberResult(SimCompletionId completion, int32_t legacyResult) override;
    /** @brief Delivers a legacy integer through the host's original route semantics. */
    void DeliverOriginalInt(const SimCompletionRoute &route, int32_t legacyResult) override;
private:
    MultiSimMonitor &simMonitor_;
    SimCallbackHostPort &simCallbacks_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_OUTPUT_LEGACY_OUTPUT_ADAPTER_H
