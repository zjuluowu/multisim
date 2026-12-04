/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0 (the "License");
 */
#ifndef OHOS_TELEPHONY_MULTISIM_ASSEMBLY_PRIMARY_HOST_LIFECYCLE_H
#define OHOS_TELEPHONY_MULTISIM_ASSEMBLY_PRIMARY_HOST_LIFECYCLE_H

#include <mutex>
#include "device/resource/resource_radio_runtime.h"
#include "infrastructure/request/runtime_operation_store.h"
#include "role_assignment/assignment_service.h"

namespace OHOS::Telephony::MultiSim {
// Narrow H-side Host coordinator for the already-implemented Primary A/R slice.
// It does not own Core, shared RIL, public Manager API, or device shutdown.
class SimPrimaryHostLifecycle final {
public:
    enum class DrainResult { Drained, CallbacksStillInFlight, DeviceEffectsUnresolved, BusinessEffectsUnresolved };
    SimPrimaryHostLifecycle(const std::shared_ptr<SimAssignmentService> &assignment, SimResourceRadioRuntime &radio,
        SimRetrySchedulerPort &scheduler, const std::shared_ptr<SimRadioOwnerDispatchPort> &ownerDispatch);
    DrainResult StopAcceptingAndDrain();
    bool IsStopped() const;
private:
    friend class SimModule;
    struct CloseObservation {
        DrainResult simResult_;
        SimRetrySchedulerAudit simScheduler_ {};
        uint64_t simRadioOwnerActivity_ {0};
        bool SameActivity(const CloseObservation &other) const;
    };
    CloseObservation ObserveClose();

    std::weak_ptr<SimAssignmentService> simAssignmentService_;
    SimResourceRadioRuntime &simRadioPort_;
    SimRetrySchedulerPort &simRetrySchedulerPort_;
    std::weak_ptr<SimRadioOwnerDispatchPort> simLifecycleOwnerDispatchPort_;
    struct State {
        std::mutex simMutex_;
        bool simSealsComplete_ {false};
        bool simClosePosted_ {false};
        bool simOwnerSealRunning_ {false};
        bool simGateSealStarted_ {false};
        bool simSchedulerSealed_ {false};
        bool simGatesSealed_ {false};
        bool simStopped_ {false};
    };
    std::shared_ptr<State> simLifecycleState_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSEMBLY_PRIMARY_HOST_LIFECYCLE_H
