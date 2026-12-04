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
// TARGET ARCHITECTURE SKELETON / PROPOSED: only the C0 parameter boundary is implemented.
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §6.3 WU-03/04、§9.3、§13.2.
#ifndef OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ADAPTERS_ASSIGNMENT_STORE_ADAPTER_H
#define OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ADAPTERS_ASSIGNMENT_STORE_ADAPTER_H

#include <array>
#include <string>
#include <string_view>
#include "role_assignment/assignment_store.h"

namespace OHOS::Telephony::MultiSim {
// Narrow platform boundary for the A-owned system-parameter fields. SIM account
// database responsibilities remain outside this C0 adapter.
class SimAssignmentParameterPort {
public:
    virtual ~SimAssignmentParameterPort() = default;
    virtual SimAssignmentParameterResult Read(const std::string &key, const std::string &fallback,
        std::string &value) = 0;
    virtual SimAssignmentParameterResult Write(const std::string &key, const std::string &value) = 0;
    virtual SimTrackedParameterOutcome WriteTrackedParameter(const SimTrackedParameterOperation &, const std::string &key,
        const std::string &value);
    virtual std::optional<SimTrackedParameterEvidence> ReadTrackedParameterEvidence(const SimTrackedParameterOperation &)
    { return std::nullopt; }
};

using SimRoleProviderValues = std::array<std::pair<std::string_view, int32_t>, 2>;
class SimAssignmentRoleProviderPort {
public:
    virtual ~SimAssignmentRoleProviderPort() = default;
    virtual bool HasIndependentRoleTransactions() const = 0;
    virtual SimRoleProviderOutcome UpdateDefaultCard(const SimRoleProviderOperation &, std::string_view uri,
        const SimRoleProviderValues &values) = 0;
    virtual std::optional<SimRoleProviderEvidence> ReadRoleProviderEvidence(const SimRoleProviderOperation &) = 0;
};

class SimAssignmentStoreAdapter final : public SimAssignmentStore {
public:
    explicit SimAssignmentStoreAdapter(SimAssignmentParameterPort &parameters, SimAssignmentRoleProviderPort *provider = nullptr)
        : simAssignmentParameterPort_(parameters), simRoleProviderPort_(provider) {}
    bool SupportsRoleProvider() const override { return simRoleProviderPort_ != nullptr; }
    bool HasIndependentRoleTransactions() const override
    { return simRoleProviderPort_ && simRoleProviderPort_->HasIndependentRoleTransactions(); }
    SimRoleProviderOutcome WriteDefaultRole(const SimRoleProviderOperation &operation) override;
    std::optional<SimRoleProviderEvidence> ReadRoleProviderEvidence(const SimRoleProviderOperation &operation) override;
    bool SupportsTrackedParameterEvidence() const override { return true; }
    SimTrackedParameterOutcome WriteTrackedParameter(const SimTrackedParameterOperation &operation, SimSlotId slot,
        const std::string &rawIccid, bool userSet) override;
    std::optional<SimTrackedParameterEvidence> ReadTrackedParameterEvidence(const SimTrackedParameterOperation &operation) override;
    SimTrackedParameterOutcome RestorePrimaryParameter(const SimTrackedParameterOperation &operation,
        const SimPrimaryParameterSnapshot &old) override;
    SimRoleStoreResult WriteDefaultRole(const SimSetRoleCommand &command) override;
    SimPrimaryParameterSnapshot ReadPrimaryParameters() override;
    SimAssignmentParameterResult WritePrimaryParameters(SimSlotId slot, const std::string &rawIccid) override;
    SimAssignmentParameterResult RestorePrimaryIfLegacyValid(const SimPrimaryParameterSnapshot &old) override;
    SimAssignmentParameterResult WriteDefaultData(SimSlotId slot) override;
    SimAssignmentParameterResult WriteUserPrimaryPreference(bool userSet) override;
private:
    SimAssignmentParameterPort &simAssignmentParameterPort_;
    SimAssignmentRoleProviderPort *simRoleProviderPort_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSIGNMENT_ADAPTERS_ASSIGNMENT_STORE_ADAPTER_H
