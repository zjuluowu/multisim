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

#ifndef OHOS_TELEPHONY_MULTISIM_RUNTIME_API_LOCAL_CARD_REQUESTS_H
#define OHOS_TELEPHONY_MULTISIM_RUNTIME_API_LOCAL_CARD_REQUESTS_H

#include "card/security/pin_requests.h"
#include "card/records/ef_requests.h"
#include "card/esim/profile_requests.h"
#include "role_assignment/profile_preference_port.h"

namespace OHOS::Telephony::MultiSim {
// C 的短应用请求所需，R SimCardRuntime 实现；不强制 PIN/APDU 创建账户或多步操作聚合。
class SimLocalCardPort {
public:
    virtual ~SimLocalCardPort() = default;
    virtual void VerifyPin(const SimVerifyPinRequest &request) = 0;
    virtual void ReadElementaryFile(const SimReadEfRequest &request) = 0;
    // R先保持原Manager的slot/File校验；非法槽不登记，未知路由不新增旧错误。
    virtual std::optional<SimLocalProfileTransitionRef> RegisterExpectedProfileTransition(
        const SimSwitchProfileRequest &request) = 0;
    virtual SimLocalProfileExecutionResult SwitchLocalProfile(const SimSwitchProfileRequest &request) = 0;
    virtual void EndLocalProfileWait(const SimLocalProfileTransitionRef &transition, SimEffectKnowledge effect) = 0;
};
class SimLocalCardRequests final {
public:
    SimLocalCardRequests(SimLocalCardPort &runtime, SimProfilePreferencePort &preferences);
    void VerifyPin(const SimVerifyPinRequest &request);
    void ReadElementaryFile(const SimReadEfRequest &request);
    SimEuiccPrimitiveResult SwitchLocalProfile(const SimSwitchProfileRequest &request);
private:
    SimLocalCardPort &simRuntimePort_;
    SimProfilePreferencePort &simPreferences_;
    // 仅短请求关联/完成门控；不持久 PIN、认证数据或完整BPP。
};
// LocalCardRequests拥有本地短请求的期望登记/等待结束，R负责签发新Session与未知效果保留。
// G3b桥未闭合的用例保持旧构建；不因缺期望证据新增旧错误或以任意READY作接续。
// SwitchLocalProfile 外层成功 != 卡成功；偏好在原节点交A，绑定观察交T而非从返回码推断。
// 下载/OSU仍走既有 EsimServiceClient/66250；不在此复制远端任务状态机。
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_RUNTIME_API_LOCAL_CARD_REQUESTS_H
