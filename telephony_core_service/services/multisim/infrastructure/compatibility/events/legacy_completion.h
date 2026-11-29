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
class LegacyCompletion final : public ShowNumberCompletionPort, public LegacyIntCompletionPort, public PinCompletionPort {
public:
    explicit LegacyCompletion(LegacyOutputPort &output) : output_(&output) {}
    LegacyCompletion(LegacyIntCompletionPort &fallback, LegacyPrimaryHostPort *primary, LegacyOutputPort *number = nullptr,
        LegacyPinHostPort *pin = nullptr, LegacyPrimaryWaitPort *primaryWait = nullptr)
        : output_(number), fallback_(&fallback), primary_(primary), pin_(pin), primaryWait_(primaryWait) {}
    std::optional<SynchronousWaitRef> RetainRoleWaiter();
    bool AwaitPrimaryResult(SynchronousWaitRef waiter, std::optional<uint64_t> budgetMilliseconds);
    std::optional<int32_t> TakeRoleResult(SynchronousWaitRef waiter);
    void CompletePin(CompletionId callback, const PinReply &result) override;
    void PublishPinStateChange(const SessionRef &session) override;
    void NotifyImsiLoaded(const SessionRef &session);
    void PublishSuccessfulPinCredential(
        const SessionRef &session, PinCredentialKind kind, const std::u16string &credential) override;
    void CompleteShowNumber(const ShowNumberCompletion &completion) override;
    void CompleteLegacyInt(const CompletionPlan &plan, int32_t legacyResult) override;
    void NotifyRetriedPrimarySuccess() override;
private:
    struct RoleWaiter {
        CompletionCell cell;
        bool ready {false};
        bool awaitingPrimary {false};
    };
    LegacyOutputPort *output_ {nullptr};
    LegacyIntCompletionPort *fallback_ {nullptr};
    LegacyPrimaryHostPort *primary_ {nullptr};
    LegacyPinHostPort *pin_ {nullptr};
    LegacyPrimaryWaitPort *primaryWait_ {nullptr};
    std::mutex waitersLock_;
    std::map<uint64_t, RoleWaiter> roleWaiters_;
    uint64_t nextWaiter_ {1};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_OUTPUT_LEGACY_COMPLETION_H
