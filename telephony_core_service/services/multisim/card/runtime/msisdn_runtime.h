/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_MSISDN_RUNTIME_H
#define OHOS_TELEPHONY_MULTISIM_MSISDN_RUNTIME_H

#include "account/number/show_number_runtime_port.h"
#include "card/runtime/card_command_transport.h"

namespace OHOS::Telephony::MultiSim {
using SimMsisdnTransportTicket = SimCardCommandTicket;
using SimMsisdnTransportEvidence = SimCardCommandEvidence;

class SimMsisdnPlatformPort {
public:
    virtual ~SimMsisdnPlatformPort() = default;
    // Physical domain and card protocol are supplied by the installed records/transport bridge.
    virtual std::optional<SimResourceKey> ResourceFor(SimSlotId slot) const = 0;
    virtual std::optional<SimCardNumberView> ReadCachedNumber(const SimSessionRef &session) const = 0;
    // The bridge hands off only to this original session and returns false only if it proved no send.
    // It returns evidence through the module ingress, including the original ticket on timeout.
    // Publish into the one records cache for the original session. The bridge must reject
    // an invalidated session at its cache commit point.
    virtual void AcceptWrittenNumber(const SimCardNumberView &view) = 0;
    virtual bool SubmitNumberWrite(const SimMsisdnTransportTicket &, const std::u16string &alphaTag,
        const std::u16string &number) = 0;
};
// The number slice of SimCardRuntime. Uses H's session and physical-resource authorities.
class SimMsisdnRuntime final : public SimShowNumberRuntimePort {
public:
    SimMsisdnRuntime(SimCardObservationRuntime &card, SimCardCommandTransport &transport, SimMsisdnPlatformPort &platform);
    void BindNumberSink(SimMsisdnResultSink &sink) { simResultSink_ = &sink; }
    std::optional<SimCardNumberView> ReadMsisdnCache(const SimSessionRef &session) const override;
    void WriteMsisdn(const SimMsisdnWriteRequest &request) override;
private:
    SimCardObservationRuntime &simCardObservationRuntime_;
    SimCardCommandTransport &simCommandTransport_;
    SimMsisdnPlatformPort &simPlatformPort_;
    SimMsisdnResultSink *simResultSink_ {nullptr};
};
} // namespace OHOS::Telephony::MultiSim
#endif
