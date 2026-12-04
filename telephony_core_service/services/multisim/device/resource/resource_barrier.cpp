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
bool EffectAllowsRelease(SimEffectRequirement requirement, SimEffectKnowledge effect)
{
    // 只读命令结束且资源可复用时，不因查询载荷丢失永久隔离；写命令仍需效果核对。
    return requirement == SimEffectRequirement::NoBusinessWrite || effect != SimEffectKnowledge::Unknown;
}
} // namespace

bool SimResourceBarrier::RegisterForInitialCheck(const SimResourceKey &key)
{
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
    // The return value and the one immutable record shared by all keys are ready before publication.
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
                return false; // 不能用同长度的重复/替换键伪造租约的全资源集合。
            }
        }
    }
    return true;
}

bool SimResourceBarrier::MarkSent(const SimResourceLease &lease)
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
    for (const auto &key : lease.simResources_) {
        simResourceBarrier_.at(key).simSent_ = true;
        simResourceBarrier_.at(key).simEffect_ = SimEffectKnowledge::Unknown;
    }
    return true;
}

void SimResourceBarrier::Release(const SimResourceLease &lease, SimEffectKnowledge effect)
{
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
            return false; // 已登记发出，恢复只能用ConfirmedNotApplied等效果，不能改写成未发送。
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
