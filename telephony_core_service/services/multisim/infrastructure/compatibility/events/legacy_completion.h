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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §5.3、§9.3 SIM-023.b、§16.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_OUTPUT_LEGACY_COMPLETION_H
#define OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_OUTPUT_LEGACY_COMPLETION_H

#include <map>
#include <mutex>
#include "infrastructure/compatibility/api/legacy_boundary_ports.h"
#include "infrastructure/compatibility/events/completion_cell.h"
#include "account/number/show_number_completion_port.h"
#include "card/security/pin_requests.h"

namespace OHOS::Telephony::MultiSim {
// T号码完成端口的实现；只解释旧出口，不通过通知再写业务状态。
class SimLegacyCompletion final : public SimShowNumberCompletionPort, public SimLegacyIntCompletionPort, public SimPinCompletionPort {
public:
    explicit SimLegacyCompletion(SimLegacyOutputPort &output) : simOutputPort_(&output) {}
    SimLegacyCompletion(SimLegacyIntCompletionPort &fallback, SimLegacyPrimaryHostPort *primary, SimLegacyOutputPort *number = nullptr,
        SimLegacyPinHostPort *pin = nullptr, SimLegacyPrimaryWaitPort *primaryWait = nullptr)
        : simOutputPort_(number), simLegacyCompletionFallback_(&fallback), simPrimaryHostPort_(primary), simPinHostPort_(pin), simPrimaryWaitPort_(primaryWait) {}
    std::optional<SimSynchronousWaitRef> RetainRoleWaiter();
    bool AwaitPrimaryResult(SimSynchronousWaitRef waiter, std::optional<uint64_t> budgetMilliseconds);
    std::optional<int32_t> TakeRoleResult(SimSynchronousWaitRef waiter);
    void CompletePin(SimCompletionId callback, const SimPinReply &result) override;
    void PublishPinStateChange(const SimSessionRef &session) override;
    void NotifyImsiLoaded(const SimSessionRef &session);
    void PublishSuccessfulPinCredential(
        const SimSessionRef &session, SimPinCredentialKind kind, const std::u16string &credential) override;
    void CompleteShowNumber(const SimShowNumberCompletion &completion) override;
    void CompleteLegacyInt(const SimCompletionPlan &plan, int32_t legacyResult) override;
    void NotifyRetriedPrimarySuccess() override;
private:
    struct RoleWaiter {
        SimCompletionCell simCell_;
        bool simReady_ {false};
        bool simAwaitingPrimary_ {false};
    };
    SimLegacyOutputPort *simOutputPort_ {nullptr};
    SimLegacyIntCompletionPort *simLegacyCompletionFallback_ {nullptr};
    SimLegacyPrimaryHostPort *simPrimaryHostPort_ {nullptr};
    SimLegacyPinHostPort *simPinHostPort_ {nullptr};
    SimLegacyPrimaryWaitPort *simPrimaryWaitPort_ {nullptr};
    std::mutex simCompletionWaitersMutex_;
    std::map<uint64_t, RoleWaiter> simRoleWaiters_;
    uint64_t simNextCompletionWaiterToken_ {1};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_OUTPUT_LEGACY_COMPLETION_H
