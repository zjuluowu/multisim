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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §3.3、§4.2、§10.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DOMAIN_BINDING_INDEX_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DOMAIN_BINDING_INDEX_H

#include <map>
#include <optional>
#include <vector>
#include "infrastructure/assembly/slot_catalog.h"

namespace OHOS::Telephony::MultiSim {
struct SimSlotRuntimeEntry {
    SimSlotId simSlot_;
    bool simInstanceAssembled_ {false};
    uint64_t simBindingRevision_ {0}; // 空位置也保存；移除后不得归零，防同卡再插ABA。
    std::optional<SimBindingRef> simAcceptedBinding_;
    std::optional<SimSessionRef> simSource_ {};
};
// T 维护已接受绑定/空位置版本；R 维护原始设备会话。目录不证明对象已装配。
// 一位置一当前绑定沿旧契约；Port映到不同逻辑槽不自动要求新schema。
class SimBindingIndex final {
public:
    explicit SimBindingIndex(const SimSlotCatalog &catalog);
    std::optional<SimBindingRef> Find(SimSlotId slot) const;
    std::optional<uint64_t> ReadPositionRevision(SimSlotId slot) const;
    std::optional<SimSessionRef> Source(SimSlotId slot) const;
    bool StillMatches(const SimBindingRef &expected) const;
    bool AcceptAssemblyState(SimSlotId slot, bool assembled);
    std::optional<SimBindingRef> PrepareBinding(SimSlotId slot, SimSubscriptionId subscription, uint64_t expectedRevision) const;
    void PublishBinding(const SimBindingRef &binding, std::optional<SimSessionRef> source) noexcept;
    void InvalidateSource(const SimSessionRef &session);
    bool CanObserve(const SimCardApplicationTarget &application) const;
    bool AcceptBinding(SimSlotId slot, SimSubscriptionId subscription, uint64_t expectedRevision);
    bool RemoveBinding(const SimBindingRef &expected);
    std::vector<SimSlotRuntimeEntry> ReadRuntimeSlots() const;
private:
    const SimSlotCatalog &simSlotCatalog_;
    std::map<SimSlotId, SimSlotRuntimeEntry> simSlots_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DOMAIN_BINDING_INDEX_H
