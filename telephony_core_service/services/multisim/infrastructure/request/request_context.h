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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§6.3、§8.2、§9.3。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_FOUNDATION_ORCHESTRATION_REQUEST_CONTEXT_H
#define OHOS_TELEPHONY_MULTISIM_FOUNDATION_ORCHESTRATION_REQUEST_CONTEXT_H

#include <optional>
#include <variant>
#include "infrastructure/request/request_ref.h"

namespace OHOS::Telephony::MultiSim {
struct SimCompletionId { uint64_t simValue_; }; // 旧callback索引；不改变IPC。
struct SimSynchronousWaitRef {
    enum class Origin { Host, ModuleRole };
    uint64_t simValue_;
    Origin simOrigin_ {Origin::Host};
};
struct SimInternalReplyRef { uint64_t simValue_; };
struct SimCallbackCompletionRoute { SimCompletionId simCallback_; };
struct SimSynchronousCompletionRoute { SimSynchronousWaitRef simWaiter_; };
struct SimInternalCompletionRoute { SimInternalReplyRef simReceiver_; };
using SimCompletionRoute = std::variant<SimCallbackCompletionRoute, SimSynchronousCompletionRoute, SimInternalCompletionRoute>;
enum class SimWaitState { Waiting, Delivered, TimedOut, CancelledWait, CallerDied };
enum class SimTerminalState { Open, Succeeded, Failed, NeedsReconciliation };
struct SimCompletionPlan {
    SimCompletionRoute simRoute_;
    bool simAccountNotificationOnWholeSuccess_;
};
struct SimRequestContext {
    SimStepRef simStep_;
    std::optional<SimStepRef> simParent_; // 跨Owner子请求；原调用可早返回，不等于子请求或设备完成。
    SimResolvedTarget simOriginTarget_;
    std::optional<SimSessionRef> simSentSession_;
    SimCompletionPlan simCompletion_;
    bool simDeviceStepRegistered_ {false};
    // R/I保存原serial/InnerEvent关联；不得在回包时读取当前会话补造。
};
struct SimRuntimeOperation {
    SimRequestContext simContext_;
    SimEffectKnowledge simDeviceEffect_;
    SimWaitState simWait_;
    SimTerminalState simTerminal_;
};
// 具名int结果出口：A切换与T激活消费，C适配旧同步/异步/内部出口。
// 不含等待、通知重试或通用Execute；等待只在原宿主入口适配层。
class SimLegacyIntCompletionPort {
public:
    virtual ~SimLegacyIntCompletionPort() = default;
    virtual void CompleteLegacyInt(const SimCompletionPlan &plan, int32_t legacyResult) = 0;
    virtual void NotifyRetriedPrimarySuccess() {}
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_FOUNDATION_ORCHESTRATION_REQUEST_CONTEXT_H
