/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#include "card/runtime/msisdn_runtime.h"

namespace OHOS::Telephony::MultiSim {
SimMsisdnRuntime::SimMsisdnRuntime(SimCardObservationRuntime &card, SimCardCommandTransport &transport,
    SimMsisdnPlatformPort &platform) : simCardObservationRuntime_(card), simCommandTransport_(transport), simPlatformPort_(platform) {}

std::optional<SimCardNumberView> SimMsisdnRuntime::ReadMsisdnCache(const SimSessionRef &session) const
{
    if (!simCardObservationRuntime_.StillCurrent(session)) { return std::nullopt; }
    const auto view = simPlatformPort_.ReadCachedNumber(session);
    return view && view->simSession_ == session && simCardObservationRuntime_.StillCurrent(session) ?
        view : std::nullopt;
}

void SimMsisdnRuntime::WriteMsisdn(const SimMsisdnWriteRequest &request)
{
    std::vector<SimResourceKey> resources;
    if (const auto key = simPlatformPort_.ResourceFor(request.simSession_.simApplication_.simSlot_)) {
        resources.push_back(*key);
    }
    simCommandTransport_.Submit({request.simStep_, request.simSession_, std::move(resources), SimEffectRequirement::VerifyWriteEffect},
        [&](const SimCardCommandTicket &ticket) {
            return simPlatformPort_.SubmitNumberWrite(ticket, request.simAlphaTag_, request.simNumber_);
        }, {
            [this, written = SimCardNumberView {request.simSession_, request.simNumber_, request.simAlphaTag_}] {
                if (simCardObservationRuntime_.StillCurrent(written.simSession_)) { simPlatformPort_.AcceptWrittenNumber(written); }
                return true;
            },
            [this](const SimCardCommandEvidence &evidence, const SimCardCommandDelivery &delivery) {
                const auto &ticket = evidence.simTicket_;
                const SimMsisdnWriteResult result {ticket.simStep_, ticket.simSession_, delivery.simEffect_,
                    delivery.simIsInitialResultDelivery_ && evidence.simLegacyWaitSucceeded_ &&
                        delivery.simEffect_ == SimEffectKnowledge::ConfirmedApplied};
                if (delivery.simIsInitialResultDelivery_) {
                    simResultSink_->AcceptMsisdnResult(result);
                } else {
                    simResultSink_->AcceptLateEvidence(result);
                }
                return true;
            }
        });
}
} // namespace OHOS::Telephony::MultiSim
