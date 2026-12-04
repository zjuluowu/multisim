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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§8.2、§9.3、§16.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ACTIVATION_ACTIVATION_PROGRESS_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ACTIVATION_ACTIVATION_PROGRESS_H

#include <map>
#include "account/topology_requests.h"

namespace OHOS::Telephony::MultiSim {
struct SimActivationTransition {
    SimStepRef simOwner_;
    SimSlotId simSlot_;
    SimSessionRef simSentSession_;
    std::optional<SimSubscriptionId> simSubscription_;
    bool simLegacyProgress_;
    uint64_t simAdmission_ {0}; // T在原执行接纳点签发，不由R回包补造。
};
// T拥有的跨模块业务进度；false可在第一次Hook前后出现，不代表R资源空闲。
class SimActivationProgress final {
public:
    explicit SimActivationProgress(SimRuntimeEpoch epoch) : simRuntimeEpoch_(epoch) {}
    std::optional<SimActivationTransition> Prepare(const SimActivationTransition &transition);
    bool Begin(const SimActivationTransition &transition);
    bool Accept(const SimStepRef &owner, const SimSessionRef &session, bool inProgress);
    bool ReadLegacy(SimSlotId slot) const;
private:
    SimRuntimeEpoch simRuntimeEpoch_;
    std::map<SimSlotId, SimActivationTransition> simTransitions_;
    std::map<SimSlotId, SimActivationTransition> simPrepared_;
    std::map<SimSlotId, uint64_t> simLastStarted_;
    uint64_t simNextAdmissionToken_ {0};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ACTIVATION_ACTIVATION_PROGRESS_H
