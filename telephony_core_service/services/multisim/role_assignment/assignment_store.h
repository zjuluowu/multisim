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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §6.3 WU-03/04、§9.3、§13.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_ASSIGNMENT_STORE_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_ASSIGNMENT_STORE_H

#include <string>
#include "role_assignment/assignment_requests.h"

namespace OHOS::Telephony::MultiSim {
struct SimPrimaryParameterSnapshot {
    std::string simSlotText_;
    std::string simMainIccidText_;
    bool simConfirmed_ {true};
    bool CanRestore() const
    {
        return simConfirmed_ && !simSlotText_.empty() && simSlotText_.find_first_not_of("0123456789") == std::string::npos;
    }
};
struct SimAssignmentParameterResult {
    int32_t simParameterResult_;
    bool simCallFinished_; // false: effect is unknown/unconfirmed; 0 must not be translated to success.
};
enum class SimTrackedParameterKey { Preference, PrimarySlot, PrimaryIccid, DefaultData, Count };
struct SimTrackedParameterOperation {
    SimStepRef simOriginal_;
    SimTrackedParameterKey simKey_;
    bool operator==(const SimTrackedParameterOperation &other) const
    { return simOriginal_ == other.simOriginal_ && simKey_ == other.simKey_; }
};
struct SimTrackedParameterOutcome {
    SimAssignmentParameterResult simCall_ {-1, false};
    SimEffectKnowledge simEffect_ {SimEffectKnowledge::Unknown};
};
struct SimTrackedParameterEvidence {
    SimTrackedParameterOperation simOperation_;
    SimTrackedParameterOutcome simOutcome_;
};
enum class SimRoleProviderEffect { Unknown, NotWritten, Applied, Partial };
struct SimRoleProviderOperation {
    SimStepRef simOriginal_;
    SimDefaultRole simRole_;
    std::optional<SimSubscriptionId> simSubscription_;
    bool operator==(const SimRoleProviderOperation &other) const
    { return simOriginal_ == other.simOriginal_ && simRole_ == other.simRole_ && simSubscription_ == other.simSubscription_; }
};
struct SimRoleProviderOutcome {
    int32_t simResult_ {-1};
    bool simCallFinished_ {false};
    SimRoleProviderEffect simEffect_ {SimRoleProviderEffect::Unknown};
    std::optional<SimStorePosition> simPosition_ {};
    bool Settled() const { return simCallFinished_ && simEffect_ != SimRoleProviderEffect::Unknown; }
};
struct SimRoleProviderEvidence {
    SimRoleProviderOperation simOperation_;
    SimRoleProviderOutcome simOutcome_;
};
struct SimRoleStoreResult { int32_t simLegacyResult_; bool simWriteConfirmed_; bool simCallFinished_; };
// A 专属字段/参数协议。A专属 SimAssignmentStoreAdapter 实现，保持原 URI/键，非新 schema。
class SimAssignmentStore {
public:
    virtual ~SimAssignmentStore() = default;
    virtual bool SupportsTrackedParameterEvidence() const { return false; }
    virtual SimTrackedParameterOutcome WriteTrackedParameter(const SimTrackedParameterOperation &, SimSlotId, const std::string &, bool)
    { return {}; }
    virtual std::optional<SimTrackedParameterEvidence> ReadTrackedParameterEvidence(const SimTrackedParameterOperation &)
    { return std::nullopt; }
    virtual SimTrackedParameterOutcome RestorePrimaryParameter(const SimTrackedParameterOperation &, const SimPrimaryParameterSnapshot &)
    { return {}; }
    virtual bool SupportsRoleProvider() const { return false; }
    virtual bool HasIndependentRoleTransactions() const { return false; }
    virtual SimRoleProviderOutcome WriteDefaultRole(const SimRoleProviderOperation &) { return {}; }
    virtual std::optional<SimRoleProviderEvidence> ReadRoleProviderEvidence(const SimRoleProviderOperation &)
    { return std::nullopt; }
    virtual SimRoleStoreResult WriteDefaultRole(const SimSetRoleCommand &command) = 0;
    virtual SimPrimaryParameterSnapshot ReadPrimaryParameters() = 0;
    // Despite the historical argument name, input is raw ICCID; the Store adapter owns Legacy-compatible encoding.
    virtual SimAssignmentParameterResult WritePrimaryParameters(SimSlotId slot, const std::string &encodedIccid) = 0;
    virtual SimAssignmentParameterResult RestorePrimaryIfLegacyValid(const SimPrimaryParameterSnapshot &old) = 0;
    virtual SimAssignmentParameterResult WriteDefaultData(SimSlotId slot) = 0;
    virtual SimAssignmentParameterResult WriteUserPrimaryPreference(bool userSet) = 0;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_ASSIGNMENT_STORE_H
