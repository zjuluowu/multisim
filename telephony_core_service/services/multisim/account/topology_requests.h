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

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_TOPOLOGY_REQUESTS_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_TOPOLOGY_REQUESTS_H

#include <string>
#include <utility>
#include "infrastructure/request/request_context.h"
#include "account/account_types.h"

namespace OHOS::Telephony::MultiSim {
struct SimSetShowNumberCommand {
    SimSlotTarget simOrigin_;
    std::u16string simNumber_;
    SimCompletionPlan simCompletion_;
};
struct SimNumberLegacyErrors {
    int32_t simNoCard_;
    int32_t simUnavailable_;
    int32_t simInvalidArgument_;
    int32_t simFailed_;
    int32_t simDatabaseWriteFailed_;
    int32_t simHistoricalMissing_;
};
enum class SimNumberSource { CardMsisdnCache, AccountDisplay, ImsImpu, Empty };
struct SimShowNumberRead {
    std::u16string simNumber_;
    SimNumberSource simSource_;
    int32_t simLegacyResult_;
};
enum class SimActivationKind { Ordinary, Force, Satellite, SatelliteForce };
struct SimActivateCommand {
    SimSlotTarget simOrigin_;
    bool simEnable_;
    SimActivationKind simKind_;
    bool simFromPublicEntry_;
    SimCompletionPlan simCompletion_;
};
struct SimAccountView {
    SimSubscriptionId simSubscription_;
    SimAccountReadView simView_;
    std::u16string simDisplayName_;
    std::u16string simDisplayNumber_;
    bool simActiveProjection_;
    uint64_t simIdentityRevision_;
    SimAccountFieldRevisions simFields_;
    std::optional<int32_t> simLegacyLabel_ {};
};
enum class SimAccountMetadataField { DisplayName, Label, ImsPreference, DisplayNumber };
enum class SimImsPreferenceReadStatus { Failed, NoRow, Value };
struct SimImsPreferenceRead {
    SimImsPreferenceReadStatus simStatus_ {SimImsPreferenceReadStatus::Failed};
    int32_t simValue_ {-1};
};
enum class SimAccountMetadataResult { Success, NoAccount, InvalidLabel, Conflict, DatabaseWriteFailed, HistoricalMissing };
struct SimAccountMetadataOperation {
    SimStepRef simOriginal_;
    SimSubscriptionId simSubscription_;
    SimAccountMetadataField simField_;
    bool operator==(const SimAccountMetadataOperation &other) const
    { return simOriginal_ == other.simOriginal_ && simSubscription_ == other.simSubscription_ && simField_ == other.simField_; }
};
struct SimAccountMetadataOutcome {
    int32_t simLegacyResult_ {-1};
    bool simCallFinished_ {false};
    SimEffectKnowledge simEffect_ {SimEffectKnowledge::Unknown};
    std::optional<SimStorePosition> simPosition_ {};
    bool Settled() const { return simCallFinished_ && simEffect_ != SimEffectKnowledge::Unknown; }
};
struct SimAccountMetadataEvidence {
    SimAccountMetadataOperation simOperation_;
    SimAccountMetadataOutcome simOutcome_;
};
struct SimAccountStoreWriteResult {
    int32_t simLegacyResult_;
    bool simWriteConfirmed_;
    bool simCallFinished_; // 不确定调用已结束时保留原冲突资格，不盲重写。
};
struct SimNumberFieldRevisions {
    std::optional<uint64_t> simCurrent_;
    std::optional<uint64_t> simHistorical_;
    bool operator==(const SimNumberFieldRevisions &other) const
    { return simCurrent_ == other.simCurrent_ && simHistorical_ == other.simHistorical_; }
};
struct SimNumberExecutionTarget {
    SimBindingRef simBinding_;
    SimSessionRef simSession_;
    uint64_t simIdentityRevision_;
    SimNumberFieldRevisions simNumberRevisions_; // 改名/IMS/active不应使合法号码结果失效。
};
struct SimNumberAcceptance {
    SimAccountMetadataResult simAcceptance_;
    SimAccountMetadataOutcome simStorage_;
    bool simCurrentCacheAccepted_;
    bool simHistoricalCacheAccepted_;
};
// 同一R应用观察流按序进入T；R已校验不替代T跨Owner/锁外I/O后的最终接纳。
struct SimCardDiscoveryObservation {
    SimCardDiscoveryObservation(SimSessionRef source, uint64_t sequence, std::string identifier)
        : simSession_(std::move(source)), simObservationSequence_(sequence), simIccid_(std::move(identifier)) {}
    SimSessionRef simSession_;
    uint64_t simObservationSequence_;
    std::string simIccid_;
    std::optional<int32_t> simLegacyLabel_;
    bool simActive_ {true};
    bool simIsEsim_ {false};
};
struct SimCardSessionInvalidation {
    SimSessionRef simInvalidatedSession_;
    uint64_t simObservationSequence_;
};
struct SimDiscoveryAcceptance {
    int32_t simLegacyResult_;
    bool simBindingAccepted_;
    std::optional<SimSubscriptionId> simStoredSubscription_;
    SimAccountStoreWriteResult simStorage_;
    bool simObservationAdmitted_ {false};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_TOPOLOGY_REQUESTS_H
