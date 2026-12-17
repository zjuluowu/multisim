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
/** @file Forwards original Account writes to the configured Provider port with per-field evidence. */

#include "account/account_store_adapter.h"

namespace OHOS::Telephony::MultiSim {
namespace {
/** @brief Provider URI used for original Account metadata field updates. */
constexpr auto kSimInfoUri = "datashare:///com.ohos.simability/sim/sim_info";
/** @brief Produces the explicit unimplemented store outcome without a false success. */
SimAccountStoreWriteResult NotImplemented()
{
    return {-1, false, false};
}
} // namespace

/** @brief Routes the untracked display-number write through the metadata provider (SetShowNumber). */
SimAccountStoreWriteResult SimAccountStoreAdapter::WriteDisplayNumber(const SimAccountNumberPatch &patch)
{
    if (!simMetadata_) { return NotImplemented(); }
    return simMetadata_->WriteUntrackedField(kSimInfoUri, "sim_id",
        std::to_string(patch.simSubscription_.simLegacySimId_), "phone_number", patch.simNumber_);
}

SimAccountMetadataOutcome SimAccountStoreAdapter::WriteDisplayNumber(const SimAccountMetadataOperation &operation,
    const SimAccountNumberPatch &patch)
{
    if (!simMetadata_) {
        return {-1, true, SimEffectKnowledge::NotSent};
    }
    return simMetadata_->UpdateAccountField(operation, kSimInfoUri, "sim_id",
        std::to_string(patch.simSubscription_.simLegacySimId_), "phone_number", patch.simNumber_);
}

SimAccountStoreWriteResult SimAccountStoreAdapter::WriteActiveProjection(const SimAccountActivePatch &)
{
    return NotImplemented();
}

/** @brief Routes the untracked display-name write through the metadata provider (SetShowName). */
SimAccountStoreWriteResult SimAccountStoreAdapter::WriteDisplayName(const SimAccountNamePatch &patch)
{
    if (!simMetadata_) { return NotImplemented(); }
    return simMetadata_->WriteUntrackedField(kSimInfoUri, "sim_id",
        std::to_string(patch.simSubscription_.simLegacySimId_), "show_name", patch.simName_);
}

/** @brief Routes the untracked label write through the metadata provider (SetSimLabelIndexByIccId). */
SimAccountStoreWriteResult SimAccountStoreAdapter::WriteLabel(const SimAccountLabelPatch &patch)
{
    if (!simMetadata_) { return NotImplemented(); }
    return simMetadata_->WriteUntrackedField(kSimInfoUri, "icc_id", patch.simIccid_,
        "sim_label_index", patch.simLegacyLabel_);
}

SimAccountMetadataOutcome SimAccountStoreAdapter::WriteDisplayName(const SimAccountMetadataOperation &operation,
    const SimAccountNamePatch &patch)
{
    if (!simMetadata_) {
        return {-1, true, SimEffectKnowledge::NotSent};
    }
    return simMetadata_->UpdateAccountField(operation, kSimInfoUri, "sim_id",
        std::to_string(patch.simSubscription_.simLegacySimId_), "show_name", patch.simName_);
}

SimAccountMetadataOutcome SimAccountStoreAdapter::WriteLabel(const SimAccountMetadataOperation &operation,
    const SimAccountLabelPatch &patch)
{
    if (!simMetadata_) {
        return {-1, true, SimEffectKnowledge::NotSent};
    }
    return simMetadata_->UpdateAccountField(operation, kSimInfoUri, "icc_id", patch.simIccid_,
        "sim_label_index", patch.simLegacyLabel_);
}

std::optional<SimAccountMetadataEvidence> SimAccountStoreAdapter::ReadMetadataEvidence(
    const SimAccountMetadataOperation &operation)
{
    return simMetadata_ ? simMetadata_->ReadMetadataEvidence(operation) : std::nullopt;
}

SimAccountMetadataOutcome SimAccountStoreAdapter::WriteImsPreference(const SimAccountMetadataOperation &operation,
    const SimAccountImsPreferencePatch &patch)
{
    if (!simMetadata_) {
        return {-1, true, SimEffectKnowledge::NotSent};
    }
    return simMetadata_->UpdateAccountField(operation, kSimInfoUri, "icc_id", patch.simIccid_, "ims_switch",
        patch.simPreference_);
}

SimAccountLoadResult SimAccountStoreAdapter::LoadAccounts(const SimAccountLoadRequest &request)
{
    return simDiscovery_ ? simDiscovery_->LoadAccounts(request) : simLegacy_.simLoad_(*simLegacy_.simStore_, request);
}

/** @brief Routes the ForgetAllData removal update through the metadata provider. */
SimAccountStoreWriteResult SimAccountStoreAdapter::WriteRemoval(const SimAccountRemovalPatch &patch)
{
    if (!simMetadata_) { return NotImplemented(); }
    return simMetadata_->WriteRemovalField(kSimInfoUri, patch);
}

/** @brief Routes the full ForgetAllData unbind (Update all SLOT_INDEX=-1, retain rows) through the provider. */
SimAccountStoreWriteResult SimAccountStoreAdapter::WriteRemovalAll()
{
    if (!simMetadata_) { return NotImplemented(); }
    return simMetadata_->WriteRemovalAllField(kSimInfoUri);
}

/** @brief Routes the legacy ClearData delete boundary through the metadata provider. */
SimAccountStoreWriteResult SimAccountStoreAdapter::ClearData()
{
    if (!simMetadata_) { return NotImplemented(); }
    return simMetadata_->ClearData(kSimInfoUri);
}

SimImsPreferenceRead SimAccountStoreAdapter::QueryImsPreferenceByIccid(const std::string &iccid)
{
    return simMetadata_ ? simMetadata_->QueryAccountField(kSimInfoUri, "icc_id", iccid, "ims_switch") :
        SimImsPreferenceRead {};
}

SimAccountIdentityMatch SimAccountStoreAdapter::MatchAccountByIccid(const std::string &iccid)
{
    return simDiscovery_ ? simDiscovery_->MatchAccountByIccid(iccid) :
        simLegacy_.simMatch_(*simLegacy_.simStore_, iccid);
}

SimAccountDiscoveryStoreResult SimAccountStoreAdapter::WriteDiscoveredAccount(const SimAccountDiscoveryWritePlan &plan)
{
    return simDiscovery_ ? simDiscovery_->WriteDiscoveredAccount(plan) :
        simLegacy_.simWrite_(*simLegacy_.simStore_, plan);
}
} // namespace OHOS::Telephony::MultiSim
