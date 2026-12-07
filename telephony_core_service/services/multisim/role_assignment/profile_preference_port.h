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

#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_PROFILE_PREFERENCE_PORT_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_PROFILE_PREFERENCE_PORT_H

#include "infrastructure/request/request_ref.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Receives the result of a local profile preference operation.
 *
 * The assignment owner implements this narrow port at the original successful
 * File-call return point. This notification is not a role-provider write and
 * does not create card-application or device resource ownership.
 */
class SimProfilePreferencePort {
public:
    virtual ~SimProfilePreferencePort() = default;
    /**
     * @brief Records that a local profile selected a slot as the user preference.
     *
     * @param[in] source Original step reference from the profile operation.
     * @param[in] slot Slot selected by the completed local profile operation.
     */
    virtual void AcceptLocalProfilePreference(const SimStepRef &source, SimSlotId slot) = 0;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_API_PROFILE_PREFERENCE_PORT_H
