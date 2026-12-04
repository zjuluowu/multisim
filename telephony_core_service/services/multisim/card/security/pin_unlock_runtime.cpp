/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#include "card/security/pin_unlock_runtime.h"


namespace OHOS::Telephony::MultiSim {
PinUnlockRuntime::PinUnlockRuntime(CardObservationRuntime &card, CardCommandTransport &transport,
    PinIoPort &io, PinCompletionPort &completion)
    : card_(card), transport_(transport), io_(io), completion_(completion) {}

void PinUnlockRuntime::Unlock(SlotId slot, const std::u16string &pin, CompletionId callback)
{
    UnlockCard(slot, callback, CardCommandKind::UnlockPin, PinCredentialKind::PinEnable, pin,
        [&](const CardCommandTicket &ticket) {
        return io_.SubmitUnlockPin(ticket, pin);
    });
}

void PinUnlockRuntime::UnlockPuk(
    SlotId slot, const std::u16string &newPin, const std::u16string &puk, CompletionId callback)
{
    UnlockCard(slot, callback, CardCommandKind::UnlockPuk, PinCredentialKind::PinAlter, newPin,
        [&](const CardCommandTicket &ticket) {
        return io_.SubmitUnlockPuk(ticket, puk, newPin);
    });
}

void PinUnlockRuntime::UnlockCard(SlotId slot, CompletionId callback, CardCommandKind kind,
    PinCredentialKind credentialKind, const std::u16string &credential,
    const CardCommandTransport::Handoff &handoff)
{
    const auto route = io_.ResolvePinRoute(slot);
    const auto *failure = std::get_if<PinRouteFailure>(&route);
    if (failure) {
        completion_.CompletePin(callback,
            {*failure == PinRouteFailure::NoCard ? PinReplyStatus::NoCard : PinReplyStatus::Unavailable, 0});
        return;
    }
    const auto *resolvedRoute = std::get_if<PinIoRoute>(&route);
    if (!resolvedRoute) {
        completion_.CompletePin(callback, {PinReplyStatus::Unavailable, 0});
        return;
    }
    const auto &resolved = *resolvedRoute;
    if (!(resolved.application.slot == slot)) {
        completion_.CompletePin(callback, {PinReplyStatus::Unavailable, 0});
        return;
    }
    const auto session = card_.ReadCurrentApplication(resolved.application);
    const auto step = session ? transport_.BeginLocalRequest(*session, {CallbackCompletionRoute {callback}, false}) :
        std::nullopt;
    if (!step) {
        completion_.CompletePin(callback, {PinReplyStatus::Unavailable, 0});
        return;
    }
    transport_.Submit({*step, *session, std::move(resolved.resources), EffectRequirement::VerifyWriteEffect,
        {}, kind}, handoff, {{}, [this, step = *step, session = *session, callback,
            credentialKind, credential](const CardCommandEvidence &reply,
            const CardCommandDelivery &delivery) {
            transport_.CloseLocalRequest(step, delivery.effect, delivery.isTransportSettled);
            if (!delivery.isInitialResultDelivery) {
                return true;
            }
            PinReply result {PinReplyStatus::Failed, 0};
            const auto *device = std::get_if<PinReply>(&reply.response);
            if (device && device->status == PinReplyStatus::TimedOut) {
                result.status = PinReplyStatus::TimedOut;
            } else if (delivery.isTransportSettled && device) {
                if (device->status == PinReplyStatus::Unlocked &&
                    delivery.effect == EffectKnowledge::ConfirmedApplied) {
                    if (const auto changed = card_.AcceptPinUnlock(session)) {
                        result = *device;
                        if (*changed) {
                            completion_.PublishPinStateChange(session);
                            completion_.PublishSuccessfulPinCredential(session, credentialKind, credential);
                        }
                    }
                } else if (device->status == PinReplyStatus::Incorrect &&
                    delivery.effect == EffectKnowledge::ConfirmedNotApplied && card_.StillCurrent(session)) {
                    result = *device;
                }
            }
            completion_.CompletePin(callback, result);
            return true;
        }});
}
} // namespace OHOS::Telephony::MultiSim
