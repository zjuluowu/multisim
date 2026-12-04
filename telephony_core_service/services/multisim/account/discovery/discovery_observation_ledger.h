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

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DISCOVERY_DISCOVERY_OBSERVATION_LEDGER_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DISCOVERY_DISCOVERY_OBSERVATION_LEDGER_H

#include <map>
#include <utility>
#include "account/topology_requests.h"
#include "account/binding_index.h"

namespace OHOS::Telephony::MultiSim {
// T私有接纳资格，不拥有R设备会话；所有观察和失效在同一T短提交域排序。
struct SimDiscoveryStoreTicket { SimCardDiscoveryObservation simObservation_; uint64_t simAdmission_; uint64_t simBindingRevision_; };
struct SimDiscoveryStoreAcceptance { bool simBindingAccepted_; bool simNeedsFieldReconciliation_; bool simDuplicate_; };
class SimDiscoveryObservationLedger final {
public:
    explicit SimDiscoveryObservationLedger(SimRuntimeEpoch epoch) : simRuntimeEpoch_(epoch) {}
    bool AcceptDiscovery(const SimCardDiscoveryObservation &observation);
    bool AcceptInvalidation(const SimCardSessionInvalidation &invalidation);
    bool StillCurrent(const SimCardDiscoveryObservation &observation) const;
    std::optional<bool> MatchesIdentity(const SimSessionRef &session, const std::string &iccid) const;
    bool RevokeIdentity(const SimSessionRef &session, uint64_t sequence);
    std::optional<SimDiscoveryStoreTicket> BeginStore(const SimCardDiscoveryObservation &observation,
        const SimBindingIndex &bindings);
    bool EndPreparationFailure(const SimDiscoveryStoreTicket &ticket, bool callFinished, const SimBindingIndex &bindings);
    std::optional<SimDiscoveryStoreTicket> RetryAfterKnownNoEffect(const SimDiscoveryStoreTicket &ticket,
        const SimBindingIndex &bindings);
    SimDiscoveryStoreAcceptance CompleteStored(const SimDiscoveryStoreTicket &ticket, SimEffectKnowledge effect,
        std::optional<SimSubscriptionId> identity, bool callFinished, SimBindingIndex &bindings,
        bool allowBinding = true);
    SimDiscoveryStoreAcceptance ReconcileStored(const SimDiscoveryStoreTicket &ticket, SimEffectKnowledge effect,
        std::optional<SimSubscriptionId> identity, bool callFinished);
    bool CanPublish(const SimDiscoveryStoreTicket &ticket, const SimBindingIndex &bindings) const
    { return MatchesStore(ticket, bindings); }
    void ReleaseStore(const SimDiscoveryStoreTicket &ticket);
private:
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
    bool MatchesStore(const SimDiscoveryStoreTicket &ticket, const SimBindingIndex &bindings) const;
    using Key = std::pair<SimSlotId, std::string>;
    SimRuntimeEpoch simRuntimeEpoch_;
    std::map<Key, Entry> simAccepted_;
    std::map<std::string, uint64_t> simActiveIccids_;
    uint64_t simNextAdmissionToken_ {0};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DISCOVERY_DISCOVERY_OBSERVATION_LEDGER_H
