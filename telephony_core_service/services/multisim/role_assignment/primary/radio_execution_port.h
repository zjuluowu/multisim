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
struct RadioProtocolCapability {
    int32_t modemId;
    int32_t technology;
    bool operator==(const RadioProtocolCapability &other) const
    { return modemId == other.modemId && technology == other.technology; }
};
struct RadioProtocolMember {
    uint32_t nativeMember;
    SlotId route;
    uint64_t routeRevision;
    std::optional<RadioProtocolCapability> capability {};
    bool MatchesRoute(const RadioProtocolMember &other) const
    { return nativeMember == other.nativeMember && route == other.route && routeRevision == other.routeRevision; }
    bool operator==(const RadioProtocolMember &other) const
    { return MatchesRoute(other) && capability == other.capability; }
};
// Platform routing facts. Target member describes a route for the requested endpoint.
// Multiple endpoints can select the same native member.
struct PrimaryProtocolRouting {
    uint32_t targetMember;
    std::vector<RadioProtocolMember> members;
};
struct PrimaryRadioObservation {
    SlotId slot;
    std::optional<int32_t> currentModemId;
    bool dedicatedPrimaryRilSupported;
    bool vendorMappingRequired;
    uint64_t observationRevision;
    bool ordinarySwitchAllowed {true};
    std::optional<PrimaryProtocolRouting> routing {};
};
enum class RadioProtocolStatus { None, Success, Fail };
struct RadioProtocolPayload {
    RadioProtocolCapability capability;
    RadioProtocolStatus status;
};
struct RadioSwitchRequest {
    StepRef step;
    SlotId target;
    RadioDomainId domain;
    PrimarySwitchMode mode;
    std::optional<BindingRef> expectedBinding;
    uint32_t protocolSession;
    uint32_t phase;
    uint32_t memberCount {1};
    std::optional<RadioProtocolMember> member {};
    std::optional<RadioProtocolPayload> payload {};
    std::vector<RadioProtocolMember> roundMembers {};
};
struct RadioSwitchResult {
    StepRef step;
    SlotId memberSlot;
    std::optional<BindingRef> expectedBinding;
    uint32_t protocolSession;
    uint32_t phase;
    bool notify; // R delivers UPDATE as a NOTIFY and can attach the original error ACK to legacyResult.
    EffectKnowledge effect;
    int32_t legacyResult;
    bool recoveryVerified {false}; // Set by R after accepting the original transport's state evidence.
    std::optional<StepRef> completedC1Check {}; // R sets this on the last accepted COMPLETE.
};
struct RadioDeviceResult {
    uint64_t transportToken;
    RadioSwitchResult result;
    bool commandEnded;
    bool resourceReusable;
    bool currentStateVerified {false};
    std::optional<int32_t> transportSerial {std::nullopt};
};
// Platform evidence for a stopped C1 protocol session and its complete original
// member set. Individual CHECK acknowledgments and UPDATE notifications carry
// no claim about the end or reuse of the whole session.
struct RadioC1RoundRecovery {
    StepRef originalCheck;
    uint32_t protocolSession;
    std::vector<RadioProtocolMember> members;
    EffectKnowledge effect;
    bool oldRoundEnded;
    bool currentStateVerified;
    bool resourcesReusable;
};
class RadioResultSink {
public:
    virtual ~RadioResultSink() = default;
    virtual void AcceptRadioStep(const RadioSwitchResult &result) = 0;
    virtual void AcceptLateRadioEvidence(const RadioSwitchResult &result) = 0;
    virtual void AcceptC1RoundRecovery(const RadioC1RoundRecovery &) {}
};
using RadioSendPermit = std::function<bool()>;
// A validates the original business target and grants R a short, synchronous registration domain.
// R evaluates stillAccepting at registration under its lock. It is a caller-safe A gate read.
using RadioPermissionRegistration = std::function<bool(const RadioSendPermit &stillAccepting)>;
using RadioSendQualification = std::function<bool(const RadioPermissionRegistration &registerPermission)>;
enum class RadioSubmitDisposition {
    ConfirmedNotSent, // strict proof that the platform handoff boundary was not crossed
    HandoffAccepted,   // request+token entered the transport association table
    HandoffUnknown,    // return failed/ended without proof that the handoff did not occur
};
// A消费；R复用三阶段控制器或原共享RIL专用命令，不反调旧混合Controller。
class RadioExecutionPort {
public:
    virtual ~RadioExecutionPort() = default;
    virtual PrimaryRadioObservation ReadPrimaryRadioObservation(SlotId slot) const = 0;
    // ConfirmedNotSent closes the entire original group. If an earlier member may
    // still have an effect, an unsent member returns HandoffUnknown instead.
    virtual RadioSubmitDisposition SwitchPrimaryRadio(const RadioSwitchRequest &request,
        const RadioSendQualification &qualify) = 0;
    virtual void EndLegacySenseSwitch(const StepRef &owner, const RadioDomainId &domain) = 0;
    virtual void AcknowledgeCompletedC1Round(const StepRef &, uint32_t) {}
};
// Narrow platform seam below R. The platform reports an opaque transport token and
// does not make A/R business decisions. Real RIL serial can be retained by an adapter.
struct RadioSubmitResult {
    RadioSubmitDisposition disposition;
    std::optional<int32_t> transportSerial;
};
enum class RadioOwnerTaskDisposition { ConfirmedNotQueued, Queued, QueueStateUnknown };
struct RadioOwnerTaskPost {
    RadioOwnerTaskDisposition disposition;
    bool ConfirmedQueued() const { return disposition == RadioOwnerTaskDisposition::Queued; }
    bool MayHaveQueued() const { return disposition != RadioOwnerTaskDisposition::ConfirmedNotQueued; }
};
class RadioOwnerDispatchPort {
public:
    virtual ~RadioOwnerDispatchPort() = default;
    // QueueStateUnknown retains the original receipt until the Owner proves quiescence.
    virtual RadioOwnerTaskPost PostRadioOwnerTask(std::function<void()> task) = 0;
    // A missing value means the drain audit was unavailable; true proves quiescence.
    virtual std::optional<bool> RadioOwnerCallbacksDrained() const = 0;
};
class RadioPlatformPort {
public:
    virtual ~RadioPlatformPort() = default;
    virtual PrimaryRadioObservation ReadPrimaryRadioObservation(SlotId slot) const = 0;
    // For a routed request the adapter must verify the original native member,
    // endpoint and route revision in the same domain as irreversible send admission.
    // Call permit once, synchronously, in that domain, immediately before accepting the send.
    // A denied permit or invalidated route requires ConfirmedNotSent. The adapter cannot retain permit.
    virtual RadioSubmitResult SubmitPrimaryRadio(const RadioSwitchRequest &request,
        uint64_t transportToken, const RadioSendPermit &permit) = 0;
    virtual void EndLegacySenseSwitch(const StepRef &owner, const RadioDomainId &domain) = 0;
};
enum class PrimaryPhaseNotification { STARTED, FINISHED };
class AssignmentOutputPort {
public:
    virtual ~AssignmentOutputPort() = default;
    virtual void PublishPrimaryPhase(PrimaryPhaseNotification phase, bool isUserSet) = 0;
    virtual void PublishMainCardChanged(SlotId slot) = 0;
    virtual void PublishMainCardChanged(SlotId slot, SubscriptionId)
    { PublishMainCardChanged(slot); }
    virtual void PublishDefaultDataChanged(SlotId slot, SubscriptionId subscription) = 0;
    virtual void ReportDefaultDataSelection(SlotId slot) = 0;
    virtual bool PublishDefaultRoleChanged(DefaultRole, std::optional<SubscriptionId>) { return false; }
}; // FINISHED表示旧阶段结束，不冒充设备成功。
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_RADIO_EXECUTION_PORT_H
