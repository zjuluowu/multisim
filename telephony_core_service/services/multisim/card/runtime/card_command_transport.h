/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_CARD_COMMAND_TRANSPORT_H
#define OHOS_TELEPHONY_MULTISIM_CARD_COMMAND_TRANSPORT_H

#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include "card/runtime/card_observation_runtime.h"
#include "card/security/pin_requests.h"
#include "device/resource/resource_barrier.h"
#include "infrastructure/request/runtime_operation_store.h"

namespace OHOS::Telephony::MultiSim {
enum class SimCardCommandKind {
    WriteMsisdn, ReadIccid, UnlockPin, ReadGid1, UnlockPuk, ReadImsi
};

struct SimCardCommandTicket {
    SimStepRef simStep_;
    SimSessionRef simSession_;
    uint64_t simFence_;
    SimCardCommandKind simKind_ {SimCardCommandKind::WriteMsisdn};
    bool operator==(const SimCardCommandTicket &other) const
    { return simStep_ == other.simStep_ && simSession_ == other.simSession_ && simFence_ == other.simFence_ && simKind_ == other.simKind_; }
};

struct SimCardCommandEvidence {
    SimCardCommandTicket simTicket_;
    SimEffectKnowledge simEffect_;
    bool simCommandEnded_;
    bool simResourceReusable_;
    bool simLegacyWaitSucceeded_;
    bool simCurrentStateVerified_ {false};
    std::variant<std::monostate, std::string, SimPinReply> simResponse_ {};
};

struct SimCardCommandExecution {
    SimStepRef simStep_;
    SimSessionRef simSession_;
    std::vector<SimResourceKey> simResources_;
    SimEffectRequirement simEffectRequirement_;
    std::function<bool()> simScopeCurrent_ {};
    SimCardCommandKind simKind_ {SimCardCommandKind::WriteMsisdn};
};

struct SimCardCommandDelivery {
    SimEffectKnowledge simEffect_;
    bool simIsInitialResultDelivery_;
    bool simIsTransportSettled_;
};

struct SimCardCommandHandlers {
    std::function<bool()> simProjectApplied_;
    std::function<bool(const SimCardCommandEvidence &, const SimCardCommandDelivery &)> simDeliver_;
};
enum class SimCardCommandHandoffDisposition { ConfirmedNotSent, HandoffAccepted, HandoffUnknown };
struct SimCardCommandHandoffResult {
    SimCardCommandHandoffDisposition simDisposition_;
    SimCardCommandHandoffResult(bool accepted)
        : simDisposition_(accepted ? SimCardCommandHandoffDisposition::HandoffAccepted :
            SimCardCommandHandoffDisposition::ConfirmedNotSent) {}
    explicit SimCardCommandHandoffResult(SimCardCommandHandoffDisposition value) : simDisposition_(value) {}
};

// One card transport owns association and resource responsibility. Each capability
// supplies its own business projection and completion for the original command.
class SimCardCommandTransport final {
public:
    SimCardCommandTransport(SimCardObservationRuntime &card, SimResourceBarrier &resources, SimRuntimeEpoch epoch);
    std::optional<SimStepRef> BeginLocalRequest(const SimSessionRef &session,
        SimCompletionPlan completion = {SimInternalCompletionRoute {{0}}, false});
    std::optional<SimStepRef> AdvanceLocalRequest(const SimStepRef &original);
    void CloseLocalRequest(const SimStepRef &original, SimEffectKnowledge evidence, bool transportEnded);
    void SealLocalCommands();
    using Handoff = std::function<SimCardCommandHandoffResult(const SimCardCommandTicket &)>;
    void Submit(const SimCardCommandExecution &execution, const Handoff &handoff, SimCardCommandHandlers handlers);
    bool AcceptEvidence(const SimCardCommandEvidence &evidence);
    bool HasPending() const;
    struct CloseEffect {
        SimCardCommandTicket simOriginal_;
        std::vector<SimResourceKey> simResources_;
        SimEffectKnowledge simEffect_;
        bool simSubmitting_;
        bool simDelivering_;
        bool simBusinessResultOffered_;
        bool simQuarantined_;
    };
    std::vector<CloseEffect> ReadCloseEffects() const;
private:
    struct Pending {
        SimCardCommandTicket simTicket_;
        SimResourceLease simLease_;
        std::shared_ptr<const SimCardCommandHandlers> simHandlers_;
        bool simSubmitting_ {true};
        bool simDelivering_ {false};
        bool simDelivered_ {false};
        bool simQuarantined_ {false};
        SimEffectKnowledge simEffect_ {SimEffectKnowledge::Unknown};
        std::vector<SimCardCommandEvidence> simEvidence_;
        bool simContradictoryEvidence_ {false};
    };
    void DrainEvidence(SimRequestId request);
    SimCardObservationRuntime &simCardObservationRuntime_;
    SimResourceBarrier &simResourceBarrier_;
    mutable std::mutex simStateMutex_;
    std::map<SimRequestId, Pending> simPending_;
    SimRuntimeOperationStore simLocalCommandOperationStore_;
    bool simIsAcceptingLocalCommands_ {true};
};
} // namespace OHOS::Telephony::MultiSim
#endif
