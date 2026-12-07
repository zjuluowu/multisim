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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.3、§8.2、§9.3。
// Intentionally undefined methods remain declarative; they provide no synthetic success or executable device path.

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_DOMAIN_ROLE_SELECTION_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_DOMAIN_ROLE_SELECTION_H

#include <optional>
#include "infrastructure/sim_identity.h"
#include "role_assignment/assignment_types.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Captures the requested and effective subscription for one SIM role.
 *
 * An absent value means that no preference or effective assignment has been
 * accepted; it is not an error sentinel. The assignment owner is the sole
 * authority for accepting these values into its projection.
 */
struct SimRoleSelection {
    /** @brief Role whose preference and effective subscription are represented. */
    SimDefaultRole simRole_;
    /** @brief Persisted or requested default subscription, if one has been accepted. */
    std::optional<SimSubscriptionId> simPreference_;
    /** @brief Subscription currently effective for the role, if one is resolvable. */
    std::optional<SimSubscriptionId> simEffective_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_DOMAIN_ROLE_SELECTION_H
