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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §6.3、§8.2、§9.2、§13.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACCOUNT_STORE_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACCOUNT_STORE_H

#include <optional>
#include <string>
#include <vector>
#include "account/topology_requests.h"
#include "role_assignment/assignment_requests.h"

namespace OHOS::Telephony::MultiSim {
struct SimAccountNumberPatch { SimSubscriptionId simSubscription_; std::u16string simNumber_; };
struct SimAccountActivePatch { SimSubscriptionId simSubscription_; bool simActive_; };
struct SimAccountNamePatch { SimSubscriptionId simSubscription_; std::u16string simName_; };
struct SimAccountLabelPatch { SimSubscriptionId simSubscription_; int32_t simLegacyLabel_; std::string simIccid_ {}; };
struct SimAccountImsPreferencePatch { SimSubscriptionId simSubscription_; int32_t simPreference_; std::string simIccid_; };
struct SimAccountStorageRow {
    SimSubscriptionId simSubscription_;
    std::string simIccid_;
    std::optional<SimSlotId> simLegacyPosition_;
    std::u16string simName_;
    std::u16string simNumber_;
    bool simActive_;
    std::optional<int32_t> simLegacyLabel_;
    std::optional<int32_t> simImsPreference_;
    uint8_t simValidReloadFields_ {ReloadAllFields};
};
struct SimAccountLoadResult {
    SimAccountLoadRequest simRequest_;
    int32_t simLegacyResult_;
    bool simComplete_; // 原Query成功且结果可用于替换；不等于旧bool返回。
    bool simLegacyReturn_; // 原GetList/GetAllList均为result != INVALID_VALUE。
    std::vector<SimAccountStorageRow> simRows_;
    std::vector<SimStoredAccountRoleFragment> simStoredRoles_; // 同次旧读取所得，交A接纳，不能用A当前值补造。
    std::optional<SimAccountLoadImage> simImage_ {};
    bool simRoleColumnsValid_ {true};
};
struct SimAccountIdentityMatch {
    int32_t simLegacyResult_;
    bool simCallFinished_;
    std::optional<SimAccountStorageRow> simExisting_;
};
struct SimAccountDiscoveryFields {
    SimSlotId simLegacyPosition_;
    std::string simIccid_;
    std::optional<int32_t> simLegacyLabel_;
    bool simActive_;
    bool simIsEsim_;
};
enum SimDiscoveryColumn : uint16_t {
    DiscoveryIccid = 1 << 0, DiscoveryPosition = 1 << 1, DiscoveryActive = 1 << 2, DiscoveryType = 1 << 3,
    DiscoveryLabel = 1 << 4, DiscoveryVoice = 1 << 5, DiscoverySms = 1 << 6, DiscoveryMain = 1 << 7,
    DiscoveryData = 1 << 8, DiscoveryCardId = 1 << 9
};
struct SimAccountDiscoveryWritePlan {
    SimCardDiscoveryObservation simObservation_;
    uint64_t simExpectedBindingRevision_;
    std::optional<SimSubscriptionId> simExistingSubscription_;
    SimAccountDiscoveryFields simAccountFields_;
    SimAccountRoleFragment simRoleFields_; // A规划并预留；T专属Adapter执行一次原Insert/Update，不另定角色。
    SimDiscoveryCallRef simCall_ {};
    uint16_t Columns() const
    {
        return DiscoveryPosition | DiscoveryActive | DiscoveryType |
            (simExistingSubscription_ ? 0 : DiscoveryIccid | DiscoveryCardId) |
            (simAccountFields_.simLegacyLabel_ ? DiscoveryLabel : 0) |
            (simRoleFields_.simIncludeInStorage_ ? DiscoveryVoice | DiscoverySms | DiscoveryMain | DiscoveryData : 0);
    }
};
struct SimDiscoveryWriteEvidence {
    SimDiscoveryCallRef simCall_;
    uint16_t simApplied_;
    uint16_t simNotApplied_;
};
struct SimAccountDiscoveryStoreResult {
    int32_t simLegacyResult_; // 原 Insert/Update 返回；不由 read-back 改写。
    std::optional<SimSubscriptionId> simAssignedSubscription_; // 原provider的返回身份，不从slot推导。
    bool simWriteConfirmed_;
    bool simCallFinished_;
    SimEffectKnowledge simEffect_; // 错误返回不补造ConfirmedNotApplied。
    std::optional<SimDiscoveryWriteEvidence> simEvidence_ {};
    std::optional<SimStorePosition> simPosition_ {};
};
struct SimAccountRemovalPatch {
    SimSubscriptionId simSubscription_;
    std::optional<int32_t> simLegacyLabel_;
    std::optional<bool> simActive_;
}; // 同一原Update将位置置-1，并按旧条件写标签/active，不夹带角色。
// T消费、T专属Adapter实现。每种view保留原查询/失败/重试，不声称provider CAS/跨行事务。
class SimAccountStore {
public:
    virtual ~SimAccountStore() = default;
    virtual SimAccountStoreWriteResult WriteDisplayNumber(const SimAccountNumberPatch &patch) = 0;
    virtual SimAccountMetadataOutcome WriteDisplayNumber(const SimAccountMetadataOperation &, const SimAccountNumberPatch &)
    { return {-1, true, SimEffectKnowledge::NotSent}; }
    virtual SimAccountStoreWriteResult WriteActiveProjection(const SimAccountActivePatch &patch) = 0;
    virtual SimAccountStoreWriteResult WriteDisplayName(const SimAccountNamePatch &patch) = 0;
    virtual SimAccountStoreWriteResult WriteLabel(const SimAccountLabelPatch &patch) = 0;
    virtual bool SupportsMetadata() const { return false; }
    virtual bool HasIndependentMetadataFields() const { return false; }
    virtual SimAccountMetadataOutcome WriteDisplayName(const SimAccountMetadataOperation &, const SimAccountNamePatch &)
    { return {-1, true, SimEffectKnowledge::NotSent}; }
    virtual SimAccountMetadataOutcome WriteLabel(const SimAccountMetadataOperation &, const SimAccountLabelPatch &)
    { return {-1, true, SimEffectKnowledge::NotSent}; }
    virtual std::optional<SimAccountMetadataEvidence> ReadMetadataEvidence(const SimAccountMetadataOperation &)
    { return std::nullopt; }
    virtual SimAccountMetadataOutcome WriteImsPreference(const SimAccountMetadataOperation &, const SimAccountImsPreferencePatch &)
    { return {-1, true, SimEffectKnowledge::NotSent}; }
    virtual SimAccountLoadResult LoadAccounts(const SimAccountLoadRequest &request) = 0;
    virtual SimAccountIdentityMatch MatchAccountByIccid(const std::string &iccid) = 0;
    virtual SimAccountIdentityMatch MatchDiscoveryAccount(SimDiscoveryCallRef, const std::string &iccid)
    { return MatchAccountByIccid(iccid); }
    // These ports can report the original execution, independently of a fresh query or a matching row.
    virtual bool DiscoveryMatchReturned(SimDiscoveryCallRef) { return false; }
    virtual std::optional<SimAccountDiscoveryStoreResult> ReadDiscoveryEvidence(SimDiscoveryCallRef)
    { return std::nullopt; }
    virtual SimAccountDiscoveryStoreResult WriteDiscoveredAccount(const SimAccountDiscoveryWritePlan &plan) = 0;
    virtual SimAccountStoreWriteResult WriteRemoval(const SimAccountRemovalPatch &patch) = 0;
    virtual SimImsPreferenceRead QueryImsPreferenceByIccid(const std::string &) { return {}; }
protected:
    SimAccountStore() = default;
private:
    SimAccountStore(const SimAccountStore &) = delete;
    SimAccountStore &operator=(const SimAccountStore &) = delete;
    SimAccountStore(SimAccountStore &&) = delete;
    SimAccountStore &operator=(SimAccountStore &&) = delete;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACCOUNT_STORE_H
