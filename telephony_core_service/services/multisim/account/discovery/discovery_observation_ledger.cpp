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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.3、§10.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。
/** @file Implements observation ordering, storage admission, and late-effect reconciliation. */

#include "account/discovery/discovery_observation_ledger.h"
#include <limits>

namespace OHOS::Telephony::MultiSim {
namespace {
/** @brief Compares epoch, application, slot, and session generation as one source identity. */
bool SameSession(const SimSessionRef &left, const SimSessionRef &right)
{
    return left.simEpoch_ == right.simEpoch_ && left.simApplication_.simSlot_ == right.simApplication_.simSlot_ &&
        left.simApplication_.simApplicationKey_ == right.simApplication_.simApplicationKey_ &&
        left.simSessionGeneration_ == right.simSessionGeneration_;
}
} // namespace

/** @brief Accepts only a newer ordered valid observation for the application key. */
bool SimDiscoveryObservationLedger::AcceptDiscovery(const SimCardDiscoveryObservation &observation)
{
    if (observation.simSession_.simEpoch_ != simRuntimeEpoch_ || observation.simObservationSequence_ == 0 || observation.simIccid_.empty()) {
        return false;
    }
    Key key {observation.simSession_.simApplication_.simSlot_, observation.simSession_.simApplication_.simApplicationKey_};
    auto current = simAccepted_.find(key);
    if (current != simAccepted_.end()) {
        const auto &previous = current->second;
        if (observation.simObservationSequence_ <= previous.simSequence_ ||
            observation.simSession_.simSessionGeneration_ < previous.simSession_.simSessionGeneration_ ||
            (SameSession(observation.simSession_, previous.simSession_) && previous.simIccid_ != observation.simIccid_)) {
            return false;
        }
    }
    simAccepted_.insert_or_assign(key, Entry {observation.simSession_, observation.simObservationSequence_, true, observation.simIccid_});
    return true;
}

/** @brief Records invalidation without allowing an old session to clear a newer one. */
bool SimDiscoveryObservationLedger::AcceptInvalidation(const SimCardSessionInvalidation &invalidation)
{
    if (invalidation.simInvalidatedSession_.simEpoch_ != simRuntimeEpoch_ || invalidation.simObservationSequence_ == 0) {
        return false;
    }
    Key key {invalidation.simInvalidatedSession_.simApplication_.simSlot_,
        invalidation.simInvalidatedSession_.simApplication_.simApplicationKey_};
    auto current = simAccepted_.find(key);
    if (current != simAccepted_.end() && (invalidation.simObservationSequence_ <= current->second.simSequence_ ||
        !SameSession(current->second.simSession_, invalidation.simInvalidatedSession_))) {
        return false; // 旧会话撤销不清除已接受的新会话。
    }
    simAccepted_.insert_or_assign(key,
        Entry {invalidation.simInvalidatedSession_, invalidation.simObservationSequence_, false, {}});
    return true;
}

/** @brief Checks that all original observation identity fields still describe the ledger entry. */
bool SimDiscoveryObservationLedger::StillCurrent(const SimCardDiscoveryObservation &observation) const
{
    Key key {observation.simSession_.simApplication_.simSlot_, observation.simSession_.simApplication_.simApplicationKey_};
    auto current = simAccepted_.find(key);
    return current != simAccepted_.end() && current->second.simValid_ &&
        current->second.simSequence_ == observation.simObservationSequence_ && current->second.simIccid_ == observation.simIccid_ &&
        SameSession(current->second.simSession_, observation.simSession_);
}
/** @brief Returns ICCID equality for an exact active source session. */
std::optional<bool> SimDiscoveryObservationLedger::MatchesIdentity(const SimSessionRef &session,
    const std::string &iccid) const
{
    const auto found = simAccepted_.find({session.simApplication_.simSlot_, session.simApplication_.simApplicationKey_});
    if (found == simAccepted_.end() || !SameSession(found->second.simSession_, session)) { return std::nullopt; }
    return found->second.simIccid_ == iccid;
}

/** @brief Invalidates an exact identity observation while retaining sequence history. */
bool SimDiscoveryObservationLedger::RevokeIdentity(const SimSessionRef &session, uint64_t sequence)
{
    const auto found = simAccepted_.find({session.simApplication_.simSlot_, session.simApplication_.simApplicationKey_});
    if (found == simAccepted_.end() || !SameSession(found->second.simSession_, session) ||
        found->second.simSequence_ != sequence || !found->second.simValid_) { return false; }
    // Preserve the last seen identity and sequence. Only a newer observation of that same
    // identity can reopen discovery within this application session.
    found->second.simValid_ = false;
    return true;
}

/** @brief Revalidates the storage ticket's revision, observation, and admission ownership. */
bool SimDiscoveryObservationLedger::MatchesStore(const SimDiscoveryStoreTicket &ticket, const SimBindingIndex &bindings) const
{
    const auto revision = bindings.ReadPositionRevision(ticket.simObservation_.simSession_.simApplication_.simSlot_);
    const Key key {ticket.simObservation_.simSession_.simApplication_.simSlot_, ticket.simObservation_.simSession_.simApplication_.simApplicationKey_};
    const auto found = simAccepted_.find(key);
    return revision && *revision == ticket.simBindingRevision_ && StillCurrent(ticket.simObservation_) &&
        found != simAccepted_.end() && found->second.simAdmission_ == ticket.simAdmission_;
}
/** @brief Reserves one ICCID and admission token for a still-current observation. */
std::optional<SimDiscoveryStoreTicket> SimDiscoveryObservationLedger::BeginStore(
    const SimCardDiscoveryObservation &observation, const SimBindingIndex &bindings)
{
    const auto revision = bindings.ReadPositionRevision(observation.simSession_.simApplication_.simSlot_);
    if (!revision || !StillCurrent(observation)) { return std::nullopt; }
    auto &entry = simAccepted_.at({observation.simSession_.simApplication_.simSlot_, observation.simSession_.simApplication_.simApplicationKey_});
    if (entry.simAdmission_ != 0) { return std::nullopt; } // 重复观察不自动重放建行。
    const auto owner = simActiveIccids_.find(observation.simIccid_);
    if (owner != simActiveIccids_.end() || simNextAdmissionToken_ == std::numeric_limits<uint64_t>::max()) {
        return std::nullopt;
    }
    simActiveIccids_.emplace(observation.simIccid_, simNextAdmissionToken_ + 1);
    entry.simAdmission_ = ++simNextAdmissionToken_;
    entry.simPending_ = true;
    return SimDiscoveryStoreTicket {observation, entry.simAdmission_, *revision};
}
/** @brief Releases an ended preparation failure that issued no storage write. */
void SimDiscoveryObservationLedger::ReleaseStore(const SimDiscoveryStoreTicket &ticket)
{
    const auto found = simActiveIccids_.find(ticket.simObservation_.simIccid_);
    if (found != simActiveIccids_.end() && found->second == ticket.simAdmission_) { simActiveIccids_.erase(found); }
}

/** @brief Marks a known-returned no-send preparation as completed. */
bool SimDiscoveryObservationLedger::EndPreparationFailure(const SimDiscoveryStoreTicket &ticket, bool callFinished,
    const SimBindingIndex &bindings)
{
    if (!callFinished || !MatchesStore(ticket, bindings)) { return false; }
    auto &entry = simAccepted_.at({ticket.simObservation_.simSession_.simApplication_.simSlot_,
        ticket.simObservation_.simSession_.simApplication_.simApplicationKey_});
    if (!entry.simPending_) { return false; }
    entry.simPending_ = false;
    entry.simEffect_ = SimEffectKnowledge::NotSent; // 仅匹配读取/角色规划失败，尚未发出建行写。
    entry.simCallFinished_ = callFinished;
    ReleaseStore(ticket);
    return true;
}
/** @brief Grants a new token only after a completed known-no-effect prior attempt. */
std::optional<SimDiscoveryStoreTicket> SimDiscoveryObservationLedger::RetryAfterKnownNoEffect(
    const SimDiscoveryStoreTicket &ticket, const SimBindingIndex &bindings)
{
    if (!MatchesStore(ticket, bindings)) { return std::nullopt; }
    auto &entry = simAccepted_.at({ticket.simObservation_.simSession_.simApplication_.simSlot_,
        ticket.simObservation_.simSession_.simApplication_.simApplicationKey_});
    if (entry.simPending_ || !entry.simCallFinished_ || simActiveIccids_.count(ticket.simObservation_.simIccid_) ||
        simNextAdmissionToken_ == std::numeric_limits<uint64_t>::max() || (entry.simEffect_ != SimEffectKnowledge::NotSent &&
        entry.simEffect_ != SimEffectKnowledge::Rejected && entry.simEffect_ != SimEffectKnowledge::ConfirmedNotApplied)) {
        return std::nullopt;
    }
    entry.simAdmission_ = ++simNextAdmissionToken_;
    entry.simPending_ = true;
    entry.simEffect_ = SimEffectKnowledge::NotSent;
    entry.simCallFinished_ = false;
    simActiveIccids_.emplace(ticket.simObservation_.simIccid_, entry.simAdmission_);
    return SimDiscoveryStoreTicket {ticket.simObservation_, entry.simAdmission_, ticket.simBindingRevision_};
}
/**
 * @brief Settles the original storage effect and publishes a binding only while current.
 *
 * Unknown or applied effects retain reconciliation responsibility when the
 * observation is no longer publishable. Known no-effect outcomes release the
 * ICCID reservation immediately.
 */
SimDiscoveryStoreAcceptance SimDiscoveryObservationLedger::CompleteStored(const SimDiscoveryStoreTicket &ticket,
    SimEffectKnowledge effect, std::optional<SimSubscriptionId> identity, bool callFinished, SimBindingIndex &bindings,
    bool allowBinding)
{
    const Key key {ticket.simObservation_.simSession_.simApplication_.simSlot_, ticket.simObservation_.simSession_.simApplication_.simApplicationKey_};
    const auto found = simAccepted_.find(key);
    if (found != simAccepted_.end() && found->second.simAdmission_ == ticket.simAdmission_ && !found->second.simPending_) {
        return {false, false, true};
    }
    const bool mayHaveWritten = effect == SimEffectKnowledge::Unknown || effect == SimEffectKnowledge::ConfirmedApplied;
    if (!MatchesStore(ticket, bindings)) { return {false, mayHaveWritten, false}; }
    auto &entry = simAccepted_.at(key);
    entry.simPending_ = false;
    entry.simEffect_ = effect;
    entry.simCallFinished_ = callFinished;
    if (!allowBinding || effect != SimEffectKnowledge::ConfirmedApplied || !identity) {
        if (!mayHaveWritten) { ReleaseStore(ticket); }
        return {false, mayHaveWritten, false};
    }
    const bool accepted = bindings.AcceptBinding(ticket.simObservation_.simSession_.simApplication_.simSlot_, *identity,
        ticket.simBindingRevision_);
    if (accepted) { ReleaseStore(ticket); }
    return {accepted, !accepted, false};
}

/** @brief Settles late evidence without publishing a binding from a stale source. */
SimDiscoveryStoreAcceptance SimDiscoveryObservationLedger::ReconcileStored(const SimDiscoveryStoreTicket &ticket,
    SimEffectKnowledge effect, std::optional<SimSubscriptionId> identity, bool callFinished)
{
    const Key key {ticket.simObservation_.simSession_.simApplication_.simSlot_, ticket.simObservation_.simSession_.simApplication_.simApplicationKey_};
    const auto found = simAccepted_.find(key);
    if (found == simAccepted_.end() || found->second.simAdmission_ != ticket.simAdmission_) {
        return {false, false, true};
    }
    if (!callFinished) { return {false, effect == SimEffectKnowledge::Unknown, false}; }
    found->second.simPending_ = false;
    found->second.simEffect_ = effect;
    found->second.simCallFinished_ = true;
    if (identity && effect == SimEffectKnowledge::ConfirmedApplied) {
        ReleaseStore(ticket);
    }
    return {false, !identity || effect == SimEffectKnowledge::Unknown, false};
}
} // namespace OHOS::Telephony::MultiSim
