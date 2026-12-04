/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#include "infrastructure/compatibility/api/legacy_sim_facade.h"

namespace OHOS::Telephony::MultiSim {
int32_t SimLegacyFacade::SetPrimarySlotId(SimSlotId slot, SimLegacyCallerRef caller, const SimSlotCatalog &catalog,
    SimLegacyPrimaryHostPort &host, const SimPrimaryTopologyPort &topology, SimLegacyCompletion &completion,
    const std::function<bool(SimSlotId)> &hasVerifiedCard,
    const std::function<PrimaryStart(const SimSwitchPrimaryCommand &)> &issue,
    const std::function<bool(SimRequestId, uint64_t)> &timeout)
{
    if (!host.IsSystemCaller(caller)) { return host.PrimaryError(SimLegacyPrimaryError::NonSystemCaller); }
    if (!host.CanSetTelephonyState(caller)) { return host.PrimaryError(SimLegacyPrimaryError::PermissionDenied); }
    if (!host.SupportsPrimarySlot(slot) || !catalog.Find(slot)) {
        return host.PrimaryError(SimLegacyPrimaryError::InvalidSlot);
    }
    if (!hasVerifiedCard(slot)) { return host.PrimaryError(SimLegacyPrimaryError::NoCard); }
    const auto target = topology.ReadPrimaryTarget(slot);
    if (!target || !target->simActive_) { return host.PrimaryError(SimLegacyPrimaryError::InvalidSlot); }

    const auto waiter = completion.RetainRoleWaiter();
    if (!waiter) { return host.PrimaryError(SimLegacyPrimaryError::Failed); }
    const auto started = issue({{slot}, true, {SimSynchronousCompletionRoute {*waiter}, true},
        std::nullopt, target->simBinding_});
    if (timeout && started.simWaitMilliseconds_ &&
        !completion.AwaitPrimaryResult(*waiter, started.simWaitMilliseconds_) &&
        !timeout(started.simRequest_, *started.simWaitMilliseconds_)) {
        // The device or Store result won the original deadline. Its publication can still be running.
        (void)completion.AwaitPrimaryResult(*waiter, std::nullopt);
    }
    const auto result = completion.TakeRoleResult(*waiter);
    if (!result || *result == -1) { return host.PrimaryError(SimLegacyPrimaryError::Failed); }
    return *result;
}

int32_t SimLegacyFacade::SetDefaultCellularDataSlotId(SimSlotId slot, SimLegacyCallerRef caller, const SimSlotCatalog &catalog,
    SimLegacyPrimaryHostPort &host, const SimPrimaryTopologyPort &topology, SimLegacyCompletion &completion,
    SimAssignmentService &assignment, const std::function<bool(SimSlotId)> &hasVerifiedCard)
{
    if (!host.IsSystemCaller(caller)) { return host.PrimaryError(SimLegacyPrimaryError::NonSystemCaller); }
    if (!host.CanSetTelephonyState(caller)) { return host.PrimaryError(SimLegacyPrimaryError::PermissionDenied); }
    if (!catalog.Find(slot) || !hasVerifiedCard(slot)) { return host.PrimaryError(SimLegacyPrimaryError::NoCard); }
    const auto target = topology.ReadPrimaryTarget(slot);
    if (!target || !target->simActive_) { return host.PrimaryError(SimLegacyPrimaryError::InvalidSlot); }

    const auto waiter = completion.RetainRoleWaiter();
    if (!waiter) { return host.PrimaryError(SimLegacyPrimaryError::Failed); }
    SetLegacyDefaultData(assignment, target->simBinding_, {SimSynchronousCompletionRoute {*waiter}, true});
    const auto result = completion.TakeRoleResult(*waiter);
    return !result || *result == -1 ? host.PrimaryError(SimLegacyPrimaryError::Failed) : *result;
}

int32_t SimLegacyFacade::SetDefaultCallMessageRole(SimDefaultRole role, SimSlotId slot, SimLegacyCallerRef caller,
    const SimSlotCatalog &catalog, SimLegacyPrimaryHostPort &host, const SimPrimaryTopologyPort &topology,
    SimLegacyCompletion &completion, SimAssignmentService &assignment, const std::function<bool(SimSlotId)> &hasVerifiedCard)
{
    if (!host.IsSystemCaller(caller)) { return host.PrimaryError(SimLegacyPrimaryError::NonSystemCaller); }
    if (!host.CanSetTelephonyState(caller)) { return host.PrimaryError(SimLegacyPrimaryError::PermissionDenied); }
    std::optional<SimBindingRef> binding;
    if (slot.simLegacySlotId_ != -1) {
        if (!catalog.Find(slot) || (role == SimDefaultRole::Voice && !host.SupportsPrimarySlot(slot))) {
            return host.PrimaryError(SimLegacyPrimaryError::InvalidSlot);
        }
        if (!hasVerifiedCard(slot)) { return host.PrimaryError(SimLegacyPrimaryError::NoCard); }
        const auto facts = topology.ReadPrimaryTarget(slot);
        if (!facts || !facts->simActive_) { return host.PrimaryError(SimLegacyPrimaryError::InactiveCard); }
        binding = facts->simBinding_;
    }

    const auto waiter = completion.RetainRoleWaiter();
    if (!waiter) { return host.PrimaryError(SimLegacyPrimaryError::Failed); }
    SetLegacyDefaultCallMessage(assignment, {role,
        binding ? std::make_optional(binding->simSubscription_) : std::nullopt, slot}, binding,
        {SimSynchronousCompletionRoute {*waiter}, true});
    const auto result = static_cast<SimLegacyRoleResult>(completion.TakeRoleResult(*waiter).value_or(-1));
    switch (result) {
        case SimLegacyRoleResult::Success: return 0;
        case SimLegacyRoleResult::StoreFailed: return host.PrimaryError(SimLegacyPrimaryError::DatabaseWriteFailed);
        case SimLegacyRoleResult::PublicationFailed: return host.PrimaryError(SimLegacyPrimaryError::BroadcastFailed);
        case SimLegacyRoleResult::Failed: return host.PrimaryError(SimLegacyPrimaryError::Failed);
    }
    return host.PrimaryError(SimLegacyPrimaryError::Failed);
}
} // namespace OHOS::Telephony::MultiSim
