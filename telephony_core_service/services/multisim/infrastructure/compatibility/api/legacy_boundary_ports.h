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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §5.4、§9.3、§14.4、§16.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_API_LEGACY_BOUNDARY_PORTS_H
#define OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_API_LEGACY_BOUNDARY_PORTS_H

#include "account/number/number_query_host_port.h"
#include "card/security/pin_requests.h"
#include <functional>

namespace OHOS::Telephony::MultiSim {
struct SimLegacyCallerRef { uint64_t simToken_; }; // Core 保存真实调用者上下文，不在异步线程重新取服务身份。
struct SimLegacyCallbackRef { uint64_t simToken_; };
struct SimEntryCheck { bool simAccepted_; int32_t simLegacyResult_; };
enum class SimLegacySynchronousCall { PrimarySwitch, SimActivation };
// C 所需的Core宿主接缝；Core提供具体实现。不是公开InnerKit API。
class SimLegacyIngressPort {
public:
    virtual ~SimLegacyIngressPort() = default;
    virtual SimEntryCheck CheckSetShowNumberEntry(SimLegacyCallerRef caller, SimSlotId slot, SimLegacyCallbackRef callback) = 0;
    virtual void QueueSetShowNumberTask(const SimSetShowNumberCommand &command) = 0;
};
enum class SimLegacyPrimaryError {
    Unavailable, NonSystemCaller, PermissionDenied, InvalidSlot, NoCard, Failed,
    InactiveCard, DatabaseWriteFailed, BroadcastFailed, InvalidArgument, HistoricalMissing
};
class SimLegacyPrimaryHostPort {
public:
    virtual ~SimLegacyPrimaryHostPort() = default;
    virtual bool IsSystemCaller(SimLegacyCallerRef caller) = 0;
    virtual bool CanSetTelephonyState(SimLegacyCallerRef caller) = 0;
    virtual bool CanGetTelephonyState(SimLegacyCallerRef) { return false; }
    virtual bool SupportsPrimarySlot(SimSlotId slot) = 0;
    virtual int32_t PrimaryError(SimLegacyPrimaryError error) const = 0;
    virtual void NotifyOriginalAccountChanged() = 0;
};
// The host waits for the original Completion cell. It owns no result or request state.
// With a budget, false means the platform clock reached the deadline.
class SimLegacyPrimaryWaitPort {
public:
    virtual ~SimLegacyPrimaryWaitPort() = default;
    virtual bool AwaitPrimaryResult(SimSynchronousWaitRef waiter, std::optional<uint64_t> budgetMilliseconds,
        const std::function<bool()> &ready) = 0;
    virtual void NotifyPrimaryResult(SimSynchronousWaitRef waiter) = 0;
};
class SimCallbackHostPort {
public:
    virtual ~SimCallbackHostPort() = default;
    virtual SimCompletionId RetainCallback(SimLegacyCallbackRef callback) = 0;
    virtual void TransferOriginalIntResult(SimCompletionId completion, int32_t legacyResult) = 0;
    virtual SimSynchronousWaitRef RetainSynchronousWaiter(SimLegacySynchronousCall call) = 0;
    virtual int32_t AwaitOriginalIntResult(SimSynchronousWaitRef waiter) = 0;
    virtual void DeliverOriginalInt(const SimCompletionRoute &route, int32_t legacyResult) = 0;
    // Retain在发起前；可在Await前完成。宿主用原FFRT设施保存各方法原预算/线程，不能阻塞Owner接纳域。
    // 同一受控域内以CompletionCell一次终结，超时/调用者死亡后的结果只核对，不重复交付。
};
// C拥有原完成与通知格式，C输出Adapter适配现有Monitor/平台；没有可写账户或角色缓存。
class SimLegacyOutputPort {
public:
    virtual ~SimLegacyOutputPort() = default;
    virtual void NotifyOriginalAccountChanged() = 0;
    virtual void NotifyOriginalImsiLoaded(const SimSessionRef &) {}
    virtual void TransferOriginalShowNumberResult(SimCompletionId completion, int32_t legacyResult) = 0;
    virtual void DeliverOriginalInt(const SimCompletionRoute &route, int32_t legacyResult) = 0;
};
enum class SimLegacyPinError { Unavailable, RilFailure, WaitExpired, NoCard };
class SimLegacyPinHostPort {
public:
    virtual ~SimLegacyPinHostPort() = default;
    virtual std::optional<SimCompletionId> RetainPinCallback(SimLegacyCallbackRef callback) = 0;
    virtual void ReleasePinCallback(SimCompletionId callback) = 0;
    virtual bool PostPinTask(std::function<void()> task) = 0;
    virtual int32_t PinError(SimLegacyPinError error) const = 0;
    virtual void TransferOriginalPinResult(SimCompletionId callback, int32_t status,
        std::optional<int32_t> unlockResult, int32_t remaining) = 0;
    virtual void CacheSuccessfulPinCredential(
        const SimSessionRef &session, SimPinCredentialKind kind, const std::u16string &credential) = 0;
    virtual void NotifyPinStateChanged(const SimSessionRef &session) = 0;
};
class SimLegacyNumberHostPort : public SimNumberQueryHostPort, public SimLegacyOutputPort {
public:
    virtual std::optional<SimCompletionId> RetainNumberCallback(SimLegacyCallbackRef callback) = 0;
    virtual void ReleaseNumberCallback(SimCompletionId completion) = 0;
    // Accepted tasks execute once asynchronously on the installed Host queue.
    virtual bool PostNumberTask(std::function<void()> task) = 0;
    virtual void TransferOriginalNumberRead(SimCompletionId completion, const SimShowNumberRead &result) = 0;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_API_LEGACY_BOUNDARY_PORTS_H
