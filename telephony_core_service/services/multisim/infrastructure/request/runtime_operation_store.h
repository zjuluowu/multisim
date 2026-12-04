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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §6.1、§11、§12.1～12.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_FOUNDATION_ORCHESTRATION_RUNTIME_OPERATION_STORE_H
#define OHOS_TELEPHONY_MULTISIM_FOUNDATION_ORCHESTRATION_RUNTIME_OPERATION_STORE_H

#include <map>
#include <memory>
#include <optional>
#include <utility>
#include "infrastructure/request/request_context.h"

namespace OHOS::Telephony::MultiSim {
struct SimScheduledRetryEvent {
    enum class Purpose { Retry, ProtocolDeadline };
    SimRequestId simRequest_;
    uint64_t simScheduleGeneration_;
    uint32_t simAttempt_;
    Purpose simPurpose_ {Purpose::Retry};
};
struct SimRetrySchedulerAudit {
    uint64_t simScheduled_ {0};
    uint64_t simDelivered_ {0};
    uint64_t simCancelled_ {0};
    uint64_t simRejected_ {0};
    size_t simPending_ {0};
    size_t simRunning_ {0};
    bool simAccepting_ {true};
};
class SimScheduledRetrySink {
public:
    virtual ~SimScheduledRetrySink() = default;
    virtual bool AcceptScheduledProtocolRetry(const SimScheduledRetryEvent &event) = 0;
};
// H owns queue/thread/cancel/drain. A supplies immutable business identity and policy decision.
class SimRetrySchedulerPort {
public:
    virtual ~SimRetrySchedulerPort() = default;
    virtual std::optional<uint64_t> ScheduleRetry(const SimScheduledRetryEvent &event,
        uint64_t delayMilliseconds, const std::weak_ptr<SimScheduledRetrySink> &sink) = 0;
    virtual bool CancelRetry(uint64_t schedulerTask) = 0;
    virtual bool CancelAllForOwner(SimRuntimeEpoch epoch, SimRequestOwner owner) = 0;
    virtual bool StopAcceptingAndCancel() = 0;
    virtual SimRetrySchedulerAudit Audit() const = 0;
};
// 消费方：T SetShowNumber/ActivateSim，A SimAssignmentService。每个 Owner 自有容器。
// 不是业务聚合/持久日志，不存账户、角色、进行中标志，不安排重试或调用端口。
class SimRuntimeOperationStore final {
public:
    enum class ResultAdmission { Accepted, Duplicate, WrongStep, AlreadyTerminal, UnknownRequest };
    SimRuntimeOperationStore(SimRuntimeEpoch epoch, SimRequestOwner owner) : simRuntimeEpoch_(epoch), simRuntimeOwner_(owner) {}
    SimRuntimeEpoch ReadRuntimeEpoch() const { return simRuntimeEpoch_; }
    SimRequestId Begin(SimResolvedTarget origin, SimCompletionPlan completion, std::optional<SimStepRef> parent = std::nullopt);
    bool AdvanceStep(SimStepRef expected, uint32_t nextStep, uint32_t attempt,
        std::optional<SimSessionRef> sentSession); // 同域推进，禁止外部直接改Context。
    bool AdvanceReconciliationStep(SimStepRef expected, uint32_t nextStep)
    {
        return AdvanceStepAtTerminal(expected, nextStep, expected.simAttempt_, std::nullopt,
            SimTerminalState::NeedsReconciliation);
    }
    bool RecordSent(SimStepRef expected, const SimSessionRef &sentSession)
    { return RegisterDeviceStep(expected, sentSession); }
    bool RecordRadioStep(SimStepRef expected)
    { return RegisterDeviceStep(expected, std::nullopt); }
    std::optional<SimRuntimeOperation> Read(SimRequestId request) const;
    ResultAdmission AcceptResult(SimStepRef step, SimEffectKnowledge evidence);
    bool AcceptLateEvidence(SimStepRef step, SimEffectKnowledge evidence);
    std::optional<SimEffectKnowledge> ReadLateEvidence(SimRequestId request) const;
    bool ClaimCompletion(SimRequestId request);
    bool ClaimEarlyCompletion(SimRequestId request);
    void EndWait(SimRequestId request, SimWaitState reason)
    {
        if (request.simEpoch_ != simRuntimeEpoch_ || request.simOwner_ != simRuntimeOwner_) { return; }
        const auto found = simRuntimeOperationStore_.find(request.simValue_);
        if (found != simRuntimeOperationStore_.end()) { found->second.simWait_ = reason; }
    }
    void MarkTerminal(SimRequestId request, SimTerminalState terminal) { (void)TryMarkTerminal(request, terminal); }
    bool TryMarkTerminal(SimRequestId request, SimTerminalState terminal);
    void RetireAfterEvidenceRetention(SimRequestId request, bool verifiedTransportEnd = false)
    {
        if (request.simEpoch_ != simRuntimeEpoch_ || request.simOwner_ != simRuntimeOwner_) { return; }
        const auto found = simRuntimeOperationStore_.find(request.simValue_);
        if (found != simRuntimeOperationStore_.end() && found->second.simTerminal_ != SimTerminalState::Open &&
            (verifiedTransportEnd || found->second.simDeviceEffect_ != SimEffectKnowledge::Unknown ||
             simLateEffects_.find(request.simValue_) != simLateEffects_.end())) {
            simStepConsumed_.erase(request.simValue_);
            simCompletionClaimed_.erase(request.simValue_);
            simLateEffects_.erase(request.simValue_);
            simRuntimeOperationStore_.erase(found);
        }
    }
private:
    bool AdvanceStepAtTerminal(SimStepRef expected, uint32_t nextStep, uint32_t attempt,
        std::optional<SimSessionRef> sentSession, SimTerminalState terminal);
    bool RegisterDeviceStep(SimStepRef expected, std::optional<SimSessionRef> sentSession)
    {
        const auto found = simRuntimeOperationStore_.find(expected.simRequest_.simValue_);
        if (expected.simRequest_.simEpoch_ != simRuntimeEpoch_ || expected.simRequest_.simOwner_ != simRuntimeOwner_ || found == simRuntimeOperationStore_.end() ||
            !(found->second.simContext_.simStep_ == expected) || found->second.simTerminal_ != SimTerminalState::Open ||
            found->second.simContext_.simDeviceStepRegistered_) {
            return false;
        }
        found->second.simContext_.simSentSession_ = std::move(sentSession);
        found->second.simContext_.simDeviceStepRegistered_ = true;
        return true;
    }
    // 由所属 Owner 的短提交域保护；未来实现使用 FFRT，不持锁跨 I/O。
    SimRuntimeEpoch simRuntimeEpoch_;
    SimRequestOwner simRuntimeOwner_;
    std::map<uint64_t, SimRuntimeOperation> simRuntimeOperationStore_;
    std::map<uint64_t, bool> simStepConsumed_;
    std::map<uint64_t, bool> simCompletionClaimed_;
    std::map<uint64_t, SimEffectKnowledge> simLateEffects_;
    uint64_t simNextRuntimeOperationId_ {1}; // Begin/Read/Accept均核验epoch+owner；无跨重启恢复。
    // Parent等待不占Owner短提交域；同一冲突集合须在唯一准入处一次登记，不能跨Owner持资格嵌套等。
};

inline SimRequestId SimRuntimeOperationStore::Begin(SimResolvedTarget origin, SimCompletionPlan completion,
    std::optional<SimStepRef> parent)
{
    const SimRequestId request {simNextRuntimeOperationId_++, simRuntimeEpoch_, simRuntimeOwner_};
    simRuntimeOperationStore_[request.simValue_] = {{SimStepRef {request, 0, 0}, parent, std::move(origin), std::nullopt,
        std::move(completion)}, SimEffectKnowledge::NotSent, SimWaitState::Waiting, SimTerminalState::Open};
    return request;
}

inline bool SimRuntimeOperationStore::AdvanceStep(SimStepRef expected, uint32_t nextStep, uint32_t attempt,
    std::optional<SimSessionRef> sentSession)
{
    return AdvanceStepAtTerminal(expected, nextStep, attempt, std::move(sentSession), SimTerminalState::Open);
}

inline bool SimRuntimeOperationStore::AdvanceStepAtTerminal(SimStepRef expected, uint32_t nextStep, uint32_t attempt,
    std::optional<SimSessionRef> sentSession, SimTerminalState terminal)
{
    if (expected.simRequest_.simEpoch_ != simRuntimeEpoch_ || expected.simRequest_.simOwner_ != simRuntimeOwner_ || nextStep <= expected.simStep_) {
        return false;
    }
    const auto found = simRuntimeOperationStore_.find(expected.simRequest_.simValue_);
    if (found == simRuntimeOperationStore_.end() || !(found->second.simContext_.simStep_ == expected) ||
        found->second.simTerminal_ != terminal) {
        return false;
    }
    found->second.simContext_.simStep_ = SimStepRef {expected.simRequest_, nextStep, attempt};
    found->second.simContext_.simDeviceStepRegistered_ = sentSession.has_value();
    found->second.simContext_.simSentSession_ = std::move(sentSession);
    found->second.simDeviceEffect_ = SimEffectKnowledge::NotSent;
    simStepConsumed_[expected.simRequest_.simValue_] = false;
    return true;
}

inline std::optional<SimRuntimeOperation> SimRuntimeOperationStore::Read(SimRequestId request) const
{
    if (request.simEpoch_ != simRuntimeEpoch_ || request.simOwner_ != simRuntimeOwner_) { return std::nullopt; }
    const auto found = simRuntimeOperationStore_.find(request.simValue_);
    return found == simRuntimeOperationStore_.end() ? std::nullopt : std::make_optional(found->second);
}

} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_FOUNDATION_ORCHESTRATION_RUNTIME_OPERATION_STORE_H
