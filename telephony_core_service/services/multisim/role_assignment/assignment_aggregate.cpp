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
// TARGET ARCHITECTURE SKELETON / PROPOSED: compiled only by the test-only skeleton.
// Production write authority is not transferred.
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§6.3、§8.2、§9.3。
// Parameter and projection admission is implemented here; Radio switching and business retry are owned elsewhere.

#include "role_assignment/assignment_aggregate.h"

namespace OHOS::Telephony::MultiSim {
/** @brief Accepts a revision-qualified Voice or SMS selection and advances aggregate revision. */
bool SimAssignmentAggregate::AcceptRoleSelection(const SimRoleSelection &selection, uint64_t expectedAssignmentRevision)
{
    if (selection.simRole_ == SimDefaultRole::Data || expectedAssignmentRevision != simAssignmentRevision_) { return false; }
    (selection.simRole_ == SimDefaultRole::Voice ? simVoiceRoleSelection_ : simSmsRoleSelection_) = selection;
    ++simAssignmentRevision_;
    return true;
}

/** @brief Reads an accepted Voice/SMS value or derives Data from the accepted Data projection. */
std::optional<SimRoleSelection> SimAssignmentAggregate::ReadRoleSelection(SimDefaultRole role) const
{
    if (role == SimDefaultRole::Data) {
        if (!simLastDataSelection_) { return std::nullopt; }
        return SimRoleSelection {role, simLastDataSelection_->second, simLastDataSelection_->second};
    }
    return role == SimDefaultRole::Voice ? simVoiceRoleSelection_ : simSmsRoleSelection_;
}

/** @brief Reserves nonoverlapping write members for one owner token. */
bool SimAssignmentAggregate::AdmitRoleWriteSet(uint64_t ownerToken, uint32_t members)
{
    if (members == 0) { return false; }
    for (const auto &[owner, held] : simRoleWriteOwners_) {
        if (owner != ownerToken && (held & members) != 0) { return false; }
    }
    auto found = simRoleWriteOwners_.find(ownerToken);
    if (found != simRoleWriteOwners_.end() && (found->second & members) != members) { return false; }
    simRoleWriteOwners_[ownerToken] = members;
    return true;
}

/** @brief Releases only members currently owned by the original token. */
bool SimAssignmentAggregate::ReleaseRoleWriteSet(uint64_t ownerToken, uint32_t members)
{
    const auto found = simRoleWriteOwners_.find(ownerToken);
    if (found == simRoleWriteOwners_.end() || (found->second & members) != members) { return false; }
    found->second &= ~members;
    if (found->second == 0) { simRoleWriteOwners_.erase(found); }
    return true;
}

/** @brief Checks exact write-member ownership for a token. */
bool SimAssignmentAggregate::OwnsRoleWriteSet(uint64_t ownerToken, uint32_t members) const
{
    const auto found = simRoleWriteOwners_.find(ownerToken);
    return found != simRoleWriteOwners_.end() && (found->second & members) == members;
}

/** @brief Atomically admits a domain transition and its role write set. */
SimTransitionAdmission SimAssignmentAggregate::AdmitTransitionWithRoleWriteSet(const SimSlotDescriptor &target,
    uint64_t transitionToken, uint32_t members)
{
    if (!target.simRadioDomain_) { return SimTransitionAdmission::UnknownResourceDomain; }
    const auto found = simTransitions_.find(*target.simRadioDomain_);
    if (found != simTransitions_.end() && found->second.simPhase_ != SimTransitionPhase::Completed &&
        found->second.simPhase_ != SimTransitionPhase::Failed) {
        return SimTransitionAdmission::DomainBusy;
    }
    if (!AdmitRoleWriteSet(transitionToken, members)) { return SimTransitionAdmission::DomainBusy; }
    simTransitions_[*target.simRadioDomain_] = SimAssignmentTransition {*target.simRadioDomain_, target.simSlot_,
        transitionToken, SimTransitionPhase::Admitted, 0};
    ++simAssignmentRevision_;
    return SimTransitionAdmission::Admitted;
}

/** @brief Admits one transition after Radio-domain availability checks. */
SimTransitionAdmission SimAssignmentAggregate::AdmitTransition(const SimSlotDescriptor &target, uint64_t transitionToken)
{
    if (!target.simRadioDomain_) { return SimTransitionAdmission::UnknownResourceDomain; }
    const auto found = simTransitions_.find(*target.simRadioDomain_);
    if (found != simTransitions_.end() && found->second.simPhase_ != SimTransitionPhase::Completed &&
        found->second.simPhase_ != SimTransitionPhase::Failed) {
        return SimTransitionAdmission::DomainBusy;
    }
    simTransitions_[*target.simRadioDomain_] = SimAssignmentTransition {*target.simRadioDomain_, target.simSlot_,
        transitionToken, SimTransitionPhase::Admitted, 0};
    ++simAssignmentRevision_;
    return SimTransitionAdmission::Admitted;
}

/** @brief Advances only a token/current-phase-qualified domain transition. */
bool SimAssignmentAggregate::AcceptTransitionPhase(const SimRadioDomainId &domain, uint64_t transitionToken,
    SimTransitionPhase expected, SimTransitionPhase next)
{
    auto found = simTransitions_.find(domain);
    if (found == simTransitions_.end() || found->second.simTransitionToken_ != transitionToken ||
        found->second.simPhase_ != expected) {
        return false;
    }
    found->second.simPhase_ = next;
    ++simAssignmentRevision_;
    return true;
}

/** @brief Reports live work, excluding terminal and NeedsReconciliation phases. */
bool SimAssignmentAggregate::IsSwitchInProgress(const SimRadioDomainId &domain) const
{
    const auto found = simTransitions_.find(domain);
    return found != simTransitions_.end() && found->second.simPhase_ != SimTransitionPhase::Completed &&
        found->second.simPhase_ != SimTransitionPhase::Failed && found->second.simPhase_ != SimTransitionPhase::NeedsReconciliation;
}

/** @brief Records an accepted Primary slot and advances revision. */
void SimAssignmentAggregate::AcceptPrimaryParameterProjection(SimSlotId lastPrimary)
{
    simLastPrimarySelection_ = lastPrimary;
    ++simAssignmentRevision_;
}

/** @brief Suppresses duplicate announcements for the same slot/subscription pair. */
bool SimAssignmentAggregate::ClaimPrimaryAnnouncement(SimSlotId slot, SimSubscriptionId subscription)
{
    const auto target = std::make_pair(slot, subscription);
    if (simLastPrimaryAnnouncement_ == target) { return false; }
    simLastPrimaryAnnouncement_ = target;
    return true;
}

/** @brief Records an accepted Data slot/subscription and advances revision. */
void SimAssignmentAggregate::AcceptDataParameterProjection(SimSlotId lastData, SimSubscriptionId subscription)
{
    simLastDataSelection_.emplace(lastData, subscription);
    ++simAssignmentRevision_;
}
} // namespace OHOS::Telephony::MultiSim
