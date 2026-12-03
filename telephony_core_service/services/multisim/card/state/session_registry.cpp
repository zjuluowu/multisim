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
// PROPOSED: R原短执行域串行保护的会话/期望纯逻辑，不发令、不恢复旧EF、不释放资源。
#include "card/state/session_registry.h"
#include <algorithm>

namespace OHOS::Telephony::MultiSim {
namespace {
bool SameStep(const StepRef &left, const StepRef &right)
{
    return left == right;
}
bool SameApplication(const CardApplicationTarget &left, const CardApplicationTarget &right)
{
    return left.slot == right.slot && left.applicationKey == right.applicationKey;
}
bool SameSession(const SessionRef &left, const SessionRef &right)
{
    return left.epoch == right.epoch && SameApplication(left.application, right.application) &&
        left.sessionGeneration == right.sessionGeneration;
}
}

std::optional<SessionRef> SessionRegistry::Current(CardApplicationTarget target) const
{
    const auto found = sessions_.find({target.slot, target.applicationKey});
    return found == sessions_.end() ? std::nullopt : std::optional<SessionRef>(found->second.session);
}

bool SessionRegistry::HasVerifiedSession(SlotId slot) const
{
    const auto first = sessions_.lower_bound({slot, {}});
    return first != sessions_.end() && first->first.slot == slot;
}

bool SessionRegistry::StillCurrent(const SessionRef &session) const
{
    const auto current = Current(session.application);
    return session.epoch == epoch_ && current && SameSession(*current, session);
}

bool SessionRegistry::MayPublishVerifiedSession(const SessionRef &session) const
{
    if (session.epoch != epoch_ || session.sessionGeneration == 0) {
        return false;
    }
    const ApplicationKey key {session.application.slot, session.application.applicationKey};
    const auto generation = generations_.find(key);
    if (generation != generations_.end() && session.sessionGeneration <= generation->second) {
        return StillCurrent(session); // 只允许当前完全相同会话幂等，不复活撤销代次。
    }
    return true;
}

bool SessionRegistry::PublishApplicationSession(const SessionRef &session)
{
    return PublishSession(session, false);
}

bool SessionRegistry::IdentityPublished(const SessionRef &session) const
{
    const auto found = sessions_.find({session.application.slot, session.application.applicationKey});
    return found != sessions_.end() && found->second.session == session && found->second.identityPublished;
}

void SessionRegistry::WithdrawPublishedIdentity(const SessionRef &session)
{
    if (StillCurrent(session)) {
        sessions_.at({session.application.slot, session.application.applicationKey}).identityPublished = false;
    }
}

std::optional<PhysicalCardUpdate> SessionRegistry::ObservePhysicalCard(SlotId slot, uint64_t sequence,
    PhysicalIccStatus raw, PhysicalCardType type, const std::optional<SessionRef> &source)
{
    if (slot.legacySlotId < 0 || sequence == 0) { return std::nullopt; }
    if (source) {
        if (!(source->application.slot == slot) || !StillCurrent(*source)) { return std::nullopt; }
    } else if (raw != PhysicalIccStatus::Absent || type != PhysicalCardType::Unknown || HasVerifiedSession(slot)) {
        return std::nullopt;
    }
    const auto found = physicalCards_.find(slot);
    const auto *prior = found == physicalCards_.end() ? nullptr : &found->second;
    if (prior && (sequence <= prior->sequence ||
        (prior->source && !(prior->source == source) && StillCurrent(*prior->source)))) {
        return std::nullopt;
    }
    if (type != PhysicalCardType::Unknown && type != PhysicalCardType::Sim &&
        type != PhysicalCardType::Usim) {
        return std::nullopt;
    }

    PhysicalCardStatus status {raw, PublicCardState::Unknown, type, PhysicalLockReason::None};
    switch (raw) {
        case PhysicalIccStatus::Unknown: break;
        case PhysicalIccStatus::Absent: status.state = PublicCardState::Absent; break;
        case PhysicalIccStatus::Ready: status.state = PublicCardState::Ready; break;
        case PhysicalIccStatus::Pin:
            status.state = PublicCardState::Locked;
            status.reason = PhysicalLockReason::Pin;
            break;
        case PhysicalIccStatus::Puk:
            status.state = PublicCardState::Locked;
            status.reason = PhysicalLockReason::Puk;
            break;
        default: return std::nullopt;
    }
    const bool rawChanged = prior ? prior->status.raw != raw : raw != PhysicalIccStatus::Unknown;
    const bool typeChanged = prior ? prior->status.type != type : type != PhysicalCardType::Unknown;
    if (prior && prior->source == source && !rawChanged) {
        // Preserve an intervening PIN/PUK result only within its source session.
        status.state = prior->status.state;
    }
    const auto internalLock = status.state == PublicCardState::Locked ? CardLockState::Locked :
        status.state == PublicCardState::NotReady ? CardLockState::NotReady : CardLockState::Unknown;
    auto *session = source ? &sessions_.at({source->application.slot, source->application.applicationKey}) : nullptr;
    physicalCards_.insert_or_assign(slot, ObservedSlot {source, sequence, status});
    if (session) { session->lockState = internalLock; }
    return PhysicalCardUpdate {typeChanged, rawChanged ? std::make_optional(status) : std::nullopt};
}

std::optional<PhysicalCardStatus> SessionRegistry::ReadPhysicalCard(SlotId slot) const
{
    const auto found = physicalCards_.find(slot);
    if (found == physicalCards_.end()) { return std::nullopt; }
    const auto &observed = found->second;
    if (observed.status.Present() && (!observed.source || !StillCurrent(*observed.source))) { return std::nullopt; }
    return found->second.status;
}

bool SessionRegistry::ObservePinLocked(const SessionRef &session)
{
    if (!StillCurrent(session)) { return false; }
    sessions_.at({session.application.slot, session.application.applicationKey}).lockState = CardLockState::Locked;
    return true;
}

std::optional<bool> SessionRegistry::AcceptPinUnlock(const SessionRef &session)
{
    if (!StillCurrent(session)) { return std::nullopt; }
    auto &state = sessions_.at({session.application.slot, session.application.applicationKey}).lockState;
    if (state != CardLockState::Locked) { return false; }
    state = CardLockState::NotReady;
    const auto physical = physicalCards_.find(session.application.slot);
    if (physical != physicalCards_.end() && physical->second.source == session &&
        physical->second.status.state == PublicCardState::Locked) {
        physical->second.status.state = PublicCardState::NotReady;
    }
    return true;
}

std::optional<CardLockState> SessionRegistry::ReadLockState(const SessionRef &session) const
{
    if (!StillCurrent(session)) { return std::nullopt; }
    return sessions_.at({session.application.slot, session.application.applicationKey}).lockState;
}

bool SessionRegistry::PublishVerifiedSession(const SessionRef &session)
{
    return PublishSession(session, true);
}

bool SessionRegistry::PublishSession(const SessionRef &session, bool identityPublished)
{
    if (!MayPublishVerifiedSession(session)) { return false; }
    const ApplicationKey key {session.application.slot, session.application.applicationKey};
    if (StillCurrent(session)) {
        if (identityPublished) { sessions_.at(key).identityPublished = true; }
        return true;
    }
    const SessionEntry candidate {session, identityPublished};
    generations_.try_emplace(key, 0);
    sessions_.insert_or_assign(key, candidate);
    generations_.at(key) = session.sessionGeneration;
    return true;
}

void SessionRegistry::InvalidateForVerifiedReplacement(const SessionRef &oldSession)
{
    if (StillCurrent(oldSession)) {
        sessions_.erase({oldSession.application.slot, oldSession.application.applicationKey});
    }
}

bool SessionRegistry::RegisterExpectedTransition(const ExpectedTransition &expected)
{
    if (!StillCurrent(expected.oldSession) || expected.consumed || expected.monotonicDeadline == 0 ||
        expected.waitEnded || expected.step.request.epoch != epoch_ ||
        expected.step.request.owner == RequestOwner::Unspecified || expected.step.request.value == 0 ||
        expected.affected.empty()) {
        return false;
    }
    const auto duplicate = std::find_if(expected_.begin(), expected_.end(), [&](const auto &item) {
        return SameStep(item.step, expected.step);
    });
    if (duplicate != expected_.end()) {
        return false; // 重复登记不得延长预算或重新开启旧用例推进资格。
    }
    auto registered = expected;
    registered.waitEnded = false;
    expected_.push_back(registered);
    return true;
}

bool SessionRegistry::CancelExpectedConfirmedNotSent(const StepRef &origin)
{
    const auto found = std::find_if(expected_.begin(), expected_.end(), [&](const auto &item) {
        return SameStep(item.step, origin);
    });
    if (found == expected_.end() || found->effect != EffectKnowledge::NotSent) { return false; }
    expected_.erase(found);
    return true;
}

void SessionRegistry::EndExpectedWait(const StepRef &origin, EffectKnowledge effect)
{
    const auto found = std::find_if(expected_.begin(), expected_.end(), [&](const auto &item) {
        return SameStep(item.step, origin);
    });
    if (found == expected_.end()) { return; }
    if (effect == EffectKnowledge::NotSent || effect == EffectKnowledge::Rejected ||
        effect == EffectKnowledge::ConfirmedNotApplied) {
        expected_.erase(found);
    } else {
        found->waitEnded = true;
        found->effect = effect; // 有界核对保留，不恢复旧请求推进/完成资格。
    }
}

size_t SessionRegistry::ExpireExpectedTransitions(uint64_t monotonicNow)
{
    const auto previous = expected_.size();
    expected_.erase(std::remove_if(expected_.begin(), expected_.end(), [&](const auto &item) {
        return item.monotonicDeadline <= monotonicNow;
    }), expected_.end());
    return previous - expected_.size();
}

std::optional<ExpectedContinuation> SessionRegistry::AcceptExpectedContinuation(const TransitionEvidence &evidence)
{
    const auto found = std::find_if(expected_.begin(), expected_.end(), [&](const auto &item) {
        return SameStep(item.step, evidence.origin);
    });
    if (found == expected_.end()) {
        return std::nullopt;
    }
    if (evidence.observedAt >= found->monotonicDeadline) {
        expected_.erase(found);
        return std::nullopt;
    }
    if (!evidence.protocolOrCorrelatedRequeryProvesCause || evidence.cause != found->allowedCause ||
        !evidence.observedSession || evidence.observedSession->epoch != epoch_ ||
        (found->expectedIdentity && found->expectedIdentity != evidence.verifiedIdentity) ||
        (SameApplication(evidence.observedSession->application, found->oldSession.application) &&
         evidence.observedSession->sessionGeneration <= found->oldSession.sessionGeneration)) {
        return std::nullopt;
    }
    const auto affected = std::find_if(found->affected.begin(), found->affected.end(), [&](const auto &application) {
        return SameApplication(application, evidence.observedSession->application);
    });
    if (affected == found->affected.end() || !StillCurrent(*evidence.observedSession)) {
        return std::nullopt;
    }
    ExpectedContinuation accepted {*evidence.observedSession, !found->waitEnded};
    expected_.erase(found); // 一次消费；不会重新接纳旧EF或重复推进请求。
    return accepted;
}
} // namespace OHOS::Telephony::MultiSim
