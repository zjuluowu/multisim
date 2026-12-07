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
// TARGET ARCHITECTURE SKELETON / PROPOSED: test-only integration.
// It is not production-wired and transfers no write authority.
// Design: docs/SIM_Target_Architecture_Design_v1.2.md sections 6.3, 10.2, 11.1, 12.3, and 14.2.
// Undefined methods are intentionally declarations only; this file supplies no false success or device path.

#include "card/runtime/card_runtime.h"
#include <utility>

namespace OHOS::Telephony::MultiSim {
/** @brief Constructs the proposed facade from borrowed production ownership. */
SimCardRuntime::SimCardRuntime(const SimSlotCatalog &catalog, SimRuntimeEpoch epoch, std::vector<SimProductionSlotBindings> slots,
    RadioProtocolController &radio, ITelRilManager &sharedRil, EsimManager *euicc)
    : simSlotCatalog_(catalog), simSlots_(std::move(slots)), simRadioPort_(radio), simSharedRil_(sharedRil), simEuicc_(euicc),
      simSessionRegistry_(epoch) {}

void SimCardRuntime::BindResultSinks(SimMsisdnResultSink &numbers, SimActivationResultSink &activation,
    SimRadioResultSink &assignment, SimCardObservationSink &observations)
{
    // The optional is an embedded set of borrowed references; it does not own the
    // consumers or create a callback cycle.
    simResultSinks_.emplace(SimRuntimeResultSinks {numbers, activation, assignment, observations});
}

void SimCardRuntime::InvalidateVerifiedCardSession(const SimSessionRef &oldSession)
{
    if (!simResultSinks_ || !simSessionRegistry_.StillCurrent(oldSession)) { return; }
    const auto key = std::make_pair(oldSession.simApplication_.simSlot_.simLegacySlotId_,
        oldSession.simApplication_.simApplicationKey_);
    const auto sequence = ++simObservationSequences_[key];
    // Synchronously withdraw Account eligibility before removing Card exposure;
    // a stale discovery I/O must not be allowed to re-order this invalidation.
    simResultSinks_->simObservations_.AcceptCardSessionInvalidation({oldSession, sequence});
    simSessionRegistry_.InvalidateForVerifiedReplacement(oldSession);
}

void SimCardRuntime::PublishAcceptedCardDiscovery(const SimSessionRef &session, const std::string &iccid)
{
    if (!simResultSinks_ || iccid.empty() || !simSessionRegistry_.MayPublishVerifiedSession(session)) { return; }
    const auto old = simSessionRegistry_.Current(session.simApplication_);
    if (old && (old->simEpoch_ != session.simEpoch_ ||
        old->simSessionGeneration_ != session.simSessionGeneration_)) {
        InvalidateVerifiedCardSession(*old); // Account invalidation precedes new Card exposure.
    }
    if (!simSessionRegistry_.PublishVerifiedSession(session)) { return; }
    const auto key = std::make_pair(session.simApplication_.simSlot_.simLegacySlotId_,
        session.simApplication_.simApplicationKey_);
    simResultSinks_->simObservations_.AcceptCardDiscoveryObservation(
        {session, ++simObservationSequences_[key], iccid});
}

void SimCardRuntime::EndLocalProfileWait(const SimLocalProfileTransitionRef &transition, SimEffectKnowledge effect)
{
    // The originating step identifies the runtime instance and request owner.
    // Ending its wait does not release a device or revive old completion authority.
    if (transition.simStep_.simRequest_.simEpoch_ == transition.simOriginalSession_.simEpoch_) {
        simSessionRegistry_.EndExpectedWait(transition.simStep_, effect);
    }
}

/* Proposed-flow notes for intentionally undeclared runtime methods:
 * WriteMsisdn(request) must locate the original SimProductionSlotBindings.files
 * through its initiating session and retain the step, number, alpha tag, and
 * original InnerEvent/RIL serial association. The existing
 * SimFileManager::SetSimTelephoneNumber -> SimFile::UpdateMsisdnNumber ->
 * IccDiallingNumbersHandler/EF-MSISDN path remains the sole card write.
 * Cache publication from ProcessSetMsisdnDone must be checked in the actual
 * production write domain. Insufficient false evidence maps to Unknown, while
 * success, failure, and delivery failure preserve the original association.
 * AcceptMsisdnWriteCompletion is the event-bridge ingress and routes valid or
 * late evidence to the corresponding owner without understanding use-case classes.
 * A late success may update a still-current Card observation, but must not revive
 * an old Account step or callback.
 *
 * BeginRecordsLoad/OnScopedRefresh must follow the installed File card-type
 * branches and dependency closure; SimLoadSession governs member eligibility only.
 * The existing SIM loaded-state, records-observer, registry, CES, voicemail, and
 * extension ordering is retained. Optional files are not made universally
 * required, and each file read is not rerouted through unrelated owners.
 * Physical observations and software ABSENT/LOADED states remain distinct, with
 * existing SENSE_SWITCH and specified-ICCID filtering preserved.
 *
 * PublishAcceptedCardDiscovery/InvalidateVerifiedCardSession recheck the
 * original session at the production state-write point and allocate one
 * application-ordered observation sequence for discovery and invalidation.
 * Account registers the sequence before any lock-external storage and reconciles
 * the original observation rather than attaching a current generation on arrival.
 * Repeated identical ICCID or synthetic duplicate ABSENT does not reuse old
 * eligibility. Card never starts Account/Role business on their behalf.
 *
 * SwitchPrimaryRadio must reuse the installed three-phase or shared-RIL path
 * selected by the request mode, without recasting vendor routing as that
 * protocol. Role Assignment remains owner of parameter ordering and retry.
 * EndLegacySenseSwitch must prove the original step still owns the phase.
 * Activation retains the existing serialization contract; a software slot count
 * does not establish independent physical concurrency.
 *
 * Local profiles borrow the existing normal/low-priority File inside euicc_;
 * legacy port/force values remain distinct from a verified route. The execution
 * result preserves preference-node reachability, dual legacy results, effect, and
 * channel evidence. Session/resource and late reconciliation remain Card duties.
 * A primitive return is not itself proof that Profile or Radio is ready.
 *
 * BindResultSinks defines private routes only. Any future production event bridge
 * must retain epoch, ownership, in-flight, and drain evidence without creating a
 * strong lifetime cycle. Resource enablement still requires real keys and
 * reachable recovery evidence; timeout alone must not imply reuse.
 */
} // namespace OHOS::Telephony::MultiSim
