#pragma once
#include "primary_environment.h"
#include <type_traits>
#include <set>
namespace Sim028Host {
// Future production lifecycle API, never a fake implementation. Missing methods
// are an explicit failing/BLOCKED contract, not a skipped or passing test.
template<class T, class = void> struct HasShutdown : std::false_type {};
template<class T> struct HasShutdown<T, std::void_t<
    decltype(std::declval<T &>().Stop()), decltype(std::declval<const T &>().IsStopping()),
    decltype(std::declval<const T &>().IsStopped())>> : std::bool_constant<
        std::is_same_v<decltype(std::declval<T &>().Stop()), bool>> {};
struct QueueBaseline {
    std::set<uintptr_t> simAddresses_;
    unsigned simFailures_;
    QueueBaseline() : simFailures_(SimHost::GetSchedulerEvidence().taskFailures)
    { for (const auto &q : SimHost::GetQueueEvidence()) simAddresses_.insert(q.address); }
    void ExpectNoOwnedWork() const
    {
        for (const auto &q : SimHost::GetQueueEvidence())
            EXPECT_TRUE(simAddresses_.count(q.address)) << "OWNED_QUEUE_REMAINS " << q.name
                << " pending=" << q.pending << " running=" << q.running;
        EXPECT_EQ(SimHost::GetSchedulerEvidence().taskFailures, simFailures_);
    }
};
/**
 * @brief Runs a shutdown contract only when the production Stop API exists.
 *
 * A missing production contract is intentionally reported as BLOCKED; this
 * helper never substitutes a mock lifecycle implementation.
 *
 * @param[in] body Contract assertions invoked when the production API exists.
 */
template<class Body> void ShutdownContract(Body body)
{
    if constexpr (HasShutdown<OHOS::Telephony::SimManager>::value) {
        body(std::true_type{});
    } else {
        testing::Test::RecordProperty("business", "NOT_RUN");
        testing::Test::RecordProperty("resource_lifetime", "BLOCKED");
        testing::Test::RecordProperty("async_safety", "BLOCKED");
        ADD_FAILURE() << "BLOCKED_PRODUCTION_STOP_API: requires bool SimManager::Stop(), "
            "IsStopping() const and IsStopped() const; no mock shutdown substituted";
    }
}
template<class Manager> void VerifyStopped(PrimaryEnvironment &s, const Manager &manager, const QueueBaseline &baseline)
{
    EXPECT_TRUE(manager->IsStopped());
    EXPECT_EQ(ActiveWatchers(), 0u) << "PARAMETER_WATCHER_NOT_UNREGISTERED";
    if (s.simCoreRilAttached_) {
        EXPECT_EQ(s.simRil_.use_count(), 2) << "SIM_MUST_PRESERVE_CORE_RIL_OWNER";
        CoreManagerInner::GetInstance().SetTelRilMangerObj(nullptr);
        s.simCoreRilAttached_ = false;
    }
    EXPECT_EQ(s.simRil_.use_count(), 1) << "PRODUCTION_RIL_REFERENCES_BEFORE_ROOT_RELEASE";
    {
        std::lock_guard<std::mutex> lock(s.simMutex_);
        EXPECT_TRUE(s.simNotifications_.empty()) << "RIL_SUBSCRIPTIONS_BEFORE_ROOT_RELEASE";
        for (const auto &r : s.simRegistrationLedger_) {
            EXPECT_FALSE(r.simActive_) << "UNPAIRED_RIL_EVENT slot=" << r.simSlot_ << " event=" << r.simEvent_;
            EXPECT_TRUE(r.simOwner_.expired()) << "RIL_OBSERVER_ALIVE slot=" << r.simSlot_ << " event=" << r.simEvent_;
        }
    }
    for (const auto &sample : s.simLifetimeSamples_)
        EXPECT_TRUE(sample.simObject_.expired()) << "RIL_SUBSCRIBER_ALIVE " << sample.simType_;
    if (s.simAccountObserver_) {
        EXPECT_EQ(s.simAccountObserver_.use_count(), 1);
        EXPECT_TRUE(s.simAccountObserver_->StopEvents()); // Caller-owned executor, not part of SIM Stop.
    }
    baseline.ExpectNoOwnedWork();
    EXPECT_FALSE(manager->IsSetPrimarySlotIdInProgress());
    EXPECT_EQ(manager->SetPrimarySlotId(1, true), TELEPHONY_ERR_LOCAL_PTR_NULL) << "NEW_BUSINESS_AFTER_STOP";
    EXPECT_FALSE(manager->OnInit(3)) << "REINITIALIZATION_OF_STOPPED_INSTANCE";
    // These value-returning public entries must not index the retired vectors.
    EXPECT_TRUE(manager->GetSimEons(0, "00101", 0, true).empty());
    EXPECT_TRUE(manager->GetLocaleFromDefaultSim(0).empty());
    EXPECT_TRUE(manager->GetSimGid2(0).empty());
    EXPECT_TRUE(manager->GetSimTeleNumberIdentifier(0).empty());
    EXPECT_TRUE(manager->ObtainAllSmsOfIcc(0).empty());
    EXPECT_TRUE(manager->GetSimIst(0).empty());
    EXPECT_EQ(manager->UpdateDBActiveByIccId("retired-card", 1), TELEPHONY_ERR_LOCAL_PTR_NULL);

    auto observer = std::make_shared<AccountObserver>([] { ADD_FAILURE() << "CALLBACK_AFTER_STOP"; });
    std::weak_ptr<AccountObserver> weak = observer;
    manager->RegisterCoreNotify(1, observer, RadioEvent::RADIO_SIM_ACCOUNT_LOADED);
    observer.reset();
    EXPECT_TRUE(weak.expired()) << "REGISTRATION_AFTER_STOP";
    testing::Test::RecordProperty("resource_lifetime", testing::Test::HasFailure() ? "FAIL" : "PASS");
    testing::Test::RecordProperty("async_safety", testing::Test::HasFailure() ? "FAIL" : "PASS");
}
}
