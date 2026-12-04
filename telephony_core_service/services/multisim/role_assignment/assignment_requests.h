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

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_ASSIGNMENT_REQUESTS_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_ASSIGNMENT_REQUESTS_H

#include <atomic>
#include <optional>
#include <string>
#include <vector>
#include "infrastructure/request/request_context.h"
#include "role_assignment/assignment_types.h"

namespace OHOS::Telephony::MultiSim {
enum class SimLegacyRoleResult : int32_t { Success = 0, Failed = -1, StoreFailed = -2, PublicationFailed = -3 };
struct SimSetRoleCommand { SimDefaultRole simRole_; std::optional<SimSubscriptionId> simSubscription_; SimSlotId simLegacySlot_; };
struct SimSwitchPrimaryCommand {
    SimSlotTarget simTarget_;
    bool simUserSet_;
    SimCompletionPlan simCompletion_;
    std::optional<SimStepRef> simParent_;
    std::optional<SimBindingRef> simExpectedBinding_; // C0 requires the T binding accepted at request origin.
};
struct SimRadioAssignmentView {
    SimSlotId simSlot_;
    int32_t simModemId_;
    uint64_t simObservationRevision_;
}; // 当前Radio观察归A接纳，不放只读SlotCatalog。
struct SimAssignmentView {
    std::optional<SimSubscriptionId> simDefaultVoice_;
    std::optional<SimSubscriptionId> simDefaultSms_;
    std::optional<SimSlotId> simLastPrimary_;
    std::optional<SimSlotId> simLastData_;
    bool simPrimarySwitchInProgress_;
    uint64_t simAssignmentRevision_;
    std::vector<SimRadioAssignmentView> simRadioAssignments_; // C按原规则做第三卡投影。
    std::optional<SimSubscriptionId> simDefaultData_ {};
    std::optional<SimSubscriptionId> simVoicePreference_ {};
    std::optional<SimSubscriptionId> simSmsPreference_ {};
};
struct SimAccountRolePlanningInput {
    std::optional<SimSubscriptionId> simExistingSubscription_;
    SimSlotId simDiscoveredSlot_;
    bool simUseLegacySingleSlotRoles_;
    std::optional<SimDiscoveryCallRef> simDiscoveryCall_ {};
};
struct SimAccountRoleReservation { uint64_t simToken_; uint64_t simAssignmentRevision_; };
struct SimAccountRoleFragment {
    std::optional<SimSubscriptionId> simSubscription_;
    SimAccountRoleReservation simReservation_;
    bool simVoice_;
    bool simSms_;
    bool simMainCardColumn_;
    bool simDataCardColumn_;
    bool simIncludeInStorage_; // 新行和单卡旧卡恢复写角色，多卡旧卡重绑定保留角色。
    std::optional<SimDiscoveryCallRef> simDiscoveryCall_ {};
}; // 新simId由原Insert返回；A资格覆盖建行I/O，不是只读快照后任意写。
struct SimStoredAccountRoleFragment {
    SimSubscriptionId simSubscription_;
    bool simVoice_;
    bool simSms_;
    bool simMainCardColumn_;
    bool simDataCardColumn_;
    bool operator==(const SimStoredAccountRoleFragment &other) const
    {
        return simSubscription_ == other.simSubscription_ && simVoice_ == other.simVoice_ && simSms_ == other.simSms_ &&
            simMainCardColumn_ == other.simMainCardColumn_ && simDataCardColumn_ == other.simDataCardColumn_;
    }
}; // 原DB读取载荷；不能以A当前态填回旧DB读取结果。
enum class SimRoleReloadDisposition {
    Available, Revoked, Applying, Accepted, Rejected, StaleRevision, InsufficientCoverage, InvalidBatch
};
struct SimRoleReloadDelivery {
    SimRuntimeEpoch simEpoch_;
    uint64_t simAttempt_;
    uint64_t simExpectedRevision_;
    bool simHistorical_;
    std::optional<SimStorePosition> simPosition_;
    std::vector<SimStoredAccountRoleFragment> simRows_;
    mutable std::atomic<SimRoleReloadDisposition> simReceipt_ {SimRoleReloadDisposition::Available};
    void Revoke() const
    {
        auto expected = SimRoleReloadDisposition::Available;
        (void)simReceipt_.compare_exchange_strong(expected, SimRoleReloadDisposition::Revoked);
    }
};
struct SimConfirmedDiscoveryRoles {
    SimDiscoveryCallRef simCall_;
    SimStoredAccountRoleFragment simStored_;
    bool simHistoricalOnly_;
};
struct SimLegacyActivationWaitResult {
    bool simPrimaryStillInProgress_;
    bool simBoundedWaitExpired_;
}; // 仅描述G2原有界等待，超时仍继续；不授予新执行租约。
struct SimActivationConflictRequest { SimStepRef simStep_; SimSessionRef simSentSession_; };
struct SimActivationConflictLease {
    SimStepRef simOwner_;
    SimSessionRef simSentSession_;
    SimRadioDomainId simDomain_;
    uint64_t simToken_;
    bool operator==(const SimActivationConflictLease &other) const
    {
        return simOwner_ == other.simOwner_ && simSentSession_.simEpoch_ == other.simSentSession_.simEpoch_ &&
            simSentSession_.simApplication_.simSlot_ == other.simSentSession_.simApplication_.simSlot_ &&
            simSentSession_.simApplication_.simApplicationKey_ == other.simSentSession_.simApplication_.simApplicationKey_ &&
            simSentSession_.simSessionGeneration_ == other.simSentSession_.simSessionGeneration_ &&
            simDomain_.simKey_ == other.simDomain_.simKey_ && simToken_ == other.simToken_;
    }
}; // A登记的应用冲突资格，不替代R真实设备租约。
struct SimActivationConflictEndEvidence { SimEffectKnowledge simEffect_; bool simDeviceStepEnded_; };
inline bool MayReleaseActivationConflict(const SimActivationConflictEndEvidence &evidence)
{
    return evidence.simDeviceStepEnded_ && evidence.simEffect_ != SimEffectKnowledge::Unknown;
}
struct SimInitialRoleFinalizationEvidence {
    bool simCallFinished_;
    SimEffectKnowledge simStorageEffect_;
    bool simProjectionsAcceptedOrReconciled_;
    std::optional<SimDiscoveryCallRef> simDiscoveryCall_ {};
    std::optional<SimSubscriptionId> simAssigned_ {};
    bool simHistoricalOnly_ {false};
    std::optional<SimStorePosition> simPosition_ {};
    bool operator==(const SimInitialRoleFinalizationEvidence &other) const
    {
        return simCallFinished_ == other.simCallFinished_ && simStorageEffect_ == other.simStorageEffect_ &&
            simProjectionsAcceptedOrReconciled_ == other.simProjectionsAcceptedOrReconciled_ &&
            simDiscoveryCall_ == other.simDiscoveryCall_ && simAssigned_ == other.simAssigned_ && simHistoricalOnly_ == other.simHistoricalOnly_ &&
            simPosition_ == other.simPosition_;
    }
};
inline bool MayFinalizeInitialRoles(const SimInitialRoleFinalizationEvidence &evidence)
{
    return evidence.simCallFinished_ && evidence.simStorageEffect_ != SimEffectKnowledge::Unknown &&
        evidence.simProjectionsAcceptedOrReconciled_;
}
struct SimPrimaryRecheck { SimSlotId simChangedSlot_; bool simCausedByActivation_; };
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_ASSIGNMENT_REQUESTS_H
