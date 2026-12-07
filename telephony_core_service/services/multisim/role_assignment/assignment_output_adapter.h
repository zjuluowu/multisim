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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §9.3、§14.4、§15。
// Intentionally undefined methods remain declarative; they provide no synthetic success or executable device path.

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ADAPTERS_ASSIGNMENT_OUTPUT_ADAPTER_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ADAPTERS_ASSIGNMENT_OUTPUT_ADAPTER_H

#include "role_assignment/primary/radio_execution_port.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Adapts accepted assignment projections to legacy output events.
 *
 * The adapter is stateless. It forwards compatibility phase, broadcast, and
 * common-event effects selected by the assignment owner; it does not cache state,
 * schedule retries, or reinterpret FINISHED as device success.
 */
class SimAssignmentOutputAdapter final : public SimAssignmentOutputPort {
public:
    /** @brief Forwards a legacy STARTED or FINISHED Primary phase event. */
    void PublishPrimaryPhase(SimPrimaryPhaseNotification phase, bool isUserSet) override;
    /** @brief Publishes the legacy Primary/MainCard-changed event. */
    void PublishMainCardChanged(SimSlotId slot) override;
    /** @brief Publishes the accepted default-Data slot/subscription change. */
    void PublishDefaultDataChanged(SimSlotId slot, SimSubscriptionId subscription) override;
    /** @brief Reports the selected slot to the legacy cellular-data observer. */
    void ReportDefaultDataSelection(SimSlotId slot) override;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ADAPTERS_ASSIGNMENT_OUTPUT_ADAPTER_H
