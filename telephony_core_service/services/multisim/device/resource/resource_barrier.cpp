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

#include "device/resource/resource_barrier.h"
#include <algorithm>
#include <limits>
#include <type_traits>

namespace OHOS::Telephony::MultiSim {
namespace {
/**
 * @brief Checks whether the lease policy permits release with the supplied effect knowledge.
 * @param[in] requirement Effect obligation selected when the resource set was acquired.
 * @param[in] effect Settled or recovered business effect for the original command.
 * @return True for a no-business-write lease regardless of an unknown read payload,
 *         or for a write lease once effect knowledge is no longer Unknown.
 */
bool EffectAllowsRelease(SimEffectRequirement requirement, SimEffectKnowledge effect)
{
    // A read-only command may release after real termination and reuse evidence even
    // when its query payload is unavailable. A business write still needs its effect
    // reconciled before release.
    return requirement == SimEffectRequirement::NoBusinessWrite || effect != SimEffectKnowledge::Unknown;
}
} // namespace

bool SimResourceBarrier::RegisterForInitialCheck(const SimResourceKey &key)
{
    // Registration and the initial state are one barrier operation, so a concurrent
    // acquisition cannot observe the key before its Checking record exists.
    std::lock_guard<std::mutex> guard(simStateMutex_);
    if (key.simVerifiedPhysicalDomain_.empty()) {
        return false;
    }
    return simResourceBarrier_.emplace(key,
        SimResourceRecord {SimResourceState::Checking, 0, nullptr, SimEffectKnowledge::Unknown, false}).second;
}

bool SimResourceBarrier::AcceptInitialRecoveryEvidence(const SimResourceKey &key,
    const SimInitialRecoveryEvidence &evidence)
{
    // The guard protects the Checking-to-Available transition. Evidence from an old
    // runtime cannot enable a rebuilt barrier, and timeout alone never reaches here.
    std::lock_guard<std::mutex> guard(simStateMutex_);
    auto record = simResourceBarrier_.find(key);
    if (record == simResourceBarrier_.end() || record->second.simState_ != SimResourceState::Checking ||
        evidence.simEpoch_ != simRuntimeEpoch_ || !evidence.simNoPriorExecutionCanContinue_ || !evidence.simResourceReusable_) {
        return false;
    }
    record->second.simState_ = SimResourceState::Available;
    return true;
}

std::optional<SimResourceLease> SimResourceBarrier::Acquire(const std::vector<SimResourceKey> &keys, SimStepRef requester,
    SimEffectRequirement requirement)
{
    // Admission stays inside this short critical section: validation, ordering,
    // complete-set availability, and publication form one atomic decision.
    std::lock_guard<std::mutex> guard(simStateMutex_);
    if (keys.empty() || requester.simRequest_.simValue_ == 0 || requester.simRequest_.simOwner_ == SimRequestOwner::Unspecified ||
        requester.simRequest_.simEpoch_ != simRuntimeEpoch_ || simNextResourceFence_ == std::numeric_limits<uint64_t>::max()) {
        return std::nullopt;
    }
    static_assert(std::is_nothrow_move_constructible_v<std::optional<SimResourceLease>>);
    std::optional<SimResourceLease> lease {SimResourceLease {simRuntimeEpoch_, keys, requester, simNextResourceFence_, requirement}};
    auto &ordered = lease->simResources_;
    std::sort(ordered.begin(), ordered.end());
    std::vector<SimResourceRecord *> records;
    records.reserve(ordered.size());
    for (size_t i = 0; i < ordered.size(); ++i) {
        const auto &key = ordered[i];
        if (i > 0 && ordered[i - 1].simVerifiedPhysicalDomain_ == key.simVerifiedPhysicalDomain_) {
            return std::nullopt;
        }
        auto record = simResourceBarrier_.find(key);
        if (record == simResourceBarrier_.end() || record->second.simState_ != SimResourceState::Available) {
            return std::nullopt;
        }
        records.push_back(&record->second);
    }
    // Allocate the immutable lease identity before publishing any record. Every
    // resource shares this control block, so one fence and holder identify the
    // complete acquisition rather than unrelated per-key leases.
    const auto registration = std::make_shared<const SimResourceLease>(*lease);
    for (auto *record : records) {
        *record = {SimResourceState::InFlight, simNextResourceFence_, registration, SimEffectKnowledge::NotSent, false};
    }
    ++simNextResourceFence_;
    return lease;
}

bool SimResourceBarrier::MatchesAll(const SimResourceLease &lease, SimResourceState state) const
{
    if (lease.simEpoch_ != simRuntimeEpoch_ || lease.simResources_.empty()) {
        return false;
    }
    for (const auto &key : lease.simResources_) {
        auto record = simResourceBarrier_.find(key);
        if (record == simResourceBarrier_.end() || record->second.simState_ != state ||
            !record->second.simLease_ || record->second.simFence_ != lease.simFence_ ||
            !(record->second.simLease_->simHolder_ == lease.simHolder_) ||
            record->second.simLease_->simEffectRequirement_ != lease.simEffectRequirement_ ||
            record->second.simLease_->simResources_.size() != lease.simResources_.size()) {
            return false;
        }
        const auto &registeredKeys = record->second.simLease_->simResources_;
        for (size_t i = 0; i < registeredKeys.size(); ++i) {
            if (registeredKeys[i].simVerifiedPhysicalDomain_ != lease.simResources_[i].simVerifiedPhysicalDomain_) {
                // Equal-sized duplicate or substituted key lists must not impersonate
                // the complete resource set registered for the fence.
                return false;
            }
        }
    }
    return true;
}

bool SimResourceBarrier::MarkSent(const SimResourceLease &lease)
{
    // Mark the whole lease sent atomically. A partial transition would allow one
    // caller to cancel a member while another record correctly requires recovery.
    std::lock_guard<std::mutex> guard(simStateMutex_);
    if (!MatchesAll(lease, SimResourceState::InFlight)) {
        return false;
    }
    for (const auto &key : lease.simResources_) {
        if (simResourceBarrier_.at(key).simSent_) {
            return false;
        }
    }
    for (const auto &key : lease.simResources_) {
        simResourceBarrier_.at(key).simSent_ = true;
        simResourceBarrier_.at(key).simEffect_ = SimEffectKnowledge::Unknown;
    }
    return true;
}

void SimResourceBarrier::Release(const SimResourceLease &lease, SimEffectKnowledge effect)
{
    // This helper is called only after the caller has validated the complete
    // lease under simStateMutex_. Dropping shared lease ownership on every key
    // is the barrier's final release of that acquisition identity.
    for (const auto &key : lease.simResources_) {
        auto &record = simResourceBarrier_.at(key);
        record.simState_ = SimResourceState::Available;
        record.simLease_.reset();
        record.simEffect_ = effect;
        record.simSent_ = false;
    }
}

bool SimResourceBarrier::CancelConfirmedNotSent(const SimResourceLease &lease)
{
    std::lock_guard<std::mutex> guard(simStateMutex_);
    if (!MatchesAll(lease, SimResourceState::InFlight)) {
        return false;
    }
    for (const auto &key : lease.simResources_) {
        if (simResourceBarrier_.at(key).simSent_) {
            return false;
        }
    }
    // Cancellation is safe only while every member still proves NotSent. Once
    // MarkSent publishes, the old command must be settled by completion or recovery.
    Release(lease, SimEffectKnowledge::NotSent);
    return true;
}

bool SimResourceBarrier::Complete(const SimResourceLease &lease, const SimCompletionEvidence &evidence)
{
    std::lock_guard<std::mutex> guard(simStateMutex_);
    if (!MatchesAll(lease, SimResourceState::InFlight) || !(evidence.simOriginal_ == lease.simHolder_) ||
        !evidence.simCommandEnded_ || !evidence.simResourceReusable_ || evidence.simEffect_ == SimEffectKnowledge::NotSent ||
        !EffectAllowsRelease(lease.simEffectRequirement_, evidence.simEffect_)) {
        return false;
    }
    for (const auto &key : lease.simResources_) {
        if (!simResourceBarrier_.at(key).simSent_) {
            return false;
        }
    }
    Release(lease, evidence.simEffect_);
    return true;
}

bool SimResourceBarrier::Quarantine(const SimResourceLease &lease, SimEffectKnowledge effect)
{
    std::lock_guard<std::mutex> guard(simStateMutex_);
    if (!MatchesAll(lease, SimResourceState::InFlight)) {
        return false;
    }
    for (const auto &key : lease.simResources_) {
        auto &record = simResourceBarrier_.at(key);
        record.simState_ = SimResourceState::Quarantined;
        record.simEffect_ = effect;
    }
    // Keep the shared lease and fence owned by all records. A later recovery
    // must resolve the original command rather than admit a replacement lease.
    return true;
}

bool SimResourceBarrier::AcceptRecoveryEvidence(const SimResourceLease &lease, const SimRecoveryEvidence &evidence)
{
    std::lock_guard<std::mutex> guard(simStateMutex_);
    if (!MatchesAll(lease, SimResourceState::Quarantined) || !(evidence.simOriginal_ == lease.simHolder_) ||
        !evidence.simOldCommandEnded_ || !evidence.simCurrentStateVerified_ || !evidence.simResourceReusable_ ||
        !EffectAllowsRelease(lease.simEffectRequirement_, evidence.simEffect_)) {
        return false;
    }
    for (const auto &key : lease.simResources_) {
        if (simResourceBarrier_.at(key).simSent_ && evidence.simEffect_ == SimEffectKnowledge::NotSent) {
            // A sent command cannot be rewritten as NotSent during recovery;
            // recovery must establish a concrete applied/not-applied/rejected effect.
            return false;
        }
    }
    Release(lease, evidence.simEffect_);
    return true;
}

std::optional<SimResourceState> SimResourceBarrier::ReadState(const SimResourceKey &key) const
{
    std::lock_guard<std::mutex> guard(simStateMutex_);
    auto record = simResourceBarrier_.find(key);
    return record == simResourceBarrier_.end() ? std::nullopt : std::optional<SimResourceState>(record->second.simState_);
}
} // namespace OHOS::Telephony::MultiSim
