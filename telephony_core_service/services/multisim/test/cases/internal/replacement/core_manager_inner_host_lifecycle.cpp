// SPDX-License-Identifier: Apache-2.0
/** @file Keeps replacement-only CMI lifecycle state out of the production consumer and header. */

#include "core_manager_inner_host_lifecycle.h"

#include <condition_variable>
#include <functional>
#include <mutex>
#include "core_manager_inner.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
/** @brief Owns one replacement-process CMI publication and its exact admitted query frames. */
struct HostPublicationState {
    std::mutex simMutex_;
    std::condition_variable simChanged_;
    std::weak_ptr<ISimManager> simManager_;
    uint64_t simPublication_ {0};
    uint64_t simAdmittedCalls_ {0};
    bool simAccepting_ {false};
    std::function<void()> simQueryBoundaryHook_;
};

HostPublicationState &PublicationState()
{
    static HostPublicationState state;
    return state;
}

bool SameControlBlock(const std::shared_ptr<ISimManager> &left, const std::shared_ptr<ISimManager> &right)
{
    return left && left.get() == right.get() &&
        !left.owner_before(right) && !right.owner_before(left);
}

enum class QueryAdmissionResult { Missing, Closed, Accepted };
/** @brief Holds one admitted replacement query frame without extending a closed publication. */
class QueryAdmission final {
public:
    /** @brief Observes the current Host publication under its admission lock. */
    QueryAdmission()
    {
        auto &state = PublicationState();
        std::lock_guard<std::mutex> lock(state.simMutex_);
        const auto manager = state.simManager_.lock();
        if (!manager) {
            return;
        }
        if (!state.simAccepting_) {
            simResult_ = QueryAdmissionResult::Closed;
            return;
        }
        ++state.simAdmittedCalls_;
        simResult_ = QueryAdmissionResult::Accepted;
    }

    /** @brief Returns the admitted frame after the original production CMI call has returned. */
    ~QueryAdmission()
    {
        if (simResult_ != QueryAdmissionResult::Accepted) {
            return;
        }
        auto &state = PublicationState();
        std::lock_guard<std::mutex> lock(state.simMutex_);
        if (state.simAdmittedCalls_ == 0) {
            return;
        }
        --state.simAdmittedCalls_;
        if (state.simAdmittedCalls_ == 0) {
            state.simChanged_.notify_all();
        }
    }

    /** @return How the production consumer call should cross this Host boundary. */
    QueryAdmissionResult Result() const { return simResult_; }

private:
    QueryAdmissionResult simResult_ {QueryAdmissionResult::Missing};
};

void RunQueryBoundaryHook()
{
    auto &state = PublicationState();
    std::function<void()> hook;
    {
        std::lock_guard<std::mutex> lock(state.simMutex_);
        hook.swap(state.simQueryBoundaryHook_);
    }
    if (hook) {
        hook();
    }
}
}

uint64_t CoreManagerInnerHostLifecycle::Publish(const std::shared_ptr<ISimManager> &manager,
    const std::shared_ptr<ITelRilManager> &ril)
{
    auto &state = PublicationState();
    std::lock_guard<std::mutex> lock(state.simMutex_);
    const auto current = state.simManager_.lock();
    if (!manager || current || state.simAdmittedCalls_ != 0) {
        return 0;
    }
    CoreManagerInner::GetInstance().OnInit(nullptr, manager, ril);
    state.simManager_ = manager;
    state.simAccepting_ = true;
    state.simChanged_.notify_all();
    return ++state.simPublication_;
}

bool CoreManagerInnerHostLifecycle::Close(uint64_t publication,
    const std::shared_ptr<ISimManager> &manager)
{
    auto &state = PublicationState();
    std::lock_guard<std::mutex> lock(state.simMutex_);
    const auto current = state.simManager_.lock();
    if (publication != state.simPublication_ || !SameControlBlock(current, manager)) {
        return false;
    }
    state.simAccepting_ = false;
    state.simChanged_.notify_all();
    return true;
}

bool CoreManagerInnerHostLifecycle::WaitForClose(uint64_t publication, std::chrono::milliseconds timeout)
{
    auto &state = PublicationState();
    std::unique_lock<std::mutex> lock(state.simMutex_);
    return state.simChanged_.wait_for(lock, timeout, [publication, &state] {
        return state.simPublication_ != publication || !state.simAccepting_;
    }) && state.simPublication_ == publication && !state.simAccepting_;
}

bool CoreManagerInnerHostLifecycle::WaitForDrain(uint64_t publication, std::chrono::milliseconds timeout)
{
    auto &state = PublicationState();
    std::unique_lock<std::mutex> lock(state.simMutex_);
    return state.simChanged_.wait_for(lock, timeout, [publication, &state] {
        return state.simPublication_ != publication ||
            state.simAdmittedCalls_ == 0;
    }) && state.simPublication_ == publication &&
        state.simAdmittedCalls_ == 0;
}

bool CoreManagerInnerHostLifecycle::IsReady()
{
    auto &state = PublicationState();
    std::lock_guard<std::mutex> lock(state.simMutex_);
    return state.simAccepting_ && !state.simManager_.expired();
}

bool CoreManagerInnerHostLifecycle::Revoke(uint64_t publication,
    const std::shared_ptr<ISimManager> &manager)
{
    auto &state = PublicationState();
    std::lock_guard<std::mutex> lock(state.simMutex_);
    const auto current = state.simManager_.lock();
    if (publication != state.simPublication_ || state.simAccepting_ ||
        state.simAdmittedCalls_ != 0 || !SameControlBlock(current, manager)) {
        return false;
    }
    CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
    state.simManager_.reset();
    ++state.simPublication_;
    state.simChanged_.notify_all();
    return true;
}

int32_t CoreManagerInnerHostLifecycle::QueryImsSwitch(int32_t slotId, int32_t &preference)
{
    const QueryAdmission admission;
    RunQueryBoundaryHook();
    if (admission.Result() == QueryAdmissionResult::Missing) {
        return OHOS::Telephony::TELEPHONY_ERROR;
    }
    if (admission.Result() == QueryAdmissionResult::Closed) {
        return OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
    }
    return CoreManagerInner::GetInstance().QueryImsSwitch(slotId, preference);
}

int32_t CoreManagerInnerHostLifecycle::InvokeDefaultRole(const std::function<int32_t(CoreManagerInner &)> &invoke)
{
    const QueryAdmission admission;
    if (admission.Result() != QueryAdmissionResult::Accepted) {
        return OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
    }
    return invoke(CoreManagerInner::GetInstance());
}

void CoreManagerInnerHostLifecycle::SetQueryBoundaryHookForTest(std::function<void()> hook)
{
    auto &state = PublicationState();
    std::lock_guard<std::mutex> lock(state.simMutex_);
    state.simQueryBoundaryHook_ = std::move(hook);
}
}
