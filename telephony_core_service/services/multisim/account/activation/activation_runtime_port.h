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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§9.3 SIM-024、§11.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACTIVATION_RUNTIME_PORT_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACTIVATION_RUNTIME_PORT_H

#include "infrastructure/request/request_ref.h"

namespace OHOS::Telephony::MultiSim {
/** @brief Device request retaining the original step and source session. */
struct SimActivationDeviceRequest {
    SimStepRef simStep_;
    SimSessionRef simSession_;
    bool simEnable_;
};
/** @brief Device result retaining call return, sent session, and effect knowledge. */
struct SimActivationDeviceResult {
    SimStepRef simStep_;
    SimSessionRef simSentSession_;
    SimEffectKnowledge simEffect_;
    int32_t simLegacyResult_;
};
/** @brief Sink used by runtime execution to return activation results to Account. */
class SimActivationResultSink {
public:
    /** @brief Destroys the borrowed result sink. */
    virtual ~SimActivationResultSink() = default;
    /** @brief Accepts correlated activation device @p result. @param[in] result Original step/effect. */
    virtual void AcceptDeviceResult(const SimActivationDeviceResult &result) = 0;
};
// T使用，R实现。保留原activeSimMutex_跨等待串行及PrimaryDone同锁关系；
// ctx_在cv.wait期间释放，不能将串行错误归因为全程持有ctx_或按槽拆分。
/**
 * @brief Narrow Card/Device port for ordinary activation.
 *
 * Implementations retain the legacy serialization and wait behavior without
 * letting Account assume that call return proves physical device completion.
 */
class SimActivationRuntimePort {
public:
    /** @brief Destroys the borrowed runtime port. */
    virtual ~SimActivationRuntimePort() = default;
    /** @brief Submits ordinary @p request for its source session. @param[in] request Step/session/value. */
    virtual void SetOrdinarySimActive(const SimActivationDeviceRequest &request) = 0;
};
// T激活用例所需的既有厂商执行节点，T专属Adapter实现；T在原节点自行接纳进度清零。
// void只保持原Hook契约，不等于设备确认；不修改厂商ABI。
/** @brief Vendor-hook boundary invoked only at Account-selected legacy nodes. */
class SimActivationHookPort {
public:
    /** @brief Destroys the borrowed hook port. */
    virtual ~SimActivationHookPort() = default;
    /** @brief Applies @p slot/@p enable hook; void is not device evidence. @param[in] slot Target. @param[in] enable State. */
    virtual void ApplyLegacySubStateHook(SimSlotId slot, bool enable) = 0;
    /** @brief Applies final @p slot/@p enable hook; void is not acceptance. @param[in] slot Target. @param[in] enable State. */
    virtual void ApplyLegacyActiveCompleteHook(SimSlotId slot, bool enable) = 0;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACTIVATION_RUNTIME_PORT_H
