/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_PIN_UNLOCK_RUNTIME_H
#define OHOS_TELEPHONY_MULTISIM_PIN_UNLOCK_RUNTIME_H

#include "card/runtime/card_command_transport.h"
#include <variant>

namespace OHOS::Telephony::MultiSim {
struct PinIoRoute {
    CardApplicationTarget application;
    std::vector<ResourceKey> resources;
};
enum class PinRouteFailure { NoCard, Unavailable };
using PinRouteResult = std::variant<PinIoRoute, PinRouteFailure>;

class PinIoPort {
public:
    virtual ~PinIoPort() = default;
    virtual std::vector<ResourceKey> InitialResources() const = 0;
    virtual PinRouteResult ResolvePinRoute(SlotId slot) = 0;
    // Reply evidence (including wait expiration) is delivered to the original ticket.
    // False proves the command did not enter transport.
    virtual bool SubmitUnlockPin(const CardCommandTicket &ticket, const std::u16string &pin) = 0;
    virtual bool SubmitUnlockPuk(
        const CardCommandTicket &ticket, const std::u16string &puk, const std::u16string &newPin) = 0;
};

class PinUnlockRuntime final {
public:
    PinUnlockRuntime(CardObservationRuntime &card, CardCommandTransport &transport,
        PinIoPort &io, PinCompletionPort &completion);
    void Unlock(SlotId slot, const std::u16string &pin, CompletionId callback);
    void UnlockPuk(SlotId slot, const std::u16string &newPin, const std::u16string &puk, CompletionId callback);
private:
    void UnlockCard(SlotId slot, CompletionId callback, CardCommandKind kind,
        PinCredentialKind credentialKind, const std::u16string &credential,
        const CardCommandTransport::Handoff &handoff);
    CardObservationRuntime &card_;
    CardCommandTransport &transport_;
    PinIoPort &io_;
    PinCompletionPort &completion_;
};
} // namespace OHOS::Telephony::MultiSim
#endif
