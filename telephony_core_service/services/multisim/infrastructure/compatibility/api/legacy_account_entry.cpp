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
#include "infrastructure/compatibility/api/legacy_sim_facade.h"


namespace OHOS::Telephony::MultiSim {
namespace {
int32_t MetadataError(SimAccountMetadataResult result, SimLegacyPrimaryHostPort &host, bool slotTarget)
{
    switch (result) {
        case SimAccountMetadataResult::Success: return 0;
        case SimAccountMetadataResult::NoAccount:
            return host.PrimaryError(slotTarget ? SimLegacyPrimaryError::NoCard : SimLegacyPrimaryError::InvalidArgument);
        case SimAccountMetadataResult::InvalidLabel: return host.PrimaryError(SimLegacyPrimaryError::InvalidArgument);
        case SimAccountMetadataResult::Conflict: return host.PrimaryError(SimLegacyPrimaryError::Failed);
        case SimAccountMetadataResult::DatabaseWriteFailed: return host.PrimaryError(SimLegacyPrimaryError::DatabaseWriteFailed);
        case SimAccountMetadataResult::HistoricalMissing: return host.PrimaryError(SimLegacyPrimaryError::HistoricalMissing);
    }
    return host.PrimaryError(SimLegacyPrimaryError::Failed);
}

int32_t CompleteAccountWrite(SimLegacyCompletion &completion, const std::function<int32_t(const SimCompletionPlan &)> &issue,
    bool notify, int32_t unavailable)
{
    const auto waiter = completion.RetainRoleWaiter();
    if (!waiter) { return unavailable; }
    const SimCompletionPlan plan {SimSynchronousCompletionRoute {*waiter}, notify};
    completion.CompleteLegacyInt(plan, issue(plan));
    const auto result = completion.TakeRoleResult(*waiter);
    return result ? *result : unavailable;
}
} // namespace

int32_t SimLegacyFacade::CheckNumberEntry(SimSlotId slot, SimLegacyCallerRef caller, SimLegacyCallbackRef callback,
    bool writing, bool available, SimLegacyPrimaryHostPort &host)
{
    if (!host.IsSystemCaller(caller)) { return host.PrimaryError(SimLegacyPrimaryError::NonSystemCaller); }
    if (!(writing ? host.CanSetTelephonyState(caller) : host.CanGetTelephonyState(caller))) {
        return host.PrimaryError(SimLegacyPrimaryError::PermissionDenied);
    }
    if (!available || !callback.simToken_) { return host.PrimaryError(SimLegacyPrimaryError::Unavailable); }
    return host.SupportsPrimarySlot(slot) ? 0 : host.PrimaryError(SimLegacyPrimaryError::InvalidSlot);
}

SimNumberLegacyErrors SimLegacyFacade::NumberErrors(const SimLegacyPrimaryHostPort &host)
{
    return {host.PrimaryError(SimLegacyPrimaryError::NoCard), host.PrimaryError(SimLegacyPrimaryError::Unavailable),
        host.PrimaryError(SimLegacyPrimaryError::InvalidArgument), host.PrimaryError(SimLegacyPrimaryError::Failed),
        host.PrimaryError(SimLegacyPrimaryError::DatabaseWriteFailed), host.PrimaryError(SimLegacyPrimaryError::HistoricalMissing)};
}

int32_t SimLegacyFacade::SaveImsSwitch(SimSlotId slot, const SimSlotCatalog &catalog, SimLegacyPrimaryHostPort &host,
    SimLegacyCompletion &completion, const std::function<int32_t(const SimCompletionPlan &)> &issue)
{
    if (!catalog.Find(slot)) { return host.PrimaryError(SimLegacyPrimaryError::InvalidArgument); }
    return CompleteAccountWrite(completion, issue, false, -1);
}

int32_t SimLegacyFacade::QueryImsSwitch(SimSlotId slot, const SimSlotCatalog &catalog, SimLegacyPrimaryHostPort &host,
    const std::function<int32_t()> &read)
{
    if (!catalog.Find(slot)) { return host.PrimaryError(SimLegacyPrimaryError::InvalidArgument); }
    return read();
}

int32_t SimLegacyFacade::SetShowName(SimSlotId slot, SimLegacyCallerRef caller, const SimSlotCatalog &catalog,
    SimLegacyPrimaryHostPort &host, SimLegacyCompletion &completion, const std::function<bool(SimSlotId)> &hasCard,
    const std::function<SimAccountMetadataResult(const SimCompletionPlan &)> &issue)
{
    if (!host.IsSystemCaller(caller)) { return host.PrimaryError(SimLegacyPrimaryError::NonSystemCaller); }
    if (!host.CanSetTelephonyState(caller)) { return host.PrimaryError(SimLegacyPrimaryError::PermissionDenied); }
    if (!host.SupportsPrimarySlot(slot)) { return host.PrimaryError(SimLegacyPrimaryError::InvalidSlot); }
    if (!catalog.Find(slot)) { return host.PrimaryError(SimLegacyPrimaryError::Unavailable); }
    if (!hasCard(slot)) { return host.PrimaryError(SimLegacyPrimaryError::NoCard); }
    return CompleteAccountWrite(completion,
        [&](const SimCompletionPlan &plan) { return MetadataError(issue(plan), host, true); },
        true, host.PrimaryError(SimLegacyPrimaryError::Failed));
}

int32_t SimLegacyFacade::SetSimLabelIndexByIccId(SimLegacyPrimaryHostPort &host, SimLegacyCompletion &completion,
    const std::function<SimAccountMetadataResult(const SimCompletionPlan &)> &issue)
{
    // The ICCID entry represents the existing in-process CMI route.
    return CompleteAccountWrite(completion,
        [&](const SimCompletionPlan &plan) { return MetadataError(issue(plan), host, false); },
        true, host.PrimaryError(SimLegacyPrimaryError::Failed));
}

int32_t SimLegacyFacade::GetShowName(SimSlotId slot, SimLegacyCallerRef caller, const SimSlotCatalog &catalog,
    SimLegacyPrimaryHostPort &host, std::u16string &name, const std::function<bool(SimSlotId)> &hasCard,
    const std::function<std::optional<SimAccountView>()> &read)
{
    if (!host.IsSystemCaller(caller)) { return host.PrimaryError(SimLegacyPrimaryError::NonSystemCaller); }
    if (!host.CanGetTelephonyState(caller)) { return host.PrimaryError(SimLegacyPrimaryError::PermissionDenied); }
    if (!host.SupportsPrimarySlot(slot)) { return host.PrimaryError(SimLegacyPrimaryError::InvalidSlot); }
    if (!catalog.Find(slot)) { return host.PrimaryError(SimLegacyPrimaryError::Unavailable); }
    if (!hasCard(slot)) { return host.PrimaryError(SimLegacyPrimaryError::NoCard); }
    const auto account = read();
    if (!account) { return host.PrimaryError(SimLegacyPrimaryError::NoCard); }
    name = account->simDisplayName_;
    return 0;
}
} // namespace OHOS::Telephony::MultiSim
