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
struct CoreSimModulePorts {
    std::shared_ptr<AccountStore> accountStore;
    std::shared_ptr<AssignmentStore> assignmentStore;
    std::shared_ptr<AssignmentOutputPort> output;
    std::shared_ptr<LegacyIntCompletionPort> completion;
    std::shared_ptr<RadioPlatformPort> radio;
    std::shared_ptr<RetrySchedulerPort> scheduler;
    std::shared_ptr<RadioOwnerDispatchPort> ownerDispatch;
    std::function<std::optional<InitialRecoveryEvidence>(const ResourceKey &, RuntimeEpoch)> initialEvidence;
    std::shared_ptr<LegacyPrimaryHostPort> primaryHost {};
    std::shared_ptr<LegacyNumberHostPort> numberHost {};
    std::shared_ptr<MsisdnPlatformPort> msisdn {};
    std::shared_ptr<EfIoPort> efIo {};
    std::shared_ptr<PinIoPort> pinIo {};
    std::shared_ptr<LegacyPinHostPort> pinHost {};
    std::shared_ptr<LegacyPrimaryWaitPort> primaryWait {};
};

// Account and card facts confirmed by the startup source. M2 adds live observation and provider writes.
struct ConfirmedSlotAccount {
    CardApplicationTarget application;
    uint64_t generation;
    AccountRecord account;
    AccountDiscoveryStoreResult stored;
};

class SimModule final : public std::enable_shared_from_this<SimModule>, public RadioResultSink {
public:
    enum class DrainResult { Drained, CallbacksStillInFlight, DeviceEffectsUnresolved, BusinessEffectsUnresolved };
    RuntimeEpoch Epoch() const { return epoch_; }
    const SlotCatalog &Catalog() const { return *catalog_; }
    std::optional<BindingRef> FindBinding(SlotId slot) const;
    std::optional<AccountView> ReadAccount(SubscriptionId subscription,
        AccountReadView view = AccountReadView::Current) const;
    ReloadResult ReloadAccounts(AccountReadView view);
    std::optional<StoredAccountRoleFragment> ReadStoredAccountRoles(SubscriptionId id, AccountReadView view) const;
    int32_t SetShowNumber(int32_t slot, const std::u16string &number, LegacyCallerRef caller, LegacyCallbackRef callback);
    int32_t GetShowNumber(int32_t slot, LegacyCallerRef caller, LegacyCallbackRef callback);
    bool AcceptMsisdnEvidence(const MsisdnTransportEvidence &evidence);
    std::optional<RequestId> LoadIccid(const SessionRef &session);
    bool RefreshIccid(const SessionRef &session);
    std::optional<IccidRecords> ReadIccidRecords(const SessionRef &session);
    bool AcceptIccidIoEvidence(const CardCommandEvidence &evidence);
    std::optional<RequestId> LoadGid1(const SessionRef &session);
    bool RefreshGid1(const SessionRef &session);
    std::optional<std::string> ReadGid1Records(const SessionRef &session);
    bool AcceptGid1IoEvidence(const CardCommandEvidence &evidence);
    std::optional<RequestId> LoadImsi(const SessionRef &session);
    bool RefreshImsi(const SessionRef &session);
    std::optional<std::string> ReadImsiRecords(const SessionRef &session);
    std::optional<std::string> ReadImsiMcc(const SessionRef &session);
    std::optional<std::string> ReadImsiMnc(const SessionRef &session);
    bool AcceptImsiIoEvidence(const CardCommandEvidence &evidence);
    int32_t UnlockPin(int32_t slot, const std::u16string &pin, LegacyCallerRef caller, LegacyCallbackRef callback);
    int32_t UnlockPuk(int32_t slot, const std::u16string &newPin, const std::u16string &puk,
        LegacyCallerRef caller, LegacyCallbackRef callback);
    bool ObservePinLocked(const SessionRef &session);
    std::optional<CardLockState> ReadLockState(const SessionRef &session);
    bool AcceptPinIoEvidence(const CardCommandEvidence &evidence);
    int32_t SaveImsSwitch(int32_t slot, int32_t preference);
    int32_t QueryImsSwitch(int32_t slot, int32_t &preference);
    int32_t SetShowName(int32_t slot, const std::u16string &name, LegacyCallerRef caller);
    int32_t GetShowName(int32_t slot, std::u16string &name, LegacyCallerRef caller);
    int32_t SetSimLabelIndexByIccId(const std::string &iccid, int32_t label);
    bool ReconcileAccountMetadata(const AccountMetadataOperation &operation);
    AssignmentView ReadAssignment() const;
    std::optional<SessionRef> ObserveCardApplication(const CardApplicationTarget &application, uint64_t generation);
    std::optional<SessionRef> ObserveVerifiedCard(const CardApplicationTarget &application,
        uint64_t generation, const std::string &iccid);
    bool InvalidateVerifiedCard(const SessionRef &session);
    bool ReconcileDiscovery(DiscoveryCallRef call);
    std::optional<TopologyService::DiscoveryReceipt> ReadDiscoveryReceipt(DiscoveryCallRef call) const;
    size_t PendingDiscoveryRoles() const;
    std::optional<ConfirmedDiscoveryRoles> ReadConfirmedDiscoveryRoles(SubscriptionId id) const;
    std::optional<AssignmentService::C0Receipt> ReadC0Receipt() const;
    // Returns false if the reconciliation call is not admitted or Assignment rejects the evidence.
    // True means the evidence was accepted. The receipt can still have other unresolved effects.
    bool ReconcilePrimaryParameter(const C0ParameterOperation &operation);
    int32_t SetDefaultVoiceSlotId(int32_t slot, LegacyCallerRef caller);
    int32_t SetDefaultSmsSlotId(int32_t slot, LegacyCallerRef caller);
    std::optional<RoleProviderEvidence> ReadRoleProviderReceipt(DefaultRole role) const;
    bool ReconcileRoleProvider(const RoleProviderOperation &operation);
    int32_t SetDefaultCellularDataSlotId(int32_t slot, LegacyCallerRef caller);
    std::optional<C0ParameterEvidence> ReadDataParameterReceipt() const;
    bool ReconcileDataParameter(const C0ParameterOperation &operation);
    int32_t SetPrimarySlotId(int32_t slot, LegacyCallerRef caller);
    std::optional<RequestId> StartPrimarySwitch(const SwitchPrimaryCommand &command);
    bool AcceptRadioDeviceResult(const RadioDeviceResult &result);
    bool AcceptRadioC1RoundRecovery(const RadioC1RoundRecovery &evidence);
    bool AcceptPrimarySwitchTimeout(RequestId request, uint64_t elapsedMilliseconds);
    bool FlushRadioOwnerDeliveries();
    DrainResult StopAcceptingAndDrain();
    struct CloseReceipt {
        RuntimeEpoch epoch;
        bool sealed;
        bool drained;
        std::vector<uint64_t> moduleFrames;
        std::optional<uint64_t> primaryFrame;
        AssignmentService::CloseReceipt assignment;
        ResourceRadioRuntime::CloseReceipt radio;
        std::vector<CardCommandTransport::CloseEffect> card;
        std::vector<TopologyService::DiscoveryReceipt> discoveries;
        std::vector<AccountMetadataEvidence> metadata;
    };
    CloseReceipt ReadCloseReceipt() const;
    std::optional<ResourceState> ReadPrimaryResourceState() const;
private:
    bool AcceptEfIoEvidence(const CardCommandEvidence &evidence, CardCommandKind kind);
    friend CoreSimModuleCreationResult CreateCoreSimModule(CoreSimModulePorts ports,
        std::shared_ptr<const SlotCatalog> catalog, const std::vector<ConfirmedSlotAccount> &accounts);
    friend struct SimModuleDeleter;
    SimModule(CoreSimModulePorts ports, std::shared_ptr<const SlotCatalog> catalog, RuntimeEpoch epoch);
    ~SimModule() = default;
    bool InitializeResources();
    bool QueueModuleTask(const std::function<bool(std::function<void()>)> &post, std::function<void()> task);
    int32_t QueueNumberEntry(SlotId slot, LegacyCallerRef caller, LegacyCallbackRef callback,
        const std::optional<std::u16string> &number);
    int32_t QueuePinEntry(SlotId slot, const std::u16string &pin, const std::u16string *puk,
        LegacyCallerRef caller, LegacyCallbackRef callback);
    bool SeedAccount(const ConfirmedSlotAccount &confirmed);
    DrainResult ReadCloseStatus(PrimaryHostLifecycle::DrainResult primaryDrainResult) const;
    bool HasPendingBusinessEffects() const;
    void UpdateModuleKeepAlive();
    void AcceptRadioStep(const RadioSwitchResult &result) override;
    void AcceptLateRadioEvidence(const RadioSwitchResult &result) override;
    void AcceptC1RoundRecovery(const RadioC1RoundRecovery &evidence) override;
    int32_t SetDefaultCallMessageRole(DefaultRole role, int32_t slot, LegacyCallerRef caller);

    enum class ModuleCallAdmission { NEW_REQUEST, EXISTING_OPERATION_COMPLETION };
    enum class PrimaryCallAdmission { NEW_REQUEST, C0_PARAMETER_RECONCILIATION };
    struct ModuleCall {
        ModuleCall(CoreSimModuleHandle moduleOwner, uint64_t frameId, bool primaryCall)
            : module(std::move(moduleOwner)), callFrameId(frameId), isPrimaryCall(primaryCall) {}
        ModuleCall(ModuleCall &&) = default;
        ModuleCall(const ModuleCall &) = delete;
        ~ModuleCall()
        {
            if (module) {
                module->ReturnCallFrame(callFrameId, isPrimaryCall);
            }
        }
        CoreSimModuleHandle module;
        uint64_t callFrameId;
        bool isPrimaryCall;
    };
    std::optional<ModuleCall> AdmitPrimaryCall(PrimaryCallAdmission admission);
    std::optional<ModuleCall> AdmitModuleCall(ModuleCallAdmission admission);
    void ReturnCallFrame(uint64_t callFrameId, bool isPrimaryCall);

    CoreSimModulePorts ports_;
    const std::shared_ptr<const SlotCatalog> catalog_;
    const RuntimeEpoch epoch_;
    const ResourceKey primaryResource_ {"primary-shared"};
    ResourceBarrier resources_;
    ResourceRadioRuntime radio_;
    SessionRegistry sessions_;
    TopologyService topology_;
    CardObservationRuntime card_;
    CardCommandTransport cardTransport_;
    LegacyCompletion completion_;
    std::optional<MsisdnRuntime> msisdn_;
    std::optional<EfRecordsRuntime> efRecords_;
    std::optional<PinUnlockRuntime> pinUnlock_;
    std::optional<SetShowNumberUseCase> numbers_;
    std::optional<ShowNumberQuery> numberQuery_;
    std::shared_ptr<AssignmentService> assignment_;
    PrimaryHostLifecycle lifecycle_;
    mutable std::mutex admissionMutex_;
    bool acceptingNewCalls_ {true};
    uint64_t nextCallFrameId_ {1};
    std::set<uint64_t> activeOrdinaryCallFrameIds_;
    std::optional<uint64_t> activePrimaryCallFrameId_;
    bool drainVerificationInProgress_ {false};
    bool callAdmittedDuringDrainVerification_ {false};
    bool drainCompleted_ {false};
    // Keeps the module alive for pending effects and from Stop until Drain completes.
    CoreSimModuleHandle moduleKeepAlive_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSEMBLY_SIM_MODULE_H
