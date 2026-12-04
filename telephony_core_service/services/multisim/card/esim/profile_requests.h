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

#ifndef OHOS_TELEPHONY_MULTISIM_RUNTIME_EUICC_PROFILE_REQUESTS_H
#define OHOS_TELEPHONY_MULTISIM_RUNTIME_EUICC_PROFILE_REQUESTS_H

#include <string>
#include "infrastructure/request/request_context.h"

namespace OHOS::Telephony::MultiSim {
struct SimVerifiedPortRoute {
    std::string simPhysicalEuiccDomain_;
    int32_t simPortIndex_;
    uint64_t simRouteRevision_;
}; // 仅有经设备/产品证实的映射时提供；不由旧port参数或标签反推。
struct SimSwitchProfileRequest {
    SimRequestContext simContext_;
    SimCardApplicationTarget simTarget_;
    std::string simIccid_;
    int32_t simLegacyPortIndex_; // 原实参原样透传；是否编码Port沿原产品MEP分支。
    bool simForceDisableProfile_; // 保留原契约；现生产保存该值，不据此声称已参与APDU编码。
    std::optional<SimVerifiedPortRoute> simVerifiedRoute_; // 未知不填0，也不覆盖legacyPortIndex。
    uint64_t simExpectedTransitionDeadline_; // 发起者的真实单调预算；不统一秒数或推断设备已结束。
};
struct SimEuiccPrimitiveResult { int32_t simOuterLegacyResult_; std::optional<int32_t> simCardEnumResult_; };
// 非法槽/File未调用时cardEnumResult为空，C保留旧out参数；有效File失败仍有enum。
struct SimLocalProfileExecutionResult {
    SimEuiccPrimitiveResult simLegacy_;
    bool simReachedLegacyPreferenceNode_; // 有效槽File调用返回；卡enum失败仍到该节点。
    SimEffectKnowledge simEffect_;
    bool simChannelUseEnded_; // 只是内部观察，完整资源恢复仍由R按命令证据负责。
};
struct SimLocalProfileTransitionRef { SimStepRef simStep_; SimSessionRef simOriginalSession_; };
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_RUNTIME_EUICC_PROFILE_REQUESTS_H
