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

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACTIVATION_ASSIGNMENT_PORT_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACTIVATION_ASSIGNMENT_PORT_H

#include "role_assignment/assignment_requests.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Narrow Role Assignment contract required by SIM activation.
 *
 * The port registers complete activation conflicts and preserves original leases
 * until a confirmed end or reconciliation transfer. It never exposes the
 * AssignmentService aggregate to Account.
 */
class SimActivationAssignmentPort {
public:
    /** @brief Destroys the borrowed polymorphic port. */
    virtual ~SimActivationAssignmentPort() = default;
    /** @brief Performs the bounded legacy wait for @p slot. @param[in] slot Target slot. @return Wait disposition. */
    virtual SimLegacyActivationWaitResult WaitForLegacyPrimaryBeforeActivation(SimSlotId slot) = 0;
    /**
     * @brief Atomically admits a complete activation conflict before device submission.
     * @param[in] request Original owner, target, and conflict write set.
     * @return The owned lease, or nullopt when admission is rejected.
     */
    virtual std::optional<SimActivationConflictLease> AdmitActivationBeforeDevice(
        const SimActivationConflictRequest &request) = 0;
    /** @brief Releases exact @p lease with @p evidence. @return True when the owner matches. */
    virtual bool ReleaseActivationConflict(const SimActivationConflictLease &lease,
        const SimActivationConflictEndEvidence &evidence) = 0;
    /** @brief Transfers exact @p lease using @p effect. @return True when reconciliation is admitted. */
    virtual bool TransferActivationConflictToReconciliation(const SimActivationConflictLease &lease,
        SimEffectKnowledge effect) = 0;
    // G3按完整请求登记/释放；G2仅保留旧等待，禁止用查询bool冒充准入或因进度false释放。
    /** @brief Records the @p userSet preference fact from the legacy public entry. */
    virtual void AcceptEntryPrimaryPreference(bool userSet) = 0;
    /** @brief Rechecks primary ownership from accepted Account change @p cause. */
    virtual void RecheckPrimaryAfterAccountChange(const SimPrimaryRecheck &cause) = 0;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACTIVATION_ASSIGNMENT_PORT_H
