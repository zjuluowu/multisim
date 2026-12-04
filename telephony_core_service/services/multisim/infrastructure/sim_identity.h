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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §3、§6.1、§10.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_FOUNDATION_SIM_IDENTITY_H
#define OHOS_TELEPHONY_MULTISIM_FOUNDATION_SIM_IDENTITY_H

#include <array>
#include <cstdint>
#include <string>
#include <variant>

namespace OHOS::Telephony::MultiSim {
// 最小纯值叶子；不是公共 Subscription API，也不是所有端口的 common 容器。
struct SimSubscriptionId {
    int32_t simLegacySimId_; // 包装旧 simId；不分配新身份，不承诺跨删除/重装稳定。
    bool operator<(const SimSubscriptionId &other) const { return simLegacySimId_ < other.simLegacySimId_; }
    bool operator==(const SimSubscriptionId &other) const { return simLegacySimId_ == other.simLegacySimId_; }
};
struct SimSlotId {
    int32_t simLegacySlotId_;
    bool operator<(const SimSlotId &other) const { return simLegacySlotId_ < other.simLegacySlotId_; }
    bool operator==(const SimSlotId &other) const { return simLegacySlotId_ == other.simLegacySlotId_; }
};
struct SimRadioDomainId {
    std::string simKey_; // 真实资源域经 H 提供；不能直接由槽数推导独立性。
    bool operator<(const SimRadioDomainId &other) const { return simKey_ < other.simKey_; }
};
struct SimSlotTarget { SimSlotId simSlot_; }; // 空槽也合法。
struct SimCardApplicationTarget {
    SimSlotId simSlot_;
    std::string simApplicationKey_; // 已知卡应用路由；不凭空填默认 Port=0。
};
struct SimSubscriptionTarget { SimSubscriptionId simSubscription_; }; // 允许离线账户资料。
using SimResolvedTarget = std::variant<SimSlotTarget, SimCardApplicationTarget, SimSubscriptionTarget>;
using SimRuntimeEpoch = std::array<uint64_t, 2>; // H 每次实例创建提供新令牌，非从零重置计数。

// Positions are issued by an authenticated Store route, never by a module counter.
struct SimStorePosition {
    uint64_t simLineage_;
    uint64_t simPosition_;
    bool Valid() const { return simLineage_ != 0 && simPosition_ != 0; }
    bool Covers(const SimStorePosition &other) const
    { return Valid() && other.Valid() && simLineage_ == other.simLineage_ && simPosition_ >= other.simPosition_; }
    bool operator==(const SimStorePosition &other) const
    { return simLineage_ == other.simLineage_ && simPosition_ == other.simPosition_; }
};

// R 拥有代次；纯值契约可跨端口传递，Domain 不拥有运行会话。
struct SimSessionRef {
    SimRuntimeEpoch simEpoch_;
    SimCardApplicationTarget simApplication_;
    uint64_t simSessionGeneration_;
    bool operator==(const SimSessionRef &other) const
    {
        return simEpoch_ == other.simEpoch_ && simApplication_.simSlot_ == other.simApplication_.simSlot_ &&
            simApplication_.simApplicationKey_ == other.simApplication_.simApplicationKey_ &&
            simSessionGeneration_ == other.simSessionGeneration_;
    }
};
struct SimBindingRef {
    SimSubscriptionId simSubscription_;
    SimSlotId simSlot_;
    uint64_t simBindingRevision_; // T 按绑定键维护；不是全局 TopologyRevision。
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_FOUNDATION_SIM_IDENTITY_H
