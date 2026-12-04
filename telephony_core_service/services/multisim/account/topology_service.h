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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2～4.3、§6.3、§9.2～9.3、§13.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_TOPOLOGY_SERVICE_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_TOPOLOGY_SERVICE_H

#include <map>
#include <mutex>
#include <optional>
#include "account/topology_requests.h"
#include "infrastructure/request/runtime_operation_store.h"
#include "account/account_registry.h"
#include "account/binding_index.h"
#include "account/discovery/discovery_observation_ledger.h"
#include "account/activation/activation_progress.h"
#include "account/account_store.h"
#include "account/account_role_planning_port.h"
#include "account/discovery/card_observation_port.h"
#include "role_assignment/primary/primary_topology_port.h"

namespace OHOS::Telephony::MultiSim {
struct SimReloadAccountInput {
    SimSubscriptionId simSubscription_;
    uint64_t simExpectedIdentityRevision_;
    SimAccountFieldRevisions simExpectedFields_;
};
struct SimReloadRequest {
    SimAccountLoadRequest simStoreRequest_;
    SimAccountReloadTicket simAcceptance_; // T生成独立view/attempt及成员快照，实际读源仍由storeRequest指定。
    uint64_t simExpectedRoleProjectionRevision_;
    std::vector<SimReloadAccountInput> simAffected_;
};
struct SimReloadResult {
    bool simAdmitted_ {false};
    int32_t simLegacyResult_ {-1};
    bool simLegacyReturn_ {false};
    SimAccountReloadResult simAccounts_ {};
    SimRoleReloadDisposition simRoles_ {SimRoleReloadDisposition::Rejected};
};
struct SimAccountFieldReservation { uint64_t simToken_; SimSubscriptionId simSubscription_; }; // 非DB锁。
// T唯一事实接纳入口；各方法在所属短提交域工作，不持锁跨DB/RIL/其他Owner调用。
class SimTopologyService final : public SimCardObservationSink, public SimPrimaryTopologyPort {
public:
    SimTopologyService(const SimSlotCatalog &catalog, SimAccountStore &store, SimRuntimeEpoch epoch);
    void BindRolePlanner(SimAccountRolePlanningPort &roles); // H在A创建后、发布前绑定，未绑定即初始化失败。
    bool AcceptSlotAssembly(SimSlotId slot, bool assembled); // H/R assembly fact; no account fact mutation.
    std::optional<SimBindingRef> FindBinding(SimSlotId slot) const;
    std::optional<SimAccountView> ReadAccount(SimSubscriptionId subscription,
        SimAccountReadView view = SimAccountReadView::Current) const;
    std::optional<SimAccountView> ReadAccountAtSlot(SimSlotTarget origin) const;
    SimAccountMetadataResult SetDisplayName(SimSlotTarget origin, const std::u16string &name, const SimCompletionPlan &completion);
    SimAccountMetadataResult SetSimLabel(const std::string &iccid, int32_t legacyLabel, const SimCompletionPlan &completion);
    size_t PendingMetadataCount() const;
    std::vector<SimAccountMetadataEvidence> ReadPendingMetadata() const;
    bool ReconcileMetadata(const SimAccountMetadataOperation &operation);
    int32_t SaveImsPreference(SimSlotTarget origin, int32_t preference, const SimCompletionPlan &completion);
    int32_t QueryImsPreference(SimSlotTarget origin, int32_t &preference);
    std::optional<SimNumberExecutionTarget> PrepareNumberTarget(SimSlotTarget origin, const SimSessionRef &session) const;
    SimNumberAcceptance AcceptNumberAfterCardWrite(const SimNumberExecutionTarget &target, const std::u16string &number,
        SimStepRef original);
    SimNumberAcceptance AcceptIndependentNumberBackwrite(const SimNumberExecutionTarget &target,
        const std::u16string &number);
    SimReloadRequest PrepareAccountReload(SimAccountReadView view);
    SimReloadResult AcceptAccountReload(const SimReloadRequest &request, const SimAccountLoadResult &loaded);
    SimReloadResult ReloadAccounts(SimAccountReadView view);
    void SealReload();
    bool RegisterCardDiscoveryObservation(const SimCardDiscoveryObservation &observation) override;
    std::optional<bool> MatchesObservedIdentity(const SimSessionRef &session, const std::string &iccid) const override;
    bool RevokePendingIdentity(const SimSessionRef &session, uint64_t sequence) override;
    void AcceptCardDiscoveryObservation(const SimCardDiscoveryObservation &observation) override;
    SimDiscoveryAcceptance DiscoverAccount(const SimCardDiscoveryObservation &observation) override;
    bool ReconcileDiscovery(const SimCardDiscoveryObservation &observation);
    bool ReconcileDiscovery(SimDiscoveryCallRef call);
    void SealDiscovery();
    size_t PendingDiscoveryCount() const;
    enum class DiscoveryPhase { Matching, WaitingMatch, Planning, Writing, WaitingEvidence, Finalizing };
    struct DiscoveryReceipt {
        SimDiscoveryCallRef simCall_;
        DiscoveryPhase simPhase_;
        bool simExecuting_;
        uint16_t simApplied_;
        uint16_t simNotApplied_;
        std::optional<uint64_t> simRoleToken_;
        std::optional<SimBindingRef> simPublished_;
    };
    std::optional<DiscoveryReceipt> ReadDiscoveryReceipt(SimDiscoveryCallRef call) const;
    std::vector<DiscoveryReceipt> ReadPendingDiscoveries() const;
    void AcceptCardSessionInvalidation(const SimCardSessionInvalidation &invalidation) override;
    // Application ingress after the original provider write is confirmed. It does not
    // allocate identities or expose the private registries.
    std::optional<SimBindingRef> AcceptStoredDiscovery(const SimCardDiscoveryObservation &observation,
        const SimAccountRecord &account, const SimAccountDiscoveryStoreResult &stored);
    void AcceptCardRemoval(const SimBindingRef &expected);
    std::optional<SimActivationTransition> PrepareActivationProgress(const SimActivationTransition &transition);
    bool BeginActivationProgress(const SimActivationTransition &transition);
    bool AcceptActivationProgress(const SimStepRef &owner, const SimSessionRef &session, bool inProgress);
    bool ReadLegacyActivationProgress(SimSlotId slot) const;
    SimAccountAcceptance AcceptActivationProjection(SimSubscriptionId subscription, SimAccountReadView view,
        uint64_t expectedActiveRevision, bool active);
    std::optional<SimPrimaryTargetFacts> ReadPrimaryTarget(SimSlotId slot) const override;
    bool WithCurrentPrimaryTarget(const SimPrimaryTargetFacts &expected, const std::function<void()> &admit) const override;
    std::optional<SimSessionRef> ReadNumberSession(SimSlotId slot) const;
    std::optional<SimRequestId> BeginRouteMapping(const SimStepRef &parent, SimSlotTarget target) override;
private:
    SimDiscoveryAcceptance ContinueDiscovery(SimDiscoveryCallRef call,
        const std::optional<SimAccountDiscoveryStoreResult> &result);
    bool FinalizeDiscovery(SimDiscoveryCallRef call);
    void MarkDiscoveryReturned(SimDiscoveryCallRef call);
    void FinishWithoutWrite(SimDiscoveryCallRef call);
    using MetadataTarget = std::variant<SimSlotTarget, std::string>;
    using MetadataValue = std::variant<std::u16string, int32_t>;
    struct MetadataWriteResult {
        SimAccountMetadataResult simAcceptance_;
        SimAccountMetadataOutcome simOutcome_ {};
        bool simCurrentAccepted_ {false};
        bool simHistoricalAccepted_ {false};
        int32_t RawResult() const { return simOutcome_.simCallFinished_ ? simOutcome_.simLegacyResult_ : -1; }
    };
    MetadataWriteResult UpdateMetadata(SimAccountMetadataField field, const MetadataTarget &target,
        const MetadataValue &value, const SimCompletionPlan &completion, const SimNumberExecutionTarget *number = nullptr,
        std::optional<SimStepRef> parent = std::nullopt);
    SimNumberAcceptance WriteNumber(const SimNumberExecutionTarget &target, const std::u16string &number,
        std::optional<SimStepRef> parent);
    std::optional<SimNumberExecutionTarget> PrepareNumberTargetLocked(SimSlotTarget origin, const SimSessionRef &session) const;
    bool StillMatchesNumberTarget(const SimNumberExecutionTarget &target) const;
    MetadataWriteResult AcceptMetadata(const SimAccountRecord &original,
        const std::optional<SimBindingRef> &binding, SimAccountMetadataField field, const MetadataValue &value,
        std::optional<SimStorePosition> position);
    bool MetadataConflictsWithDiscovery(const std::string &iccid) const;
    struct PendingMetadata {
        SimAccountMetadataEvidence simEvidence_;
        bool simReconcilable_ {false};
    };
    void RevokeReloadRoles();
    static uint8_t ReloadField(SimAccountMetadataField field);
    SimAccountRegistry simAccounts_;
    std::array<std::weak_ptr<const SimRoleReloadDelivery>, 2> simReloadDeliveries_;
    bool simIsReloadOpen_ {true};
    SimBindingIndex simBindingIndex_;
    SimDiscoveryObservationLedger simDiscoveryObservationLedger_;
    SimAccountStore &simStorePort_;
    SimAccountRolePlanningPort *simAccountRolePlanningPort_ {nullptr}; // H借用，无强环；只在发布前绑定。
    bool simUseLegacySingleSlotRoles_ {false};
    mutable std::recursive_mutex simCommitMutex_;
    struct PendingDiscovery {
        SimDiscoveryStoreTicket simTicket_;
        DiscoveryPhase simPhase_ {DiscoveryPhase::Matching};
        bool simExecuting_ {true};
        std::optional<SimAccountRoleFragment> simRolePlan_ {};
        std::optional<SimAccountDiscoveryWritePlan> simPlan_ {};
        std::optional<SimAccountStorageRow> simMatched_ {};
        std::optional<SimSubscriptionId> simAssigned_ {};
        int32_t simOriginalLegacyResult_ {0};
        uint16_t simApplied_ {0};
        uint16_t simNotApplied_ {0};
        bool simAmbiguous_ {false};
        bool simCallFinished_ {false};
        std::optional<SimInitialRoleFinalizationEvidence> simFinalization_ {};
        std::optional<SimBindingRef> simPublished_ {};
        std::optional<SimStorePosition> simPosition_ {};
    };
    static DiscoveryReceipt MakeDiscoveryReceipt(SimDiscoveryCallRef call, const PendingDiscovery &pending);
    const SimRuntimeEpoch simDiscoveryEpoch_;
    bool simIsAcceptingDiscovery_ {true};
    std::map<uint64_t, PendingDiscovery> simPendingDiscoveries_;
    const bool simSupportsMetadata_;
    const bool simHasIndependentMetadataFields_;
    SimRuntimeOperationStore simMetadataOperations_;
    std::map<SimRequestId, PendingMetadata> simPendingMetadata_;
    SimActivationProgress simActivationProgress_;
    // 发现：R顺序观察进入observations_；预留旧/新键；Match→A角色预留→一次原Insert/Update。
    // 返回后复核observations_/绑定键/角色资格，分别接纳；已写但失效进入核对。
    // 加载：Current/Historical独立尝试/失败/重试，按identity和相关字段版本接纳。
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_TOPOLOGY_SERVICE_H
