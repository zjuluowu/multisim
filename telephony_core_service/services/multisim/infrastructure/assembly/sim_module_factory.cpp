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
#include "infrastructure/assembly/sim_module.h"
#include "infrastructure/compatibility/api/legacy_sim_facade.h"

#include <atomic>
#include <limits>
#include <stdexcept>
#include <set>
#include <utility>

namespace OHOS::Telephony::MultiSim {
namespace {
std::optional<RuntimeEpoch> AllocateEpoch()
{
    // A process-local generation; cross-process recovery must establish its own initial evidence.
    static std::atomic<uint64_t> next {1};
    auto current = next.load(std::memory_order_relaxed);
    while (current != std::numeric_limits<uint64_t>::max()) {
        if (next.compare_exchange_weak(current, current + 1, std::memory_order_relaxed)) {
            return RuntimeEpoch {0, current};
        }
    }
    return std::nullopt;
}

bool ValidCatalog(const SlotCatalog &catalog)
{
    std::set<SlotId> slots;
    for (const auto &slot : catalog.Slots()) {
        if (slot.slot.legacySlotId < 0 || !slots.insert(slot.slot).second) {
            return false;
        }
    }
    return !slots.empty();
}
} // namespace

SimModule::SimModule(CoreSimModulePorts ports, std::shared_ptr<const SlotCatalog> catalog, RuntimeEpoch epoch)
    : ports_(std::move(ports)), catalog_(std::move(catalog)), epoch_(epoch), resources_(epoch_),
      radio_(resources_, *ports_.radio, {primaryResource_},
          ports_.primaryWait ? ResourceRadioRuntime::Mode::Execute : ResourceRadioRuntime::Mode::ObserveOnly),
      sessions_(epoch_),
      topology_(*catalog_, *ports_.accountStore, epoch_), card_(*catalog_, sessions_, topology_, epoch_),
      cardTransport_(card_, resources_, epoch_),
      completion_(*ports_.completion, ports_.primaryHost.get(), ports_.numberHost.get(), ports_.pinHost.get(),
          ports_.primaryWait.get()),
      assignment_(std::make_shared<AssignmentService>(*catalog_, *ports_.assignmentStore, radio_,
          *ports_.output, topology_, completion_, epoch_, ports_.primaryWait ?
              AssignmentService::PrimaryScope::TrackedHost : AssignmentService::PrimaryScope::C0Only)),
      lifecycle_(assignment_, radio_, *ports_.scheduler, ports_.ownerDispatch)
{
    for (const auto &slot : catalog_->Slots()) {
        (void)topology_.AcceptSlotAssembly(slot.slot, true);
    }
    topology_.BindRolePlanner(*assignment_);
    if (ports_.efIo) { efRecords_.emplace(card_, cardTransport_, *ports_.efIo); }
    if (ports_.pinIo && ports_.pinHost && ports_.primaryHost) {
        pinUnlock_.emplace(card_, cardTransport_, *ports_.pinIo, completion_);
    }
    assignment_->BindRetryScheduler(ports_.scheduler);
    radio_.BindOwnerDispatch(ports_.ownerDispatch);
    if (ports_.numberHost && ports_.msisdn && ports_.primaryHost) {
        msisdn_.emplace(card_, cardTransport_, *ports_.msisdn);
        numbers_.emplace(topology_, *msisdn_, completion_, epoch_);
        numberQuery_.emplace(topology_, *msisdn_, *ports_.numberHost);
        msisdn_->BindNumberSink(*numbers_);
    }
}

bool SimModule::InitializeResources()
{
    std::set<ResourceKey> keys {primaryResource_};
    if (msisdn_) {
        for (const auto &slot : catalog_->Slots()) {
            if (const auto key = ports_.msisdn->ResourceFor(slot.slot)) { keys.insert(*key); }
        }
    }
    if (ports_.efIo) {
        const auto cardKeys = ports_.efIo->InitialResources();
        keys.insert(cardKeys.begin(), cardKeys.end());
    }
    if (pinUnlock_) {
        const auto pinKeys = ports_.pinIo->InitialResources();
        keys.insert(pinKeys.begin(), pinKeys.end());
    }
    auto provider = std::move(ports_.initialEvidence);
    for (const auto &key : keys) {
        if (!resources_.RegisterForInitialCheck(key)) { return false; }
        const auto evidence = provider(key, epoch_);
        if (!evidence || !resources_.AcceptInitialRecoveryEvidence(key, *evidence)) { return false; }
    }
    return true;
}

bool SimModule::SeedAccount(const ConfirmedSlotAccount &confirmed)
{
    const auto slot = confirmed.application.slot;
    if (!catalog_->Find(slot) || topology_.FindBinding(slot) || confirmed.application.applicationKey.empty()) {
        return false;
    }
    const SessionRef session {epoch_, confirmed.application, confirmed.generation};
    return sessions_.PublishVerifiedSession(session) && topology_.AcceptSlotAssembly(slot, true) &&
        topology_.AcceptStoredDiscovery({session, 1, confirmed.account.iccid}, confirmed.account, confirmed.stored);
}

ReloadResult SimModule::ReloadAccounts(AccountReadView view)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return {}; }
    return topology_.ReloadAccounts(view);
}

std::optional<StoredAccountRoleFragment> SimModule::ReadStoredAccountRoles(SubscriptionId id,
    AccountReadView view) const
{
    return assignment_->ReadStoredAccountRoles(id, view == AccountReadView::Historical);
}

std::optional<BindingRef> SimModule::FindBinding(SlotId slot) const
{
    return topology_.FindBinding(slot);
}

std::optional<AccountView> SimModule::ReadAccount(SubscriptionId subscription, AccountReadView view) const
{
    return topology_.ReadAccount(subscription, view);
}

bool SimModule::QueueModuleTask(const std::function<bool(std::function<void()>)> &post, std::function<void()> task)
{
    auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return false; }
    const auto lifetime = std::make_shared<ModuleCall>(std::move(*call));
    try {
        return post([lifetime, task = std::move(task)]() mutable {
            const auto executing = std::move(lifetime);
            if (!executing) { return; }
            auto work = std::move(task);
            work();
        });
    } catch (const std::exception &) {
        return false;
    }
}

int32_t SimModule::SetShowNumber(int32_t slot, const std::u16string &number, LegacyCallerRef caller,
    LegacyCallbackRef callback)
{
    return QueueNumberEntry({slot}, caller, callback, number);
}

int32_t SimModule::GetShowNumber(int32_t slot, LegacyCallerRef caller, LegacyCallbackRef callback)
{
    return QueueNumberEntry({slot}, caller, callback, std::nullopt);
}

int32_t SimModule::QueueNumberEntry(SlotId slot, LegacyCallerRef caller, LegacyCallbackRef callback,
    const std::optional<std::u16string> &number)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    const auto checked = LegacySimFacade::CheckNumberEntry(slot, caller, callback, number.has_value(),
        numberQuery_.has_value(), *ports_.primaryHost);
    if (checked != 0) { return checked; }
    const auto errors = LegacySimFacade::NumberErrors(*ports_.primaryHost);
    const auto receiver = ports_.numberHost->RetainNumberCallback(callback);
    if (!receiver) { return errors.unavailable; }
    const auto post = [this](auto task) { return ports_.numberHost->PostNumberTask(std::move(task)); };
    if (!QueueModuleTask(post, [this, post, slot, receiver = *receiver, number, errors] {
        if (number) {
            const CompletionPlan plan {CallbackCompletionRoute {receiver}, true};
            if (!catalog_->Find(slot)) {
                completion_.CompleteShowNumber({plan, errors.unavailable, EffectKnowledge::NotSent, {}});
            } else {
                numbers_->StartAtExecutionPoint({{slot}, *number, plan}, errors);
            }
            return;
        }
        ShowNumberRead result {{}, NumberSource::Empty, errors.unavailable};
        if (catalog_->Find(slot)) {
            result = numberQuery_->QueryWithConditionalBackwrite(
                {slot}, errors, [this, post](NumberBackwrite backwrite) {
                    QueueModuleTask(post, [this, backwrite = std::move(backwrite)] {
                        numberQuery_->RunIndependentBackwrite(backwrite);
                    });
                });
        }
        ports_.numberHost->TransferOriginalNumberRead(receiver, result);
    })) {
        ports_.numberHost->ReleaseNumberCallback(*receiver);
        return errors.unavailable;
    }
    return 0;
}

bool SimModule::AcceptMsisdnEvidence(const MsisdnTransportEvidence &evidence)
{
    if (!msisdn_ || evidence.ticket.step.request.owner != RequestOwner::ShowNumber ||
        evidence.ticket.kind != CardCommandKind::WriteMsisdn) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return cardTransport_.AcceptEvidence(evidence);
}

std::optional<RequestId> SimModule::LoadIccid(const SessionRef &session)
{
    if (!efRecords_) { return std::nullopt; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return efRecords_->Load(session, EfField::Iccid);
}

bool SimModule::RefreshIccid(const SessionRef &session)
{
    if (!efRecords_) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return false; }
    return efRecords_->Refresh(session, EfField::Iccid);
}

std::optional<IccidRecords> SimModule::ReadIccidRecords(const SessionRef &session)
{
    if (!efRecords_) { return std::nullopt; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return efRecords_->ReadIccid(session);
}

bool SimModule::AcceptIccidIoEvidence(const CardCommandEvidence &evidence)
{
    return AcceptEfIoEvidence(evidence, CardCommandKind::ReadIccid);
}

std::optional<RequestId> SimModule::LoadGid1(const SessionRef &session)
{
    if (!efRecords_) { return std::nullopt; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return efRecords_->Load(session, EfField::Gid1);
}

bool SimModule::RefreshGid1(const SessionRef &session)
{
    if (!efRecords_) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return false; }
    return efRecords_->Refresh(session, EfField::Gid1);
}

std::optional<std::string> SimModule::ReadGid1Records(const SessionRef &session)
{
    if (!efRecords_) { return std::nullopt; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return efRecords_->ReadGid1(session);
}

bool SimModule::AcceptGid1IoEvidence(const CardCommandEvidence &evidence)
{
    return AcceptEfIoEvidence(evidence, CardCommandKind::ReadGid1);
}

std::optional<RequestId> SimModule::LoadImsi(const SessionRef &session)
{
    if (!efRecords_) { return std::nullopt; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return efRecords_->Load(session, EfField::Imsi);
}

bool SimModule::RefreshImsi(const SessionRef &session)
{
    if (!efRecords_) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return false; }
    return efRecords_->Refresh(session, EfField::Imsi);
}

std::optional<std::string> SimModule::ReadImsiRecords(const SessionRef &session)
{
    if (!efRecords_) { return std::nullopt; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return efRecords_->ReadImsi(session);
}

std::optional<std::string> SimModule::ReadImsiMcc(const SessionRef &session)
{
    if (!efRecords_) { return std::nullopt; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return efRecords_->ReadImsiMcc(session);
}

std::optional<std::string> SimModule::ReadImsiMnc(const SessionRef &session)
{
    if (!efRecords_) { return std::nullopt; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return efRecords_->ReadImsiMnc(session);
}

bool SimModule::AcceptImsiIoEvidence(const CardCommandEvidence &evidence)
{
    const bool accepted = AcceptEfIoEvidence(evidence, CardCommandKind::ReadImsi);
    if (accepted && efRecords_ &&
        efRecords_->ReadImsi(evidence.ticket.session)) {
        completion_.NotifyImsiLoaded(evidence.ticket.session);
    }
    return accepted;
}

bool SimModule::AcceptEfIoEvidence(const CardCommandEvidence &evidence, CardCommandKind kind)
{
    if (!efRecords_ || evidence.ticket.step.request.owner != RequestOwner::LocalCard ||
        evidence.ticket.kind != kind) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return cardTransport_.AcceptEvidence(evidence);
}

int32_t SimModule::UnlockPin(int32_t slot, const std::u16string &pin, LegacyCallerRef caller,
    LegacyCallbackRef callback)
{
    return QueuePinEntry({slot}, pin, nullptr, caller, callback);
}

int32_t SimModule::UnlockPuk(int32_t slot, const std::u16string &newPin, const std::u16string &puk,
    LegacyCallerRef caller, LegacyCallbackRef callback)
{
    return QueuePinEntry({slot}, newPin, &puk, caller, callback);
}

int32_t SimModule::QueuePinEntry(SlotId slot, const std::u16string &pin, const std::u16string *puk,
    LegacyCallerRef caller, LegacyCallbackRef callback)
{
    if (!ports_.primaryHost) { return -1; }
    auto &host = *ports_.primaryHost;
    const auto unavailable = host.PrimaryError(LegacyPrimaryError::Unavailable);
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return unavailable; }
    if (!host.IsSystemCaller(caller)) { return host.PrimaryError(LegacyPrimaryError::NonSystemCaller); }
    if (!host.CanSetTelephonyState(caller)) { return host.PrimaryError(LegacyPrimaryError::PermissionDenied); }
    if (!pinUnlock_ || callback.token == 0) { return unavailable; }
    if (!catalog_->Find(slot) || !host.SupportsPrimarySlot(slot)) {
        return host.PrimaryError(LegacyPrimaryError::InvalidSlot);
    }
    const auto receiver = ports_.pinHost->RetainPinCallback(callback);
    if (!receiver) { return unavailable; }
    if (!QueueModuleTask([this](auto task) { return ports_.pinHost->PostPinTask(std::move(task)); },
        [this, slot, pin, puk = puk ? std::make_optional(*puk) : std::nullopt, receiver = *receiver] {
            if (puk) {
                pinUnlock_->UnlockPuk(slot, pin, *puk, receiver);
            } else {
                pinUnlock_->Unlock(slot, pin, receiver);
            }
        })) {
        ports_.pinHost->ReleasePinCallback(*receiver);
        return unavailable;
    }
    return 0;
}

bool SimModule::ObservePinLocked(const SessionRef &session)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return false; }
    return card_.ObservePinLocked(session);
}

std::optional<CardLockState> SimModule::ReadLockState(const SessionRef &session)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return card_.ReadLockState(session);
}

bool SimModule::AcceptPinIoEvidence(const CardCommandEvidence &evidence)
{
    if (!pinUnlock_ || evidence.ticket.step.request.owner != RequestOwner::LocalCard ||
        (evidence.ticket.kind != CardCommandKind::UnlockPin &&
            evidence.ticket.kind != CardCommandKind::UnlockPuk)) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return cardTransport_.AcceptEvidence(evidence);
}

int32_t SimModule::SaveImsSwitch(int32_t slot, int32_t preference)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    return LegacySimFacade::SaveImsSwitch({slot}, *catalog_, *ports_.primaryHost, completion_,
        [&](const CompletionPlan &plan) { return topology_.SaveImsPreference({{slot}}, preference, plan); });
}

int32_t SimModule::QueryImsSwitch(int32_t slot, int32_t &preference)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    return LegacySimFacade::QueryImsSwitch({slot}, *catalog_, *ports_.primaryHost,
        [&] { return topology_.QueryImsPreference({{slot}}, preference); });
}

int32_t SimModule::SetShowName(int32_t slot, const std::u16string &name, LegacyCallerRef caller)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    return LegacySimFacade::SetShowName({slot}, caller, *catalog_, *ports_.primaryHost, completion_,
        [this](SlotId target) { return card_.HasVerifiedCard(target); },
        [&](const CompletionPlan &plan) { return topology_.SetDisplayName({{slot}}, name, plan); });
}

int32_t SimModule::GetShowName(int32_t slot, std::u16string &name, LegacyCallerRef caller)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    return LegacySimFacade::GetShowName({slot}, caller, *catalog_, *ports_.primaryHost, name,
        [this](SlotId target) { return card_.HasVerifiedCard(target); },
        [&] { return topology_.ReadAccountAtSlot({{slot}}); });
}

int32_t SimModule::SetSimLabelIndexByIccId(const std::string &iccid, int32_t label)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    return LegacySimFacade::SetSimLabelIndexByIccId(*ports_.primaryHost, completion_,
        [&](const CompletionPlan &plan) { return topology_.SetSimLabel(iccid, label, plan); });
}

bool SimModule::ReconcileAccountMetadata(const AccountMetadataOperation &operation)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return topology_.ReconcileMetadata(operation);
}

AssignmentView SimModule::ReadAssignment() const
{
    return assignment_->ReadLegacyAssignment();
}

std::optional<AssignmentService::C0Receipt> SimModule::ReadC0Receipt() const
{
    return assignment_->ReadC0Receipt();
}

std::optional<ResourceState> SimModule::ReadPrimaryResourceState() const
{
    return resources_.ReadState(primaryResource_);
}

std::optional<SimModule::ModuleCall> SimModule::AdmitPrimaryCall(PrimaryCallAdmission admission)
{
    std::lock_guard<std::mutex> guard(admissionMutex_);
    if (drainCompleted_ || activePrimaryCallFrameId_ || nextCallFrameId_ == std::numeric_limits<uint64_t>::max()) {
        return std::nullopt;
    }
    const bool hasOutstandingC0Receipt = assignment_->ReadC0Receipt().has_value();
    const bool isReconciliation = admission == PrimaryCallAdmission::C0_PARAMETER_RECONCILIATION;
    if (isReconciliation ? !hasOutstandingC0Receipt : (!acceptingNewCalls_ || hasOutstandingC0Receipt)) {
        return std::nullopt;
    }
    activePrimaryCallFrameId_ = nextCallFrameId_++;
    if (drainVerificationInProgress_) {
        callAdmittedDuringDrainVerification_ = true;
    }
    return ModuleCall {shared_from_this(), *activePrimaryCallFrameId_, true};
}

int32_t SimModule::SetPrimarySlotId(int32_t slot, LegacyCallerRef caller)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitPrimaryCall(PrimaryCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    std::function<bool(RequestId, uint64_t)> timeout;
    if (ports_.primaryWait) {
        timeout = [this](RequestId request, uint64_t elapsed) {
            return AcceptPrimarySwitchTimeout(request, elapsed);
        };
    }
    return LegacySimFacade::SetPrimarySlotId({slot}, caller, *catalog_, *ports_.primaryHost, topology_, completion_,
        [this](SlotId target) { return card_.HasVerifiedCard(target); },
        [this](const SwitchPrimaryCommand &command) {
            const auto request = StartLegacyPrimarySwitch(*assignment_, command);
            return LegacySimFacade::PrimaryStart {request, assignment_->ReadLegacyPrimaryWaitBudget(request)};
        }, timeout);
}

int32_t SimModule::SetDefaultCellularDataSlotId(int32_t slot, LegacyCallerRef caller)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    return LegacySimFacade::SetDefaultCellularDataSlotId({slot}, caller, *catalog_, *ports_.primaryHost, topology_,
        completion_, *assignment_, [this](SlotId target) { return card_.HasVerifiedCard(target); });
}

int32_t SimModule::SetDefaultVoiceSlotId(int32_t slot, LegacyCallerRef caller)
{
    return SetDefaultCallMessageRole(DefaultRole::Voice, slot, caller);
}

int32_t SimModule::SetDefaultSmsSlotId(int32_t slot, LegacyCallerRef caller)
{
    return SetDefaultCallMessageRole(DefaultRole::Sms, slot, caller);
}

int32_t SimModule::SetDefaultCallMessageRole(DefaultRole role, int32_t slot, LegacyCallerRef caller)
{
    if (!ports_.primaryHost) { return -1; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return ports_.primaryHost->PrimaryError(LegacyPrimaryError::Unavailable); }
    return LegacySimFacade::SetDefaultCallMessageRole(role, {slot}, caller, *catalog_, *ports_.primaryHost,
        topology_, completion_, *assignment_, [this](SlotId target) { return card_.HasVerifiedCard(target); });
}

std::optional<RoleProviderEvidence> SimModule::ReadRoleProviderReceipt(DefaultRole role) const
{
    return assignment_->ReadRoleProviderReceipt(role);
}

bool SimModule::ReconcileRoleProvider(const RoleProviderOperation &operation)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return assignment_->ReconcileRoleProvider(operation);
}

std::optional<C0ParameterEvidence> SimModule::ReadDataParameterReceipt() const
{
    return assignment_->ReadDataParameterReceipt();
}

bool SimModule::ReconcileDataParameter(const C0ParameterOperation &operation)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    const auto receipt = assignment_->ReadDataParameterReceipt();
    return receipt && receipt->operation == operation && assignment_->ReconcileC0Parameter(operation);
}

std::optional<RequestId> SimModule::StartPrimarySwitch(const SwitchPrimaryCommand &command)
{
    const auto call = AdmitPrimaryCall(PrimaryCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return assignment_->StartPrimarySwitch(command);
}

bool SimModule::AcceptRadioDeviceResult(const RadioDeviceResult &result)
{
    if (!ports_.primaryWait) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return radio_.AcceptDeviceResult(result);
}

bool SimModule::AcceptRadioC1RoundRecovery(const RadioC1RoundRecovery &evidence)
{
    if (!ports_.primaryWait) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return radio_.RecoverC1Round(evidence);
}

bool SimModule::AcceptPrimarySwitchTimeout(RequestId request, uint64_t elapsedMilliseconds)
{
    if (!ports_.primaryWait) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return assignment_->AcceptPrimarySwitchTimeout(request, elapsedMilliseconds);
}

bool SimModule::FlushRadioOwnerDeliveries()
{
    if (!ports_.primaryWait) { return false; }
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return radio_.FlushOwnerDeliveries();
}

void SimModule::AcceptRadioStep(const RadioSwitchResult &result)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return; }
    assignment_->AcceptRadioStep(result);
}

void SimModule::AcceptLateRadioEvidence(const RadioSwitchResult &result)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return; }
    assignment_->AcceptLateRadioEvidence(result);
}

void SimModule::AcceptC1RoundRecovery(const RadioC1RoundRecovery &evidence)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return; }
    assignment_->AcceptC1RoundRecovery(evidence);
}

bool SimModule::ReconcilePrimaryParameter(const C0ParameterOperation &operation)
{
    const auto call = AdmitPrimaryCall(PrimaryCallAdmission::C0_PARAMETER_RECONCILIATION);
    if (!call) { return false; }
    return assignment_->ReconcileC0Parameter(operation);
}

SimModule::DrainResult SimModule::StopAcceptingAndDrain()
{
    const auto self = shared_from_this();
    {
        std::lock_guard<std::mutex> guard(admissionMutex_);
        if (drainCompleted_) {
            return DrainResult::Drained;
        }
        if (acceptingNewCalls_) {
            acceptingNewCalls_ = false;
            moduleKeepAlive_ = self;
            if (ports_.primaryWait) { assignment_->RequestStopAccepting(); }
            cardTransport_.SealLocalCommands();
            topology_.SealDiscovery();
            topology_.SealReload();
        }
        if (activePrimaryCallFrameId_ || !activeOrdinaryCallFrameIds_.empty() || drainVerificationInProgress_) {
            return DrainResult::CallbacksStillInFlight;
        }
        drainVerificationInProgress_ = true;
        callAdmittedDuringDrainVerification_ = false;
    }

    try {
        const auto first = lifecycle_.ObserveClose();
        {
            std::lock_guard<std::mutex> guard(admissionMutex_);
            const auto status = ReadCloseStatus(first.result);
            if (status != DrainResult::Drained) {
                drainVerificationInProgress_ = false;
                return status;
            }
        }
        const auto second = lifecycle_.ObserveClose();
        std::lock_guard<std::mutex> guard(admissionMutex_);
        drainVerificationInProgress_ = false;
        const auto status = ReadCloseStatus(second.result);
        if (status != DrainResult::Drained) { return status; }
        if (!first.SameActivity(second)) { return DrainResult::CallbacksStillInFlight; }
        drainCompleted_ = true;
        moduleKeepAlive_.reset();
        return DrainResult::Drained;
    } catch (const std::exception &) {
        std::lock_guard<std::mutex> guard(admissionMutex_);
        drainVerificationInProgress_ = false;
        return DrainResult::CallbacksStillInFlight;
    }
}

SimModule::DrainResult SimModule::ReadCloseStatus(PrimaryHostLifecycle::DrainResult primaryDrainResult) const
{
    // Called with the admission lock. An original frame can both enter and
    // return between observations, leaving the in-flight counters at zero.
    if (callAdmittedDuringDrainVerification_ || activePrimaryCallFrameId_ || !activeOrdinaryCallFrameIds_.empty() ||
        primaryDrainResult == PrimaryHostLifecycle::DrainResult::CallbacksStillInFlight) {
        return DrainResult::CallbacksStillInFlight;
    }
    if (primaryDrainResult == PrimaryHostLifecycle::DrainResult::DeviceEffectsUnresolved) {
        return DrainResult::DeviceEffectsUnresolved;
    }
    if (cardTransport_.HasPending()) { return DrainResult::DeviceEffectsUnresolved; }
    if (primaryDrainResult == PrimaryHostLifecycle::DrainResult::BusinessEffectsUnresolved ||
        HasPendingBusinessEffects()) {
        return DrainResult::BusinessEffectsUnresolved;
    }
    return DrainResult::Drained;
}

std::optional<SimModule::ModuleCall> SimModule::AdmitModuleCall(ModuleCallAdmission admission)
{
    std::lock_guard<std::mutex> guard(admissionMutex_);
    if (drainCompleted_ || (admission == ModuleCallAdmission::NEW_REQUEST && !acceptingNewCalls_) ||
        nextCallFrameId_ == std::numeric_limits<uint64_t>::max()) {
        return std::nullopt;
    }
    const auto callFrameId = nextCallFrameId_++;
    activeOrdinaryCallFrameIds_.insert(callFrameId);
    if (drainVerificationInProgress_) {
        callAdmittedDuringDrainVerification_ = true;
    }
    return ModuleCall {shared_from_this(), callFrameId, false};
}

void SimModule::ReturnCallFrame(uint64_t callFrameId, bool isPrimaryCall)
{
    std::lock_guard<std::mutex> guard(admissionMutex_);
    if (isPrimaryCall) {
        if (activePrimaryCallFrameId_ == callFrameId) {
            activePrimaryCallFrameId_.reset();
        }
    } else {
        activeOrdinaryCallFrameIds_.erase(callFrameId);
    }
    UpdateModuleKeepAlive();
}

SimModule::CloseReceipt SimModule::ReadCloseReceipt() const
{
    CloseReceipt receipt {};
    receipt.epoch = epoch_;
    {
        std::lock_guard<std::mutex> guard(admissionMutex_);
        receipt.sealed = !acceptingNewCalls_;
        receipt.drained = drainCompleted_;
        receipt.primaryFrame = activePrimaryCallFrameId_;
        receipt.moduleFrames.assign(activeOrdinaryCallFrameIds_.begin(), activeOrdinaryCallFrameIds_.end());
    }
    receipt.assignment = assignment_->ReadCloseReceipt();
    receipt.radio = radio_.ReadCloseReceipt();
    receipt.card = cardTransport_.ReadCloseEffects();
    receipt.discoveries = topology_.ReadPendingDiscoveries();
    receipt.metadata = topology_.ReadPendingMetadata();
    return receipt;
}

void SimModule::UpdateModuleKeepAlive()
{
    if (HasPendingBusinessEffects() || (ports_.primaryWait &&
        (assignment_->HasPendingDeviceEffects() || !radio_.DeviceResourcesDrained() ||
            radio_.HasCompletedC1Receipts()))) {
        moduleKeepAlive_ = shared_from_this();
    } else if (acceptingNewCalls_) {
        moduleKeepAlive_.reset();
    }
}

bool SimModule::HasPendingBusinessEffects() const
{
    return assignment_->ReadPrimaryCloseEffects().HasBusinessEffects() || assignment_->ReadDataParameterReceipt() ||
        assignment_->ReadRoleProviderReceipt(DefaultRole::Voice) || assignment_->ReadRoleProviderReceipt(DefaultRole::Sms) ||
        cardTransport_.HasPending() || topology_.PendingDiscoveryCount() || topology_.PendingMetadataCount() || assignment_->PendingDiscoveryRoles();
}

std::optional<SessionRef> SimModule::ObserveCardApplication(const CardApplicationTarget &application, uint64_t generation)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return card_.ObserveCardApplication(application, generation);
}

std::optional<SessionRef> SimModule::ObserveVerifiedCard(const CardApplicationTarget &application,
    uint64_t generation, const std::string &iccid)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::NEW_REQUEST);
    if (!call) { return std::nullopt; }
    return card_.ObserveVerifiedCard(application, generation, iccid);
}

bool SimModule::InvalidateVerifiedCard(const SessionRef &session)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return card_.InvalidateVerifiedCard(session);
}

bool SimModule::ReconcileDiscovery(DiscoveryCallRef original)
{
    const auto call = AdmitModuleCall(ModuleCallAdmission::EXISTING_OPERATION_COMPLETION);
    if (!call) { return false; }
    return topology_.ReconcileDiscovery(original);
}

std::optional<TopologyService::DiscoveryReceipt> SimModule::ReadDiscoveryReceipt(DiscoveryCallRef call) const
{
    return topology_.ReadDiscoveryReceipt(call);
}

std::optional<ConfirmedDiscoveryRoles> SimModule::ReadConfirmedDiscoveryRoles(SubscriptionId id) const
{
    return assignment_->ReadConfirmedDiscoveryRoles(id);
}

size_t SimModule::PendingDiscoveryRoles() const
{
    return assignment_->PendingDiscoveryRoles();
}

void SimModuleDeleter::operator()(SimModule *module) const
{
    delete module;
}

CoreSimModuleCreationResult CreateCoreSimModule(CoreSimModulePorts ports,
    std::shared_ptr<const SlotCatalog> catalog, const std::vector<ConfirmedSlotAccount> &accounts)
{
    using Stage = SimModuleInitFailure::Stage;
    Stage stage = Stage::ValidateCatalog;
    try {
        if (!catalog || !ValidCatalog(*catalog)) {
            return SimModuleInitFailure {stage, -1};
        }
        stage = Stage::BindHostPorts;
        if (!ports.accountStore || !ports.assignmentStore || !ports.output || !ports.completion ||
            !ports.radio || !ports.scheduler || !ports.ownerDispatch || !ports.initialEvidence) {
            return SimModuleInitFailure {stage, -1};
        }
        if (ports.primaryWait && (!ports.primaryHost || !ports.assignmentStore->SupportsTrackedC0())) {
            return SimModuleInitFailure {stage, -1};
        }
        stage = Stage::AllocateCore;
        const auto epoch = AllocateEpoch();
        if (!epoch) { return SimModuleInitFailure {stage, -1}; }
        CoreSimModuleHandle module(new SimModule(std::move(ports), std::move(catalog), *epoch), SimModuleDeleter {});
        stage = Stage::InitializeResources;
        if (!module->InitializeResources()) { return SimModuleInitFailure {stage, -1}; }
        stage = Stage::SeedAccount;
        for (const auto &account : accounts) {
            if (!module->SeedAccount(account)) { return SimModuleInitFailure {stage, -1}; }
        }
        module->radio_.BindResultSink(module);
        return module;
    } catch (const std::exception &) {
        return SimModuleInitFailure {stage, -1};
    }
}
} // namespace OHOS::Telephony::MultiSim
