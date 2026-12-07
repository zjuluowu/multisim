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
/** @file Defines Account's ordered Card-observation and discovery-admission ledger. */

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DISCOVERY_DISCOVERY_OBSERVATION_LEDGER_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DISCOVERY_DISCOVERY_OBSERVATION_LEDGER_H

#include <map>
#include <utility>
#include "account/topology_requests.h"
#include "account/binding_index.h"

namespace OHOS::Telephony::MultiSim {
/** @brief Original observation, Account admission, and slot revision for one storage attempt. */
struct SimDiscoveryStoreTicket { SimCardDiscoveryObservation simObservation_; uint64_t simAdmission_; uint64_t simBindingRevision_; };
/** @brief Binding and reconciliation disposition for completed discovery storage. */
struct SimDiscoveryStoreAcceptance { bool simBindingAccepted_; bool simNeedsFieldReconciliation_; bool simDuplicate_; };
/**
 * @brief Orders Card observations and grants one-at-a-time storage admissions.
 *
 * The ledger owns no device session and performs no I/O. It records whether an
 * exact observation is current, whether a provider write is pending, and which
 * storage admission still owns an ICCID reservation.
 *
 * @note Access is serialized by the enclosing Account commit domain.
 */
class SimDiscoveryObservationLedger final {
public:
    /** @brief Constructs state scoped to @p epoch. @param[in] epoch Accepted observation generation. */
    explicit SimDiscoveryObservationLedger(SimRuntimeEpoch epoch) : simRuntimeEpoch_(epoch) {}
    /** @brief Accepts newer valid @p observation. @param[in] observation Exact event. @return Acceptance. */
    bool AcceptDiscovery(const SimCardDiscoveryObservation &observation);
    /** @brief Accepts exact/newer @p invalidation. @param[in] invalidation Ordered event. @return Acceptance. */
    bool AcceptInvalidation(const SimCardSessionInvalidation &invalidation);
    /** @brief Tests exact current @p observation. @param[in] observation Candidate event. @return Current validity. */
    bool StillCurrent(const SimCardDiscoveryObservation &observation) const;
    /** @brief Compares @p iccid for exact @p session. @return Equality or nullopt if unknown. */
    std::optional<bool> MatchesIdentity(const SimSessionRef &session, const std::string &iccid) const;
    /** @brief Marks exact @p session/@p sequence invalid. @return Acceptance. */
    bool RevokeIdentity(const SimSessionRef &session, uint64_t sequence);
    /** @brief Reserves storage for exact @p observation and current binding revision. @return Ticket or nullopt. */
    std::optional<SimDiscoveryStoreTicket> BeginStore(const SimCardDiscoveryObservation &observation,
        const SimBindingIndex &bindings);
    /** @brief Settles no-send @p ticket. @param[in] callFinished Original call state. @param[in] bindings Source. @return Acceptance. */
    bool EndPreparationFailure(const SimDiscoveryStoreTicket &ticket, bool callFinished, const SimBindingIndex &bindings);
    /** @brief Grants a new admission after @p ticket has confirmed no prior effect. @return New ticket or nullopt. */
    std::optional<SimDiscoveryStoreTicket> RetryAfterKnownNoEffect(const SimDiscoveryStoreTicket &ticket,
        const SimBindingIndex &bindings);
    /**
     * @brief Accepts original storage effect and optionally publishes its binding.
     * @param[in] ticket Exact original storage admission.
     * @param[in] effect Evidence-known storage effect.
     * @param[in] identity Optional provider-assigned subscription.
     * @param[in] callFinished Whether the original provider call ended.
     * @param[in,out] bindings Account-owned binding state.
     * @param[in] allowBinding Whether this call is allowed to publish a binding.
     * @return Binding, reconciliation, and duplicate disposition.
     */
    SimDiscoveryStoreAcceptance CompleteStored(const SimDiscoveryStoreTicket &ticket, SimEffectKnowledge effect,
        std::optional<SimSubscriptionId> identity, bool callFinished, SimBindingIndex &bindings,
        bool allowBinding = true);
    /** @brief Settles late evidence for @p ticket without rebinding a stale source. @return Disposition. */
    SimDiscoveryStoreAcceptance ReconcileStored(const SimDiscoveryStoreTicket &ticket, SimEffectKnowledge effect,
        std::optional<SimSubscriptionId> identity, bool callFinished);
    /** @brief Reports whether exact @p ticket still owns publication eligibility. */
    bool CanPublish(const SimDiscoveryStoreTicket &ticket, const SimBindingIndex &bindings) const
    { return MatchesStore(ticket, bindings); }
    /** @brief Releases the reservation of @p ticket. @param[in] ticket Exact admission. */
    void ReleaseStore(const SimDiscoveryStoreTicket &ticket);
private:
    /** @brief Mutable lifecycle state for the latest observation of one application. */
    struct Entry {
        SimSessionRef simSession_;
        uint64_t simSequence_;
        bool simValid_;
        std::string simIccid_;
        uint64_t simAdmission_ {0};
        bool simPending_ {false};
        SimEffectKnowledge simEffect_ {SimEffectKnowledge::NotSent};
        bool simCallFinished_ {false};
    };
    /** @brief Revalidates observation, admission, and binding revision as one token. */
    bool MatchesStore(const SimDiscoveryStoreTicket &ticket, const SimBindingIndex &bindings) const;
    using Key = std::pair<SimSlotId, std::string>;
    /** @brief Epoch required for all accepted observations. */
    SimRuntimeEpoch simRuntimeEpoch_;
    /** @brief Latest observation state indexed by slot and Card application key. */
    std::map<Key, Entry> simAccepted_;
    /** @brief ICCIDs reserved by in-flight discovery admissions. */
    std::map<std::string, uint64_t> simActiveIccids_;
    /** @brief Monotonic admission clock for storage attempts. */
    uint64_t simNextAdmissionToken_ {0};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DISCOVERY_DISCOVERY_OBSERVATION_LEDGER_H
