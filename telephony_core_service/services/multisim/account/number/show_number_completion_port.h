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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §5.3、§9.1～9.3、§16.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_SHOW_NUMBER_COMPLETION_PORT_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_SHOW_NUMBER_COMPLETION_PORT_H

#include <optional>
#include "account/topology_requests.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Legacy number completion plus independent Card and Account facts.
 *
 * The optional Account acceptance is absent when the Card write did not qualify
 * for store/cache processing.
 */
struct SimShowNumberCompletion {
    SimCompletionPlan simPlan_;
    int32_t simLegacyResult_;
    SimEffectKnowledge simCardEffect_;
    std::optional<SimNumberAcceptance> simAccount_;
};
/**
 * @brief Output port from the show-number use case to compatibility delivery.
 *
 * The completion preserves original routing and legacy result interpretation;
 * the port performs no Account acceptance itself.
 */
class SimShowNumberCompletionPort {
public:
    /** @brief Destroys the borrowed completion port. */
    virtual ~SimShowNumberCompletionPort() = default;
    /** @brief Delivers original show-number @p completion once. */
    virtual void CompleteShowNumber(const SimShowNumberCompletion &completion) = 0;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_SHOW_NUMBER_COMPLETION_PORT_H
