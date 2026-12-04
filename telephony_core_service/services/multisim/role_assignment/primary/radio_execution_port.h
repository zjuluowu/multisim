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

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_RADIO_EXECUTION_PORT_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_RADIO_EXECUTION_PORT_H

#include <functional>
#include <optional>
#include <vector>
#include "infrastructure/request/request_ref.h"
#include "role_assignment/assignment_types.h"
#include "role_assignment/primary/primary_execution.h"

namespace OHOS::Telephony::MultiSim {
struct SimRadioProtocolCapability {
    int32_t simModemId_;
    int32_t simTechnology_;
    bool operator==(const SimRadioProtocolCapability &other) const
    { return simModemId_ == other.simModemId_ && simTechnology_ == other.simTechnology_; }
};
struct SimRadioProtocolMember {
    uint32_t simNativeMember_;
    SimSlotId simRoute_;
    uint64_t simRouteRevision_;
    std::optional<SimRadioProtocolCapability> simCapability_ {};
    bool MatchesRoute(const SimRadioProtocolMember &other) const
    { return simNativeMember_ == other.simNativeMember_ && simRoute_ == other.simRoute_ && simRouteRevision_ == other.simRouteRevision_; }
    bool operator==(const SimRadioProtocolMember &other) const
    { return MatchesRoute(other) && simCapability_ == other.simCapability_; }
};
// Platform routing facts. Target member describes a route for the requested endpoint.
// Multiple endpoints can select the same native member.
struct SimPrimaryProtocolRouting {
    uint32_t simTargetMember_;
    std::vector<SimRadioProtocolMember> simMembers_;
};
struct SimPrimaryRadioObservation {
    SimSlotId simSlot_;
    std::optional<int32_t> simCurrentModemId_;
    bool simDedicatedPrimaryRilSupported_;
    bool simVendorMappingRequired_;
    uint64_t simObservationRevision_;
    bool simOrdinarySwitchAllowed_ {true};
    std::optional<SimPrimaryProtocolRouting> simRouting_ {};
};
enum class SimRadioProtocolStatus { None, Success, Fail };
struct SimRadioProtocolPayload {
    SimRadioProtocolCapability simCapability_;
    SimRadioProtocolStatus simStatus_;
};
struct SimRadioSwitchRequest {
    SimStepRef simStep_;
    SimSlotId simTarget_;
    SimRadioDomainId simDomain_;
    SimPrimarySwitchMode simMode_;
    std::optional<SimBindingRef> simExpectedBinding_;
    uint32_t simProtocolSession_;
    uint32_t simPhase_;
    uint32_t simMemberCount_ {1};
    std::optional<SimRadioProtocolMember> simMember_ {};
    std::optional<SimRadioProtocolPayload> simPayload_ {};
    std::vector<SimRadioProtocolMember> simRoundMembers_ {};
};
struct SimRadioSwitchResult {
    SimStepRef simStep_;
    SimSlotId simMemberSlot_;
    std::optional<SimBindingRef> simExpectedBinding_;
    uint32_t simProtocolSession_;
    uint32_t simPhase_;
    bool simNotify_; // R delivers UPDATE as a NOTIFY and can attach the original error ACK to legacyResult.
    SimEffectKnowledge simEffect_;
    int32_t simLegacyResult_;
    bool simRecoveryVerified_ {false}; // Set by R after accepting the original transport's state evidence.
    std::optional<SimStepRef> simCompletedProtocolCheck_ {}; // R sets this on the last accepted COMPLETE.
};
struct SimRadioDeviceResult {
    uint64_t simTransportToken_;
    SimRadioSwitchResult simResult_;
    bool simCommandEnded_;
    bool simResourceReusable_;
    bool simCurrentStateVerified_ {false};
    std::optional<int32_t> simTransportSerial_ {std::nullopt};
};
// Platform evidence for a stopped C1 protocol session and its complete original
// member set. Individual CHECK acknowledgments and UPDATE notifications carry
// no claim about the end or reuse of the whole session.
struct SimRadioProtocolRoundRecovery {
    SimStepRef simOriginalCheck_;
    uint32_t simProtocolSession_;
    std::vector<SimRadioProtocolMember> simMembers_;
    SimEffectKnowledge simEffect_;
    bool simOldRoundEnded_;
    bool simCurrentStateVerified_;
    bool simResourcesReusable_;
};
class SimRadioResultSink {
public:
    virtual ~SimRadioResultSink() = default;
    virtual void AcceptRadioStep(const SimRadioSwitchResult &result) = 0;
    virtual void AcceptLateRadioEvidence(const SimRadioSwitchResult &result) = 0;
    virtual void ForwardRadioProtocolRoundRecovery(const SimRadioProtocolRoundRecovery &) {}
};
using SimRadioSendPermit = std::function<bool()>;
// A validates the original business target and grants R a short, synchronous registration domain.
// R evaluates stillAccepting at registration under its lock. It is a caller-safe A gate read.
using SimRadioPermissionRegistration = std::function<bool(const SimRadioSendPermit &stillAccepting)>;
using SimRadioSendQualification = std::function<bool(const SimRadioPermissionRegistration &registerPermission)>;
enum class SimRadioSubmitDisposition {
    ConfirmedNotSent, // strict proof that the platform handoff boundary was not crossed
    HandoffAccepted,   // request+token entered the transport association table
    HandoffUnknown,    // return failed/ended without proof that the handoff did not occur
};
// A消费；R复用三阶段控制器或原共享RIL专用命令，不反调旧混合Controller。
class SimRadioExecutionPort {
public:
    virtual ~SimRadioExecutionPort() = default;
    virtual SimPrimaryRadioObservation ReadPrimaryRadioObservation(SimSlotId slot) const = 0;
    // ConfirmedNotSent closes the entire original group. If an earlier member may
    // still have an effect, an unsent member returns HandoffUnknown instead.
    virtual SimRadioSubmitDisposition SwitchPrimaryRadio(const SimRadioSwitchRequest &request,
        const SimRadioSendQualification &qualify) = 0;
    virtual void EndLegacySenseSwitch(const SimStepRef &owner, const SimRadioDomainId &domain) = 0;
    virtual void AcknowledgeCompletedProtocolRound(const SimStepRef &, uint32_t) {}
};
// Narrow platform seam below R. The platform reports an opaque transport token and
// does not make A/R business decisions. Real RIL serial can be retained by an adapter.
struct SimRadioSubmitResult {
    SimRadioSubmitDisposition simDisposition_;
    std::optional<int32_t> simTransportSerial_;
};
enum class SimRadioOwnerTaskDisposition { ConfirmedNotQueued, Queued, QueueStateUnknown };
struct SimRadioOwnerTaskPost {
    SimRadioOwnerTaskDisposition simDisposition_;
    bool ConfirmedQueued() const { return simDisposition_ == SimRadioOwnerTaskDisposition::Queued; }
    bool MayHaveQueued() const { return simDisposition_ != SimRadioOwnerTaskDisposition::ConfirmedNotQueued; }
};
class SimRadioOwnerDispatchPort {
public:
    virtual ~SimRadioOwnerDispatchPort() = default;
    // QueueStateUnknown retains the original receipt until the Owner proves quiescence.
    virtual SimRadioOwnerTaskPost PostRadioOwnerTask(std::function<void()> task) = 0;
    // A missing value means the drain audit was unavailable; true proves quiescence.
    virtual std::optional<bool> RadioOwnerCallbacksDrained() const = 0;
};
class SimRadioPlatformPort {
public:
    virtual ~SimRadioPlatformPort() = default;
    virtual SimPrimaryRadioObservation ReadPrimaryRadioObservation(SimSlotId slot) const = 0;
    // For a routed request the adapter must verify the original native member,
    // endpoint and route revision in the same domain as irreversible send admission.
    // Call permit once, synchronously, in that domain, immediately before accepting the send.
    // A denied permit or invalidated route requires ConfirmedNotSent. The adapter cannot retain permit.
    virtual SimRadioSubmitResult SubmitPrimaryRadio(const SimRadioSwitchRequest &request,
        uint64_t transportToken, const SimRadioSendPermit &permit) = 0;
    virtual void EndLegacySenseSwitch(const SimStepRef &owner, const SimRadioDomainId &domain) = 0;
};
enum class SimPrimaryPhaseNotification { STARTED, FINISHED };
class SimAssignmentOutputPort {
public:
    virtual ~SimAssignmentOutputPort() = default;
    virtual void PublishPrimaryPhase(SimPrimaryPhaseNotification phase, bool isUserSet) = 0;
    virtual void PublishMainCardChanged(SimSlotId slot) = 0;
    virtual void PublishMainCardChanged(SimSlotId slot, SimSubscriptionId)
    { PublishMainCardChanged(slot); }
    virtual void PublishDefaultDataChanged(SimSlotId slot, SimSubscriptionId subscription) = 0;
    virtual void ReportDefaultDataSelection(SimSlotId slot) = 0;
    virtual bool PublishDefaultRoleChanged(SimDefaultRole, std::optional<SimSubscriptionId>) { return false; }
}; // FINISHED表示旧阶段结束，不冒充设备成功。
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_RADIO_EXECUTION_PORT_H
