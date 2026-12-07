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

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ADAPTERS_ACTIVATION_HOOK_ADAPTER_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ADAPTERS_ACTIVATION_HOOK_ADAPTER_H

#include "account/activation/activation_runtime_port.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Executes vendor hooks at the legacy nodes selected by the activation owner.
 *
 * A hook return is not device completion and does not accept any Account fact.
 */
class SimActivationHookAdapter final : public SimActivationHookPort {
public:
    /** @brief Applies the hook for @p slot/@p enable. @param[in] slot Target. @param[in] enable Requested state. */
    void ApplyLegacySubStateHook(SimSlotId slot, bool enable) override;
    /** @brief Applies final hook for @p slot/@p enable. @param[in] slot Target. @param[in] enable Requested state. */
    void ApplyLegacyActiveCompleteHook(SimSlotId slot, bool enable) override;
};
// 仍仅声明：按T的原节点复用UpdateSubState/SetActiveSimFunc厂商Hook；
// 原进度清零仍交T接纳，不持T可写状态，不修改Hook ABI或决定业务完成。
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ADAPTERS_ACTIVATION_HOOK_ADAPTER_H
