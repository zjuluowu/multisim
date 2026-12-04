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

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_DOMAIN_ASSIGNMENT_AGGREGATE_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_DOMAIN_ASSIGNMENT_AGGREGATE_H

#include <map>
#include <optional>
#include "infrastructure/assembly/slot_catalog.h"
#include "role_assignment/role_selection.h"

namespace OHOS::Telephony::MultiSim {
enum class SimTransitionPhase { Admitted, ParametersWritten, DevicePending, Reconciling,
    NeedsReconciliation, Completed, Failed };
struct SimAssignmentTransition {
    SimRadioDomainId simDomain_;
    SimSlotId simTarget_;
    uint64_t simTransitionToken_; // A本地资格，旧请求不能结束新切换。
    SimTransitionPhase simPhase_;
    uint32_t simBusinessAttempt_;
};
enum class SimTransitionAdmission { Admitted, DomainBusy, UnknownResourceDomain };
enum SimRoleWriteMember : uint32_t {
    kUserPreference = 1u << 0,
    kPrimaryParameters = 1u << 1,
    kPrimaryNotification = 1u << 2,
    kDataParameters = 1u << 3,
    kDataNotification = 1u << 4,
    kVoiceParameters = 1u << 5,
    kSmsParameters = 1u << 6,
};
inline constexpr uint32_t kPrimaryWriteSet = kPrimaryParameters | kPrimaryNotification;
inline constexpr uint32_t kDefaultDataWriteSet = kDataParameters | kDataNotification;
inline constexpr uint32_t kPrimaryRoleWriteSet = kUserPreference | kPrimaryParameters | kPrimaryNotification |
    kDataParameters | kDataNotification;
class SimAssignmentAggregate final {
public:
    bool AcceptRoleSelection(const SimRoleSelection &selection, uint64_t expectedAssignmentRevision);
    std::optional<SimRoleSelection> ReadRoleSelection(SimDefaultRole role) const;
    SimTransitionAdmission AdmitTransition(const SimSlotDescriptor &target, uint64_t transitionToken);
    SimTransitionAdmission AdmitTransitionWithRoleWriteSet(const SimSlotDescriptor &target, uint64_t transitionToken,
        uint32_t members);
    bool AdmitRoleWriteSet(uint64_t ownerToken, uint32_t members);
    bool ReleaseRoleWriteSet(uint64_t ownerToken, uint32_t members);
    bool OwnsRoleWriteSet(uint64_t ownerToken, uint32_t members) const;
    bool AcceptTransitionPhase(const SimRadioDomainId &domain, uint64_t transitionToken,
        SimTransitionPhase expected, SimTransitionPhase next);
    bool IsSwitchInProgress(const SimRadioDomainId &domain) const;
    void AcceptPrimaryParameterProjection(SimSlotId lastPrimary);
    bool ClaimPrimaryAnnouncement(SimSlotId slot, SimSubscriptionId subscription);
    void AcceptDataParameterProjection(SimSlotId lastData, SimSubscriptionId subscription);
    std::optional<SimSlotId> ReadLastPrimary() const { return simLastPrimarySelection_; }
    std::optional<SimSlotId> ReadLastData() const
    { return simLastDataSelection_ ? std::make_optional(simLastDataSelection_->first) : std::nullopt; }
    std::optional<SimAssignmentTransition> ReadTransition(const SimRadioDomainId &domain) const
    {
        const auto found = simTransitions_.find(domain);
        return found == simTransitions_.end() ? std::nullopt : std::make_optional(found->second);
    }
    uint64_t Revision() const { return simAssignmentRevision_; }
private:
    std::optional<SimRoleSelection> simVoiceRoleSelection_;
    std::optional<SimRoleSelection> simSmsRoleSelection_;
    uint64_t simAssignmentRevision_ {0};
    std::map<SimRadioDomainId, SimAssignmentTransition> simTransitions_;
    std::map<uint64_t, uint32_t> simRoleWriteOwners_;
    std::optional<SimSlotId> simLastPrimarySelection_;
    std::optional<std::pair<SimSlotId, SimSubscriptionId>> simLastPrimaryAnnouncement_;
    std::optional<std::pair<SimSlotId, SimSubscriptionId>> simLastDataSelection_;
    // current/all角色列按各自旧节点接纳，重载版本分别保存，不交T整行覆盖。
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_DOMAIN_ASSIGNMENT_AGGREGATE_H
