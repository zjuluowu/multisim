/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#include "infrastructure/compatibility/api/legacy_sim_facade.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Preserves legacy validation, synchronous waiting, timeout handling, and result mapping for Primary changes.
 *
 * The initial wait may expire, but a deadline alone is not proof that the device command was absent or completed.
 * If timeout reconciliation does not claim the effect, the call waits without a bound for the original owner result.
 */
int32_t SimLegacyFacade::SetPrimarySlotId(SimSlotId slot, std::optional<SimLegacyCallerRef> caller, bool isUserSet,
    const SimSlotCatalog &catalog, SimLegacyPrimaryHostPort &host, const SimPrimaryTopologyPort &topology,
    SimLegacyCompletion &completion,
    const std::function<bool(SimSlotId)> &hasVerifiedCard,
    const std::function<PrimaryStart(const SimSwitchPrimaryCommand &)> &issue,
    const std::function<bool(SimRequestId, uint64_t)> &timeout)
{
    if (caller && !host.IsSystemCaller(*caller)) {
        return host.PrimaryError(SimLegacyPrimaryError::NonSystemCaller);
    }
    if (caller && !host.CanSetTelephonyState(*caller)) {
        return host.PrimaryError(SimLegacyPrimaryError::PermissionDenied);
    }
    if ((caller && !host.SupportsPrimarySlot(slot)) || !catalog.Find(slot)) {
        return host.PrimaryError(SimLegacyPrimaryError::InvalidSlot);
    }
    // Legacy Controller checks card presence again after Core's preference write.
    if (!hasVerifiedCard(slot)) {
        return host.PrimaryError(SimLegacyPrimaryError::NoCard);
    }
    const auto target = topology.ReadPrimaryTarget(slot);
    if (!target || !target->simActive_) {
        return host.PrimaryError(caller ? SimLegacyPrimaryError::InvalidSlot : SimLegacyPrimaryError::NoCard);
    }

    const auto waiter = completion.RetainRoleWaiter();
    if (!waiter) { return host.PrimaryError(SimLegacyPrimaryError::Failed); }
    // A trusted Manager caller has already handled any user-preference write.
    const auto preferenceWrite = caller ?
        SimPrimaryPreferenceWrite::ASSIGNMENT : SimPrimaryPreferenceWrite::CALLER_OWNED;
    const auto started = issue({{slot}, isUserSet, {SimSynchronousCompletionRoute {*waiter}, true},
        std::nullopt, target->simBinding_, preferenceWrite});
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

/**
 * @brief Preserves the legacy default-data validation and synchronous completion route.
 * @return Original integer result from Assignment, with unavailable completion mapped to failure.
 */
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

/**
 * @brief Sets a legacy Voice or SMS role and maps the Target result to the original error categories.
 *
 * The special slot value -1 selects the historical no-default route without
 * requiring a current binding. Other values must resolve to an active binding.
 *
 * @param[in] role Voice or SMS role to update.
 * @param[in] slot Requested slot, or -1 for the legacy no-default route.
 * @param[in] caller Identity and token used for legacy permission checks.
 * @param[in] catalog Installed-slot view used to validate a concrete slot.
 * @param[in,out] host Legacy permission checker and error-code mapper.
 * @param[in] topology Port that resolves the current Account binding for a slot.
 * @param[in,out] completion Owns the temporary waiter and supplies the final role result.
 * @param[in,out] assignment Assignment Owner that receives the admitted role request.
 * @param[in] hasVerifiedCard Predicate for an inserted and verified physical card.
 * @return Zero on success; otherwise the mapped legacy validation, Store, broadcast,
 *         or generic failure result.
 */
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
