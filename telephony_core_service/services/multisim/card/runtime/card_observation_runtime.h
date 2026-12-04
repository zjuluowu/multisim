/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_CARD_OBSERVATION_RUNTIME_H
#define OHOS_TELEPHONY_MULTISIM_CARD_OBSERVATION_RUNTIME_H

#include <functional>
#include <mutex>
#include "account/discovery/card_observation_port.h"
#include "card/state/session_registry.h"
#include "infrastructure/assembly/slot_catalog.h"

namespace OHOS::Telephony::MultiSim {
// Verified input comes from the card source. R translates its application generation to an instance session.
class SimCardObservationRuntime final {
public:
    SimCardObservationRuntime(const SimSlotCatalog &catalog, SimSessionRegistry &sessions,
        SimCardObservationSink &sink, SimRuntimeEpoch epoch);
    std::optional<SimSessionRef> ObserveCardApplication(const SimCardApplicationTarget &application, uint64_t generation);
    std::optional<SimSessionRef> ObserveVerifiedCard(const SimCardApplicationTarget &application, uint64_t generation,
        const std::string &iccid);
    bool StillCurrent(const SimSessionRef &session);
    std::optional<SimSessionRef> ReadCurrentApplication(const SimCardApplicationTarget &application);
    bool ObservePinLocked(const SimSessionRef &session);
    std::optional<bool> AcceptPinUnlock(const SimSessionRef &session);
    std::optional<SimCardLockState> ReadLockState(const SimSessionRef &session);
    // Only register local responsibilities here. The callback cannot invoke the platform or deliver results.
    bool WithCurrentApplication(const SimSessionRef &session, const std::function<bool()> &commit);
    bool PublishRecordIdentity(const SimSessionRef &session, const std::string &full, const std::string &decimal,
        const std::function<bool(bool accepted, std::optional<uint64_t> sequence)> &commit);
    bool RefreshRecordIdentity(const SimSessionRef &session,
        const std::function<bool(std::optional<uint64_t> &sequence)> &refresh);
    bool HasVerifiedCard(SimSlotId slot);
    bool InvalidateVerifiedCard(const SimSessionRef &session);
private:
    bool AcceptApplication(const SimSessionRef &session);
    const SimSlotCatalog &simSlotCatalog_;
    SimSessionRegistry &simSessionRegistry_;
    SimCardObservationSink &simResultSink_;
    const SimRuntimeEpoch simRuntimeEpoch_;
    std::mutex simStateMutex_;
    uint64_t simSequence_ {1}; // Startup seed uses sequence 1.
};
} // namespace OHOS::Telephony::MultiSim
#endif
