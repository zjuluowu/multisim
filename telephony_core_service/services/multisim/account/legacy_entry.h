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

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_LEGACY_ENTRY_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_LEGACY_ENTRY_H

#include "account/topology_requests.h"

namespace OHOS::Telephony::MultiSim {
class SimSetShowNumberUseCase;
class SimShowNumberQuery;
class SimActivateUseCase;
/**
 * @brief Delegates the legacy ordinary-activation entry to the Account use case.
 *
 * Compatibility sees only this seam, while the concrete use-case lifetime is
 * owned by Assembly. The function creates no additional runtime object or state.
 *
 * @param[in,out] entry Borrowed activation use-case owner.
 * @param[in] command Original ordinary activation command.
 * @return The original activation request identity issued by the use case.
 */
SimRequestId StartLegacyOrdinaryActivation(SimActivateUseCase &entry, const SimActivateCommand &command);
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_LEGACY_ENTRY_H
