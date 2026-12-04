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

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_PRIMARY_PRIMARY_SWITCH_PLAN_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_PRIMARY_PRIMARY_SWITCH_PLAN_H
#include <optional>
#include <vector>
#include "role_assignment/primary/primary_execution.h"
namespace OHOS::Telephony::MultiSim {
enum class SimPrimaryAction {
    ValidateOrdinaryGuards, ValidateDedicatedGuards, BeginProgress, BeginSenseSwitch,
    SaveOldParameters, WritePrimaryParameters, PublishStarted, SendSwitchType,
    ExecuteThreePhase, ExecuteDedicatedRil, PublishMainCard, SaveDefaultData,
    RestoreValidOldParameters, FinishOrdinary, FinishDedicated, ScheduleLegacyRetry,
    ResetRetry, RemoveDedicatedTimeout, ClearDedicatedTarget, RequestThirdCardRoute, ReturnOriginalResult
};
struct SimPrimarySwitchPlan {
    SimSlotId simTarget_;
    SimRadioDomainId simDomain_;
    SimPrimarySwitchMode simMode_;
    SimParameterWritePosition simParameterWrite_;
    bool simFollowWithDefaultData_;
    std::vector<SimPrimaryAction> simBeforeDevice_;
    std::vector<SimPrimaryAction> simOnDeviceSuccess_;
    std::vector<SimPrimaryAction> simOnDeviceFailure_;
};
// 兼容参数/设备/完成偏序属于Application，非Domain纯角色规则。
std::optional<SimPrimarySwitchPlan> PlanPrimarySwitch(const SimPrimaryDecisionFacts &facts);
} // namespace OHOS::Telephony::MultiSim
#endif
