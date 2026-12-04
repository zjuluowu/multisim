/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_PIN_UNLOCK_RUNTIME_H
#define OHOS_TELEPHONY_MULTISIM_PIN_UNLOCK_RUNTIME_H

#include "card/runtime/card_command_transport.h"
#include <variant>

namespace OHOS::Telephony::MultiSim {
struct SimPinIoRoute {
    SimCardApplicationTarget simApplication_;
    std::vector<SimResourceKey> simResources_;
};
enum class SimPinRouteFailure { NoCard, Unavailable };
using SimPinRouteResult = std::variant<SimPinIoRoute, SimPinRouteFailure>;

class SimPinIoPort {
public:
    virtual ~SimPinIoPort() = default;
    virtual std::vector<SimResourceKey> InitialResources() const = 0;
    virtual SimPinRouteResult ResolvePinRoute(SimSlotId slot) = 0;
    // Reply evidence (including wait expiration) is delivered to the original ticket.
    // False proves the command did not enter transport.
    virtual bool SubmitUnlockPin(const SimCardCommandTicket &ticket, const std::u16string &pin) = 0;
    virtual bool SubmitUnlockPuk(
        const SimCardCommandTicket &ticket, const std::u16string &puk, const std::u16string &newPin) = 0;
};

class SimPinUnlockRuntime final {
public:
    SimPinUnlockRuntime(SimCardObservationRuntime &card, SimCardCommandTransport &transport,
        SimPinIoPort &io, SimPinCompletionPort &completion);
    void Unlock(SimSlotId slot, const std::u16string &pin, SimCompletionId callback);
    void UnlockPuk(SimSlotId slot, const std::u16string &newPin, const std::u16string &puk, SimCompletionId callback);
private:
    void UnlockCard(SimSlotId slot, SimCompletionId callback, SimCardCommandKind kind,
        SimPinCredentialKind credentialKind, const std::u16string &credential,
        const SimCardCommandTransport::Handoff &handoff);
    SimCardObservationRuntime &simCardObservationRuntime_;
    SimCardCommandTransport &simCommandTransport_;
    SimPinIoPort &simCardIoPort_;
    SimPinCompletionPort &simCompletionPort_;
};
} // namespace OHOS::Telephony::MultiSim
#endif
