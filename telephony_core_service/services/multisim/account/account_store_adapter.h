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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §6.3、§9.2、§13.1～13.2。
// Match/Write discovery 已定义；其余方法保持显式失败，不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ADAPTERS_ACCOUNT_STORE_ADAPTER_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ADAPTERS_ACCOUNT_STORE_ADAPTER_H

#include <string_view>
#include "account/account_store.h"

namespace OHOS::Telephony { class SimRdbHelper; }
namespace OHOS::Telephony::MultiSim {
// Narrow legacy-provider bridge. The production implementation calls the existing
// SimRdbHelper; it is linked by the future owning assembly, not by the closed skeleton.
SimAccountLoadResult LoadLegacyAccounts(OHOS::Telephony::SimRdbHelper &store,
    const SimAccountLoadRequest &request);
SimAccountIdentityMatch MatchLegacyAccountByIccid(OHOS::Telephony::SimRdbHelper &store,
    const std::string &iccid);
SimAccountDiscoveryStoreResult WriteLegacyDiscoveredAccount(OHOS::Telephony::SimRdbHelper &store,
    const SimAccountDiscoveryWritePlan &plan);
using SimAccountMetadataValue = std::variant<std::u16string, int32_t>;
class SimAccountMetadataProviderPort {
public:
    virtual ~SimAccountMetadataProviderPort() = default;
    virtual bool HasIndependentMetadataFields() const = 0;
    virtual SimAccountMetadataOutcome UpdateAccountField(const SimAccountMetadataOperation &, std::string_view uri,
        std::string_view predicateColumn, const std::string &predicateValue, std::string_view field,
        const SimAccountMetadataValue &value) = 0;
    // A found row can carry the original UNKNOWN value. Query results never attribute a write.
    virtual SimImsPreferenceRead QueryAccountField(std::string_view, std::string_view,
        const std::string &, std::string_view) { return {}; }
    virtual std::optional<SimAccountMetadataEvidence> ReadMetadataEvidence(const SimAccountMetadataOperation &) = 0;
};
// The platform port encodes the typed value in the original DataShare values bucket.

class SimAccountStoreAdapter final : public SimAccountStore {
public:
    explicit SimAccountStoreAdapter(SimRdbHelper &legacyStore)
        : simLegacy_ {&legacyStore, LoadLegacyAccounts, MatchLegacyAccountByIccid, WriteLegacyDiscoveredAccount} {}
    SimAccountStoreAdapter(SimAccountStore &discovery, SimAccountMetadataProviderPort &metadata)
        : simDiscovery_(&discovery), simMetadata_(&metadata) {}
    bool SupportsMetadata() const override { return simMetadata_ != nullptr; }
    bool HasIndependentMetadataFields() const override
    { return simMetadata_ && simMetadata_->HasIndependentMetadataFields(); }
    SimAccountMetadataOutcome WriteDisplayName(const SimAccountMetadataOperation &, const SimAccountNamePatch &) override;
    SimAccountMetadataOutcome WriteLabel(const SimAccountMetadataOperation &, const SimAccountLabelPatch &) override;
    std::optional<SimAccountMetadataEvidence> ReadMetadataEvidence(const SimAccountMetadataOperation &) override;
    SimAccountStoreWriteResult WriteDisplayNumber(const SimAccountNumberPatch &patch) override;
    SimAccountMetadataOutcome WriteDisplayNumber(const SimAccountMetadataOperation &, const SimAccountNumberPatch &) override;
    SimAccountStoreWriteResult WriteActiveProjection(const SimAccountActivePatch &patch) override;
    SimAccountStoreWriteResult WriteDisplayName(const SimAccountNamePatch &patch) override;
    SimAccountStoreWriteResult WriteLabel(const SimAccountLabelPatch &patch) override;
    SimAccountMetadataOutcome WriteImsPreference(const SimAccountMetadataOperation &operation,
        const SimAccountImsPreferencePatch &patch) override;
    SimAccountLoadResult LoadAccounts(const SimAccountLoadRequest &request) override;
    SimAccountIdentityMatch MatchAccountByIccid(const std::string &iccid) override;
    SimAccountIdentityMatch MatchDiscoveryAccount(SimDiscoveryCallRef call, const std::string &iccid) override
    { return simDiscovery_ ? simDiscovery_->MatchDiscoveryAccount(call, iccid) : MatchAccountByIccid(iccid); }
    bool DiscoveryMatchReturned(SimDiscoveryCallRef call) override
    { return simDiscovery_ && simDiscovery_->DiscoveryMatchReturned(call); }
    std::optional<SimAccountDiscoveryStoreResult> ReadDiscoveryEvidence(SimDiscoveryCallRef call) override
    { return simDiscovery_ ? simDiscovery_->ReadDiscoveryEvidence(call) : std::nullopt; }
    SimAccountDiscoveryStoreResult WriteDiscoveredAccount(const SimAccountDiscoveryWritePlan &plan) override;
    SimAccountStoreWriteResult WriteRemoval(const SimAccountRemovalPatch &patch) override;
    SimImsPreferenceRead QueryImsPreferenceByIccid(const std::string &iccid) override;
private:
    struct LegacyDiscoveryBridge {
        SimRdbHelper *simStore_ {nullptr};
        decltype(&LoadLegacyAccounts) simLoad_ {nullptr};
        decltype(&MatchLegacyAccountByIccid) simMatch_ {nullptr};
        decltype(&WriteLegacyDiscoveredAccount) simWrite_ {nullptr};
    };
    LegacyDiscoveryBridge simLegacy_;
    SimAccountStore *simDiscovery_ {nullptr};
    SimAccountMetadataProviderPort *simMetadata_ {nullptr};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_ADAPTERS_ACCOUNT_STORE_ADAPTER_H
