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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2～4.3、§6.3、§8～9。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DOMAIN_ACCOUNT_REGISTRY_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DOMAIN_ACCOUNT_REGISTRY_H

#include <map>
#include <optional>
#include <string>
#include <vector>
#include "infrastructure/sim_identity.h"
#include "account/account_types.h"

namespace OHOS::Telephony::MultiSim {
struct SimAccountProjection {
    std::u16string simDisplayName_;
    std::u16string simDisplayNumber_;
    std::optional<int32_t> simLegacyLabel_;
    std::optional<int32_t> simImsPreference_;
    bool simActive_ {false};
    SimAccountFieldRevisions simRevisions_;
    std::optional<SimSlotId> simLegacyPosition_; // current/all的旧位置读源可暂不同；不代替已接受Binding。
};
// WU-01/02/05 同一 T Owner 的两个兼容投影，不是两个独立业务写者。
// 原 QueryAllValidData/QueryAllData 分别加载、失败、重试；同字段也可能暂时不同。
struct SimAccountRecord {
    SimSubscriptionId simSubscription_;
    std::string simIccid_;
    uint64_t simIdentityRevision_ {0};
    std::optional<SimAccountProjection> simCurrent_;
    std::optional<SimAccountProjection> simHistorical_;
};
enum class SimAccountAcceptance { Accepted, MissingAccount, MissingProjection, ChangedInputs };
struct SimAccountReloadAcceptance {
    bool simIdentityAccepted_ {false};
    bool simNameAccepted_ {false};
    bool simNumberAccepted_ {false};
    bool simActiveAccepted_ {false};
    bool simLabelAccepted_ {false};
    bool simImsAccepted_ {false};
    bool simPositionAccepted_ {false};
};
struct SimAccountReloadInput { uint64_t simIdentityRevision_; SimAccountFieldRevisions simFields_; };
struct SimAccountReloadTicket {
    SimAccountReadView simView_;
    uint64_t simAttempt_;
    uint64_t simMembershipWatermark_;
    std::map<SimSubscriptionId, SimAccountReloadInput> simExpected_;
};
enum class SimAccountReloadMembership { Retained, Present, Added, Removed };
struct SimAccountReloadRowResult {
    SimAccountReloadMembership simMembership_ {SimAccountReloadMembership::Retained};
    uint8_t simAccepted_ {0};
    uint8_t simInvalid_ {0};
    uint8_t simUnresolved_ {0};
    uint8_t simUncovered_ {0};
    uint8_t simChangedInputs_ {0};
};
struct SimAccountReloadResult {
    bool simAcceptedAttempt_ {false};
    size_t simAcceptedFields_ {0};
    size_t simConflictedFields_ {0};
    bool simRoleMembershipEligible_ {false};
    std::map<SimSubscriptionId, SimAccountReloadRowResult> simRows_ {};
};
enum class SimAccountRemovalEvidencePolicy { ALLOW_UNCERTIFIED, REQUIRE_CERTIFIED };
struct SimAccountReloadPending { SimSubscriptionId simSubscription_; uint8_t simFields_; };
class SimAccountRegistry final {
public:
    std::optional<SimAccountRecord> Read(SimSubscriptionId subscription) const;
    std::optional<SimSubscriptionId> FindByIccid(const std::string &iccid) const;
    SimAccountReloadTicket BeginReload(SimAccountReadView view);
    SimAccountReloadResult AcceptReload(const SimAccountReloadTicket &ticket, bool isCompleteSnapshot,
        const std::vector<SimAccountRecord> &loaded, const std::vector<uint8_t> &validFields = {},
        const std::optional<SimAccountLoadImage> &image = {}, const std::vector<SimAccountReloadPending> &pending = {},
        bool hasPendingDiscoveries = false,
        SimAccountRemovalEvidencePolicy removalEvidencePolicy = SimAccountRemovalEvidencePolicy::ALLOW_UNCERTIFIED);
    void ReserveReloadFieldProtection(SimSubscriptionId id);
    void ProtectReloadFields(SimSubscriptionId id, SimAccountReadView view, uint8_t fields,
        std::optional<SimStorePosition> position);
    void ProtectDiscovery(SimSubscriptionId id, bool current, bool label, std::optional<SimStorePosition> position);
    std::optional<SimAccountProjection> ReadProjection(SimSubscriptionId subscription, SimAccountReadView view) const;
    SimAccountAcceptance AcceptNumberVisibility(SimSubscriptionId subscription, SimAccountReadView view,
        uint64_t expectedNumberRevision, const std::u16string &number);
    SimAccountAcceptance AcceptActiveProjection(SimSubscriptionId subscription, SimAccountReadView view,
        uint64_t expectedActiveRevision, bool active);
    SimAccountAcceptance AcceptDisplayName(SimSubscriptionId subscription, SimAccountReadView view,
        uint64_t expectedNameRevision, const std::u16string &name);
    SimAccountAcceptance AcceptLabel(SimSubscriptionId subscription, SimAccountReadView view,
        uint64_t expectedLabelRevision, int32_t legacyLabel);
    SimAccountAcceptance ConfirmImsPreferenceWrite(SimSubscriptionId subscription, SimAccountReadView view,
        uint64_t expectedImsRevision);
    SimAccountAcceptance AcceptImsPreference(SimSubscriptionId subscription, SimAccountReadView view,
        uint64_t expectedImsRevision, int32_t preference);
    // 仅首次导入已由旧provider分配的身份；已有账户通过字段接纳，不整行覆盖。
    // Publishes only prepared nodes; every potentially allocating operation precedes the first visible change.
    SimAccountAcceptance PublishDiscovery(SimAccountRecord account, bool rewriteLabel,
        std::optional<SimStorePosition> position);
    SimAccountAcceptance AcceptDiscoveredAccount(const SimAccountRecord &account);
    SimAccountReloadAcceptance AcceptReloadProjection(SimSubscriptionId subscription, SimAccountReadView view,
        uint64_t expectedIdentityRevision, const SimAccountFieldRevisions &expected,
        const SimAccountProjection &loaded, uint8_t allowedFields = ReloadAllFields);
private:
    std::optional<SimAccountProjection> &Projection(SimAccountRecord &record, SimAccountReadView view);
    std::map<SimSubscriptionId, SimAccountRecord> simAccounts_;
    std::map<SimAccountReadView, uint64_t> simIssuedLoads_;
    std::map<SimAccountReadView, uint64_t> simConsumedLoads_;
    std::map<SimAccountReadView, std::map<SimSubscriptionId, uint64_t>> simMembershipVersions_;
    std::map<SimAccountReadView, std::map<SimSubscriptionId, SimAccountFieldRevisions>> simRetiredFieldRevisions_;
    // 移除投影只撤销内容；重建时字段版本继续，防旧号码资格在同一绑定上ABA。
    struct Protection {
        bool simKnown_ {false};
        std::optional<SimStorePosition> simFloor_;
        bool simObserved_ {false};
        bool CoveredBy(const std::optional<SimStorePosition> &position) const
        { return !simKnown_ || (simFloor_ && position && position->Covers(*simFloor_)); }
        void Set(std::optional<SimStorePosition> position, bool fromRead = false)
        {
            if (simKnown_ && simFloor_ && position && !position->Covers(*simFloor_)) { position.reset(); }
            simKnown_ = true;
            simFloor_ = position;
            simObserved_ = fromRead;
        }
    };
    struct Membership {
        uint64_t simContinuousSince_ {0};
        std::string simIccid_;
        Protection simProtection_;
        std::array<Protection, 6> simFields_ {};
    };
    std::map<SimAccountReadView, std::map<SimSubscriptionId, Membership>> simReloadMembers_;
    uint64_t simMembershipClock_ {0}; // 删除不归零；旧读取不得复活已移除的投影。
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_DOMAIN_ACCOUNT_REGISTRY_H
