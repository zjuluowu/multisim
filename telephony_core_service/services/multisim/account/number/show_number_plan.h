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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §5.3、§9.3 SIM-023.b。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_PROFILE_SHOW_NUMBER_PLAN_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_PROFILE_SHOW_NUMBER_PLAN_H

#include <array>
#include "infrastructure/sim_identity.h"

namespace OHOS::Telephony::MultiSim {
/** @brief Ordered owner nodes in the legacy show-number update path. */
enum class SimNumberUpdateNode { CardMsisdn, SimAccountStore, CurrentAccountCache, HistoricalAccountCache };
/**
 * @brief Fixed legacy partial order for a show-number update.
 *
 * The plan is not a cross-device/database transaction and does not merge Card
 * and Account number facts into a second authority.
 */
struct SimShowNumberPlan {
    std::array<SimNumberUpdateNode, 4> simOrderedNodes_;
    bool simRollbackCardOnAccountFailure_;
};
/**
 * @brief Returns the approved Card, store, Current-cache, Historical-cache order.
 * @note Phone-number format validation remains owned by the caller/protocol.
 */
SimShowNumberPlan PlanShowNumberUpdate();
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_PROFILE_SHOW_NUMBER_PLAN_H
