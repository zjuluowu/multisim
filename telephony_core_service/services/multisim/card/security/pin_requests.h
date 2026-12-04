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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§6.2 SIM-005～019/046～054、§7.2、§17.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_RUNTIME_STATE_PIN_REQUESTS_H
#define OHOS_TELEPHONY_MULTISIM_RUNTIME_STATE_PIN_REQUESTS_H

#include <string>
#include "infrastructure/request/request_context.h"

namespace OHOS::Telephony::MultiSim {
struct SimVerifyPinRequest { SimRequestContext simContext_; SimCardApplicationTarget simTarget_; std::string simPin_; };
enum class SimPinReplyStatus { Unlocked, Incorrect, Failed, TimedOut, Unavailable, NoCard };
enum class SimPinCredentialKind { PinEnable, PinAlter };
struct SimPinReply {
    SimPinReplyStatus simStatus_;
    int32_t simRemaining_;
    bool operator==(const SimPinReply &other) const { return simStatus_ == other.simStatus_ && simRemaining_ == other.simRemaining_; }
};
class SimPinCompletionPort {
public:
    virtual ~SimPinCompletionPort() = default;
    virtual void CompletePin(SimCompletionId callback, const SimPinReply &result) = 0;
    virtual void PublishPinStateChange(const SimSessionRef &session) = 0;
    virtual void PublishSuccessfulPinCredential(
        const SimSessionRef &session, SimPinCredentialKind kind, const std::u16string &credential) = 0;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_RUNTIME_STATE_PIN_REQUESTS_H
