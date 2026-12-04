/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0 (the "License");
 */
#include "device/resource/resource_radio_runtime.h"

#include <algorithm>
#include <limits>

namespace OHOS::Telephony::MultiSim {
namespace {
bool IsUpdate(const RadioSwitchRequest &request)
{
    return request.mode == PrimarySwitchMode::ThreePhaseProtocol && request.phase == 2;
}

bool IsUpdateErrorAck(const RadioSwitchRequest &request, const RadioSwitchResult &result)
{
    return IsUpdate(request) && !result.notify && result.legacyResult != 0;
}

bool IsC1IntermediatePhase(const RadioSwitchRequest &request)
{
    return request.mode == PrimarySwitchMode::ThreePhaseProtocol && (request.phase == 1 || request.phase == 2);
}

bool SameC1Round(const RadioSwitchRequest &left, const RadioSwitchRequest &right)
{
    return left.mode == PrimarySwitchMode::ThreePhaseProtocol && right.mode == left.mode &&
        left.step.request == right.step.request && left.step.attempt == right.step.attempt &&
        left.protocolSession == right.protocolSession && left.domain.key == right.domain.key &&
        left.memberCount == right.memberCount;
}

bool ValidC1MemberSet(const RadioSwitchRequest &request)
{
    if (request.roundMembers.size() != request.memberCount || !request.member) { return false; }
    std::set<uint32_t> nativeIds;
    std::set<SlotId> routes;
    for (const auto &member : request.roundMembers) {
        if (!nativeIds.insert(member.nativeMember).second || !routes.insert(member.route).second) { return false; }
    }
    return std::find(request.roundMembers.begin(), request.roundMembers.end(), *request.member) !=
        request.roundMembers.end();
}
} // namespace

ResourceRadioRuntime::ResourceRadioRuntime(ResourceBarrier &barrier, RadioPlatformPort &platform,
    std::vector<ResourceKey> primaryResources, Mode mode)
    : platform_(platform), resources_(std::move(primaryResources)), barrier_(barrier), mode_(mode)
{}

bool ResourceRadioRuntime::Initialize(const ResourceKey &key, const InitialRecoveryEvidence &evidence)
{
    std::lock_guard<std::mutex> guard(lock_);
    return barrier_.AcceptInitialRecoveryEvidence(key, evidence);
}

void ResourceRadioRuntime::OwnerDeliveryFrame::Begin()
{
    ++owner_.ownerDeliveryFrames_;
    if (owner_.ownerDeliveryRevision_ != std::numeric_limits<uint64_t>::max()) {
        ++owner_.ownerDeliveryRevision_;
    }
    active_ = true;
}

ResourceRadioRuntime::OwnerDeliveryFrame::~OwnerDeliveryFrame()
{
    if (active_) {
        std::lock_guard<std::mutex> guard(owner_.lock_);
        --owner_.ownerDeliveryFrames_;
    }
}

bool ResourceRadioRuntime::LocalOwnerCallbacksDrained() const
{
    ownerDeliveryReceipts_.erase(std::remove_if(ownerDeliveryReceipts_.begin(), ownerDeliveryReceipts_.end(),
        [](const auto &receipt) { return receipt->delivered.load(std::memory_order_acquire); }),
        ownerDeliveryReceipts_.end());
    return ownerDeliveryFrames_ == 0 && pendingOwnerDeliveries_.empty() && ownerDeliveryReceipts_.empty();
}

bool ResourceRadioRuntime::OwnerCallbacksDrained(uint64_t *observedActivity) const
{
    return ObserveOwnerCallbacksDrained(observedActivity).value_or(false);
}

std::optional<bool> ResourceRadioRuntime::ObserveOwnerCallbacksDrained(uint64_t *observedActivity) const
{
    std::unique_lock<std::mutex> guard(lock_);
    if (ownerDeliveryRevision_ == std::numeric_limits<uint64_t>::max() || !LocalOwnerCallbacksDrained()) {
        return false;
    }
    const auto dispatch = dispatch_.lock();
    const auto activity = ownerDeliveryRevision_;
    guard.unlock();
    const auto ownerDrained = dispatch ? dispatch->RadioOwnerCallbacksDrained() : std::optional<bool> {};
    if (!ownerDrained) { return std::nullopt; }
    if (!*ownerDrained) { return false; }
    guard.lock();
    if (dispatch_.lock() != dispatch || activity != ownerDeliveryRevision_ || !LocalOwnerCallbacksDrained()) {
        return false;
    }
    if (observedActivity) { *observedActivity = activity; }
    return true;
}

ResourceRadioRuntime::CloseReceipt ResourceRadioRuntime::ReadCloseReceipt() const
{
    std::lock_guard<std::mutex> guard(lock_);
    CloseReceipt receipt {ownerDeliveryRevision_, ownerDeliveryFrames_, {}, {}, {}};
    for (const auto &[fence, group] : groups_) {
        if (group.deviceEnded) { receipt.endedRounds.push_back(group.lease.holder); continue; }
        PendingDeviceWork work {group.lease, group.first.step, group.first.protocolSession,
            group.first.roundMembers, {}, group.quarantined};
        for (const auto &[token, command] : transmissions_) {
            if (command.fence == fence && !command.updateGroupEnded) { work.transmissions.push_back(token); }
        }
        receipt.device.push_back(std::move(work));
    }
    for (const auto &delivery : pendingOwnerDeliveries_) { receipt.owner.push_back(delivery.ReadReceipt()); }
    for (const auto &delivery : ownerDeliveryReceipts_) {
        if (!delivery->delivered.load(std::memory_order_acquire)) {
            receipt.owner.push_back(delivery->delivery.ReadReceipt());
        }
    }
    return receipt;
}

PrimaryRadioObservation ResourceRadioRuntime::ReadPrimaryRadioObservation(SlotId slot) const
{
    auto observed = platform_.ReadPrimaryRadioObservation(slot);
    if (!observed.routing) { return observed; }
    std::map<uint32_t, RadioProtocolMember> byNativeMember;
    std::set<SlotId> routes;
    std::vector<RadioProtocolMember> unique;
    for (const auto &member : observed.routing->members) {
        const auto [existing, inserted] = byNativeMember.emplace(member.nativeMember, member);
        if (member.routeRevision == 0 || member.route.legacySlotId < 0 ||
            (inserted && !routes.insert(member.route).second) || !(existing->second == member)) {
            observed.routing.reset();
            return observed;
        }
        if (inserted) { unique.push_back(member); }
    }
    if (!byNativeMember.count(observed.routing->targetMember)) {
        observed.routing.reset();
    } else {
        observed.routing->members = std::move(unique);
    }
    return observed;
}

bool ResourceRadioRuntime::SameGroup(const RadioSwitchRequest &left, const RadioSwitchRequest &right)
{
    return left.step == right.step && left.protocolSession == right.protocolSession &&
        left.phase == right.phase && left.mode == right.mode && left.domain.key == right.domain.key &&
        left.memberCount == right.memberCount;
}

bool ResourceRadioRuntime::SameBinding(const RadioSwitchRequest &request, const RadioSwitchResult &result)
{
    return (!request.expectedBinding && !result.expectedBinding) ||
        (request.expectedBinding && result.expectedBinding &&
         request.expectedBinding->subscription == result.expectedBinding->subscription &&
         request.expectedBinding->slot == result.expectedBinding->slot &&
         request.expectedBinding->bindingRevision == result.expectedBinding->bindingRevision);
}

bool ResourceRadioRuntime::SameCommand(const RadioSwitchRequest &request, const RadioSwitchResult &result)
{
    return result.step == request.step && result.memberSlot == request.target && SameBinding(request, result) &&
        result.protocolSession == request.protocolSession && result.phase == request.phase &&
        (result.notify == IsUpdate(request) || IsUpdateErrorAck(request, result));
}

ResourceRadioRuntime::Group *ResourceRadioRuntime::FindGroup(const RadioSwitchRequest &request)
{
    for (auto &[fence, group] : groups_) {
        if (SameGroup(group.first, request) || SameC1Round(group.first, request)) { return &group; }
        (void)fence;
    }
    return nullptr;
}

bool ResourceRadioRuntime::AdvanceC1Phase(Group &group, const RadioSwitchRequest &request)
{
    const auto &previous = group.first;
    const bool nextPhase = (previous.phase == 1 && (request.phase == 2 || request.phase == 4)) ||
        (previous.phase == 2 && request.phase == 4);
    if (!group.awaitingC1Phase || group.quarantined || group.endRequested ||
        !nextPhase || request.step.step != previous.step.step + 1) {
        return false;
    }
    group.first = request;
    group.awaitingC1Phase = false;
    group.admittedMembers.clear();
    group.acceptedMembers.clear();
    group.accepted.clear();
    group.closedUpdateTransmissions.clear();
    return true;
}

RadioSubmitDisposition ResourceRadioRuntime::SwitchPrimaryRadio(const RadioSwitchRequest &request,
    const RadioSendQualification &qualify)
{
    uint64_t fence = 0;
    uint64_t transport = 0;
    {
        std::lock_guard<std::mutex> guard(lock_);
        Group *group = FindGroup(request);
        const bool c1 = request.mode == PrimarySwitchMode::ThreePhaseProtocol;
        if (mode_ != Mode::Execute || stopping_ || !qualify || sink_.expired() || dispatch_.expired() ||
            nextTransportToken_ == std::numeric_limits<uint64_t>::max() ||
            (request.member && !(request.member->route == request.target)) ||
            (c1 && (!ValidC1MemberSet(request) || (group && request.roundMembers != group->first.roundMembers)))) {
            return group ? RadioSubmitDisposition::HandoffUnknown : RadioSubmitDisposition::ConfirmedNotSent;
        }
        if (!group) {
            if (c1 && request.phase != 1) {
                return RadioSubmitDisposition::ConfirmedNotSent;
            }
            const auto lease = barrier_.Acquire(resources_, request.step);
            if (!lease) { return RadioSubmitDisposition::ConfirmedNotSent; }
            auto inserted = groups_.emplace(lease->fence,
                Group {*lease, request, request.memberCount == 0 ? 1u : request.memberCount,
                    {}, {}, {}, {}, {}, {}, false, false});
            group = &inserted.first->second;
        } else if (group->deviceEnded || (!SameGroup(group->first, request) && !AdvanceC1Phase(*group, request))) {
            return RadioSubmitDisposition::HandoffUnknown;
        }
        if (group->endRequested || group->quarantined || group->admittedMembers.size() >= group->expected ||
            group->admittedMembers.find(request.target.legacySlotId) != group->admittedMembers.end()) {
            return RadioSubmitDisposition::HandoffUnknown;
        }
        fence = group->lease.fence;
        transport = nextTransportToken_++;
        transmissions_[transport] = {fence, request, std::nullopt};
        submittingTransmissions_.insert(transport);
        group->admittedMembers.insert(request.target.legacySlotId);
        ++group->submitting;
    }

    // HandoffUnknown does not prove the original handoff was never entered.
    const auto handoff = platform_.SubmitPrimaryRadio(request, transport, [&] {
        return qualify([&](const RadioSendPermit &stillAccepting) {
            std::lock_guard<std::mutex> guard(lock_);
            const auto original = transmissions_.find(transport);
            const auto group = groups_.find(fence);
            if (stopping_ || original == transmissions_.end() || group == groups_.end() ||
                !submittingTransmissions_.count(transport) || original->second.sendPermitted ||
                group->second.endRequested || group->second.quarantined || group->second.hasNotSentMember ||
                !stillAccepting()) {
                return false;
            }
            original->second.sendPermitted = true;
            return true;
        });
    });

    bool accepted = false;
    std::vector<RadioSwitchResult> normal;
    std::vector<RadioSwitchResult> late;
    OwnerDeliveryFrame delivery(*this);
    std::shared_ptr<RadioResultSink> sink;
    std::shared_ptr<RadioOwnerDispatchPort> dispatch;
    {
        std::lock_guard<std::mutex> guard(lock_);
        submittingTransmissions_.erase(transport);
        const auto found = groups_.find(fence);
        if (found == groups_.end()) {
            transmissions_.erase(transport);
            return RadioSubmitDisposition::HandoffUnknown;
        }
        Group &group = found->second;
        --group.submitting;
        bool callbackSeen = false;
        auto buffered = pendingSubmissionResults_.lower_bound({transport, false, std::nullopt});
        while (buffered != pendingSubmissionResults_.end() && std::get<0>(buffered->first) == transport) {
            const auto &result = buffered->second.first;
            if (!result.result.notify && handoff.transportSerial && result.transportSerial != handoff.transportSerial) {
                ++rejectedStaleResults_;
                buffered = pendingSubmissionResults_.erase(buffered);
            } else {
                callbackSeen = true;
                ++buffered;
            }
        }
        if (handoff.disposition == RadioSubmitDisposition::ConfirmedNotSent && !callbackSeen) {
            transmissions_.erase(transport);
            group.hasNotSentMember = true;
            if (group.sent) {
                Quarantine(group, EffectKnowledge::Unknown);
            } else if (group.submitting == 0 && barrier_.CancelConfirmedNotSent(group.lease)) {
                groups_.erase(found);
                return RadioSubmitDisposition::ConfirmedNotSent;
            }
        } else {
            if (!group.sent) {
                if (!barrier_.MarkSent(group.lease)) { Quarantine(group, EffectKnowledge::Unknown); }
                group.sent = true;
            }
            ++submittedCommands_;
            auto &transmission = transmissions_.at(transport);
            transmission.transportSerial = handoff.transportSerial;
            group.submittedTransmissions.insert(transport);
            accepted = handoff.disposition == RadioSubmitDisposition::HandoffAccepted &&
                transmission.sendPermitted && handoff.transportSerial.has_value();
            if (group.endRequested || group.hasNotSentMember || !accepted) {
                Quarantine(group, EffectKnowledge::Unknown);
            }
            if (callbackSeen && handoff.disposition == RadioSubmitDisposition::ConfirmedNotSent) {
                Quarantine(group, EffectKnowledge::Unknown);
                pendingSubmissionResults_.erase(
                    pendingSubmissionResults_.lower_bound({transport, false, std::nullopt}), buffered);
            }
        }
        if (group.submitting == 0) {
            std::vector<BufferedSubmissionEvidence> pending;
            for (const auto token : group.submittedTransmissions) {
                auto evidence = pendingSubmissionResults_.lower_bound({token, false, std::nullopt});
                while (evidence != pendingSubmissionResults_.end() && std::get<0>(evidence->first) == token) {
                    if (evidence->second.conflict) { Quarantine(group, EffectKnowledge::Unknown); }
                    else { pending.push_back(evidence->second); }
                    evidence = pendingSubmissionResults_.erase(evidence);
                }
            }
            std::sort(pending.begin(), pending.end(), [](const auto &left, const auto &right) {
                return left.order < right.order;
            });
            // Classify the original buffered callbacks before any live callback
            // can overtake them. Release the lock before calling the Owner.
            for (const auto &evidence : pending) {
                (void)AcceptDeviceResultLocked(evidence.first, normal, late);
            }
        }
        if (!normal.empty() || !late.empty()) {
            delivery.Begin();
            sink = sink_.lock();
            dispatch = dispatch_.lock();
        }
    }
    if (!normal.empty() || !late.empty()) { (void)DeliverDeviceResults(normal, late, sink, dispatch); }
    return accepted ? RadioSubmitDisposition::HandoffAccepted : RadioSubmitDisposition::HandoffUnknown;
}

void ResourceRadioRuntime::EndLegacySenseSwitch(const StepRef &owner, const RadioDomainId &domain)
{
    if (mode_ == Mode::ObserveOnly) { return; }
    {
        std::lock_guard<std::mutex> guard(lock_);
        (void)CloseUpdateAssociations(owner);
        for (auto &[fence, group] : groups_) {
            (void)fence;
            const bool c1Round = group.first.mode == PrimarySwitchMode::ThreePhaseProtocol &&
                group.first.step.request == owner.request && group.first.step.attempt == owner.attempt;
            if (!c1Round && !(group.lease.holder == owner)) { continue; }
            // Close further admission immediately. While the original Submit is
            // still being classified, a lease with no issued member must remain
            // cancellable if all of its handoffs prove ConfirmedNotSent.
            group.endRequested = true;
            if (!group.deviceEnded && group.sent && !group.quarantined) { Quarantine(group, EffectKnowledge::Unknown); }
        }
    }
    platform_.EndLegacySenseSwitch(owner, domain);
}

void ResourceRadioRuntime::AcknowledgeCompletedC1Round(const StepRef &original, uint32_t protocolSession)
{
    std::lock_guard<std::mutex> guard(lock_);
    const auto found = std::find_if(groups_.begin(), groups_.end(), [&](const auto &entry) {
        const auto &group = entry.second;
        return group.deviceEnded && !group.endRequested && group.lease.holder == original &&
            group.first.protocolSession == protocolSession;
    });
    if (found != groups_.end()) { groups_.erase(found); }
}

void ResourceRadioRuntime::Quarantine(Group &group, EffectKnowledge effect)
{
    group.quarantined = true;
    (void)barrier_.Quarantine(group.lease, effect);
}

std::optional<int32_t> ResourceRadioRuntime::CloseUpdateAssociations(const StepRef &owner)
{
    std::optional<int32_t> error;
    for (auto entry = transmissions_.begin(); entry != transmissions_.end();) {
        const auto &transmission = entry->second;
        if (!transmission.updateGroupEnded || !(transmission.request.step.request == owner.request) ||
            transmission.request.step.attempt != owner.attempt) {
            ++entry;
            continue;
        }
        if (!error && transmission.updateError) { error = transmission.updateError; }
        entry = transmissions_.erase(entry);
    }
    return error;
}

bool ResourceRadioRuntime::AcceptDeviceResult(const RadioDeviceResult &deviceResult)
{
    std::vector<RadioSwitchResult> normal;
    std::vector<RadioSwitchResult> late;
    bool accepted = false;
    OwnerDeliveryFrame delivery(*this);
    std::shared_ptr<RadioResultSink> sink;
    std::shared_ptr<RadioOwnerDispatchPort> dispatch;
    {
        std::lock_guard<std::mutex> guard(lock_);
        accepted = AcceptDeviceResultLocked(deviceResult, normal, late);
        if (!normal.empty() || !late.empty()) { delivery.Begin(); }
        sink = sink_.lock();
        dispatch = dispatch_.lock();
    }
    if (normal.empty() && late.empty()) { return accepted; }
    return DeliverDeviceResults(normal, late, sink, dispatch) && accepted;
}

bool ResourceRadioRuntime::AcceptDeviceResultLocked(const RadioDeviceResult &deviceResult,
    std::vector<RadioSwitchResult> &normal, std::vector<RadioSwitchResult> &late)
{
    bool accepted = false;
    const auto original = transmissions_.find(deviceResult.transportToken);
    const auto originalGroup = original == transmissions_.end() ? groups_.end() : groups_.find(original->second.fence);
    if (submittingTransmissions_.count(deviceResult.transportToken) ||
        (originalGroup != groups_.end() && !original->second.updateGroupEnded &&
         originalGroup->second.quarantined && originalGroup->second.submitting)) {
        if (original == transmissions_.end() || !SameCommand(original->second.request, deviceResult.result) ||
            (originalGroup != groups_.end() &&
             originalGroup->second.acceptedMembers.count(deviceResult.result.memberSlot.legacySlotId))) {
            ++rejectedStaleResults_;
            return false;
        }
        const BufferedKey key {deviceResult.transportToken, deviceResult.result.notify,
            deviceResult.result.notify ? std::nullopt : deviceResult.transportSerial};
        auto found = pendingSubmissionResults_.find(key);
        if (found == pendingSubmissionResults_.end()) {
            pendingSubmissionResults_[key] = {deviceResult, nextBufferedOrder_++, false};
            return true;
        }
        const auto &old = found->second.first;
        const bool bindingEqual = (!old.result.expectedBinding && !deviceResult.result.expectedBinding) ||
            (old.result.expectedBinding && deviceResult.result.expectedBinding &&
             old.result.expectedBinding->subscription == deviceResult.result.expectedBinding->subscription &&
             old.result.expectedBinding->slot == deviceResult.result.expectedBinding->slot &&
             old.result.expectedBinding->bindingRevision == deviceResult.result.expectedBinding->bindingRevision);
        const bool identical = old.transportToken == deviceResult.transportToken &&
            old.transportSerial == deviceResult.transportSerial && old.result.step == deviceResult.result.step &&
            old.result.memberSlot == deviceResult.result.memberSlot && bindingEqual &&
            old.result.protocolSession == deviceResult.result.protocolSession &&
            old.result.phase == deviceResult.result.phase && old.result.notify == deviceResult.result.notify &&
            old.result.effect == deviceResult.result.effect && old.result.legacyResult == deviceResult.result.legacyResult &&
            old.commandEnded == deviceResult.commandEnded && old.resourceReusable == deviceResult.resourceReusable &&
            old.currentStateVerified == deviceResult.currentStateVerified;
        if (!identical) { found->second.conflict = true; }
        return true;
    }
    const auto transmission = transmissions_.find(deviceResult.transportToken);
    if (transmission == transmissions_.end()) { ++rejectedStaleResults_; return false; }
    const RadioSwitchRequest request = transmission->second.request;
    if (!deviceResult.result.notify && transmission->second.transportSerial &&
        (!deviceResult.transportSerial ||
         *deviceResult.transportSerial != *transmission->second.transportSerial)) {
        ++rejectedStaleResults_;
        return false;
    }
    auto result = deviceResult.result;
    result.recoveryVerified = false;
    result.completedC1Check.reset();
    if (!SameCommand(request, result)) { ++rejectedStaleResults_; return false; }
    auto &updateError = transmission->second.updateError;
    if (transmission->second.updateGroupEnded) {
        if (!IsUpdateErrorAck(request, result) || updateError) { ++rejectedStaleResults_; return false; }
        updateError = result.legacyResult;
        return true;
    }
    const uint64_t fence = transmission->second.fence;
    const auto groupFound = groups_.find(fence);
    if (groupFound == groups_.end()) {
        transmissions_.erase(transmission);
        ++rejectedStaleResults_;
        return false;
    }
    Group &group = groupFound->second;
    if (IsUpdateErrorAck(request, result)) {
        if (updateError || group.quarantined) { ++rejectedStaleResults_; return false; }
        updateError = result.legacyResult;
        // An error ACK is part of the original round's result. Only the
        // member's NOTIFY certifies completion and consumes its command.
        const auto notified = std::find_if(group.accepted.begin(), group.accepted.end(), [&](const auto &item) {
            return item.memberSlot == request.target;
        });
        if (notified != group.accepted.end() && notified->legacyResult == 0) {
            notified->legacyResult = *updateError;
        }
        return true;
    }
    if (group.acceptedMembers.count(result.memberSlot.legacySlotId)) {
        ++rejectedStaleResults_;
        return false;
    }
    if (updateError && result.legacyResult == 0) { result.legacyResult = *updateError; }
    if (group.quarantined) {
        if (group.submitting != 0) { return false; }
        if (!group.submittedTransmissions.count(deviceResult.transportToken) ||
            group.recoveredTransmissions.find(deviceResult.transportToken) !=
                group.recoveredTransmissions.end() ||
            !deviceResult.commandEnded || !deviceResult.resourceReusable ||
            !deviceResult.currentStateVerified || result.effect == EffectKnowledge::Unknown) {
            ++rejectedStaleResults_;
            return false;
        }
        group.recoveredTransmissions.insert(deviceResult.transportToken);
        result.recoveryVerified = true;
        group.recovered.push_back(result);
        transmissions_.erase(transmission);
        if (request.mode == PrimarySwitchMode::ThreePhaseProtocol) {
            const bool allMembersSettled = group.accepted.size() + group.recovered.size() == group.expected;
            const auto noEffect = [](const auto &member) {
                return member.recoveryVerified && member.effect == EffectKnowledge::ConfirmedNotApplied;
            };
            const bool provenCheckAbort = request.phase == 1 && allMembersSettled &&
                std::all_of(group.accepted.begin(), group.accepted.end(), noEffect) &&
                std::all_of(group.recovered.begin(), group.recovered.end(), noEffect);
            if (!provenCheckAbort) {
                // Settling a command cannot certify the end of a C1 session.
                late.push_back(result);
                return true;
            }
        }
        if (group.recoveredTransmissions.size() < group.submittedTransmissions.size()) { return true; }
        EffectKnowledge effect = EffectKnowledge::ConfirmedApplied;
        for (const auto &row : group.recovered) {
            if (row.effect == EffectKnowledge::ConfirmedNotApplied || row.effect == EffectKnowledge::Rejected) {
                effect = row.effect;
                break;
            }
        }
        if (!barrier_.AcceptRecoveryEvidence(group.lease,
            {group.lease.holder, effect, true, true, true})) {
            return false;
        }
        late.insert(late.end(), group.accepted.begin(), group.accepted.end());
        late.insert(late.end(), group.recovered.begin(), group.recovered.end());
        for (const auto token : group.closedUpdateTransmissions) { transmissions_.erase(token); }
        if (request.mode == PrimarySwitchMode::ThreePhaseProtocol && request.phase == 4) {
            (void)CloseUpdateAssociations(request.step);
        }
        groups_.erase(groupFound);
        accepted = true;
    } else {
        if (!deviceResult.commandEnded || !deviceResult.resourceReusable ||
            result.effect == EffectKnowledge::Unknown) {
            ++rejectedStaleResults_;
            Quarantine(group, result.effect);
            auto unresolved = result;
            unresolved.effect = EffectKnowledge::Unknown;
            normal.push_back(unresolved);
            accepted = false;
        } else {
            if (IsUpdate(request)) {
                group.closedUpdateTransmissions.push_back(deviceResult.transportToken);
            } else {
                transmissions_.erase(transmission);
            }
            group.submittedTransmissions.erase(deviceResult.transportToken);
            group.acceptedMembers.insert(result.memberSlot.legacySlotId);
            result.recoveryVerified = deviceResult.currentStateVerified;
            group.accepted.push_back(result);
            if (group.acceptedMembers.size() < group.expected) { accepted = true; }
            else {
                EffectKnowledge effect = EffectKnowledge::ConfirmedApplied;
                for (const auto &row : group.accepted) {
                    if (row.effect == EffectKnowledge::ConfirmedNotApplied ||
                        row.effect == EffectKnowledge::Rejected) {
                        effect = row.effect;
                        break;
                    }
                }
                const bool intermediateC1 = IsC1IntermediatePhase(request);
                if (!intermediateC1 && !barrier_.Complete(group.lease, {group.lease.holder, effect, true, true})) {
                    Quarantine(group, effect);
                    return false;
                }
                normal.assign(group.accepted.begin(), group.accepted.end());
                for (const auto token : group.closedUpdateTransmissions) {
                    transmissions_.at(token).updateGroupEnded = true;
                }
                if (request.mode == PrimarySwitchMode::ThreePhaseProtocol && request.phase == 4) {
                    // The physical lease is available. Preserve the original round
                    // identity until the Owner claims its COMPLETE or reconciles.
                    group.deviceEnded = true;
                    normal.back().completedC1Check = group.lease.holder;
                    const auto updateFailure = CloseUpdateAssociations(request.step);
                    if (updateFailure && normal.back().legacyResult == 0) {
                        normal.back().legacyResult = *updateFailure;
                    }
                }
                if (intermediateC1) {
                    group.awaitingC1Phase = true;
                    if (stopping_) {
                        group.endRequested = true;
                        Quarantine(group, EffectKnowledge::Unknown);
                    }
                } else if (!group.deviceEnded) {
                    groups_.erase(groupFound);
                }
                accepted = true;
            }
        }
    }
    return accepted;
}

void ResourceRadioRuntime::OwnerDelivery::Deliver(RadioResultSink &sink) const
{
    if (const auto *round = std::get_if<RadioC1RoundRecovery>(&evidence)) {
        sink.AcceptC1RoundRecovery(*round);
    } else if (const auto *result = std::get_if<RadioSwitchResult>(&evidence)) {
        if (late) { sink.AcceptLateRadioEvidence(*result); }
        else { sink.AcceptRadioStep(*result); }
    }
}

ResourceRadioRuntime::PendingOwnerWork ResourceRadioRuntime::OwnerDelivery::ReadReceipt() const
{
    if (const auto *round = std::get_if<RadioC1RoundRecovery>(&evidence)) {
        return {round->originalCheck, std::nullopt, round->protocolSession, true};
    }
    const auto *result = std::get_if<RadioSwitchResult>(&evidence);
    return result ? PendingOwnerWork {result->step, result->memberSlot, result->protocolSession, late} :
        PendingOwnerWork {};
}

bool ResourceRadioRuntime::DeliverDeviceResults(const std::vector<RadioSwitchResult> &normal,
    const std::vector<RadioSwitchResult> &late, const std::shared_ptr<RadioResultSink> &sink,
    const std::shared_ptr<RadioOwnerDispatchPort> &dispatch)
{
    std::vector<OwnerDelivery> deliveries;
    deliveries.reserve(normal.size() + late.size());
    for (const auto &result : normal) { deliveries.push_back({result}); }
    for (const auto &result : late) { deliveries.push_back({result, true}); }
    return DeliverOwnerResults(deliveries, sink, dispatch);
}

bool ResourceRadioRuntime::DeliverOwnerResults(const std::vector<OwnerDelivery> &deliveries,
    const std::shared_ptr<RadioResultSink> &sink, const std::shared_ptr<RadioOwnerDispatchPort> &dispatch)
{
    if (!sink || !dispatch) {
        std::lock_guard<std::mutex> guard(lock_);
        pendingOwnerDeliveries_.insert(pendingOwnerDeliveries_.end(), deliveries.begin(), deliveries.end());
        return !sink;
    }
    for (auto item = deliveries.begin(); item != deliveries.end(); ++item) {
        auto receipt = std::make_shared<OwnerDeliveryReceipt>(*item);
        {
            std::lock_guard<std::mutex> guard(lock_);
            ownerDeliveryReceipts_.push_back(receipt);
        }
        const auto post = dispatch->PostRadioOwnerTask([sink, receipt] {
            receipt->delivery.Deliver(*sink);
            receipt->delivered.store(true, std::memory_order_release);
        });
        if (post.disposition == RadioOwnerTaskDisposition::QueueStateUnknown) {
            // This receipt may still run. Only replay it once the Owner reports quiescence.
            std::lock_guard<std::mutex> guard(lock_);
            pendingOwnerDeliveries_.insert(pendingOwnerDeliveries_.end(), item + 1, deliveries.end());
            return false;
        }
        if (!post.ConfirmedQueued()) {
            std::lock_guard<std::mutex> guard(lock_);
            ownerDeliveryReceipts_.erase(std::remove(ownerDeliveryReceipts_.begin(),
                ownerDeliveryReceipts_.end(), receipt), ownerDeliveryReceipts_.end());
            pendingOwnerDeliveries_.insert(pendingOwnerDeliveries_.end(), item, deliveries.end());
            return false;
        }
    }
    return true;
}

bool ResourceRadioRuntime::FlushOwnerDeliveries()
{
    OwnerDeliveryFrame delivery(*this);
    std::shared_ptr<RadioResultSink> sink;
    std::shared_ptr<RadioOwnerDispatchPort> dispatch;
    std::vector<OwnerDelivery> deliveries;
    {
        std::unique_lock<std::mutex> guard(lock_);
        sink = sink_.lock();
        dispatch = dispatch_.lock();
        if (!sink || !dispatch || ownerDeliveryFrames_ ||
            ownerDeliveryRevision_ == std::numeric_limits<uint64_t>::max()) { return false; }
        const auto revision = ownerDeliveryRevision_;
        guard.unlock();
        const auto ownerDrained = dispatch->RadioOwnerCallbacksDrained();
        if (!ownerDrained || !*ownerDrained) { return false; }
        guard.lock();
        if (sink_.lock() != sink || dispatch_.lock() != dispatch ||
            ownerDeliveryFrames_ || ownerDeliveryRevision_ != revision) {
            return false;
        }
        for (const auto &receipt : ownerDeliveryReceipts_) {
            if (!receipt->delivered.load(std::memory_order_acquire)) { deliveries.push_back(receipt->delivery); }
        }
        ownerDeliveryReceipts_.clear();
        deliveries.insert(deliveries.end(), pendingOwnerDeliveries_.begin(), pendingOwnerDeliveries_.end());
        if (!deliveries.empty()) { delivery.Begin(); }
        pendingOwnerDeliveries_.clear();
    }
    return DeliverOwnerResults(deliveries, sink, dispatch);
}

bool ResourceRadioRuntime::Recover(const StepRef &original, const RecoveryEvidence &evidence)
{
    std::lock_guard<std::mutex> guard(lock_);
    if (!(original == evidence.original)) { return false; }
    for (auto found = groups_.begin(); found != groups_.end();) {
        if (found->second.first.mode != PrimarySwitchMode::ThreePhaseProtocol &&
            found->second.lease.holder == original && found->second.submitting == 0 &&
            found->second.submittedTransmissions.empty() &&
            barrier_.AcceptRecoveryEvidence(found->second.lease, evidence)) {
            for (auto tx = transmissions_.begin(); tx != transmissions_.end();) {
                if (tx->second.fence == found->first) { tx = transmissions_.erase(tx); }
                else { ++tx; }
            }
            found = groups_.erase(found);
            return true;
        }
        ++found;
    }
    return false;
}

bool ResourceRadioRuntime::RecoverC1Round(const RadioC1RoundRecovery &evidence)
{
    if (evidence.effect != EffectKnowledge::ConfirmedNotApplied || !evidence.oldRoundEnded ||
        !evidence.currentStateVerified || !evidence.resourcesReusable) { return false; }
    OwnerDeliveryFrame delivery(*this);
    std::shared_ptr<RadioResultSink> sink;
    std::shared_ptr<RadioOwnerDispatchPort> dispatch;
    {
        std::lock_guard<std::mutex> guard(lock_);
        const auto found = std::find_if(groups_.begin(), groups_.end(), [&](const auto &entry) {
            const auto &group = entry.second;
            return group.first.mode == PrimarySwitchMode::ThreePhaseProtocol &&
                (group.quarantined || (group.deviceEnded && group.endRequested)) &&
                group.lease.holder == evidence.originalCheck && group.first.protocolSession == evidence.protocolSession;
        });
        if (found == groups_.end()) { return false; }
        const auto &group = found->second;
        const auto &members = group.first.roundMembers;
        if (group.submitting || evidence.members.size() != members.size() ||
            !std::is_permutation(members.begin(), members.end(), evidence.members.begin()) ||
            (!group.deviceEnded && !barrier_.AcceptRecoveryEvidence(group.lease, {evidence.originalCheck, evidence.effect,
                evidence.oldRoundEnded, evidence.currentStateVerified, evidence.resourcesReusable}))) { return false; }
        delivery.Begin();
        sink = sink_.lock();
        dispatch = dispatch_.lock();
        for (auto tx = transmissions_.begin(); tx != transmissions_.end();) {
            if (tx->second.fence == found->first) { tx = transmissions_.erase(tx); }
            else { ++tx; }
        }
        groups_.erase(found);
    }
    (void)DeliverOwnerResults({{evidence}}, sink, dispatch);
    return true;
}

bool ResourceRadioRuntime::StopAcceptingAndObserveDrained()
{
    return StopAcceptingAndObserveCloseGate().value_or(false);
}

std::optional<bool> ResourceRadioRuntime::StopAcceptingAndObserveCloseGate()
{
    std::unique_lock<std::mutex> guard(lock_);
    stopping_ = true;
    for (auto &[fence, group] : groups_) {
        (void)fence;
        if (!group.deviceEnded && (group.awaitingC1Phase || group.admittedMembers.size() < group.expected)) {
            // No remaining member can cross the gate. Already admitted transmissions
            // keep their original responsibility, including calls still in Submit.
            group.hasNotSentMember = true;
            if (group.sent) { Quarantine(group, EffectKnowledge::Unknown); }
        }
    }
    if (!groups_.empty() || !transmissions_.empty() || !submittingTransmissions_.empty() ||
        !pendingSubmissionResults_.empty() || !LocalOwnerCallbacksDrained()) { return false; }
    for (const auto &resource : resources_) {
        const auto state = barrier_.ReadState(resource);
        if (!state || *state != ResourceState::Available) { return false; }
    }
    guard.unlock();
    return ObserveOwnerCallbacksDrained();
}

bool ResourceRadioRuntime::DeviceResourcesDrained() const
{
    std::lock_guard<std::mutex> guard(lock_);
    for (const auto &resource : resources_) {
        const auto state = barrier_.ReadState(resource);
        if (!state || *state != ResourceState::Available) { return false; }
    }
    const bool active = std::any_of(groups_.begin(), groups_.end(),
        [](const auto &entry) { return !entry.second.deviceEnded; });
    return !active && submittingTransmissions_.empty() &&
        std::all_of(transmissions_.begin(), transmissions_.end(),
            [](const auto &entry) { return entry.second.updateGroupEnded; }) &&
        pendingSubmissionResults_.empty();
}

size_t ResourceRadioRuntime::SubmittedCommands() const
{
    std::lock_guard<std::mutex> guard(lock_);
    return submittedCommands_;
}

bool ResourceRadioRuntime::HasCompletedC1Receipts() const
{
    std::lock_guard<std::mutex> guard(lock_);
    return std::any_of(groups_.begin(), groups_.end(), [](const auto &entry) { return entry.second.deviceEnded; });
}

size_t ResourceRadioRuntime::RejectedStaleResults() const
{
    std::lock_guard<std::mutex> guard(lock_);
    return rejectedStaleResults_;
}

std::optional<int32_t> ResourceRadioRuntime::ReadTransportSerial(uint64_t token) const
{
    std::lock_guard<std::mutex> guard(lock_);
    const auto found = transmissions_.find(token);
    return found == transmissions_.end() ? std::nullopt : found->second.transportSerial;
}

std::optional<ResourceState> ResourceRadioRuntime::ReadResourceState(const ResourceKey &key) const
{
    std::lock_guard<std::mutex> guard(lock_);
    return barrier_.ReadState(key);
}
} // namespace OHOS::Telephony::MultiSim
