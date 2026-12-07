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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§6.3、§8.2、§9.3。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_FOUNDATION_REQUEST_REF_H
#define OHOS_TELEPHONY_MULTISIM_FOUNDATION_REQUEST_REF_H

#include <tuple>
#include "infrastructure/sim_identity.h"

namespace OHOS::Telephony::MultiSim {
/** @brief Correlates one account-discovery admission with the module epoch that issued it. */
struct SimDiscoveryCallRef {
    SimRuntimeEpoch simEpoch_;
    uint64_t simAdmission_;
    /** @param[in] other Reference compared with this admission. @return True for the same epoch and admission. */
    bool operator==(const SimDiscoveryCallRef &other) const
    { return simEpoch_ == other.simEpoch_ && simAdmission_ == other.simAdmission_; }
    /** @param[in] other Reference compared with this admission. @return True when the admissions differ. */
    bool operator!=(const SimDiscoveryCallRef &other) const { return !(*this == other); }
};
/** @brief Selects the business Owner whose request namespace contains an operation. */
enum class SimRequestOwner { Unspecified, ShowNumber, Activation, Assignment, LocalCard, LegacyBridge, AccountMetadata };
/**
 * @brief Identifies a runtime request by value, module epoch, and business owner.
 *
 * @note The numeric value is not globally unique and must not be used alone by shared barriers.
 */
struct SimRequestId {
    uint64_t simValue_;
    SimRuntimeEpoch simEpoch_ {};
    SimRequestOwner simOwner_ {SimRequestOwner::Unspecified};
    /** @param[in] other Identifier to compare. @return True for the same value, epoch, and owner. */
    bool operator==(const SimRequestId &other) const
    {
        return simValue_ == other.simValue_ && simEpoch_ == other.simEpoch_ && simOwner_ == other.simOwner_;
    }
    /** @param[in] other Identifier to order. @return True when this identifier sorts before @p other. */
    bool operator<(const SimRequestId &other) const
    {
        return std::tie(simEpoch_, simOwner_, simValue_) < std::tie(other.simEpoch_, other.simOwner_, other.simValue_);
    }
};
/** @brief Identifies one step and attempt of an already-issued request. */
struct SimStepRef {
    SimRequestId simRequest_;
    uint32_t simStep_;
    uint32_t simAttempt_;
    /** @param[in] other Step reference to compare. @return True for the same request, step, and attempt. */
    bool operator==(const SimStepRef &other) const
    {
        return simRequest_ == other.simRequest_ && simStep_ == other.simStep_ && simAttempt_ == other.simAttempt_;
    }
};
/**
 * @brief Describes what is currently known about an external side effect.
 *
 * `Unknown` requires reconciliation and prevents a safe assumption that a resource may be retried or released.
 */
enum class SimEffectKnowledge { NotSent, Rejected, ConfirmedApplied, ConfirmedNotApplied, Unknown };
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_FOUNDATION_REQUEST_REF_H
