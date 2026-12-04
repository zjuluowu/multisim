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

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ASSIGNMENT_SERVICE_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ASSIGNMENT_SERVICE_H

#include "infrastructure/request/runtime_operation_store.h"
#include <array>
#include <atomic>
#include <mutex>
#include <vector>
#include "role_assignment/assignment_requests.h"
#include "role_assignment/assignment_aggregate.h"
#include "role_assignment/account_role_protocol.h"
#include "role_assignment/assignment_store.h"
#include "role_assignment/primary/radio_execution_port.h"
#include "role_assignment/primary/primary_topology_port.h"
#include "role_assignment/profile_preference_port.h"
#include "account/account_role_planning_port.h"
#include "account/activation/activation_assignment_port.h"

namespace OHOS::Telephony::MultiSim {
// A唯一应用写入口；跨Owner只依消费方所需窄端口，不认识T具体Service。
class SimAssignmentService final : public SimRadioResultSink, public SimProfilePreferencePort,
    public SimAccountRolePlanningPort, public SimActivationAssignmentPort, public SimScheduledRetrySink,
    public std::enable_shared_from_this<SimAssignmentService> {
public:
    enum class SimPrimarySwitchScope { ExistingBranches, DirectPrimaryUpdateOnly, TrackedHost };
    enum class SimPrimaryProjectionStage { Preference, PrimaryParameters, MainNotification, DataParameters, DataNotification, Completion };
    struct SimPrimaryProjectionReceipt {
        SimRequestId simRequest_;
        SimPrimaryProjectionStage simOutstanding_;
        SimBindingRef simBinding_;
        std::array<std::optional<SimTrackedParameterEvidence>, static_cast<size_t>(SimTrackedParameterKey::Count)> simWrites_ {};
        bool simBusinessSucceeded_ {false};
        uint32_t simWriteSet_ {kPrimaryRoleWriteSet};
        bool simStoreCallInFlight_ {false};
        std::optional<SimPrimaryParameterSnapshot> simRestore_ {};
        bool simRestoreAfterPrewrite_ {false};
    };

    SimAssignmentService(const SimSlotCatalog &catalog, SimAssignmentStore &store, SimRadioExecutionPort &radio,
        SimAssignmentOutputPort &output, SimPrimaryTopologyPort &topology, SimLegacyIntCompletionPort &completion,
        SimRuntimeEpoch epoch, SimPrimarySwitchScope primaryScope = SimPrimarySwitchScope::ExistingBranches);
    int32_t SetDefaultRole(const SimSetRoleCommand &command);
    void SetDefaultRole(const SimSetRoleCommand &command, const SimBindingRef &binding, const SimCompletionPlan &completion);
    void SetDefaultRole(const SimSetRoleCommand &command, const std::optional<SimBindingRef> &binding,
        const SimCompletionPlan &completion);
    std::optional<SimRoleProviderEvidence> ReadRoleProviderReceipt(SimDefaultRole role) const;
    bool ReconcileRoleProvider(const SimRoleProviderOperation &operation);
    std::optional<SimTrackedParameterEvidence> ReadDataParameterReceipt() const;
    SimRequestId StartPrimarySwitch(const SimSwitchPrimaryCommand &command);
    void AcceptRadioStep(const SimRadioSwitchResult &result) override;
    void AcceptLateRadioEvidence(const SimRadioSwitchResult &result) override;
    void ForwardRadioProtocolRoundRecovery(const SimRadioProtocolRoundRecovery &evidence) override;
    std::optional<SimEffectKnowledge> ReadPrimaryDeviceEvidence(const SimStepRef &original) const;
    std::optional<uint64_t> ReadLegacyPrimaryWaitBudget(SimRequestId request) const;
    bool AcceptPrimarySwitchTimeout(SimRequestId request, uint64_t elapsedMilliseconds);
    bool AcceptProtocolRetryDue(SimRequestId request);
    void BindRetryScheduler(const std::shared_ptr<SimRetrySchedulerPort> &scheduler);
    bool AcceptScheduledProtocolRetry(const SimScheduledRetryEvent &event) override;
    void RequestStopAccepting();
    struct ScheduledRetryStopResult {
        bool simNoPending_;
        bool simCancellationAcknowledged_;
    };
    ScheduledRetryStopResult StopAcceptingAndObserveScheduledRetries();
    bool StopAcceptingAndCancelScheduledRetries();
    bool IsStoppingPrimaryRequests() const;
    bool HasPendingDeviceEffects() const;
    struct PrimaryCloseEffects {
        bool simDevice_;
        bool simStore_;
        bool simCompletedDeviceNeedsReconciliation_;
        bool HasBusinessEffects() const { return simStore_ || simCompletedDeviceNeedsReconciliation_; }
    };
    PrimaryCloseEffects ReadPrimaryCloseEffects() const;
    struct PendingPrimaryWork {
        SimStepRef simCurrent_;
        std::optional<SimStepRef> simOriginalCheck_;
        uint32_t simProtocolSession_;
        std::optional<uint64_t> simRetryTask_;
        std::optional<uint64_t> simProtocolDeadline_;
        bool simDeviceEnded_;
    };
    struct CloseReceipt {
        std::vector<PendingPrimaryWork> simPrimary_;
        std::optional<SimPrimaryProjectionReceipt> simParameterWrites_;
        std::vector<SimRoleProviderEvidence> simProviderWrites_;
        std::vector<SimAccountRoleFragment> simDiscoveryRoles_;
    };
    CloseReceipt ReadCloseReceipt() const;
    std::optional<SimPrimaryProjectionReceipt> ReadPrimaryProjectionReceipt() const;
    bool ReconcileTrackedParameter(const SimTrackedParameterOperation &operation);
    void RetryPrimaryAfterReconciliation(SimRequestId request);
    SimAssignmentView ReadLegacyAssignment() const;
    SimLegacyActivationWaitResult WaitForLegacyPrimaryBeforeActivation(SimSlotId slot) override;
    std::optional<SimActivationConflictLease> AdmitActivationBeforeDevice(
        const SimActivationConflictRequest &request) override;
    bool ReleaseActivationConflict(const SimActivationConflictLease &lease,
        const SimActivationConflictEndEvidence &evidence) override;
    bool TransferActivationConflictToReconciliation(const SimActivationConflictLease &lease,
        SimEffectKnowledge effect) override;
    void AcceptEntryPrimaryPreference(bool userSet) override;
    void RecheckPrimaryAfterAccountChange(const SimPrimaryRecheck &cause) override;
    void AcceptLocalProfilePreference(const SimStepRef &source, SimSlotId slot) override;
    std::optional<SimAccountRoleFragment> PrepareAccountRoleFragment(const SimAccountRolePlanningInput &input) override;
    bool AcceptDiscoveredRoleProjection(const SimAccountRoleFragment &planned, SimSubscriptionId assigned) override;
    bool StillOwnsInitialRoleReservation(const SimAccountRoleFragment &planned) const override;
    bool FinalizeInitialRoleReservation(const SimAccountRoleFragment &planned,
        const SimInitialRoleFinalizationEvidence &evidence) override;
    void ConfirmInitialRoleReceipt(const SimAccountRoleFragment &planned,
        const SimInitialRoleFinalizationEvidence &evidence) override;
    size_t PendingDiscoveryRoles() const;
    std::optional<SimConfirmedDiscoveryRoles> ReadConfirmedDiscoveryRoles(SimSubscriptionId id) const;
    uint64_t ReadRoleProjectionRevision(bool historicalView) const override;
    std::optional<SimStoredAccountRoleFragment> ReadStoredAccountRoles(SimSubscriptionId id, bool historical) const;
    void AcceptReloadedRoleProjectionSet(const SimRoleReloadDelivery &delivery) override;
private:
    mutable std::recursive_mutex simPrimaryCommitMutex_;
    struct SimPrimarySwitchStartContext {
        const SimSwitchPrimaryCommand &simCommand_;
        SimRequestId simRequest_;
        const SimSlotDescriptor *simTarget_ {nullptr};
        std::optional<SimPrimaryTargetFacts> simFacts_;
        std::optional<SimPrimaryRadioObservation> simObservation_;
        std::optional<SimRadioProtocolMember> simTargetMember_;
    };
    bool ReadInitialPrimarySwitchTarget(SimPrimarySwitchStartContext &context);
    bool ReadCurrentPrimarySwitchObservation(SimPrimarySwitchStartContext &context, bool directPrimaryUpdateOnly,
        std::unique_lock<std::recursive_mutex> &guard);
    bool PlanPreparedPrimarySwitch(SimPrimarySwitchStartContext &context, bool directPrimaryUpdateOnly, SimPrimarySwitchMode &mode);
    void ExecutePreparedPrimarySwitch(SimPrimarySwitchStartContext &context, SimPrimarySwitchMode mode, bool trackedHost,
        std::unique_lock<std::recursive_mutex> &guard);
    void ExecuteDedicatedPrimarySwitch(SimPrimarySwitchStartContext &context, SimPrimarySwitchMode mode,
        std::unique_lock<std::recursive_mutex> &guard);
    std::optional<bool> WritePrimaryPreferenceBeforeDedicatedSwitch(SimPrimarySwitchStartContext &simPrimarySwitchContext,
        SimStepRef &simPrimaryPreferenceStep, std::unique_lock<std::recursive_mutex> &simPrimaryCommitGuard);
    void SubmitDedicatedPrimarySwitch(const SimPrimarySwitchStartContext &context, const SimStepRef &sentStep,
        bool preferenceSettled, std::unique_lock<std::recursive_mutex> &guard);
    void ExecuteThreePhasePrimarySwitch(SimPrimarySwitchStartContext &context,
        std::unique_lock<std::recursive_mutex> &guard);
    std::optional<SimPrimaryParameterSnapshot> ReadThreePhaseOldParameters(
        std::unique_lock<std::recursive_mutex> &guard);
    bool PrepareThreePhaseParameters(SimPrimarySwitchStartContext &context, SimStepRef &step,
        const SimPrimaryParameterSnapshot &oldParameters, std::unique_lock<std::recursive_mutex> &guard);
    void ExecuteParameterOnlyPrimarySwitch(const SimPrimarySwitchStartContext &context);
    void CompleteOnce(SimRequestId request, const SimCompletionPlan &plan, int32_t result,
        SimTerminalState terminal, std::unique_lock<std::recursive_mutex> *commit = nullptr);
    bool WriteTrackedParameter(SimTrackedParameterKey key, SimStepRef &step, const SimPrimaryTargetFacts *facts, bool userSet,
        std::unique_lock<std::recursive_mutex> &guard, const SimPrimaryParameterSnapshot *restore = nullptr,
        bool requireOpenAdmission = false);
    bool RestoreTrackedPrimary(SimStepRef &step, const SimPrimaryTargetFacts &facts, const SimPrimaryParameterSnapshot &old,
        std::unique_lock<std::recursive_mutex> &guard);
    bool PrepareTrackedProtocolParameters(SimStepRef &step, const SimPrimaryTargetFacts &facts, const SimPrimaryParameterSnapshot &old,
        std::optional<bool> preference, std::unique_lock<std::recursive_mutex> &guard);
    void FailProtocolPreparation(SimRequestId request, const SimRadioDomainId &domain, SimTransitionPhase phase,
        const SimCompletionPlan &completion, std::unique_lock<std::recursive_mutex> &guard);
    bool ContinuePrimaryRestore(SimStepRef &step, std::unique_lock<std::recursive_mutex> &guard);
    void AcceptRestoredPrimaryProjection(const SimPrimaryParameterSnapshot &old);
    void RunTrackedPrimaryParameters(SimStepRef step, SimTransitionPhase phase, const SimSwitchPrimaryCommand &command,
        const SimSlotDescriptor &target, const SimPrimaryTargetFacts &facts, std::unique_lock<std::recursive_mutex> &guard,
        const SimPrimaryParameterSnapshot *protocolPrewrite = nullptr);
    void FinishProtocolPhase(const SimStepRef &step, const SimRadioDomainId &domain,
        std::unique_lock<std::recursive_mutex> &guard);
    bool ScheduleProtocolRetry(SimRequestId request, uint32_t attempt, std::unique_lock<std::recursive_mutex> &guard);
    bool ArmProtocolDeadline(const SimStepRef &step, std::unique_lock<std::recursive_mutex> &guard);
    void CancelProtocolDeadline(const SimStepRef &step, std::unique_lock<std::recursive_mutex> &guard);
    void CancelScheduledTask(std::optional<uint64_t> task, std::unique_lock<std::recursive_mutex> &guard);
    enum class PrimarySwitchExpirationSource { LEGACY_WAIT_BUDGET, PROTOCOL_DEADLINE };
    bool ExpirePrimarySwitch(SimRequestId request, PrimarySwitchExpirationSource source,
        std::unique_lock<std::recursive_mutex> &guard);
    struct RoleProviderReceipt {
        SimRoleProviderEvidence simEvidence_;
        uint32_t simWriteSet_;
        bool simReconcilable_ {false};
    };
    std::array<std::optional<RoleProviderReceipt>, 2> simRoleProviderReceipts_;
    const bool simSupportsRoleProvider_;
    const bool simHasIndependentRoleTransactions_;
    const SimSlotCatalog &simSlotCatalog_;
    const SimPrimarySwitchScope simPrimarySwitchScope_;
    const SimRuntimeEpoch simReloadEpoch_;
    std::optional<SimPrimaryProjectionReceipt> simPrimaryProjectionReceipt_;
    SimAssignmentAggregate simAssignmentService_;
    SimRuntimeOperationStore simRuntimeOperationStore_;
    SimAssignmentStore &simStorePort_;
    SimRadioExecutionPort &simRadioPort_;
    SimAssignmentOutputPort &simOutputPort_;
    SimPrimaryTopologyPort &simTopologyService_;
    SimLegacyIntCompletionPort &simCompletionPort_;
    SimAccountRoleProtocol simAccountRoleProtocol_; // 原角色资格/两投影唯一状态，不与另一套角色缓存并存。
    enum class ConflictKind { Primary, Activation };
    struct AssignmentConflictRegistration {
        SimStepRef simOwner_;
        ConflictKind simKind_;
        std::optional<SimSessionRef> simSentSession_;
        std::vector<SimRadioDomainId> simRadioDomains_;
        bool simReservesPrimaryParameterDomain_;
        bool simReconciling_;
    };
    // Primary与Activation在这一个A准入登记处核验完整冲突集合并一次预留，不先后持域嵌套等。
    // Release/Transfer核验epoch/owner/request/step、domain和token；旧完成不清新登记。
    std::map<uint64_t, AssignmentConflictRegistration> simAssignmentConflictsByToken_;
    struct PendingPrimarySwitch {
        SimStepRef simStep_;
        SimPrimaryTargetFacts simFacts_;
        SimSlotDescriptor simTarget_;
        std::string simIccid_;
        bool simUserSet_;
        SimCompletionPlan simCompletion_;
        SimPrimarySwitchMode simMode_;
        uint32_t simPhase_ {0};
        uint32_t simProtocolSession_ {0};
        uint32_t simTargetMember_;
        std::vector<SimRadioProtocolMember> simMembers_;
        std::vector<SimSlotId> simCompletedMembers_;
        SimPrimaryParameterSnapshot simOldParameters_;
        bool simRoundFailed_ {false};
        uint32_t simAttemptCount_ {0};
        bool simCompletionDelivered_ {false};
        bool simRetryReady_ {false};
        bool simRetryScheduled_ {false};
        uint64_t simRetryScheduleGeneration_ {0};
        std::optional<uint64_t> simRetrySchedulerTask_;
        std::optional<SimEffectKnowledge> simLateDeviceEffect_;
        bool simTimeoutDeliveryInFlight_ {false};
        bool simNoDeviceEffect_ {false};
        uint64_t simProtocolDeadlineGeneration_ {0};
        std::optional<uint64_t> simProtocolDeadlineTask_ {};
        std::map<SimSlotId, SimRadioSwitchResult> simLateProtocolEvidence_ {};
        std::optional<SimStepRef> simOriginalProtocolCheck_ {};
        bool simProtocolPhaseEndStarted_ {false};
        bool simProtocolDeviceEnded_ {false};
    };
    using PendingPrimaryIterator = std::map<uint64_t, PendingPrimarySwitch>::iterator;
    struct SimRadioProtocolRoundAcknowledgement {
        std::optional<SimStepRef> simCompletedCheck_;
        uint32_t simProtocolSession_;
    };
    bool MatchesPendingPrimaryRadioResult(const PendingPrimarySwitch &pending, const SimRadioSwitchResult &result) const;
    bool ConsumeProtocolPhaseResult(PendingPrimarySwitch &pending, const SimRadioSwitchResult &result,
        std::unique_lock<std::recursive_mutex> &guard);
    void CompleteAcceptedPrimaryRadioResult(PendingPrimaryIterator pending, const SimRadioSwitchResult &result,
        std::unique_lock<std::recursive_mutex> &guard);
    void AcknowledgeCompletedRadioProtocolRound(const SimRadioProtocolRoundAcknowledgement &acknowledgement);
    void CompleteFailedProtocolRadioResult(PendingPrimaryIterator pending, const SimRadioSwitchResult &result,
        const SimRadioProtocolRoundAcknowledgement &acknowledgement,
        std::unique_lock<std::recursive_mutex> &guard);
    void ScheduleFailedProtocolRadioRetry(PendingPrimaryIterator pending, const SimRadioSwitchResult &result,
        std::unique_lock<std::recursive_mutex> &guard);
    void CompleteTrackedPrimaryRadioSuccess(PendingPrimaryIterator pending, const SimRadioSwitchResult &result,
        const SimRadioProtocolRoundAcknowledgement &acknowledgement, bool prewrittenProtocol,
        std::unique_lock<std::recursive_mutex> &guard);
    void CompleteLegacyPrimaryRadioSuccess(PendingPrimaryIterator pending, const SimRadioSwitchResult &result,
        const SimRadioProtocolRoundAcknowledgement &acknowledgement, std::unique_lock<std::recursive_mutex> &guard);
    void CompleteUnsuccessfulPrimaryRadioResult(PendingPrimaryIterator pending, const SimRadioSwitchResult &result,
        bool bindingCurrent, const SimRadioProtocolRoundAcknowledgement &acknowledgement,
        std::unique_lock<std::recursive_mutex> &guard);
    void FinishUnsuccessfulPrimaryRadioDevice(PendingPrimaryIterator pending, const SimRadioSwitchResult &result,
        bool needsReconciliation, const SimRadioProtocolRoundAcknowledgement &acknowledgement,
        std::unique_lock<std::recursive_mutex> &guard);
    bool AcceptProtocolRetryDue(SimRequestId request, std::unique_lock<std::recursive_mutex> &guard);
    SimRadioSubmitDisposition SubmitRadioOutsideCommit(const SimRadioSwitchRequest &device, const SimPrimaryTargetFacts &facts,
        std::unique_lock<std::recursive_mutex> &guard);
    void FinishPrimaryWithNoDeviceEffect(const SimStepRef &step);
    void FinishProtocolWithNoDeviceEffect(PendingPrimarySwitch &round, std::unique_lock<std::recursive_mutex> &guard,
        bool wholeRoundVerified = false);
    void AcceptLateRadioEvidenceLocked(const SimRadioSwitchResult &result, std::unique_lock<std::recursive_mutex> &guard);
    bool SubmitProtocolCheck(const SimStepRef &step, std::unique_lock<std::recursive_mutex> &guard);
    bool SubmitProtocolRound(const PendingPrimarySwitch &round, std::unique_lock<std::recursive_mutex> &guard);
    std::map<uint64_t, PendingPrimarySwitch> simPendingPrimarySwitches_;
    std::weak_ptr<SimRetrySchedulerPort> simAssignmentRetrySchedulerPort_;
    bool simRetrySchedulerIsBound_ {false};
    std::atomic<bool> simIsStopping_ {false};
    uint64_t simNextRetryScheduleGeneration_ {1};
    uint32_t simNextRadioProtocolSession_ {1};
    uint64_t simNextAssignmentConflictToken_ {1};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ASSIGNMENT_SERVICE_H
