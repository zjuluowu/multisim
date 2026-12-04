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
#include "account/topology_service.h"

#include <algorithm>

namespace OHOS::Telephony::MultiSim {
std::optional<AccountView> TopologyService::ReadAccountAtSlot(SlotTarget origin) const
{
    std::lock_guard<std::recursive_mutex> guard(commitLock_);
    const auto binding = bindings_.Find(origin.slot);
    return binding && bindings_.StillMatches(*binding) ? ReadAccount(binding->subscription) : std::nullopt;
}

AccountMetadataResult TopologyService::SetDisplayName(SlotTarget origin, const std::u16string &name,
    const CompletionPlan &completion)
{
    return UpdateMetadata(AccountMetadataField::DisplayName, origin, name, completion).acceptance;
}

AccountMetadataResult TopologyService::SetSimLabel(const std::string &iccid, int32_t legacyLabel,
    const CompletionPlan &completion)
{
    if (iccid.empty() || legacyLabel < 1 || legacyLabel > 10) { return AccountMetadataResult::InvalidLabel; }
    return UpdateMetadata(AccountMetadataField::Label, iccid, legacyLabel, completion).acceptance;
}

int32_t TopologyService::SaveImsPreference(SlotTarget origin, int32_t preference, const CompletionPlan &completion)
{
    return UpdateMetadata(AccountMetadataField::ImsPreference, origin, preference, completion).RawResult();
}

int32_t TopologyService::QueryImsPreference(SlotTarget origin, int32_t &preference)
{
    preference = -1; // Legacy UNKNOWN, also the fallback for a missing Provider row or failed query.
    std::string iccid;
    {
        std::lock_guard<std::recursive_mutex> guard(commitLock_);
        const auto binding = bindings_.Find(origin.slot);
        const auto account = binding ? accounts_.Read(binding->subscription) : std::nullopt;
        if (!supportsMetadata_ || !account || !account->current || account->iccid.empty() ||
            !bindings_.StillMatches(*binding)) {
            return -1;
        }
        iccid = account->iccid;
    }
    const auto read = store_.QueryImsPreferenceByIccid(iccid);
    if (read.status == ImsPreferenceReadStatus::Value) {
        preference = read.value;
    }
    return 0;
}

std::optional<SessionRef> TopologyService::ReadNumberSession(SlotId slot) const
{
    std::lock_guard<std::recursive_mutex> guard(commitLock_);
    return bindings_.Source(slot);
}

std::optional<NumberExecutionTarget> TopologyService::PrepareNumberTarget(SlotTarget origin,
    const SessionRef &session) const
{
    std::lock_guard<std::recursive_mutex> guard(commitLock_);
    return PrepareNumberTargetLocked(origin, session);
}

std::optional<NumberExecutionTarget> TopologyService::PrepareNumberTargetLocked(SlotTarget origin,
    const SessionRef &session) const
{
    const auto binding = bindings_.Find(origin.slot);
    const auto source = bindings_.Source(origin.slot);
    if (!binding || !source || !(*source == session)) { return std::nullopt; }
    const auto account = accounts_.Read(binding->subscription);
    if (!account || !account->current) { return std::nullopt; }
    return NumberExecutionTarget {*binding, session, account->identityRevision,
        {account->current->revisions.number, account->historical ?
            std::make_optional(account->historical->revisions.number) : std::nullopt}};
}

bool TopologyService::StillMatchesNumberTarget(const NumberExecutionTarget &target) const
{
    const auto current = PrepareNumberTargetLocked({target.binding.slot}, target.session);
    return current && current->binding.bindingRevision == target.binding.bindingRevision &&
        current->binding.subscription == target.binding.subscription &&
        current->identityRevision == target.identityRevision && current->numberRevisions == target.numberRevisions;
}

NumberAcceptance TopologyService::AcceptNumberAfterCardWrite(const NumberExecutionTarget &target,
    const std::u16string &number, StepRef original)
{
    return WriteNumber(target, number, original);
}

NumberAcceptance TopologyService::WriteNumber(const NumberExecutionTarget &target, const std::u16string &number,
    std::optional<StepRef> parent)
{
    const CompletionPlan internal {InternalCompletionRoute {{0}}, false};
    const auto result = UpdateMetadata(AccountMetadataField::DisplayNumber, SlotTarget {target.binding.slot},
        number, internal, &target, parent);
    return {result.acceptance, result.outcome, result.currentAccepted, result.historicalAccepted};
}

NumberAcceptance TopologyService::AcceptIndependentNumberBackwrite(const NumberExecutionTarget &target,
    const std::u16string &number)
{
    return WriteNumber(target, number, std::nullopt);
}

bool TopologyService::MetadataConflictsWithDiscovery(const std::string &iccid) const
{
    if (pendingMetadata_.empty()) { return false; }
    const auto subscription = accounts_.FindByIccid(iccid);
    return std::any_of(pendingMetadata_.begin(), pendingMetadata_.end(), [&](const auto &entry) {
        const auto &operation = entry.second.evidence.operation;
        return subscription == operation.subscription &&
            (!metadataFieldsIndependent_ || operation.field == AccountMetadataField::Label);
    });
}

TopologyService::MetadataWriteResult TopologyService::UpdateMetadata(AccountMetadataField field,
    const MetadataTarget &target, const MetadataValue &value, const CompletionPlan &completion,
    const NumberExecutionTarget *number, std::optional<StepRef> parent)
{
    std::unique_lock<std::recursive_mutex> guard(commitLock_);
    if ((!acceptingDiscovery_ && !number) || (number && !StillMatchesNumberTarget(*number))) {
        return {AccountMetadataResult::Conflict};
    }
    if (!supportsMetadata_) { return {AccountMetadataResult::DatabaseWriteFailed}; }

    const auto *location = std::get_if<SlotTarget>(&target);
    const auto *iccidTarget = std::get_if<std::string>(&target);
    if (!location && !iccidTarget) { return {AccountMetadataResult::NoAccount}; }
    const auto binding = location ? bindings_.Find(location->slot) : std::nullopt;
    const auto identity = location ? (binding ? std::make_optional(binding->subscription) : std::nullopt) :
        accounts_.FindByIccid(*iccidTarget);
    const auto account = identity ? accounts_.Read(*identity) : std::nullopt;
    if (!account || account->iccid.empty() ||
        (location && (!binding || !bindings_.StillMatches(*binding) || !account->current))) {
        return {AccountMetadataResult::NoAccount};
    }
    const auto overlaps = [&](const auto &entry) {
        const auto &operation = entry.second.evidence.operation;
        return operation.subscription == *identity &&
            (!metadataFieldsIndependent_ || operation.field == field);
    };
    if (std::any_of(pendingMetadata_.begin(), pendingMetadata_.end(), overlaps) ||
        ((!metadataFieldsIndependent_ || field == AccountMetadataField::Label) &&
         std::any_of(pendingDiscoveries_.begin(), pendingDiscoveries_.end(), [&](const auto &entry) {
             return entry.second.ticket.observation.iccid == account->iccid;
         }))) {
        return {AccountMetadataResult::Conflict};
    }

    using Patch = std::variant<AccountNamePatch, AccountLabelPatch, AccountImsPreferencePatch, AccountNumberPatch>;
    std::optional<Patch> write;
    const auto setStringPatch = [&](AccountMetadataField expected) -> const std::u16string * {
        return field == expected ? std::get_if<std::u16string>(&value) : nullptr;
    };
    switch (field) {
        case AccountMetadataField::DisplayNumber:
            if (const auto *text = setStringPatch(AccountMetadataField::DisplayNumber)) {
                write = AccountNumberPatch {*identity, *text};
            }
            break;
        case AccountMetadataField::DisplayName:
            if (const auto *text = setStringPatch(AccountMetadataField::DisplayName)) {
                write = AccountNamePatch {*identity, *text};
            }
            break;
        case AccountMetadataField::Label:
            if (const auto *label = std::get_if<int32_t>(&value)) {
                write = AccountLabelPatch {*identity, *label, account->iccid};
            }
            break;
        case AccountMetadataField::ImsPreference:
            if (const auto *preferenceValue = std::get_if<int32_t>(&value)) {
                write = AccountImsPreferencePatch {*identity, *preferenceValue, account->iccid};
            }
            break;
    }
    if (!write) { return {AccountMetadataResult::Conflict}; }
    const auto request = metadataOperations_.Begin(SubscriptionTarget {*identity}, completion, parent);
    const AccountMetadataOperation operation {{request, 1, 0}, *identity, field};
    if (!metadataOperations_.AdvanceStep({request, 0, 0}, 1, 0, std::nullopt)) {
        metadataOperations_.MarkTerminal(request, TerminalState::Failed);
        metadataOperations_.RetireAfterEvidenceRetention(request);
        return {AccountMetadataResult::Conflict};
    }
    accounts_.ReserveReloadFieldProtection(*identity);
    pendingMetadata_.emplace(request, PendingMetadata {{operation, {}}});

    guard.unlock();
    AccountMetadataOutcome outcome;
    switch (field) {
        case AccountMetadataField::DisplayNumber: {
            const auto *patch = std::get_if<AccountNumberPatch>(&*write);
            if (!patch) { outcome = {}; break; }
            outcome = store_.WriteDisplayNumber(operation, *patch);
            break;
        }
        case AccountMetadataField::DisplayName: {
            const auto *patch = std::get_if<AccountNamePatch>(&*write);
            if (!patch) { outcome = {}; break; }
            outcome = store_.WriteDisplayName(operation, *patch);
            break;
        }
        case AccountMetadataField::Label: {
            const auto *patch = std::get_if<AccountLabelPatch>(&*write);
            if (!patch) { outcome = {}; break; }
            outcome = store_.WriteLabel(operation, *patch);
            break;
        }
        case AccountMetadataField::ImsPreference: {
            const auto *patch = std::get_if<AccountImsPreferencePatch>(&*write);
            if (!patch) { outcome = {}; break; }
            outcome = store_.WriteImsPreference(operation, *patch);
            break;
        }
    }
    guard.lock();

    const bool unresolved = !outcome.Settled();
    metadataOperations_.AcceptResult(operation.original, unresolved ? EffectKnowledge::Unknown : outcome.effect);
    MetadataWriteResult result {AccountMetadataResult::DatabaseWriteFailed, outcome};
    const bool mayAccept = field == AccountMetadataField::ImsPreference ||
        (field == AccountMetadataField::Label ? outcome.legacyResult == 0 : outcome.legacyResult != -1);
    if (outcome.callFinished && outcome.effect == EffectKnowledge::ConfirmedApplied && mayAccept) {
        result = AcceptMetadata(*account, binding, field, value, outcome.position);
        result.outcome = outcome;
    }
    auto &pending = pendingMetadata_.at(request);
    pending.evidence.outcome = outcome;
    metadataOperations_.MarkTerminal(request, unresolved ? TerminalState::NeedsReconciliation :
        (result.acceptance == AccountMetadataResult::Success ? TerminalState::Succeeded : TerminalState::Failed));
    if (!metadataOperations_.ClaimCompletion(request)) { return {AccountMetadataResult::Conflict}; }
    if (unresolved) {
        pending.reconcilable = true;
    } else {
        metadataOperations_.RetireAfterEvidenceRetention(request);
        pendingMetadata_.erase(request);
    }
    return result;
}

TopologyService::MetadataWriteResult TopologyService::AcceptMetadata(const AccountRecord &original,
    const std::optional<BindingRef> &binding, AccountMetadataField field, const MetadataValue &value,
    std::optional<StorePosition> position)
{
    const auto current = accounts_.Read(original.subscription);
    if (!current || current->identityRevision != original.identityRevision || current->iccid != original.iccid ||
        (binding && !bindings_.StillMatches(*binding))) {
        return {AccountMetadataResult::Conflict};
    }
    MetadataWriteResult acceptance {AccountMetadataResult::Success};
    const auto apply = [&](AccountReadView view, const std::optional<AccountProjection> &projection) {
        if (!projection) { return true; }
        auto result = AccountAcceptance::ChangedInputs;
        switch (field) {
            case AccountMetadataField::DisplayNumber: {
                const auto *text = std::get_if<std::u16string>(&value);
                if (!text) { return false; }
                result = accounts_.AcceptNumberVisibility(
                    original.subscription, view, projection->revisions.number, *text);
                break;
            }
            case AccountMetadataField::DisplayName: {
                const auto *text = std::get_if<std::u16string>(&value);
                if (!text) { return false; }
                result = accounts_.AcceptDisplayName(original.subscription, view, projection->revisions.name, *text);
                break;
            }
            case AccountMetadataField::Label: {
                const auto *label = std::get_if<int32_t>(&value);
                if (!label) { return false; }
                result = accounts_.AcceptLabel(original.subscription, view, projection->revisions.label, *label);
                break;
            }
            case AccountMetadataField::ImsPreference:
                result = accounts_.ConfirmImsPreferenceWrite(original.subscription, view,
                    projection->revisions.imsPreference);
                break;
        }
        if (result != AccountAcceptance::Accepted) { return false; }
        accounts_.ProtectReloadFields(original.subscription, view, ReloadField(field), position);
        return true;
    };
    const bool currentAccepted = apply(AccountReadView::Current, original.current);
    const bool historicalAccepted = apply(AccountReadView::Historical, original.historical);
    acceptance.currentAccepted = original.current && currentAccepted;
    acceptance.historicalAccepted = original.historical && historicalAccepted;
    if (!currentAccepted || !historicalAccepted) {
        acceptance.acceptance = AccountMetadataResult::Conflict;
    } else if (!original.historical &&
        (field == AccountMetadataField::DisplayName || field == AccountMetadataField::DisplayNumber)) {
        acceptance.acceptance = AccountMetadataResult::HistoricalMissing;
    }
    return acceptance;
}

uint8_t TopologyService::ReloadField(AccountMetadataField field)
{
    switch (field) {
        case AccountMetadataField::DisplayName: return ReloadName;
        case AccountMetadataField::DisplayNumber: return ReloadNumber;
        case AccountMetadataField::Label: return ReloadLabel;
        case AccountMetadataField::ImsPreference: return ReloadIms;
    }
    return 0;
}

size_t TopologyService::PendingMetadataCount() const
{
    std::lock_guard<std::recursive_mutex> guard(commitLock_);
    return pendingMetadata_.size();
}

std::vector<AccountMetadataEvidence> TopologyService::ReadPendingMetadata() const
{
    std::lock_guard<std::recursive_mutex> guard(commitLock_);
    std::vector<AccountMetadataEvidence> receipts;
    receipts.reserve(pendingMetadata_.size());
    for (const auto &entry : pendingMetadata_) { receipts.push_back(entry.second.evidence); }
    return receipts;
}

bool TopologyService::ReconcileMetadata(const AccountMetadataOperation &operation)
{
    std::unique_lock<std::recursive_mutex> guard(commitLock_);
    const auto matches = [&] {
        const auto found = pendingMetadata_.find(operation.original.request);
        return found != pendingMetadata_.end() && found->second.reconcilable &&
            found->second.evidence.operation == operation;
    };
    if (!matches()) { return false; }
    guard.unlock();
    const auto evidence = store_.ReadMetadataEvidence(operation);
    guard.lock();
    if (!matches() || !evidence || !(evidence->operation == operation) || !evidence->outcome.Settled()) { return false; }
    const auto previous = pendingMetadata_.at(operation.original.request).evidence.outcome.effect;
    if (previous != EffectKnowledge::Unknown && previous != evidence->outcome.effect) { return false; }
    if (!metadataOperations_.AcceptLateEvidence(operation.original, evidence->outcome.effect)) { return false; }
    if (evidence->outcome.effect == EffectKnowledge::ConfirmedApplied) {
        for (const auto view : {AccountReadView::Current, AccountReadView::Historical}) {
            accounts_.ProtectReloadFields(operation.subscription, view, ReloadField(operation.field),
                evidence->outcome.position);
        }
    }
    metadataOperations_.RetireAfterEvidenceRetention(operation.original.request);
    pendingMetadata_.erase(operation.original.request);
    return true;
}
} // namespace OHOS::Telephony::MultiSim
