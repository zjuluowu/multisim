/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// TARGET ARCHITECTURE SKELETON / PROPOSED: Included only by the test-only architecture build; not connected to
// production and not granted production write authority.
// Design: docs/SIM_Target_Architecture_Design_v1.2.md sections 12.3-12.5 and 17.1.
// These Target contracts do not create a production platform connection or transfer production write authority.

#ifndef OHOS_TELEPHONY_MULTISIM_RUNTIME_RESOURCE_RESOURCE_BARRIER_H
#define OHOS_TELEPHONY_MULTISIM_RUNTIME_RESOURCE_RESOURCE_BARRIER_H

#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>
#include "infrastructure/request/request_ref.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Describes the admission state of one verified physical resource domain.
 *
 * A resource starts in Checking, becomes Available only after startup recovery
 * evidence, and is InFlight while one command lease owns execution authority.
 * Quarantined preserves an unresolved effect or termination obligation after the
 * original caller has lost a normal completion path.
 */
enum class SimResourceState { Checking, Available, InFlight, Quarantined };

/**
 * @brief Defines how much effect knowledge is required before a lease may be released.
 *
 * NoBusinessWrite permits a command with no business-side mutation to end after
 * real termination and reuse evidence. VerifyWriteEffect additionally requires a
 * known applied or not-applied business effect.
 */
enum class SimEffectRequirement { NoBusinessWrite, VerifyWriteEffect };

/**
 * @brief Identifies one verified physical Modem/eUICC sharing domain.
 *
 * The key is supplied by the runtime owner; it is deliberately not inferred
 * from a logical slot. Unknown independence must be represented conservatively
 * by the same key rather than by assumed parallel domains.
 */
struct SimResourceKey {
    /** Verified sharing identity; ordinary and low-priority paths use the same key when they share the domain. */
    std::string simVerifiedPhysicalDomain_;
    /**
     * @brief Orders physical resource keys for atomic multi-resource acquisition.
     * @param[in] other The key compared with this key.
     * @return True when this key's physical-domain identity sorts before other.
     */
    bool operator<(const SimResourceKey &other) const { return simVerifiedPhysicalDomain_ < other.simVerifiedPhysicalDomain_; }
};

/**
 * @brief Carries exclusive execution authority for a complete resource set.
 *
 * A lease identifies the runtime epoch, original request step, and resource fence
 * acquired atomically by SimResourceBarrier. The barrier owns the records and an
 * immutable shared registration; the caller retains the returned value and sole
 * submission responsibility until completion, confirmed non-send, or quarantine.
 */
struct SimResourceLease {
    /** Runtime generation that prevents an old module instance from claiming a later lease. */
    SimRuntimeEpoch simEpoch_;
    /** Complete, sorted resource set reserved as one indivisible acquisition. */
    std::vector<SimResourceKey> simResources_;
    /** Original request step that owns submission and result reconciliation. */
    SimStepRef simHolder_;
    /** Barrier-instance fence that identifies this acquisition; it is not global across runtime epochs. */
    uint64_t simFence_;
    /** Release policy selected for the command's business effect obligation. */
    SimEffectRequirement simEffectRequirement_;
};

/**
 * @brief Proves that a newly registered runtime may initially admit a resource.
 *
 * The evidence must establish that no prior command can continue and that the
 * actual device resource is reusable. A local connection, timeout, or new
 * transport table alone does not establish either fact.
 */
struct SimInitialRecoveryEvidence {
    /** Epoch of the runtime that obtained this startup evidence. */
    SimRuntimeEpoch simEpoch_;
    /** True only when prior execution for the resource has been proven impossible. */
    bool simNoPriorExecutionCanContinue_;
    /** True only when the real device resource is available for a new command. */
    bool simResourceReusable_;
};

/**
 * @brief Supplies normal completion evidence for a sent command lease.
 *
 * The original request association is checked by the barrier. CommandEnded and
 * ResourceReusable are independent termination obligations; neither local
 * channel cleanup nor a call return substitutes for them.
 */
struct SimCompletionEvidence {
    /** Original request step that must match the lease holder. */
    SimStepRef simOriginal_;
    /** Effect, excluding NotSent for a sent lease; Unknown is allowed only by the no-business-write policy. */
    SimEffectKnowledge simEffect_;
    /** True when the submitted device command can no longer continue. */
    bool simCommandEnded_;
    /** True after real termination establishes reuse; a local channel value of zero is insufficient. */
    bool simResourceReusable_;
};

/**
 * @brief Supplies evidence needed to release a quarantined command lease.
 *
 * Recovery must both terminate the old command and verify current business state
 * before reuse. Agreement with the current state alone cannot prove that the
 * old command has stopped.
 */
struct SimRecoveryEvidence {
    /** Original request step that must match the quarantined lease. */
    SimStepRef simOriginal_;
    /** Effect established for the original command during recovery. */
    SimEffectKnowledge simEffect_;
    /** True only when the old command can no longer continue or produce another result. */
    bool simOldCommandEnded_;
    /** True when the relevant current state has been observed after the old command ended. */
    bool simCurrentStateVerified_;
    /** True only after real channel/resource termination; state agreement alone does not establish reuse. */
    bool simResourceReusable_;
};

/**
 * @brief Stores the authoritative runtime state for one physical resource key.
 *
 * Records are protected by the barrier mutex. The optional shared lease record
 * provides one immutable identity object to every key in an atomic acquisition;
 * the record itself remains owned by SimResourceBarrier.
 */
struct SimResourceRecord {
    /** Current admission and termination state under the barrier mutex. */
    SimResourceState simState_;
    /** Fence copied from the active lease; zero is used while initially checking. */
    uint64_t simFence_;
    /** Shared immutable lease identity retained by every resource in the same acquisition. */
    std::shared_ptr<const SimResourceLease> simLease_;
    /** Latest known business effect, retained through quarantine and release. */
    SimEffectKnowledge simEffect_;
    /** Whether the command crossed the submission boundary and therefore cannot be treated as NotSent. */
    bool simSent_;
};

/**
 * @brief Serializes qualified device commands across verified physical sharing domains.
 *
 * Device owns the physical lease facts; Card and Radio execution adapters
 * borrow this barrier and acquire the complete key set before external
 * submission. Role-assignment admission is distinct from device admission.
 * Assembly owns the one instance for its module graph and must not replace it
 * while unresolved leases can still exist.
 *
 * @note The mutex makes each acquisition and state transition atomic only within
 *       this instance. The barrier does not prove exclusivity across processes,
 *       old SIM executors, or RIL consumers that do not use it.
 */
class SimResourceBarrier final {
public:
    /**
     * @brief Creates an empty barrier bound to one runtime generation.
     * @param[in] epoch Runtime generation copied into leases and accepted evidence.
     */
    explicit SimResourceBarrier(SimRuntimeEpoch epoch) : simRuntimeEpoch_(epoch) {}
    /**
     * @brief Registers a verified domain in Checking so startup evidence can be audited.
     * @param[in] key Non-empty physical-domain key.
     * @return True only when a previously unknown key was registered.
     * @post On success, the key is Checking and cannot be acquired until recovery is accepted.
     */
    bool RegisterForInitialCheck(const SimResourceKey &key);
    /**
     * @brief Makes a checked resource available after valid same-epoch startup evidence.
     * @param[in] key Resource previously registered in Checking.
     * @param[in] evidence Proof that old execution ended and the real resource is reusable.
     * @return True only for matching-epoch, reusable, quiescent evidence on a Checking key.
     */
    bool AcceptInitialRecoveryEvidence(const SimResourceKey &key, const SimInitialRecoveryEvidence &evidence);
    /**
     * @brief Atomically reserves all requested physical domains for one request step.
     * @param[in] keys Complete, non-empty resource set; duplicates are rejected.
     * @param[in] requester Original request step that will own submission and completion.
     * @param[in] requirement Effect knowledge required when releasing the lease.
     * @return An acquisition snapshot, or no value on invalid identity,
     *         exhausted fences, duplicate keys, unknown keys, or any unavailable key.
     * @post On success, every key is InFlight and references one shared immutable lease record.
     * @note Keys are sorted locally before validation; no external call is made while holding the barrier lock.
     */
    std::optional<SimResourceLease> Acquire(const std::vector<SimResourceKey> &keys, SimStepRef requester,
        SimEffectRequirement requirement = SimEffectRequirement::VerifyWriteEffect);
    /**
     * @brief Records that a matching lease crossed the platform submission boundary.
     * @param[in] lease Lease returned by Acquire.
     * @return True once all records match the InFlight lease and have not previously been marked sent.
     * @post On success, all records carry Unknown effect and can no longer be cancelled as unsent.
     */
    bool MarkSent(const SimResourceLease &lease);
    /**
     * @brief Releases an in-flight reservation after strict proof that no member was sent.
     * @param[in] lease Matching lease whose records are all still marked not sent.
     * @return True when every record was cancelled and returned to Available.
     */
    bool CancelConfirmedNotSent(const SimResourceLease &lease);
    /**
     * @brief Releases a sent lease after normal command-end and reuse evidence.
     * @param[in] lease Matching InFlight lease previously marked sent.
     * @param[in] evidence Original request, known effect policy, termination, and reuse proof.
     * @return True only when all records and evidence satisfy the lease contract.
     */
    bool Complete(const SimResourceLease &lease, const SimCompletionEvidence &evidence);
    /**
     * @brief Preserves a lease as quarantined when its normal release cannot be proved.
     * @param[in] lease Matching InFlight lease.
     * @param[in] effect Best accepted effect knowledge before recovery.
     * @return True when every matching resource record was isolated.
     * @post The lease and fence remain registered until valid recovery evidence releases them.
     */
    bool Quarantine(const SimResourceLease &lease, SimEffectKnowledge effect);
    /**
     * @brief Releases a quarantined lease after old-command, state, and reuse reconciliation.
     * @param[in] lease Matching Quarantined lease.
     * @param[in] evidence Original request and recovery proof satisfying the lease policy.
     * @return True only after the complete resource set is safely returned to Available.
     */
    bool AcceptRecoveryEvidence(const SimResourceLease &lease, const SimRecoveryEvidence &evidence);
    /**
     * @brief Reads the current synchronized admission state for one key.
     * @param[in] key Registered or unregistered physical-domain key.
     * @return The state snapshot, or no value when the key is unknown.
     */
    std::optional<SimResourceState> ReadState(const SimResourceKey &key) const;
private:
    /**
     * @brief Verifies that every lease key points to the same immutable acquisition in state.
     * @param[in] lease Candidate lease to validate.
     * @param[in] state Required state for every resource record.
     * @return True only for the matching epoch, fence, holder, policy, and full sorted key set.
     * @pre The barrier mutex is held by the caller.
     */
    bool MatchesAll(const SimResourceLease &lease, SimResourceState state) const;
    /**
     * @brief Resets all records of a fully validated lease to Available.
     * @param[in] lease Fully validated lease with no remaining submission.
     * @param[in] effect Settled effect retained for the released records.
     * @pre The barrier mutex is held and lease membership has been proven.
     */
    void Release(const SimResourceLease &lease, SimEffectKnowledge effect);
    /** Serializes record transitions, leases, and fence allocation; guards no external device calls. */
    mutable std::mutex simStateMutex_;
    /** Immutable generation assigned to every key registered by this barrier instance. */
    const SimRuntimeEpoch simRuntimeEpoch_;
    /** Next fence unique within this instance; fence checks must also match the runtime epoch. */
    uint64_t simNextResourceFence_ {1};
    /** Authoritative resource records; new keys remain Checking until evidence arrives, never on timeout alone. */
    std::map<SimResourceKey, SimResourceRecord> simResourceBarrier_;
    // The barrier never calls the platform. Adapters retain original-step and
    // transport associations at the actual handoff and supply the evidence
    // required here; evidence booleans cannot prove an unclosed command ended.
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_RUNTIME_RESOURCE_RESOURCE_BARRIER_H
