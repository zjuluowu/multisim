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
/**
 * @brief Identifies a subscription account using the legacy sparse SIM identifier.
 *
 * @note This value object does not guarantee identity stability across account deletion or device reprovisioning.
 */
struct SimSubscriptionId {
    int32_t simLegacySimId_; // 包装旧 simId；不分配新身份，不承诺跨删除/重装稳定。
    /** @return True when the legacy SIM IDs sort in ascending order. */
    bool operator<(const SimSubscriptionId &other) const { return simLegacySimId_ < other.simLegacySimId_; }
    /** @return True when both values name the same legacy sparse SIM ID. */
    bool operator==(const SimSubscriptionId &other) const { return simLegacySimId_ == other.simLegacySimId_; }
};
/**
 * @brief Identifies a legacy-compatible logical slot without implying account identity.
 */
struct SimSlotId {
    int32_t simLegacySlotId_;
    /** @return True when the legacy slot IDs sort in ascending order. */
    bool operator<(const SimSlotId &other) const { return simLegacySlotId_ < other.simLegacySlotId_; }
    /** @return True when both values name the same legacy slot. */
    bool operator==(const SimSlotId &other) const { return simLegacySlotId_ == other.simLegacySlotId_; }
};
/**
 * @brief Names a shared physical radio domain supplied by the host.
 */
struct SimRadioDomainId {
    std::string simKey_; // 真实资源域经 H 提供；不能直接由槽数推导独立性。
    /** @return True when this host-defined domain key sorts before the other key. */
    bool operator<(const SimRadioDomainId &other) const { return simKey_ < other.simKey_; }
};
/** @brief Resolves an operation by a slot while allowing the slot to be empty. */
struct SimSlotTarget { SimSlotId simSlot_; }; // 空槽也合法。
/**
 * @brief Identifies a card application that is currently reachable through a slot.
 *
 * @note The application key is supplied by the card-observation owner; callers must not synthesize Port 0.
 */
struct SimCardApplicationTarget {
    SimSlotId simSlot_;
    std::string simApplicationKey_; // 已知卡应用路由；不凭空填默认 Port=0。
};
/** @brief Resolves an operation to an account, including an account no longer bound to a slot. */
struct SimSubscriptionTarget { SimSubscriptionId simSubscription_; }; // 允许离线账户资料。
/**
 * @brief Closed set of target forms used to retain the original owner and routing intent.
 */
using SimResolvedTarget = std::variant<SimSlotTarget, SimCardApplicationTarget, SimSubscriptionTarget>;
/**
 * @brief Tokens that isolate request and session identities across module instances.
 *
 * @note The host supplies a fresh epoch for each module instance; counters are not reset as a substitute for an epoch.
 */
using SimRuntimeEpoch = std::array<uint64_t, 2>; // H 每次实例创建提供新令牌，非从零重置计数。

/**
 * @brief Identifies an ordered position within one authenticated Store lineage.
 *
 * Positions are issued by the Store route rather than inferred from row order or a module counter.
 */
struct SimStorePosition {
    uint64_t simLineage_;
    uint64_t simPosition_;
    /** @return True when both lineage and position are non-zero. */
    bool Valid() const { return simLineage_ != 0 && simPosition_ != 0; }
    /**
     * @brief Tests whether this position is at or after another position in the same lineage.
     * @param[in] other Position that may be covered.
     * @return True for valid positions in one lineage when this position is not earlier than @p other.
     */
    bool Covers(const SimStorePosition &other) const
    { return Valid() && other.Valid() && simLineage_ == other.simLineage_ && simPosition_ >= other.simPosition_; }
    /** @return True when lineage and position match exactly. */
    bool operator==(const SimStorePosition &other) const
    { return simLineage_ == other.simLineage_ && simPosition_ == other.simPosition_; }
};

/**
 * @brief Identifies one generation of access to a specific card application.
 *
 * The card Session owner issues the generation and invalidates stale references. Other domains only transport the
 * value; they do not own the running session.
 */
struct SimSessionRef {
    SimRuntimeEpoch simEpoch_;
    SimCardApplicationTarget simApplication_;
    uint64_t simSessionGeneration_;
    /** @return True for the same epoch, application route, and card-session generation. */
    bool operator==(const SimSessionRef &other) const
    {
        return simEpoch_ == other.simEpoch_ && simApplication_.simSlot_ == other.simApplication_.simSlot_ &&
            simApplication_.simApplicationKey_ == other.simApplication_.simApplicationKey_ &&
            simSessionGeneration_ == other.simSessionGeneration_;
    }
};
/**
 * @brief Captures the account, slot, and revision of one Account-owned binding.
 *
 * @note A binding revision is local to the binding key and is not a global topology revision.
 */
struct SimBindingRef {
    SimSubscriptionId simSubscription_;
    SimSlotId simSlot_;
    uint64_t simBindingRevision_; // T 按绑定键维护；不是全局 TopologyRevision。
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_FOUNDATION_SIM_IDENTITY_H
