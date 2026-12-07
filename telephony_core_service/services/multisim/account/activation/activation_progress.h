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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§8.2、§9.3、§16.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ACTIVATION_ACTIVATION_PROGRESS_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ACTIVATION_ACTIVATION_PROGRESS_H

#include <map>
#include "account/topology_requests.h"

namespace OHOS::Telephony::MultiSim {
/** @brief Captures the owner, source session, and Account admission for activation progress. */
struct SimActivationTransition {
    SimStepRef simOwner_;
    SimSlotId simSlot_;
    SimSessionRef simSentSession_;
    std::optional<SimSubscriptionId> simSubscription_;
    bool simLegacyProgress_;
    uint64_t simAdmission_ {0}; // T在原执行接纳点签发，不由R回包补造。
};
/**
 * @brief Owns legacy activation-progress facts for Account.
 *
 * A false progress flag does not prove device resources are idle. Updates must
 * match the original epoch, request, step, slot, application, and session.
 */
class SimActivationProgress final {
public:
    /** @brief Constructs state scoped to @p epoch. @param[in] epoch Accepted transition runtime generation. */
    explicit SimActivationProgress(SimRuntimeEpoch epoch) : simRuntimeEpoch_(epoch) {}
    /**
     * @brief Qualifies and reserves an activation transition for later start.
     * @param[in] transition Owner, slot, and source-session facts.
     * @return The qualified transition with a new admission, or nullopt.
     */
    std::optional<SimActivationTransition> Prepare(const SimActivationTransition &transition);
    /** @brief Starts exact @p transition if newest. @param[in] transition Prepared value. @return Acceptance. */
    bool Begin(const SimActivationTransition &transition);
    /**
     * @brief Accepts a progress change from the exact owner/session.
     * @param[in] owner Original request step that owns progress.
     * @param[in] session Original Card source session.
     * @param[in] inProgress New compatibility progress fact.
     * @return False for stale ownership, session mismatch, or resurrection.
     */
    bool Accept(const SimStepRef &owner, const SimSessionRef &session, bool inProgress);
    /** @brief Returns legacy progress for @p slot. @param[in] slot Slot identity. @return Progress flag. */
    bool ReadLegacy(SimSlotId slot) const;
private:
    /** @brief Runtime epoch required for every accepted transition. */
    SimRuntimeEpoch simRuntimeEpoch_;
    /** @brief Current transition facts indexed by slot. */
    std::map<SimSlotId, SimActivationTransition> simTransitions_;
    /** @brief Prepared transitions awaiting original-owner Begin. */
    std::map<SimSlotId, SimActivationTransition> simPrepared_;
    /** @brief Most recent started admission token for each slot. */
    std::map<SimSlotId, uint64_t> simLastStarted_;
    /** @brief Monotonic local admission clock. */
    uint64_t simNextAdmissionToken_ {0};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ACTIVATION_ACTIVATION_PROGRESS_H
