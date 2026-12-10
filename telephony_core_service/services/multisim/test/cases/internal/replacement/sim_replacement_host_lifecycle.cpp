// SPDX-License-Identifier: Apache-2.0
/** @file Implements the shared Linux Host publication, admission-close and revocation transaction. */

#include "sim_replacement_host_lifecycle.h"

#include "core_manager_inner.h"
#include "core_service_sim.h"
#include "infrastructure/assembly/manager_publication.h"

namespace OHOS::Telephony::MultiSim::Test {
bool SimReplacementHostLifecycle::Publish(const std::shared_ptr<ISimManager> &manager,
    const std::shared_ptr<ITelRilManager> &ril, CoreServiceSim *core)
{
    std::lock_guard<std::mutex> lock(simMutex_);
    if (simManager_ || !manager || !core) {
        return false;
    }
    simSequence_ = std::make_unique<SimManagerPublicationSequence>(false);
    if (!simSequence_->RecordSimInitialization({manager, true})) {
        simSequence_.reset();
        return false;
    }
    core->SetSimManager(manager);
    const auto publication = CoreManagerInner::GetInstance().PublishSimManagerForHost(manager, ril);
    if (publication == 0 || !simSequence_->ConfirmSimPublished(manager)) {
        core->SetSimManager(nullptr);
        simSequence_.reset();
        return false;
    }
    simCore_ = core;
    simManager_ = manager;
    simPublication_.store(publication);
    simClosed_ = false;
    return true;
}

bool SimReplacementHostLifecycle::CloseAndWait(std::chrono::milliseconds timeout)
{
    std::lock_guard<std::mutex> lock(simMutex_);
    if (!simManager_ || !simCore_) {
        return false;
    }
    if (!simClosed_) {
        simCore_->StopAccepting();
        if (!CoreManagerInner::GetInstance().CloseSimManagerPublicationForHost(
            simPublication_, simManager_)) {
            return false;
        }
        simClosed_ = true;
    }
    return simCore_->WaitForAcceptedCallsDrained(timeout) &&
        CoreManagerInner::GetInstance().WaitForSimManagerPublicationDrain(simPublication_, timeout);
}

bool SimReplacementHostLifecycle::WaitForClose(std::chrono::milliseconds timeout) const
{
    const auto publication = simPublication_.load();
    return publication != 0 &&
        CoreManagerInner::GetInstance().WaitForSimManagerPublicationClose(publication, timeout);
}

bool SimReplacementHostLifecycle::Revoke()
{
    std::lock_guard<std::mutex> lock(simMutex_);
    if (!simClosed_ || !simManager_ || !simCore_) {
        return false;
    }
    if (!simCore_->AcceptedCallsDrained() ||
        !CoreManagerInner::GetInstance().WaitForSimManagerPublicationDrain(
            simPublication_, std::chrono::milliseconds(0))) {
        return false;
    }
    if (!CoreManagerInner::GetInstance().RevokeSimManagerPublicationForHost(
        simPublication_, simManager_)) {
        return false;
    }
    simCore_->SetSimManager(nullptr);
    if (!simSequence_ || !simSequence_->ConfirmSimRevoked(simManager_)) {
        return false;
    }
    simCore_ = nullptr;
    simManager_.reset();
    simSequence_.reset();
    simPreviousPublication_ = simPublication_.load();
    simPublication_.store(0);
    return true;
}

bool SimReplacementHostLifecycle::PreviousPublicationCannotRevoke(
    const std::shared_ptr<ISimManager> &currentManager) const
{
    std::lock_guard<std::mutex> lock(simMutex_);
    return simPreviousPublication_ != 0 && simPublication_.load() != simPreviousPublication_ &&
        !CoreManagerInner::GetInstance().RevokeSimManagerPublicationForHost(
            simPreviousPublication_, currentManager);
}
}
