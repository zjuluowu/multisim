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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §3.3、§17.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_FOUNDATION_SLOT_CATALOG_H
#define OHOS_TELEPHONY_MULTISIM_FOUNDATION_SLOT_CATALOG_H

#include <optional>
#include <vector>
#include "infrastructure/sim_identity.h"

namespace OHOS::Telephony::MultiSim {
enum class SimEndpointKind { Physical, EuiccCapable, Virtual, RestrictedPhysical, Distributed, Unknown };
enum class SimVisibilityClass { Ordinary, CallerCapabilityRequired, Internal, Unknown };
struct SimSlotDescriptor {
    SimSlotId simSlot_;
    SimEndpointKind simKind_;
    std::optional<int32_t> simRilInstance_;
    std::optional<SimRadioDomainId> simRadioDomain_;
    SimVisibilityClass simVisibility_;
    bool simMayJoinAtRuntime_;
};
struct SimLegacyCapacityMeasures {
    std::optional<uint32_t> simConfigured_;
    std::optional<uint32_t> simRoutable_;
    std::optional<uint32_t> simAssembled_;
    std::optional<uint32_t> simExternallyVisible_;
    std::optional<uint32_t> simRadioStackSlots_;
};
// H 构建后以 const 引用注入 T/A/R/C；不维护在位/绑定，不是新 Manager。
// 来源：multi_sim_controller.h / sim_utils / capability_mgr / EXT 槽与容量规则。
// 各调用点旧容量不一致的产品组合需单列裁决，不能静默统一。
class SimSlotCatalog final {
public:
    SimSlotCatalog(std::vector<SimSlotDescriptor> slots, SimLegacyCapacityMeasures capacities);
    const SimSlotDescriptor *Find(SimSlotId slot) const;
    const std::vector<SimSlotDescriptor> &Slots() const { return simSlots_; }
    const SimLegacyCapacityMeasures &Capacities() const { return simCapacities_; }
private:
    const std::vector<SimSlotDescriptor> simSlots_;
    const SimLegacyCapacityMeasures simCapacities_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_FOUNDATION_SLOT_CATALOG_H
