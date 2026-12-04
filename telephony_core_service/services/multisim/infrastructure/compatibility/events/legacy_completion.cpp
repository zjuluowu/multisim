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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §9.1～9.4、§15.1、§16.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#include "infrastructure/compatibility/events/legacy_completion.h"
#include <limits>

namespace OHOS::Telephony::MultiSim {
std::optional<SimSynchronousWaitRef> SimLegacyCompletion::RetainRoleWaiter()
{
    std::lock_guard<std::mutex> guard(simCompletionWaitersMutex_);
    if (simNextCompletionWaiterToken_ == std::numeric_limits<uint64_t>::max()) { return std::nullopt; }
    const auto waiter = simNextCompletionWaiterToken_;
    simRoleWaiters_.try_emplace(waiter);
    ++simNextCompletionWaiterToken_;
    return SimSynchronousWaitRef {waiter, SimSynchronousWaitRef::Origin::ModuleRole};
}

std::optional<int32_t> SimLegacyCompletion::TakeRoleResult(SimSynchronousWaitRef waiter)
{
    if (waiter.simOrigin_ != SimSynchronousWaitRef::Origin::ModuleRole) { return std::nullopt; }
    std::lock_guard<std::mutex> guard(simCompletionWaitersMutex_);
    const auto found = simRoleWaiters_.find(waiter.simValue_);
    if (found == simRoleWaiters_.end()) { return std::nullopt; }
    const auto result = found->second.simReady_ ? found->second.simCell_.Result() : std::nullopt;
    simRoleWaiters_.erase(found);
    return result;
}

bool SimLegacyCompletion::AwaitPrimaryResult(SimSynchronousWaitRef waiter, std::optional<uint64_t> budgetMilliseconds)
{
    if (waiter.simOrigin_ != SimSynchronousWaitRef::Origin::ModuleRole) { return false; }
    {
        std::lock_guard<std::mutex> guard(simCompletionWaitersMutex_);
        const auto original = simRoleWaiters_.find(waiter.simValue_);
        if (original == simRoleWaiters_.end()) { return false; }
        if (original->second.simReady_) { return true; }
        if (!simPrimaryWaitPort_) { return false; }
        original->second.simAwaitingPrimary_ = true;
    }
    const auto ready = [&] {
        std::lock_guard<std::mutex> guard(simCompletionWaitersMutex_);
        const auto original = simRoleWaiters_.find(waiter.simValue_);
        return original != simRoleWaiters_.end() && original->second.simReady_;
    };
    return simPrimaryWaitPort_->AwaitPrimaryResult(waiter, budgetMilliseconds, ready);
}

void SimLegacyCompletion::CompleteLegacyInt(const SimCompletionPlan &plan, int32_t legacyResult)
{
    const auto *route = std::get_if<SimSynchronousCompletionRoute>(&plan.simRoute_);
    if (route && route->simWaiter_.simOrigin_ == SimSynchronousWaitRef::Origin::ModuleRole) {
        {
            std::lock_guard<std::mutex> guard(simCompletionWaitersMutex_);
            const auto found = simRoleWaiters_.find(route->simWaiter_.simValue_);
            if (found == simRoleWaiters_.end() || !found->second.simCell_.Deliver(legacyResult)) { return; }
        }
        if (simPrimaryHostPort_ && legacyResult == 0 && plan.simAccountNotificationOnWholeSuccess_) {
            simPrimaryHostPort_->NotifyOriginalAccountChanged();
        }
        bool notify = false;
        {
            std::lock_guard<std::mutex> guard(simCompletionWaitersMutex_);
            const auto found = simRoleWaiters_.find(route->simWaiter_.simValue_);
            if (found == simRoleWaiters_.end()) { return; }
            found->second.simReady_ = true;
            notify = found->second.simAwaitingPrimary_;
        }
        if (notify) { simPrimaryWaitPort_->NotifyPrimaryResult(route->simWaiter_); }
        return;
    }
    if (simLegacyCompletionFallback_) {
        simLegacyCompletionFallback_->CompleteLegacyInt(plan, legacyResult);
        return;
    }
    if (legacyResult == 0 && plan.simAccountNotificationOnWholeSuccess_) { simOutputPort_->NotifyOriginalAccountChanged(); }
    simOutputPort_->DeliverOriginalInt(plan.simRoute_, legacyResult);
}

void SimLegacyCompletion::NotifyRetriedPrimarySuccess()
{
    if (simPrimaryHostPort_) {
        simPrimaryHostPort_->NotifyOriginalAccountChanged();
    } else if (simLegacyCompletionFallback_) {
        simLegacyCompletionFallback_->NotifyRetriedPrimarySuccess();
    } else if (simOutputPort_) {
        simOutputPort_->NotifyOriginalAccountChanged();
    }
}

void SimLegacyCompletion::CompletePin(SimCompletionId callback, const SimPinReply &result)
{
    if (!simPinHostPort_) { return; }
    // The legacy callback carries UNLOCK_OK or UNLOCK_INCORRECT only when API status is success.
    if (result.simStatus_ == SimPinReplyStatus::Unlocked || result.simStatus_ == SimPinReplyStatus::Incorrect) {
        simPinHostPort_->TransferOriginalPinResult(callback, 0, result.simStatus_ == SimPinReplyStatus::Unlocked ? 0 : -1,
            result.simRemaining_);
        return;
    }
    auto error = SimLegacyPinError::RilFailure;
    if (result.simStatus_ == SimPinReplyStatus::TimedOut) { error = SimLegacyPinError::WaitExpired; }
    if (result.simStatus_ == SimPinReplyStatus::Unavailable) { error = SimLegacyPinError::Unavailable; }
    if (result.simStatus_ == SimPinReplyStatus::NoCard) { error = SimLegacyPinError::NoCard; }
    simPinHostPort_->TransferOriginalPinResult(callback, simPinHostPort_->PinError(error), std::nullopt, 0);
}

void SimLegacyCompletion::PublishSuccessfulPinCredential(
    const SimSessionRef &session, SimPinCredentialKind kind, const std::u16string &credential)
{
    if (simPinHostPort_) { simPinHostPort_->CacheSuccessfulPinCredential(session, kind, credential); }
}

void SimLegacyCompletion::NotifyImsiLoaded(const SimSessionRef &session)
{
    if (!simOutputPort_) { return; }
    simOutputPort_->NotifyOriginalImsiLoaded(session);
}

void SimLegacyCompletion::PublishPinStateChange(const SimSessionRef &session)
{
    if (!simPinHostPort_) { return; }
    simPinHostPort_->NotifyPinStateChanged(session);
}

void SimLegacyCompletion::CompleteShowNumber(const SimShowNumberCompletion &completion)
{
    if (simOutputPort_) {
        if (const auto *route = std::get_if<SimCallbackCompletionRoute>(&completion.simPlan_.simRoute_)) {
            if (completion.simLegacyResult_ == 0 && completion.simPlan_.simAccountNotificationOnWholeSuccess_) {
                simOutputPort_->NotifyOriginalAccountChanged();
            }
            simOutputPort_->TransferOriginalShowNumberResult(route->simCallback_, completion.simLegacyResult_);
            return;
        }
    }
    CompleteLegacyInt(completion.simPlan_, completion.simLegacyResult_);
}
} // namespace OHOS::Telephony::MultiSim
