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
// TARGET ARCHITECTURE SKELETON / PROPOSED: compiled only by the test-only skeleton.
// Production write authority is not transferred.
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§6.3、§8.2、§9.3。
// Intentionally undefined methods remain declarative; they provide no synthetic success or executable device path.

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_PRIMARY_PRIMARY_SWITCH_PLAN_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_PRIMARY_PRIMARY_SWITCH_PLAN_H
#include <optional>
#include <vector>
#include "role_assignment/primary/primary_execution.h"
namespace OHOS::Telephony::MultiSim {
/**
 * @brief Compatibility-ordering actions represented in a Primary switch plan.
 *
 * The values model the original parameter, notification, Radio, recovery, and
 * completion ordering. They are descriptive plan data; execution still belongs
 * to SimAssignmentService and its ports.
 */
enum class SimPrimaryAction {
    ValidateOrdinaryGuards, ValidateDedicatedGuards, BeginProgress, BeginSenseSwitch,
    SaveOldParameters, WritePrimaryParameters, PublishStarted, SendSwitchType,
    ExecuteThreePhase, ExecuteDedicatedRil, PublishMainCard, SaveDefaultData,
    RestoreValidOldParameters, FinishOrdinary, FinishDedicated, ScheduleLegacyRetry,
    ResetRetry, RemoveDedicatedTimeout, ClearDedicatedTarget, RequestThirdCardRoute, ReturnOriginalResult
};
/**
 * @brief Immutable ordering plan selected for one Primary request.
 *
 * The plan preserves target/domain identity, the selected execution mode,
 * parameter timing, and the actions to run before device handoff and after each
 * device outcome. It carries no execution resources or ownership.
 */
struct SimPrimarySwitchPlan {
    /** @brief Target logical slot. */
    SimSlotId simTarget_;
    /** @brief Radio resource domain in which the request is admitted. */
    SimRadioDomainId simDomain_;
    /** @brief Selected Primary execution branch. */
    SimPrimarySwitchMode simMode_;
    /** @brief Position of parameter writes relative to device work. */
    SimParameterWritePosition simParameterWrite_;
    /** @brief Whether successful completion is followed by default-Data selection. */
    bool simFollowWithDefaultData_;
    /** @brief Ordered actions performed before device work. */
    std::vector<SimPrimaryAction> simBeforeDevice_;
    /** @brief Ordered actions selected for a successful device outcome. */
    std::vector<SimPrimaryAction> simOnDeviceSuccess_;
    /** @brief Ordered actions selected for a failed device outcome. */
    std::vector<SimPrimaryAction> simOnDeviceFailure_;
};
/**
 * @brief Selects the compatibility branch and ordered actions for a Primary switch.
 *
 * Vendor mapping takes precedence, followed by a user-set dedicated command,
 * an already-primary parameter-only path, and the ordinary three-phase protocol.
 *
 * @param[in] facts Target, request, support, topology, and mapping facts.
 * @return A concrete plan, or no value if the target lacks a Radio resource
 *         domain. This function performs no I/O and acquires no ownership.
 */
std::optional<SimPrimarySwitchPlan> PlanPrimarySwitch(const SimPrimaryDecisionFacts &facts);
} // namespace OHOS::Telephony::MultiSim
#endif
