/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0 (the "License");
 */
#ifndef OHOS_TELEPHONY_MULTISIM_DEVICE_RESOURCE_RESOURCE_RADIO_RUNTIME_H
#define OHOS_TELEPHONY_MULTISIM_DEVICE_RESOURCE_RESOURCE_RADIO_RUNTIME_H

#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <tuple>
#include <variant>
#include <vector>
#include "device/resource/resource_barrier.h"
#include "role_assignment/primary/radio_execution_port.h"

namespace OHOS::Telephony::MultiSim {
// R-owned adapter. A decides business; this class only acquires the complete
// physical-resource set, associates one transport token per command, and accepts
// device end/reuse evidence before forwarding a business result.
class SimResourceRadioRuntime final : public SimRadioExecutionPort {
public:
    enum class Mode { ObserveOnly, Execute };
    SimResourceRadioRuntime(SimResourceBarrier &barrier, SimRadioPlatformPort &platform,
        std::vector<SimResourceKey> primaryResources, Mode mode);
    void BindResultSink(const std::shared_ptr<SimRadioResultSink> &sink) { simResultSink_ = sink; }
    void BindOwnerDispatch(const std::shared_ptr<SimRadioOwnerDispatchPort> &dispatch) { simRadioOwnerDispatchPort_ = dispatch; }
    bool Initialize(const SimResourceKey &key, const SimInitialRecoveryEvidence &evidence);
    SimPrimaryRadioObservation ReadPrimaryRadioObservation(SimSlotId slot) const override;
    SimRadioSubmitDisposition SwitchPrimaryRadio(const SimRadioSwitchRequest &request,
        const SimRadioSendQualification &qualify) override;
    void EndLegacySenseSwitch(const SimStepRef &owner, const SimRadioDomainId &domain) override;
    void AcknowledgeCompletedProtocolRound(const SimStepRef &original, uint32_t protocolSession) override;
    bool AcceptDeviceResult(const SimRadioDeviceResult &deviceResult);
    bool Recover(const SimStepRef &original, const SimRecoveryEvidence &evidence);
    bool RecoverProtocolRound(const SimRadioProtocolRoundRecovery &evidence);
    // Closes new admission and reports whether existing device and Owner delivery
    // responsibilities are drained at this observation.
    bool StopAcceptingAndObserveDrained();
    std::optional<bool> StopAcceptingAndObserveCloseGate();
    bool OwnerCallbacksDrained(uint64_t *observedActivity = nullptr) const;
    bool FlushOwnerDeliveries();
    bool DeviceResourcesDrained() const;
    bool HasCompletedProtocolReceipts() const;
    std::optional<SimResourceState> ReadResourceState(const SimResourceKey &key) const;
    size_t SubmittedCommands() const;
    size_t RejectedStaleResults() const;
    std::optional<int32_t> ReadTransportSerial(uint64_t token) const;
    struct PendingDeviceWork {
        SimResourceLease simLease_;
        SimStepRef simCurrent_;
        uint32_t simProtocolSession_;
        std::vector<SimRadioProtocolMember> simMembers_;
        std::vector<uint64_t> simTransmissions_;
        bool simQuarantined_;
    };
    struct PendingOwnerWork {
        SimStepRef simOriginal_;
        std::optional<SimSlotId> simMember_;
        uint32_t simProtocolSession_;
        bool simLate_;
    };
    struct CloseReceipt {
        uint64_t simOwnerActivity_;
        size_t simOwnerFrames_;
        std::vector<PendingDeviceWork> simDevice_;
        std::vector<SimStepRef> simEndedRounds_;
        std::vector<PendingOwnerWork> simOwner_;
    };
    CloseReceipt ReadCloseReceipt() const;
private:
    // Holds the receipt responsibility across the R-to-Owner transfer, including
    // the interval before the dispatcher accepts the callback.
    class OwnerDeliveryFrame {
    public:
        explicit OwnerDeliveryFrame(SimResourceRadioRuntime &owner) : simRuntimeOwner_(owner) {}
        ~OwnerDeliveryFrame();
        void Begin(); // Called under R's lock, before the current receipt source is retired.
        OwnerDeliveryFrame(const OwnerDeliveryFrame &) = delete;
        OwnerDeliveryFrame &operator=(const OwnerDeliveryFrame &) = delete;
    private:
        SimResourceRadioRuntime &simRuntimeOwner_;
        bool simIsActive_ {false};
    };
    struct Group {
        SimResourceLease simLease_;
        SimRadioSwitchRequest simFirst_;
        uint32_t simExpected_;
        std::vector<SimRadioSwitchResult> simAccepted_;
        std::vector<SimRadioSwitchResult> simRecovered_;
        std::set<int32_t> simAdmittedMembers_;
        std::set<int32_t> simAcceptedMembers_;
        std::set<uint64_t> simSubmittedTransmissions_;
        std::set<uint64_t> simRecoveredTransmissions_;
        bool simQuarantined_ {false};
        bool simSent_ {false};
        uint32_t simSubmitting_ {0};
        bool simHasNotSentMember_ {false};
        bool simEndRequested_ {false};
        std::vector<uint64_t> simClosedUpdateTransmissions_ {};
        bool simAwaitingProtocolPhase_ {false};
        bool simDeviceEnded_ {false};
    };
    struct Transmission {
        uint64_t simFence_;
        SimRadioSwitchRequest simRequest_;
        std::optional<int32_t> simTransportSerial_;
        bool simSendPermitted_ {false};
        std::optional<int32_t> simUpdateError_ {};
        bool simUpdateGroupEnded_ {false};
    };
    struct BufferedSubmissionEvidence {
        SimRadioDeviceResult simFirst_;
        uint64_t simOrder_;
        bool simConflict_ {false};
    };
    struct OwnerDelivery {
        std::variant<SimRadioSwitchResult, SimRadioProtocolRoundRecovery> simEvidence_;
        bool simLate_ {false};
        void Deliver(SimRadioResultSink &sink) const;
        PendingOwnerWork ReadReceipt() const;
    };
    struct OwnerDeliveryReceipt {
        explicit OwnerDeliveryReceipt(const OwnerDelivery &value) : simDelivery_(value) {}
        OwnerDelivery simDelivery_;
        std::atomic<bool> simDelivered_ {false};
    };
    Group *FindGroup(const SimRadioSwitchRequest &request);
    static bool AdvanceProtocolPhase(Group &group, const SimRadioSwitchRequest &request);
    static bool SameGroup(const SimRadioSwitchRequest &left, const SimRadioSwitchRequest &right);
    static bool SameBinding(const SimRadioSwitchRequest &request, const SimRadioSwitchResult &result);
    static bool SameCommand(const SimRadioSwitchRequest &request, const SimRadioSwitchResult &result);
    std::optional<int32_t> CloseUpdateAssociations(const SimStepRef &owner);
    bool AcceptDeviceResultLocked(const SimRadioDeviceResult &deviceResult, std::vector<SimRadioSwitchResult> &normal,
        std::vector<SimRadioSwitchResult> &late);
    bool DeliverDeviceResults(const std::vector<SimRadioSwitchResult> &normal, const std::vector<SimRadioSwitchResult> &late,
        const std::shared_ptr<SimRadioResultSink> &sink, const std::shared_ptr<SimRadioOwnerDispatchPort> &dispatch);
    bool DeliverOwnerResults(const std::vector<OwnerDelivery> &deliveries, const std::shared_ptr<SimRadioResultSink> &sink,
        const std::shared_ptr<SimRadioOwnerDispatchPort> &dispatch);
    bool LocalOwnerCallbacksDrained() const;
    std::optional<bool> ObserveOwnerCallbacksDrained(
        uint64_t *observedActivity = nullptr) const;
    void Quarantine(Group &group, SimEffectKnowledge effect);

    mutable std::mutex simRuntimeMutex_;
    SimRadioPlatformPort &simPlatformPort_;
    std::vector<SimResourceKey> simResourceBarrier_;
    SimResourceBarrier &simRadioResourceBarrier_;
    const Mode simRuntimeMode_;
    std::weak_ptr<SimRadioResultSink> simResultSink_;
    std::weak_ptr<SimRadioOwnerDispatchPort> simRadioOwnerDispatchPort_;
    bool simIsStopping_ {false};
    uint64_t simNextRadioTransportToken_ {1};
    uint64_t simNextBufferedOrder_ {1};
    size_t simSubmittedCommands_ {0};
    size_t simRejectedStaleResults_ {0};
    std::map<uint64_t, Group> simGroups_;
    std::map<uint64_t, Transmission> simTransmissions_;
    std::set<uint64_t> simSubmittingTransmissions_;
    using BufferedKey = std::tuple<uint64_t, bool, std::optional<int32_t>>;
    std::map<BufferedKey, BufferedSubmissionEvidence> simPendingSubmissionResults_;
    std::vector<OwnerDelivery> simPendingOwnerDeliveries_;
    mutable std::vector<std::shared_ptr<OwnerDeliveryReceipt>> simOwnerDeliveryReceipts_;
    size_t simOwnerDeliveryFrames_ {0};
    uint64_t simOwnerDeliveryRevision_ {0};
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_DEVICE_RESOURCE_RESOURCE_RADIO_RUNTIME_H
