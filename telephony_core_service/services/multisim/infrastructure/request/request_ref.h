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
struct SimDiscoveryCallRef {
    SimRuntimeEpoch simEpoch_;
    uint64_t simAdmission_;
    bool operator==(const SimDiscoveryCallRef &other) const
    { return simEpoch_ == other.simEpoch_ && simAdmission_ == other.simAdmission_; }
    bool operator!=(const SimDiscoveryCallRef &other) const { return !(*this == other); }
};
enum class SimRequestOwner { Unspecified, ShowNumber, Activation, Assignment, LocalCard, LegacyBridge, AccountMetadata };
struct SimRequestId {
    uint64_t simValue_;
    SimRuntimeEpoch simEpoch_ {};
    SimRequestOwner simOwner_ {SimRequestOwner::Unspecified};
    bool operator==(const SimRequestId &other) const
    {
        return simValue_ == other.simValue_ && simEpoch_ == other.simEpoch_ && simOwner_ == other.simOwner_;
    }
    bool operator<(const SimRequestId &other) const
    {
        return std::tie(simEpoch_, simOwner_, simValue_) < std::tie(other.simEpoch_, other.simOwner_, other.simValue_);
    }
}; // 序号只在实例+用例命名空间有效；R共享屏障不能仅按value识别Owner。
struct SimStepRef {
    SimRequestId simRequest_;
    uint32_t simStep_;
    uint32_t simAttempt_;
    bool operator==(const SimStepRef &other) const
    {
        return simRequest_ == other.simRequest_ && simStep_ == other.simStep_ && simAttempt_ == other.simAttempt_;
    }
};
enum class SimEffectKnowledge { NotSent, Rejected, ConfirmedApplied, ConfirmedNotApplied, Unknown };
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_FOUNDATION_REQUEST_REF_H
