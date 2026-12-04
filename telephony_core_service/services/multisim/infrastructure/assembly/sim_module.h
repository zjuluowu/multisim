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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §5.2、§7.1、§14.2～14.3、§22.1。
// M1 core assembly; Legacy attachment and product startup remain separate.

#ifndef OHOS_TELEPHONY_MULTISIM_ASSEMBLY_SIM_MODULE_H
#define OHOS_TELEPHONY_MULTISIM_ASSEMBLY_SIM_MODULE_H

#include <set>
#include "infrastructure/assembly/sim_module_factory.h"
#include "infrastructure/assembly/primary_host_lifecycle.h"
#include "account/topology_service.h"
#include "infrastructure/compatibility/events/legacy_completion.h"
#include "card/runtime/card_observation_runtime.h"
#include "card/records/ef_records_runtime.h"
#include "card/security/pin_unlock_runtime.h"
#include "card/runtime/msisdn_runtime.h"
#include "account/number/set_show_number_use_case.h"
#include "account/number/show_number_query.h"

namespace OHOS::Telephony::MultiSim {
// Startup adapters are dedicated to this instance, except for the borrowed platform service.
struct SimCoreModulePorts {
    std::shared_ptr<SimAccountStore> simAccountStore_;
    std::shared_ptr<SimAssignmentStore> simAssignmentStore_;
    std::shared_ptr<SimAssignmentOutputPort> simOutput_;
    std::shared_ptr<SimLegacyIntCompletionPort> simCompletion_;
    std::shared_ptr<SimRadioPlatformPort> simRadio_;
    std::shared_ptr<SimRetrySchedulerPort> simScheduler_;
    std::shared_ptr<SimRadioOwnerDispatchPort> simOwnerDispatch_;
    std::function<std::optional<SimInitialRecoveryEvidence>(const SimResourceKey &, SimRuntimeEpoch)> simInitialEvidence_;
    std::shared_ptr<SimLegacyPrimaryHostPort> simPrimaryHost_ {};
    std::shared_ptr<SimLegacyNumberHostPort> simNumberHost_ {};
    std::shared_ptr<SimMsisdnPlatformPort> simMsisdn_ {};
    std::shared_ptr<SimEfIoPort> simEfIo_ {};
    std::shared_ptr<SimPinIoPort> simPinIo_ {};
    std::shared_ptr<SimLegacyPinHostPort> simPinHost_ {};
    std::shared_ptr<SimLegacyPrimaryWaitPort> simPrimaryWait_ {};
};

// Account and card facts confirmed by the startup source. M2 adds live observation and provider writes.
struct SimConfirmedSlotAccount {
    SimCardApplicationTarget simApplication_;
    uint64_t simGeneration_;
    SimAccountRecord simAccount_;
    SimAccountDiscoveryStoreResult simStored_;
};

class SimModule final : public std::enable_shared_from_this<SimModule>, public SimRadioResultSink {
public:
    enum class DrainResult { Drained, CallbacksStillInFlight, DeviceEffectsUnresolved, BusinessEffectsUnresolved };
    SimRuntimeEpoch Epoch() const { return simRuntimeEpoch_; }
    const SimSlotCatalog &Catalog() const { return *simSlotCatalog_; }
    std::optional<SimBindingRef> FindBinding(SimSlotId slot) const;
    std::optional<SimAccountView> ReadAccount(SimSubscriptionId subscription,
        SimAccountReadView view = SimAccountReadView::Current) const;
    SimReloadResult ReloadAccounts(SimAccountReadView view);
    std::optional<SimStoredAccountRoleFragment> ReadStoredAccountRoles(SimSubscriptionId id, SimAccountReadView view) const;
    int32_t SetShowNumber(int32_t slot, const std::u16string &number, SimLegacyCallerRef caller, SimLegacyCallbackRef callback);
    int32_t GetShowNumber(int32_t slot, SimLegacyCallerRef caller, SimLegacyCallbackRef callback);
    bool AcceptMsisdnEvidence(const SimMsisdnTransportEvidence &evidence);
    std::optional<SimRequestId> LoadIccid(const SimSessionRef &session);
    bool RefreshIccid(const SimSessionRef &session);
    std::optional<SimIccidRecords> ReadIccidRecords(const SimSessionRef &session);
    bool AcceptIccidIoEvidence(const SimCardCommandEvidence &evidence);
    std::optional<SimRequestId> LoadGid1(const SimSessionRef &session);
    bool RefreshGid1(const SimSessionRef &session);
    std::optional<std::string> ReadGid1Records(const SimSessionRef &session);
    bool AcceptGid1IoEvidence(const SimCardCommandEvidence &evidence);
    std::optional<SimRequestId> LoadImsi(const SimSessionRef &session);
    bool RefreshImsi(const SimSessionRef &session);
    std::optional<std::string> ReadImsiRecords(const SimSessionRef &session);
    std::optional<std::string> ReadImsiMcc(const SimSessionRef &session);
    std::optional<std::string> ReadImsiMnc(const SimSessionRef &session);
    bool AcceptImsiIoEvidence(const SimCardCommandEvidence &evidence);
    int32_t UnlockPin(int32_t slot, const std::u16string &pin, SimLegacyCallerRef caller, SimLegacyCallbackRef callback);
    int32_t UnlockPuk(int32_t slot, const std::u16string &newPin, const std::u16string &puk,
        SimLegacyCallerRef caller, SimLegacyCallbackRef callback);
    bool ObservePinLocked(const SimSessionRef &session);
    std::optional<SimCardLockState> ReadLockState(const SimSessionRef &session);
    bool AcceptPinIoEvidence(const SimCardCommandEvidence &evidence);
    int32_t SaveImsSwitch(int32_t slot, int32_t preference);
    int32_t QueryImsSwitch(int32_t slot, int32_t &preference);
    int32_t SetShowName(int32_t slot, const std::u16string &name, SimLegacyCallerRef caller);
    int32_t GetShowName(int32_t slot, std::u16string &name, SimLegacyCallerRef caller);
    int32_t SetSimLabelIndexByIccId(const std::string &iccid, int32_t label);
    bool ReconcileAccountMetadata(const SimAccountMetadataOperation &operation);
    SimAssignmentView ReadAssignment() const;
    std::optional<SimSessionRef> ObserveCardApplication(const SimCardApplicationTarget &application, uint64_t generation);
    std::optional<SimSessionRef> ObserveVerifiedCard(const SimCardApplicationTarget &application,
        uint64_t generation, const std::string &iccid);
    bool InvalidateVerifiedCard(const SimSessionRef &session);
    bool ReconcileDiscovery(SimDiscoveryCallRef call);
    std::optional<SimTopologyService::DiscoveryReceipt> ReadDiscoveryReceipt(SimDiscoveryCallRef call) const;
    size_t PendingDiscoveryRoles() const;
    std::optional<SimConfirmedDiscoveryRoles> ReadConfirmedDiscoveryRoles(SimSubscriptionId id) const;
    std::optional<SimAssignmentService::SimPrimaryProjectionReceipt> ReadPrimaryProjectionReceipt() const;
    // Returns false if the reconciliation call is not admitted or Assignment rejects the evidence.
    // True means the evidence was accepted. The receipt can still have other unresolved effects.
    bool ReconcilePrimaryParameter(const SimTrackedParameterOperation &operation);
    int32_t SetDefaultVoiceSlotId(int32_t slot, SimLegacyCallerRef caller);
    int32_t SetDefaultSmsSlotId(int32_t slot, SimLegacyCallerRef caller);
    std::optional<SimRoleProviderEvidence> ReadRoleProviderReceipt(SimDefaultRole role) const;
    bool ReconcileRoleProvider(const SimRoleProviderOperation &operation);
    int32_t SetDefaultCellularDataSlotId(int32_t slot, SimLegacyCallerRef caller);
    std::optional<SimTrackedParameterEvidence> ReadDataParameterReceipt() const;
    bool ReconcileDataParameter(const SimTrackedParameterOperation &operation);
    int32_t SetPrimarySlotId(int32_t slot, SimLegacyCallerRef caller);
    std::optional<SimRequestId> StartPrimarySwitch(const SimSwitchPrimaryCommand &command);
    bool AcceptRadioDeviceResult(const SimRadioDeviceResult &result);
    bool AcceptRadioProtocolRoundRecovery(const SimRadioProtocolRoundRecovery &evidence);
    bool AcceptPrimarySwitchTimeout(SimRequestId request, uint64_t elapsedMilliseconds);
    bool FlushRadioOwnerDeliveries();
    DrainResult StopAcceptingAndDrain();
    struct CloseReceipt {
        SimRuntimeEpoch simEpoch_;
        bool simSealed_;
        bool simDrained_;
        std::vector<uint64_t> simModuleFrames_;
        std::optional<uint64_t> simPrimaryFrame_;
        SimAssignmentService::CloseReceipt simAssignment_;
        SimResourceRadioRuntime::CloseReceipt simRadio_;
        std::vector<SimCardCommandTransport::CloseEffect> simCard_;
        std::vector<SimTopologyService::DiscoveryReceipt> simDiscoveries_;
        std::vector<SimAccountMetadataEvidence> simMetadata_;
    };
    CloseReceipt ReadCloseReceipt() const;
    std::optional<SimResourceState> ReadPrimaryResourceState() const;
private:
    bool AcceptEfIoEvidence(const SimCardCommandEvidence &evidence, SimCardCommandKind kind);
    friend SimCoreModuleCreationResult CreateCoreSimModule(SimCoreModulePorts ports,
        std::shared_ptr<const SimSlotCatalog> catalog, const std::vector<SimConfirmedSlotAccount> &accounts);
    friend struct SimModuleDeleter;
    SimModule(SimCoreModulePorts ports, std::shared_ptr<const SimSlotCatalog> catalog, SimRuntimeEpoch epoch);
    ~SimModule() = default;
    bool InitializeResources();
    bool QueueModuleTask(const std::function<bool(std::function<void()>)> &post, std::function<void()> task);
    int32_t QueueNumberEntry(SimSlotId slot, SimLegacyCallerRef caller, SimLegacyCallbackRef callback,
        const std::optional<std::u16string> &number);
    int32_t QueuePinEntry(SimSlotId slot, const std::u16string &pin, const std::u16string *puk,
        SimLegacyCallerRef caller, SimLegacyCallbackRef callback);
    bool SeedAccount(const SimConfirmedSlotAccount &confirmed);
    DrainResult ReadCloseStatus(SimPrimaryHostLifecycle::DrainResult primaryDrainResult) const;
    bool HasPendingBusinessEffects() const;
    void UpdateModuleKeepAlive();
    void AcceptRadioStep(const SimRadioSwitchResult &result) override;
    void AcceptLateRadioEvidence(const SimRadioSwitchResult &result) override;
    void ForwardRadioProtocolRoundRecovery(const SimRadioProtocolRoundRecovery &evidence) override;
    int32_t SetDefaultCallMessageRole(SimDefaultRole role, int32_t slot, SimLegacyCallerRef caller);

    enum class SimModuleCallAdmission { NEW_REQUEST, EXISTING_OPERATION_COMPLETION };
    enum class SimPrimaryCallAdmission { NEW_REQUEST, TRACKED_PARAMETER_RECONCILIATION };
    struct SimModuleCallLease {
        SimModuleCallLease(SimCoreModuleHandle moduleOwner, uint64_t frameId, bool primaryCall)
            : simModule_(std::move(moduleOwner)), simCallFrameId_(frameId), simIsPrimaryCall_(primaryCall) {}
        SimModuleCallLease(SimModuleCallLease &&) = default;
        SimModuleCallLease(const SimModuleCallLease &) = delete;
        ~SimModuleCallLease()
        {
            if (simModule_) {
                simModule_->ReturnCallFrame(simCallFrameId_, simIsPrimaryCall_);
            }
        }
        SimCoreModuleHandle simModule_;
        uint64_t simCallFrameId_;
        bool simIsPrimaryCall_;
    };
    std::optional<SimModuleCallLease> AdmitPrimaryCall(SimPrimaryCallAdmission simPrimaryCallAdmission);
    std::optional<SimModuleCallLease> AdmitModuleCall(SimModuleCallAdmission simModuleCallAdmission);
    void ReturnCallFrame(uint64_t callFrameId, bool isPrimaryCall);

    SimCoreModulePorts simModulePorts_;
    const std::shared_ptr<const SimSlotCatalog> simSlotCatalog_;
    const SimRuntimeEpoch simRuntimeEpoch_;
    const SimResourceKey simPrimaryResourceKey_ {"primary-shared"};
    SimResourceBarrier simResourceBarrier_;
    SimResourceRadioRuntime simRadioPort_;
    SimSessionRegistry simSessionRegistry_;
    SimTopologyService simTopologyService_;
    SimCardObservationRuntime simCardObservationRuntime_;
    SimCardCommandTransport simCardCommandTransport_;
    SimLegacyCompletion simCompletionPort_;
    std::optional<SimMsisdnRuntime> simMsisdnRuntime_;
    std::optional<SimEfRecordsRuntime> simEfRecordsRuntime_;
    std::optional<SimPinUnlockRuntime> simPinUnlockRuntime_;
    std::optional<SimSetShowNumberUseCase> simSetShowNumberUseCase_;
    std::optional<SimShowNumberQuery> simShowNumberQuery_;
    std::shared_ptr<SimAssignmentService> simAssignmentService_;
    SimPrimaryHostLifecycle simPrimaryHostLifecycle_;
    mutable std::mutex simModuleAdmissionMutex_;
    bool simAcceptingNewModuleCalls_ {true};
    uint64_t simNextModuleCallFrameId_ {1};
    std::set<uint64_t> simActiveOrdinaryModuleCallFrameIds_;
    std::optional<uint64_t> simActivePrimaryCallFrameId_;
    bool simModuleDrainVerificationInProgress_ {false};
    bool simModuleCallAdmittedDuringDrainVerification_ {false};
    bool simModuleDrainCompleted_ {false};
    // Keeps the module alive for pending effects and from Stop until Drain completes.
    SimCoreModuleHandle simModuleKeepAlive_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSEMBLY_SIM_MODULE_H
