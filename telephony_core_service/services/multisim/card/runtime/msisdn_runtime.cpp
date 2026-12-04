/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#include "card/runtime/msisdn_runtime.h"

namespace OHOS::Telephony::MultiSim {
MsisdnRuntime::MsisdnRuntime(CardObservationRuntime &card, CardCommandTransport &transport,
    MsisdnPlatformPort &platform) : card_(card), transport_(transport), platform_(platform) {}

std::optional<CardNumberView> MsisdnRuntime::ReadMsisdnCache(const SessionRef &session) const
{
    if (!card_.StillCurrent(session)) { return std::nullopt; }
    const auto view = platform_.ReadCachedNumber(session);
    return view && view->session == session && card_.StillCurrent(session) ? view : std::nullopt;
}

void MsisdnRuntime::WriteMsisdn(const MsisdnWriteRequest &request)
{
    std::vector<ResourceKey> resources;
    if (const auto key = platform_.ResourceFor(request.session.application.slot)) {
        resources.push_back(*key);
    }
    transport_.Submit({request.step, request.session, std::move(resources), EffectRequirement::VerifyWriteEffect},
        [&](const CardCommandTicket &ticket) {
            return platform_.SubmitNumberWrite(ticket, request.alphaTag, request.number);
        }, {
            [this, written = CardNumberView {request.session, request.number, request.alphaTag}] {
                if (card_.StillCurrent(written.session)) { platform_.AcceptWrittenNumber(written); }
                return true;
            },
            [this](const CardCommandEvidence &evidence, const CardCommandDelivery &delivery) {
                const auto &ticket = evidence.ticket;
                const MsisdnWriteResult result {ticket.step, ticket.session, delivery.effect,
                    delivery.isInitialResultDelivery && evidence.legacyWaitSucceeded &&
                        delivery.effect == EffectKnowledge::ConfirmedApplied};
                if (delivery.isInitialResultDelivery) {
                    sink_->AcceptMsisdnResult(result);
                } else {
                    sink_->AcceptLateEvidence(result);
                }
                return true;
            }
        });
}
} // namespace OHOS::Telephony::MultiSim
