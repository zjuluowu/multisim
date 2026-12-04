#include "internal/common/lifecycle_fixture.h"
#include "internal/host/primary/core_legacy_host.h"
#include "account/account_store_adapter.h"
#include "core_service_errors.h"
#include "sim_rdb_info.h"
#include "sim_data.h"
#include <future>
#include <optional>
namespace {
using namespace Sim028Host;
using namespace OHOS::Telephony::MultiSim;
using OHOS::MessageParcel;
using OHOS::Telephony::CORE_ERR_SIM_CARD_UPDATE_FAILED;
using OHOS::Telephony::CardType;
using OHOS::Telephony::ELEMENTARY_FILE_AD;
using OHOS::Telephony::ELEMENTARY_FILE_CFF_CPHS;
using OHOS::Telephony::ELEMENTARY_FILE_CFIS;
using OHOS::Telephony::ELEMENTARY_FILE_GID1;
using OHOS::Telephony::ELEMENTARY_FILE_GID2;
using OHOS::Telephony::ELEMENTARY_FILE_SST;
using OHOS::Telephony::ELEMENTARY_FILE_VOICE_MAIL_INDICATOR_CPHS;
using OHOS::Telephony::ICC_CONTENT_READY;
using OHOS::Telephony::ICC_CONTENT_UNKNOWN;
using OHOS::Telephony::IccSimStatus;
using OHOS::Telephony::LockStatusResponse;
using OHOS::Telephony::ObserverHandler;
using OHOS::Telephony::RadioProtocolController;
using OHOS::Telephony::SimRdbHelper;
using OHOS::Telephony::SimRdbInfo;
using OHOS::Telephony::TelLifecycle;
using OHOS::Telephony::TELEPHONY_ERR_RIL_CMD_FAIL;
using OHOS::sptr;
using namespace std::chrono_literals;

class ControlledSimRdb final : public SimRdbHelper {
public:
    MOCK_METHOD(int32_t, QueryDataByIccId, (std::string, SimRdbInfo &), (override));
    MOCK_METHOD(int32_t, InsertData, (int64_t &, const DataShare::DataShareValuesBucket &), (override));
    MOCK_METHOD(int32_t, UpdateDataByIccId, (std::string, const DataShare::DataShareValuesBucket &), (override));
    MOCK_METHOD(int32_t, QueryAllData, (std::vector<SimRdbInfo> &), (override));
    MOCK_METHOD(int32_t, QueryAllValidData, (std::vector<SimRdbInfo> &), (override));
};

class BlockingRawCallback final : public OHOS::Telephony::IRawParcelCallback {
public:
    explicit BlockingRawCallback(bool requestStopFromCallback=false)
        : simRequestStopFromCallback_(requestStopFromCallback) {}
    CoreServiceSim *simCore_ {nullptr};
    void Transfer(std::function<void(MessageParcel &)> writer, MessageParcel &data) override
    {
        simEntered_.set_value();
        ++simTransfers_;
        try { writer(data); } catch (...) { ++simTransferErrors_; }
        if (simRequestStopFromCallback_ && simCore_) { simCore_->StopAccepting(); }
        simRelease_.wait();
    }
    std::atomic<unsigned> simTransfers_ {0};
    std::atomic<unsigned> simTransferErrors_ {0};
    std::promise<void> simEntered_;
    std::promise<void> simGo_;
    std::shared_future<void> simRelease_=simGo_.get_future().share();
private:
    bool simRequestStopFromCallback_;
};

TEST(AccountProviderHost, AdapterMatchDistinguishesFailureFromConfirmedNoRow)
{
    using namespace testing;
    ControlledSimRdb failureRdb;
    EXPECT_CALL(failureRdb,QueryDataByIccId("failure",_)).WillOnce(Return(-1));
    SimAccountStoreAdapter failureAdapter(failureRdb);
    const auto failed=failureAdapter.MatchAccountByIccid("failure");
    EXPECT_FALSE(failed.simCallFinished_);
    EXPECT_EQ(failed.simLegacyResult_,-1);

    ControlledSimRdb emptyRdb;
    EXPECT_CALL(emptyRdb,QueryDataByIccId("empty",_)).WillOnce(Return(TELEPHONY_ERR_SUCCESS));
    SimAccountStoreAdapter emptyAdapter(emptyRdb);
    const auto empty=emptyAdapter.MatchAccountByIccid("empty");
    EXPECT_TRUE(empty.simCallFinished_);
    EXPECT_FALSE(empty.simExisting_.has_value());

    ControlledSimRdb knownRdb;
    EXPECT_CALL(knownRdb,QueryDataByIccId("known",_)).WillOnce(Invoke(
        [](const std::string &, SimRdbInfo &row) {
            row.simId=7;row.iccId="known";row.slotIndex=1;row.isActive=1;return TELEPHONY_ERR_SUCCESS;
        }));
    SimAccountStoreAdapter knownAdapter(knownRdb);
    const auto known=knownAdapter.MatchAccountByIccid("known");
    EXPECT_TRUE(known.simCallFinished_);
    ASSERT_TRUE(known.simExisting_.has_value());
    EXPECT_EQ(known.simExisting_->simSubscription_.simLegacySimId_,7);
}

TEST(AccountProviderHost, LoadAccountsMapsCurrentAndHistoricalSourceSeparately)
{
    using namespace testing;
    ControlledSimRdb rdb;
    SimRdbInfo row {}; row.simId=41;row.iccId="known";row.slotIndex=1;row.isVoiceCard=1;
    EXPECT_CALL(rdb,QueryAllValidData(_)).WillOnce(Invoke([&](std::vector<SimRdbInfo> &rows) {
        rows.push_back(row); return TELEPHONY_ERR_SUCCESS;
    }));
    EXPECT_CALL(rdb,QueryAllData(_)).WillOnce(Invoke([&](std::vector<SimRdbInfo> &rows) {
        rows.push_back(row); return TELEPHONY_ERR_SUCCESS;
    }));
    SimAccountStoreAdapter adapter(rdb);
    const auto current=adapter.LoadAccounts({SimAccountReadView::Current,3});
    const auto historical=adapter.LoadAccounts({SimAccountReadView::Historical,4});
    ASSERT_TRUE(current.simComplete_); ASSERT_EQ(current.simRows_.size(),1u);
    ASSERT_EQ(current.simStoredRoles_.size(),1u);
    EXPECT_TRUE(current.simStoredRoles_.front().simVoice_);
    EXPECT_EQ(current.simRequest_.simLoadAttempt_,3u);
    ASSERT_TRUE(historical.simComplete_); EXPECT_EQ(historical.simRequest_.simLoadAttempt_,4u);
}

TEST(AccountProviderHost, LoadAccountsFailureIsNotReplaceableEmptySuccess)
{
    using namespace testing;
    ControlledSimRdb rdb;
    EXPECT_CALL(rdb,QueryAllValidData(_)).WillOnce(Return(-1));
    EXPECT_CALL(rdb,QueryAllData(_)).WillOnce(Invoke([](std::vector<SimRdbInfo> &) {
        return TELEPHONY_ERR_SUCCESS;
    }));
    SimAccountStoreAdapter adapter(rdb);
    const auto failed=adapter.LoadAccounts({SimAccountReadView::Current,1});
    const auto empty=adapter.LoadAccounts({SimAccountReadView::Historical,1});
    EXPECT_FALSE(failed.simComplete_); EXPECT_FALSE(failed.simLegacyReturn_);
    EXPECT_TRUE(empty.simComplete_); EXPECT_TRUE(empty.simRows_.empty());
}

TEST(AccountProviderHost, AdapterUsesOneInsertThenReadBackIdentity)
{
    using namespace testing;
    ControlledSimRdb rdb;
    EXPECT_CALL(rdb,InsertData(_,Truly([](const DataShare::DataShareValuesBucket &values) {
        bool valid=false; auto iccid=values.Get(SimData::ICC_ID,valid); return valid &&
            std::get<std::string>(iccid.value)=="new-iccid";
    }))).WillOnce([](int64_t &id, const auto &) { id=41; return 41; });
    SimAccountStoreAdapter adapter(rdb);
    const SimAccountDiscoveryWritePlan plan {
        {{SimRuntimeEpoch{5,9},{SimSlotId{1},"USIM"},4},1,"new-iccid"}, 0,
        std::nullopt, {{1},"new-iccid",std::nullopt,true,false},
        {std::nullopt, {1,0}, false,false,false,false,true}};
    SimAccountDiscoveryStoreResult result;
    EXPECT_CALL(rdb,QueryDataByIccId("new-iccid",_)).WillOnce(Invoke(
        [&](const std::string &, SimRdbInfo &row) {
            row.simId=41;row.iccId="new-iccid";row.slotIndex=1;row.isActive=1;row.isEsim=0;
            return TELEPHONY_ERR_SUCCESS;
        }));
    result=adapter.WriteDiscoveredAccount(plan);
    EXPECT_TRUE(result.simWriteConfirmed_);
    EXPECT_EQ(result.simEffect_,SimEffectKnowledge::ConfirmedApplied);
    ASSERT_TRUE(result.simAssignedSubscription_.has_value());
    EXPECT_EQ(result.simAssignedSubscription_->simLegacySimId_,41);
}

TEST(AccountProviderHost, AdapterFailedWriteWithMatchingReadBackStaysUnknown)
{
    using namespace testing;
    ControlledSimRdb rdb;
    EXPECT_CALL(rdb,UpdateDataByIccId("known-iccid",_)).WillOnce(Return(0));
    EXPECT_CALL(rdb,QueryDataByIccId("known-iccid",_)).WillOnce(Invoke(
        [](const std::string &, SimRdbInfo &row) {
            row.simId=7;row.iccId="known-iccid";row.slotIndex=1;row.isActive=1;row.isEsim=0;
            return TELEPHONY_ERR_SUCCESS;
        }));
    SimAccountStoreAdapter adapter(rdb);
    const SimAccountDiscoveryWritePlan plan {
        {{SimRuntimeEpoch{5,9},{SimSlotId{1},"USIM"},4},1,"known-iccid"}, 0,
        SimSubscriptionId{7}, {{1},"known-iccid",std::nullopt,true,false},
        {SimSubscriptionId{7}, {1,0}, false,false,false,false,false}};
    const auto result=adapter.WriteDiscoveredAccount(plan);
    EXPECT_EQ(result.simLegacyResult_,0);
    EXPECT_TRUE(result.simAssignedSubscription_.has_value());
    EXPECT_FALSE(result.simWriteConfirmed_);
    EXPECT_EQ(result.simEffect_,SimEffectKnowledge::Unknown);
}

TEST(AccountProviderHost, AdapterDoesNotTurnUnknownReadBackIntoSuccess)
{
    using namespace testing;
    ControlledSimRdb rdb;
    EXPECT_CALL(rdb,UpdateDataByIccId("known-iccid",_)).WillOnce(Return(TELEPHONY_ERR_SUCCESS));
    EXPECT_CALL(rdb,QueryDataByIccId("known-iccid",_)).WillOnce(Return(-1));
    SimAccountStoreAdapter adapter(rdb);
    const SimAccountDiscoveryWritePlan plan {
        {{SimRuntimeEpoch{5,9},{SimSlotId{1},"USIM"},4},1,"known-iccid"}, 0,
        SimSubscriptionId{7}, {{1},"known-iccid",std::nullopt,true,false},
        {SimSubscriptionId{7}, {1,0}, false,false,false,false,false}};
    const auto result=adapter.WriteDiscoveredAccount(plan);
    EXPECT_TRUE(result.simCallFinished_);
    EXPECT_FALSE(result.simWriteConfirmed_);
    EXPECT_FALSE(result.simAssignedSubscription_.has_value());
    EXPECT_EQ(result.simEffect_,SimEffectKnowledge::Unknown);
}

TEST(PairingReview, AllThreeSlotsPublicDetach)
{
    PrimaryEnvironment environment;
    QueueBaseline baseline;
    std::vector<std::unique_ptr<OwnedCardGraph>> graphs;
    std::vector<std::weak_ptr<SimStateManager>> states;
    for (int slot = 0; slot < 3; ++slot) {
        graphs.push_back(std::make_unique<OwnedCardGraph>(environment.simRil_, slot));
        states.push_back(graphs.back()->simState_);
    }
    for (auto &g : graphs) { g->Stop(); g->Stop(); }
    for (const auto &s : states) EXPECT_TRUE(s.expired());
    baseline.ExpectNoOwnedWork();
    EXPECT_EQ(environment.simRil_.use_count(), 1);
    std::lock_guard<std::mutex> lock(environment.simMutex_);
    EXPECT_TRUE(environment.simNotifications_.empty());
}
TEST(PairingReview, IccidObserverUnregisterReleasesSubscriber)
{
    PrimaryEnvironment environment;
    QueueBaseline baseline;
    auto state = std::make_shared<SimStateManager>(environment.simRil_);
    state->Init(0);
    auto observer = std::make_shared<AccountObserver>([] {});
    std::weak_ptr<AccountObserver> retiring = observer;
    state->RegisterCoreNotify(observer, RadioEvent::RADIO_SIM_ICCID_LOADED);
    state->UnRegisterCoreNotify(observer, RadioEvent::RADIO_SIM_ICCID_LOADED);
    state->UnRegisterCoreNotify(observer, RadioEvent::RADIO_SIM_ICCID_LOADED);
    observer.reset();
    EXPECT_TRUE(retiring.expired());
    state.reset();
    baseline.ExpectNoOwnedWork();
    EXPECT_EQ(environment.simRil_.use_count(), 1);
}

TEST(PairingReview, PartialInitializationAndRepeatedUnregister)
{
    PrimaryEnvironment environment;
    QueueBaseline baseline;
    auto state = std::make_shared<SimStateManager>(environment.simRil_); state->Init(0);
    auto missing = SimFileManager::CreateInstance({}, state);
    EXPECT_EQ(missing, nullptr); // real factory rejects absent RIL before File allocation
    auto observer = std::make_shared<AccountObserver>([] {});
    std::weak_ptr<AccountObserver> retiring = observer;
    state->RegisterCoreNotify(observer, RadioEvent::RADIO_CARD_TYPE_CHANGE);
    state->UnRegisterCoreNotify(observer, RadioEvent::RADIO_CARD_TYPE_CHANGE);
    state->UnRegisterCoreNotify(observer, RadioEvent::RADIO_CARD_TYPE_CHANGE);
    observer.reset(); EXPECT_TRUE(retiring.expired());
    std::weak_ptr<SimStateManager> weak = state; state.reset(); EXPECT_TRUE(weak.expired());
    baseline.ExpectNoOwnedWork();
    EXPECT_EQ(environment.simRil_.use_count(), 1);
}
TEST(PairingReview, DestroyThenReinitializeCardGraph)
{
    PrimaryEnvironment environment;
    QueueBaseline baseline;
    for (int generation = 0; generation < 2; ++generation) {
        OwnedCardGraph g(environment.simRil_);
        std::weak_ptr<SimStateManager> state = g.simState_;
        std::weak_ptr<IccFile> records = g.simRecords_;
        g.Stop(); EXPECT_TRUE(state.expired()); EXPECT_TRUE(records.expired());
        baseline.ExpectNoOwnedWork(); EXPECT_EQ(environment.simRil_.use_count(), 1);
    }
}
TEST(PairingReview, UnrelatedRuntimeWorkerIsBaseline)
{
    PrimaryEnvironment environment;
    auto unrelated = std::make_unique<ffrt::queue>("unrelated-runtime-worker");
    QueueBaseline baseline;
    EXPECT_GT(SimHost::GetSchedulerEvidence().workers, 0u);
    auto state = std::make_shared<SimStateManager>(environment.simRil_); state->Init(0);
    state.reset(); baseline.ExpectNoOwnedWork();
    EXPECT_GT(SimHost::GetSchedulerEvidence().workers, 0u); // independent worker is allowed
    unrelated.reset(); // preserve the existing fixture's isolated-process cleanup assertions
}

template<class M = SimManager, class F> void WithRealGraph(F body, bool locked = true)
{
    if constexpr (HasShutdown<M>::value) {
        WatchBoundaryScope watchers;
        PrimaryEnvironment s(true);
        // FFRT's caller executor is runtime-owned; create it before measuring
        // component queues. Stop is still required to drain all SIM tasks.
        ffrt::submit([] {}); ffrt::wait();
        QueueBaseline baseline;
        if (locked) ASSERT_TRUE(s.StartLockedCard());
        else {
            s.simManager_ = std::make_shared<M>(nullptr);
            ASSERT_TRUE(s.simManager_->OnInit(3));
            s.simLifetimeSamples_=TelLifetimeEvidence::Live();
        }
        auto manager = std::static_pointer_cast<M>(s.simManager_);
        body(s, manager, baseline);
    } else {
        ShutdownContract([](auto) {});
    }
}
TEST(ShutdownContract, ANormalPrimaryThenStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        s.ClearObservations(); s.Permit();
        EXPECT_CALL(*s.simRil_, SetPrimarySlot(1, testing::_)).WillOnce([](int slot, const auto &event) {
            auto reply = std::make_shared<RadioResponseInfo>(); reply->error = ErrType::NONE;
            PrimaryEnvironment::Reply({slot, event->GetOwner(), event->GetInnerEventId()}, reply); return 0;
        });
        EXPECT_EQ(s.SetPrimarySlotId(1), TELEPHONY_ERR_SUCCESS);
        testing::Test::RecordProperty("business", testing::Test::HasFailure() ? "FAIL" : "PASS");
        EXPECT_TRUE(manager->Stop()); VerifyStopped(s, manager, baseline);
    });
}
TEST(ShutdownContract, BThreeSlotsThenStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        EXPECT_EQ(manager->GetMaxSimCount(), 2); // physical capacity; assembly has three logical objects
        {
            std::lock_guard<std::mutex> lock(s.simMutex_);
            std::set<int> slots;
            for (const auto &r : s.simRegistrationLedger_)
                if (r.simActive_ && r.simEvent_ == RadioEvent::RADIO_SIM_STATE_CHANGE) slots.insert(r.simSlot_);
            EXPECT_EQ(slots, (std::set<int>{0, 1, 2}));
        }
        testing::Test::RecordProperty("business", "PASS");
        EXPECT_TRUE(manager->Stop()); VerifyStopped(s, manager, baseline);
    });
}
TEST(ShutdownContract, CPartialInitializationThenStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        EXPECT_EQ(manager->SetPrimarySlotId(1,true),TELEPHONY_ERR_NO_SIM_CARD);
        testing::Test::RecordProperty("business", "NOT_RUN");
        EXPECT_TRUE(manager->Stop()); VerifyStopped(s, manager, baseline);
    }, false);
}
TEST(PukManagerContract, CharacterizesUnobservedRemovedAndUnavailableDevice)
{
    WithRealGraph([](auto &, auto &manager, const auto &) {
        LockStatusResponse response {};
        const auto unobserved = manager->UnlockPuk(1, "2468", "12345678", response);
        EXPECT_EQ(unobserved, TELEPHONY_ERR_NO_SIM_CARD);
        RecordProperty("unobserved", unobserved);
        EXPECT_TRUE(manager->Stop());
    }, false);

    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        using testing::_;
        bool present = false;
        ASSERT_EQ(manager->HasSimCard(1, present), TELEPHONY_ERR_SUCCESS);
        ASSERT_TRUE(present);
        EXPECT_CALL(*s.simRil_, UnlockPuk(1, "12345678", "2468", _))
            .WillOnce(testing::Return(TELEPHONY_ERR_LOCAL_PTR_NULL));
        LockStatusResponse response {};
        const auto unavailable = manager->UnlockPuk(1, "2468", "12345678", response);
        EXPECT_EQ(unavailable, CORE_ERR_SIM_CARD_UPDATE_FAILED);
        RecordProperty("device_unavailable", unavailable);

        EXPECT_CALL(*s.simRil_, GetSimStatus(1, _)).WillRepeatedly([](int slot, const auto &event) {
            auto absent = PrimaryEnvironment::CardStatus(slot);
            absent->simState = ICC_CARD_ABSENT;
            absent->iccid.clear();
            PrimaryEnvironment::Reply({slot, event->GetOwner(), event->GetInnerEventId(), 0, event->GetParam()}, absent);
            return TELEPHONY_ERR_SUCCESS;
        });
        ASSERT_EQ(manager->RefreshSimState(1), TELEPHONY_ERR_SUCCESS);
        present = false;
        ASSERT_EQ(manager->HasSimCard(1, present), TELEPHONY_ERR_SUCCESS);
        ASSERT_FALSE(present);
        const auto removed = manager->UnlockPuk(1, "2468", "12345678", response);
        EXPECT_EQ(removed, TELEPHONY_ERR_NO_SIM_CARD);
        RecordProperty("removed", removed);
        EXPECT_TRUE(manager->Stop()); VerifyStopped(s, manager, baseline);
    });
}
TEST(ShutdownContract, DRepeatedStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        auto first = std::async(std::launch::async, [&] { return manager->Stop(); });
        auto second = std::async(std::launch::async, [&] { return manager->Stop(); });
        EXPECT_TRUE(first.get()); EXPECT_TRUE(second.get()); EXPECT_TRUE(manager->Stop());
        testing::Test::RecordProperty("business", "NOT_RUN"); VerifyStopped(s, manager, baseline);
    });
}
template<class S, class M> void StopWithReply(S &s, M &manager, const QueueBaseline &baseline, bool error)
{
    std::optional<PrimaryEnvironment::Pending> request;
    s.ClearObservations(); s.Permit();
    EXPECT_CALL(*s.simRil_, SetPrimarySlot(1, testing::_)).WillOnce([&](int slot, const auto &event) {
        std::lock_guard<std::mutex> lock(s.simMutex_);
        request = PrimaryEnvironment::Pending{slot, event->GetOwner(), event->GetInnerEventId()};
        s.simChanged_.notify_all(); return 0;
    });
    auto caller = std::async(std::launch::async, [&] { return s.SetPrimarySlotId(1); });
    {
        std::unique_lock<std::mutex> lock(s.simMutex_);
        EXPECT_TRUE(s.simChanged_.wait_for(lock, 3s, [&] { return request.has_value(); }));
    }
    auto stop = std::async(std::launch::async, [&] { return manager->Stop(); });
    auto deadline = std::chrono::steady_clock::now() + 3s;
    while (!manager->IsStopping() && !manager->IsStopped() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    EXPECT_TRUE(manager->IsStopping());
    EXPECT_EQ(stop.wait_for(0s), std::future_status::timeout);
    if (request) {
        auto response = std::make_shared<RadioResponseInfo>();
        response->error = error ? ErrType::ERR_GENERIC_FAILURE : ErrType::NONE;
        PrimaryEnvironment::Reply(*request, response);
    }
    EXPECT_EQ(caller.get(), error ? TELEPHONY_ERR_LOCAL_PTR_NULL : TELEPHONY_ERR_SUCCESS);
    testing::Test::RecordProperty("business", testing::Test::HasFailure() ? "FAIL" : "PASS");
    EXPECT_TRUE(stop.get()); VerifyStopped(s, manager, baseline);
}
TEST(ShutdownContract, EInFlightSuccessCompletesBeforeRelease)
{ WithRealGraph([](auto &s, auto &manager, const auto &baseline) { StopWithReply(s, manager, baseline, false); }); }
TEST(ShutdownContract, FErrorReplyDuringStoppingKeepsOriginalResult)
{ WithRealGraph([](auto &s, auto &manager, const auto &baseline) { StopWithReply(s, manager, baseline, true); }); }
TEST(ShutdownContract, GDelayedDispatchAfterStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        // Snapshot the real pending FFRT callbacks, not fabricated SIM results.
        auto delayed = SimHost::CapturePendingActions("SimStateHandle");
        EXPECT_EQ(delayed.size(),3u);
        EXPECT_TRUE(manager->Stop()); VerifyStopped(s, manager, baseline);
        unsigned writes;
        { std::lock_guard<std::mutex> lock(s.simMutex_); writes = s.simWrites_.size(); }
        for (auto &action : delayed) action(); // committed-before-cancel late-dispatch race
        { std::lock_guard<std::mutex> lock(s.simMutex_); EXPECT_EQ(s.simWrites_.size(), writes); }
        baseline.ExpectNoOwnedWork();
        testing::Test::RecordProperty("business", "NOT_RUN");
    });
}
TEST(ShutdownContract, HDestroyAndCreateNewGraph)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        EXPECT_TRUE(manager->Stop()); VerifyStopped(s, manager, baseline);
        std::weak_ptr<SimManager> old = manager;
        s.simCore_.SetSimManager(nullptr); CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
        s.simManager_.reset(); manager.reset(); EXPECT_TRUE(old.expired());
        // A new instance is supported; re-OnInit of a stopped instance is a separate contract.
        {
            std::lock_guard<std::mutex> lock(s.simMutex_);
            s.simAccountLoaded_ = false; s.simAutoStatus_ = false; s.simStatusRequests_.clear(); s.simUpdates_ = 0;
        }
        s.simAccountObserver_.reset();
        ASSERT_TRUE(s.StartLockedCard());
        auto replacement = std::static_pointer_cast<typename std::decay_t<decltype(manager)>::element_type>(s.simManager_);
        EXPECT_TRUE(replacement->Stop()); VerifyStopped(s, replacement, baseline);
        testing::Test::RecordProperty("business", "NOT_RUN");
    });
}

TEST(ShutdownExtra, CoreLegacyHostCoordinatesRealManagerStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        auto unrelatedRilConsumer=s.simRil_;
        CoreLegacyHostStop host(s.simCore_,manager);
        EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::Drained);
        EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::Drained);
        EXPECT_EQ(unrelatedRilConsumer.get(),s.simRil_.get());
        EXPECT_TRUE(unrelatedRilConsumer);
        unrelatedRilConsumer.reset();
        VerifyStopped(s,manager,baseline);
    });
}

TEST(ShutdownExtra, CoreLegacyHostRetainsManagerAfterStopFailureAndRetries)
{
    WatchBoundaryScope watchers;
    PrimaryEnvironment s(true);ffrt::submit([]{});ffrt::wait();QueueBaseline baseline;
    ASSERT_TRUE(s.StartLockedCard());
    CoreLegacyHostStop host(s.simCore_,std::static_pointer_cast<SimManager>(s.simManager_));
    FailWatcherRemoval(true);
    EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::ManagerStopFailed);
    EXPECT_TRUE(std::static_pointer_cast<SimManager>(s.simManager_)->IsStopping());
    EXPECT_EQ(s.simCore_.AcceptedCallsDrained(),true);
    FailWatcherRemoval(false);
    EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::Drained);
    VerifyStopped(s,s.simManager_,baseline);
}

TEST(ShutdownExtra, CoreEntrySealDrainsAcceptedIpcBeforeLegacyStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        auto callback=sptr<BlockingRawCallback>(new BlockingRawCallback());
        EXPECT_EQ(s.simCore_.HasSimCard(0,callback),TELEPHONY_ERR_SUCCESS);
        ASSERT_EQ(callback->simEntered_.get_future().wait_for(3s),std::future_status::ready);
        CoreLegacyHostStop host(s.simCore_,manager);
        s.simCore_.StopAccepting();
        auto drain=std::async(std::launch::async,[&] { return host.StopAndDrain(); });
        ASSERT_TRUE(host.WaitUntilStopping());
        EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::AlreadyStopping);
        EXPECT_FALSE(s.simCore_.AcceptedCallsDrained());
        EXPECT_EQ(s.simCore_.SetPrimarySlotId(1),TELEPHONY_ERR_LOCAL_PTR_NULL);
        callback->simGo_.set_value();
        EXPECT_EQ(drain.get(),CoreLegacyHostStop::Result::Drained);
        EXPECT_EQ(callback->simTransfers_.load(),1u);
        EXPECT_EQ(callback->simTransferErrors_.load(),1u);
        EXPECT_TRUE(StopExternalRunner());
        VerifyStopped(s,manager,baseline);
    });
}

TEST(ShutdownExtra, CoreCallbackMayRequestSealWithoutWaitingForSelf)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        auto callback=sptr<BlockingRawCallback>(new BlockingRawCallback(true));
        callback->simCore_=&s.simCore_;
        EXPECT_EQ(s.simCore_.HasSimCard(0,callback),TELEPHONY_ERR_SUCCESS);
        ASSERT_EQ(callback->simEntered_.get_future().wait_for(3s),std::future_status::ready);
        EXPECT_FALSE(s.simCore_.AcceptedCallsDrained());
        callback->simGo_.set_value();
        EXPECT_TRUE(s.simCore_.WaitForAcceptedCallsDrained(3s));
        EXPECT_TRUE(manager->Stop());
        EXPECT_EQ(callback->simTransferErrors_.load(),1u);
        EXPECT_TRUE(StopExternalRunner());
        VerifyStopped(s,manager,baseline);
    });
}

TEST(ShutdownExtra, CorePostTaskFailureReturnsNoCompletionOwnership)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        EXPECT_TRUE(StopExternalRunner());
        auto callback=sptr<BlockingRawCallback>(new BlockingRawCallback());
        EXPECT_EQ(s.simCore_.HasSimCard(0,callback),TELEPHONY_ERR_LOCAL_PTR_NULL);
        EXPECT_EQ(callback->simTransfers_.load(),0u);
        EXPECT_TRUE(s.simCore_.AcceptedCallsDrained());
        EXPECT_TRUE(StartExternalRunner());
        EXPECT_TRUE(manager->Stop());
        VerifyStopped(s,manager,baseline);
    });
}

TEST(RealStateQueries, RawUnknownWithPhysicalCard)
{
    WithRealGraph([](auto &environment, auto &manager, const auto &baseline) {
        using testing::_;
        const auto check = [&](int slot, SimState expectedState, IccSimStatus expectedIcc, CardType expectedType) {
            bool present = false;
            SimState state = SimState::SIM_STATE_NOT_PRESENT;
            IccSimStatus icc = IccSimStatus::ICC_CARD_ABSENT;
            CardType type = CardType::UNKNOWN_CARD;
            EXPECT_EQ(manager->HasSimCard(slot, present), TELEPHONY_ERR_SUCCESS);
            EXPECT_TRUE(present);
            EXPECT_EQ(manager->GetSimState(slot, state), TELEPHONY_ERR_SUCCESS);
            EXPECT_EQ(state, expectedState);
            EXPECT_EQ(manager->GetSimIccStatus(slot, icc), TELEPHONY_ERR_SUCCESS);
            EXPECT_EQ(icc, expectedIcc);
            EXPECT_EQ(manager->GetCardType(slot, type), TELEPHONY_ERR_SUCCESS);
            EXPECT_EQ(type, expectedType);
        };
        // READY starts real Records loading. Keep the device boundary strict and
        // explicitly return unavailable for the unrelated IMSI and EF reads.
        EXPECT_CALL(*environment.simRil_, GetImsi(1, _)).WillRepeatedly(testing::Return(TELEPHONY_ERR_RIL_CMD_FAIL));
        EXPECT_CALL(*environment.simRil_, GetSimIO(1, _, _)).WillRepeatedly([](int slot, const auto &info, const auto &event) {
            EXPECT_THAT(info.fileId, testing::AnyOf(ELEMENTARY_FILE_ICCID, ELEMENTARY_FILE_LI, ELEMENTARY_FILE_PBR,
                ELEMENTARY_FILE_AD, ELEMENTARY_FILE_SST, ELEMENTARY_FILE_GID1, ELEMENTARY_FILE_GID2,
                ELEMENTARY_FILE_CFIS, ELEMENTARY_FILE_CFF_CPHS, ELEMENTARY_FILE_VOICE_MAIL_INDICATOR_CPHS));
            EXPECT_EQ(info.command, 0xc0);
            auto request = event->template GetUniqueObject<IccToRilMsg>();
            if (!request) { throw std::logic_error("Missing Records I/O holder"); }
            auto reply = std::make_shared<IccFromRilMsg>(request->controlHolder);
            auto error = std::make_shared<RadioResponseInfo>();
            error->error = ErrType::ERR_GENERIC_FAILURE;
            reply->fileData.exception = error;
            PrimaryEnvironment::Reply({slot, event->GetOwner(), event->GetInnerEventId()}, reply);
            return TELEPHONY_ERR_SUCCESS;
        });
        std::atomic<int32_t> rawStatus {ICC_CONTENT_READY};
        EXPECT_CALL(*environment.simRil_, GetSimStatus(1, _))
            .WillRepeatedly(testing::Invoke([&](int slot, const auto &event) {
                auto response = PrimaryEnvironment::CardStatus(slot);
                response->simState = rawStatus.load();
                PrimaryEnvironment::Reply({slot, event->GetOwner(), event->GetInnerEventId(), 0, event->GetParam()},
                    response);
                return TELEPHONY_ERR_SUCCESS;
            }));
        ASSERT_EQ(manager->RefreshSimState(1), TELEPHONY_ERR_SUCCESS);
        check(1, SimState::SIM_STATE_READY, IccSimStatus::ICC_CONTENT_READY, CardType::SINGLE_MODE_USIM_CARD);
        ASSERT_TRUE(SimHost::AwaitSchedulerReadyIdle(5s));
        rawStatus = ICC_CONTENT_UNKNOWN;
        ASSERT_EQ(manager->RefreshSimState(1), TELEPHONY_ERR_SUCCESS);
        check(1, SimState::SIM_STATE_UNKNOWN, IccSimStatus::ICC_CONTENT_UNKNOWN, CardType::SINGLE_MODE_USIM_CARD);
        EXPECT_TRUE(manager->Stop());
        VerifyStopped(environment, manager, baseline);
    });
}

TEST(ShutdownExtra, StateQueriesPreserveCallerOutputOnUnavailableSlot)
{
    WithRealGraph([](auto &environment, auto &manager, const auto &baseline) {
        const auto check = [&](int slot, int32_t presenceResult, bool stopped) {
            bool present = true;
            SimState state = SimState::SIM_STATE_LOCKED;
            IccSimStatus icc = IccSimStatus::ICC_CONTENT_PUK;
            CardType type = CardType::SINGLE_MODE_ISIM_CARD;
            EXPECT_EQ(manager->HasSimCard(slot, present), presenceResult);
            EXPECT_TRUE(present); // Direct Manager keeps a true sentinel even when no card is found.
            const auto stateResult = stopped ? TELEPHONY_ERR_LOCAL_PTR_NULL : TELEPHONY_ERR_SUCCESS;
            EXPECT_EQ(manager->GetSimState(slot, state), stateResult);
            EXPECT_EQ(state, stopped ? SimState::SIM_STATE_LOCKED : SimState::SIM_STATE_NOT_PRESENT);
            EXPECT_EQ(manager->GetSimIccStatus(slot, icc), stateResult);
            EXPECT_EQ(icc, stopped ? IccSimStatus::ICC_CONTENT_PUK : IccSimStatus::ICC_CARD_ABSENT);
            EXPECT_EQ(manager->GetCardType(slot, type),
                stopped ? TELEPHONY_ERR_LOCAL_PTR_NULL : TELEPHONY_ERR_NO_SIM_CARD);
            EXPECT_EQ(type, CardType::SINGLE_MODE_ISIM_CARD);
        };
        check(1, TELEPHONY_ERR_SUCCESS, false); // Valid manager slot with no initialized Handle.
        check(-1, TELEPHONY_ERR_LOCAL_PTR_NULL, false);
        check(99, TELEPHONY_ERR_LOCAL_PTR_NULL, false);
        EXPECT_TRUE(manager->Stop());
        check(1, TELEPHONY_ERR_LOCAL_PTR_NULL, true);
        VerifyStopped(environment, manager, baseline);
    }, false);
}

TEST(ShutdownExtra, WatcherLateCallbackAfterOwnerDestruction)
{
    std::vector<WatchedCallback> callbacks;
    {
        WatchBoundaryScope watchers;
        PrimaryEnvironment s(true); ffrt::submit([]{});ffrt::wait();QueueBaseline baseline;
        ASSERT_TRUE(s.StartLockedCard());callbacks=WatchCallbacks();ASSERT_EQ(callbacks.size(),5u);
        for(auto &callback:callbacks)callback.simInvoke_(); // real registered callback while Running
        EXPECT_TRUE(s.simManager_->Stop());VerifyStopped(s,s.simManager_,baseline);
        EXPECT_EQ(ActiveWatchers(),0u);
        for(auto &callback:callbacks)callback.simInvoke_(); // closed context while root still alive
    }
    for(auto &callback:callbacks)callback.simInvoke_(); // stale service copy after all actors destroyed
}
TEST(ShutdownExtra, PartialWatcherRegistration)
{
    WatchBoundaryScope watchers;FailWatcherRegistration(1);
    PrimaryEnvironment s(true);ffrt::submit([]{});ffrt::wait();QueueBaseline baseline;
    ASSERT_TRUE(s.StartLockedCard());ASSERT_EQ(ActiveWatchers(),4u);
    EXPECT_TRUE(s.simManager_->Stop());VerifyStopped(s,s.simManager_,baseline);
}
TEST(ShutdownExtra, FailedWatcherRemovalKeepsStoppingAndRetries)
{
    WatchBoundaryScope watchers;
    PrimaryEnvironment s(true);ffrt::submit([]{});ffrt::wait();QueueBaseline baseline;
    ASSERT_TRUE(s.StartLockedCard());auto callbacks=WatchCallbacks();ASSERT_EQ(callbacks.size(),5u);
    FailWatcherRemoval(true);EXPECT_FALSE(s.simManager_->Stop());
    EXPECT_TRUE(s.simManager_->IsStopping());EXPECT_FALSE(s.simManager_->IsStopped());EXPECT_EQ(ActiveWatchers(),5u);
    unsigned writes;{std::lock_guard<std::mutex> lock(s.simMutex_);writes=s.simWrites_.size();}
    for(auto &callback:callbacks)callback.simInvoke_(); // service still registered, actor access is fenced
    {std::lock_guard<std::mutex> lock(s.simMutex_);EXPECT_EQ(s.simWrites_.size(),writes);}
    FailWatcherRemoval(false);EXPECT_TRUE(s.simManager_->Stop());VerifyStopped(s,s.simManager_,baseline);
}
TEST(ShutdownExtra, ObserverReleaseOutsideLockAllowsReentrantDestruction)
{
    ObserverHandler observers;
    struct Reentrant final:TelEventHandler {
        ObserverHandler &simOwner_;bool &simDestroyed_;
        Reentrant(ObserverHandler &o,bool &d)
            : TelEventHandler("reentrant-subscriber"), simOwner_(o), simDestroyed_(d) {}
        ~Reentrant(){simOwner_.RemoveAll();simDestroyed_=true;}
    };
    bool destroyed=false;auto subscriber=std::make_shared<Reentrant>(observers,destroyed);
    observers.RegObserver(17,subscriber);std::weak_ptr<Reentrant> weak=subscriber;
    subscriber.reset();observers.RemoveAll();EXPECT_TRUE(destroyed);EXPECT_TRUE(weak.expired());
}
void StopC1AtPhase(unsigned stopStage)
{
    WatchBoundaryScope watchers;PrimaryEnvironment s;
    ffrt::submit([]{});ffrt::wait();QueueBaseline baseline;
    ASSERT_TRUE(s.StartLockedCard());s.ClearObservations();s.Permit();
    EXPECT_CALL(*s.simRil_,SetPrimarySlot(testing::_,testing::_)).Times(0);
    EXPECT_CALL(*s.simRil_,GetRadioProtocol(testing::_,testing::_)).Times(2).WillRepeatedly([](int slot,const auto &event){
        auto value=std::make_shared<RadioProtocol>();value->slotId=slot;value->modemId=slot;value->technology=slot?0x22:0x11;
        PrimaryEnvironment::Reply({slot,event->GetOwner(),event->GetInnerEventId()},value);return 0;
    });
    s.simManager_->GetRadioProtocol(0);s.simManager_->GetRadioProtocol(1);
    auto deadline=std::chrono::steady_clock::now()+3s;
    while(s.simManager_->GetRadioProtocolSlotIdByModemId(1)!=1 && std::chrono::steady_clock::now()<deadline)std::this_thread::yield();
    ASSERT_EQ(s.simManager_->GetRadioProtocolSlotIdByModemId(1),1);
    struct Request {PrimaryEnvironment::Pending simTransport_;RadioProtocol simValue_;};std::vector<Request> requests;
    EXPECT_CALL(*s.simRil_,SetRadioProtocol(testing::_,testing::_,testing::_)).Times(6).WillRepeatedly([&](int slot,RadioProtocol value,const auto &event){
        EXPECT_EQ(value.slotId,slot);EXPECT_TRUE(std::dynamic_pointer_cast<RadioProtocolController>(event->GetOwner()));
        std::lock_guard<std::mutex> lock(s.simMutex_);requests.push_back({{slot,event->GetOwner(),event->GetInnerEventId()},value});s.simChanged_.notify_all();return 0;
    });
    auto caller=std::async(std::launch::async,[&]{return s.simCore_.SetPrimarySlotId(1);});std::future<bool> stopper;int session=-1;
    for(unsigned stage=0;stage<3;++stage){
        std::vector<Request> pair;
        {std::unique_lock<std::mutex> lock(s.simMutex_);
         ASSERT_TRUE(s.simChanged_.wait_for(lock,3s,[&]{return requests.size()>=(stage+1)*2;}));
         pair.assign(requests.begin()+stage*2,requests.begin()+stage*2+2);
         EXPECT_EQ(caller.wait_for(0s),std::future_status::timeout);
         // C1 saves tentative parameters before CHECK and restores them on failure.
         // A successful MAIN/DATA broadcast must still wait for COMPLETE.
         for(const auto &want:s.simBroadcasts_)
             EXPECT_NE(want.GetAction(),EventFwk::CommonEventSupport::COMMON_EVENT_SIM_CARD_DEFAULT_MAIN_SUBSCRIPTION_CHANGED);}
        if(stage==stopStage){
            stopper=std::async(std::launch::async,[&]{return s.simManager_->Stop();});auto limit=std::chrono::steady_clock::now()+3s;
            while(!s.simManager_->IsStopping()&&!s.simManager_->IsStopped()&&std::chrono::steady_clock::now()<limit)std::this_thread::yield();
            ASSERT_TRUE(s.simManager_->IsStopping());EXPECT_EQ(stopper.wait_for(0s),std::future_status::timeout);
            EXPECT_EQ(s.simManager_->SetPrimarySlotId(0,true),TELEPHONY_ERR_LOCAL_PTR_NULL)<<"NEW_REQUEST_REJECTED_WHILE_STOPPING";
        }
        for(auto &request:pair){
            auto reply=std::make_shared<RadioProtocol>(request.simValue_);
            if(session<0)session=reply->sessionId;EXPECT_EQ(reply->sessionId,session);
            EXPECT_EQ(static_cast<int>(reply->phase),stage==0?1:stage==1?2:4);
            EXPECT_EQ(reply->modemId,stage==0?request.simTransport_.simSlot_:1-request.simTransport_.simSlot_);
            std::cout<<"STOP_C1 stage="<<stage<<" session="<<session<<" slot="<<request.simTransport_.simSlot_<<"\n";
            PrimaryEnvironment::Reply(request.simTransport_,reply);
            if(stage==1){
                reply=std::make_shared<RadioProtocol>(*reply);reply->phase=RadioProtocolPhase::RADIO_PROTOCOL_PHASE_NOTIFY;
                reply->status=RadioProtocolStatus::RADIO_PROTOCOL_STATUS_SUCCESS;
                std::weak_ptr<AppExecFwk::EventHandler> owner;
                {std::lock_guard<std::mutex> lock(s.simMutex_);owner=s.simNotifications_.at({request.simTransport_.simSlot_,RADIO_SIM_RADIO_PROTOCOL_NOTIFY});}
                PrimaryEnvironment::Reply({request.simTransport_.simSlot_,owner,RADIO_SIM_RADIO_PROTOCOL_NOTIFY},reply);
            }
        }
    }
    ASSERT_EQ(caller.wait_for(3s),std::future_status::ready);EXPECT_EQ(caller.get(),TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(stopper.wait_for(3s),std::future_status::ready);EXPECT_TRUE(stopper.get());
    {std::lock_guard<std::mutex> lock(s.simMutex_);EXPECT_EQ(s.simParametersDb_["persist.telephony.MainSlotId"],"1");s.ExpectNotifications(true,1,false);}
    testing::Test::RecordProperty("business","PASS");VerifyStopped(s,s.simManager_,baseline);
}
TEST(ShutdownExtra,C1StopAtCheck){StopC1AtPhase(0);}
TEST(ShutdownExtra,C1StopAtUpdate){StopC1AtPhase(1);}
TEST(ShutdownExtra,C1StopAtComplete){StopC1AtPhase(2);}

TEST(ShutdownExtra, WatcherInFlightIsDrainedAndSelfStopIsRejected)
{
    WatchBoundaryScope watchers;PrimaryEnvironment s(true);ffrt::submit([]{});ffrt::wait();QueueBaseline baseline;
    std::promise<void> entered,release;auto released=release.get_future().share();std::atomic<bool> intercept{false};
    // Configure all mock behavior before any production threads start. Only an
    // atomic latch changes during execution; no concurrent EXPECT_CALL mutation.
    s.simBeforeParameterRead_=[&](const char *key){
        if(std::string(key)!="persist.ril.reboot_detect_sim0" || !intercept.exchange(false))return;
        EXPECT_FALSE(s.simManager_->Stop())<<"CALLBACK_MUST_NOT_WAIT_FOR_ITSELF";
        EXPECT_FALSE(s.simManager_->IsStopping());entered.set_value();released.wait();
    };
    ASSERT_TRUE(s.StartLockedCard());auto callbacks=WatchCallbacks();
    auto it=std::find_if(callbacks.begin(),callbacks.end(),
        [](const auto &c){return c.simKey_=="persist.ril.reboot_detect_sim0";});
    ASSERT_NE(it,callbacks.end());
    intercept=true;
    auto callback=std::async(std::launch::async,[&]{it->simInvoke_();});
    ASSERT_EQ(entered.get_future().wait_for(3s),std::future_status::ready);
    auto stopper=std::async(std::launch::async,[&]{return s.simManager_->Stop();});auto deadline=std::chrono::steady_clock::now()+3s;
    while(!s.simManager_->IsStopping() && std::chrono::steady_clock::now()<deadline)std::this_thread::yield();
    EXPECT_TRUE(s.simManager_->IsStopping());EXPECT_EQ(stopper.wait_for(0s),std::future_status::timeout);
    release.set_value();callback.get();EXPECT_TRUE(stopper.get());VerifyStopped(s,s.simManager_,baseline);
    s.simBeforeParameterRead_={};
}

TEST(ShutdownExtra, OwnedTaskClosureDestructionIsPartOfStopBarrier)
{
    for(bool threadMode:{false,true}) {
        auto group=std::make_shared<TelLifecycle>();
        std::promise<void> entered,release,start;auto released=release.get_future().share();auto started=start.get_future().share();
        struct ExitLatch {
            std::promise<void> &simEntered_;std::shared_future<void> simReleased_;
            ExitLatch(std::promise<void> &e,std::shared_future<void> r)
                : simEntered_(e), simReleased_(std::move(r)) {}
            ~ExitLatch(){simEntered_.set_value();simReleased_.wait();}
        };
        auto latch=std::make_shared<ExitLatch>(entered,released);std::weak_ptr<ExitLatch> weak=latch;
        auto resource=std::make_shared<int>(17);std::weak_ptr<int> resourceWeak=resource;
        ASSERT_TRUE(group->Submit(resource,[latch,started]{started.wait();},threadMode));resource.reset();latch.reset();start.set_value();
        ASSERT_EQ(entered.get_future().wait_for(3s),std::future_status::ready);
        auto stop=std::async(std::launch::async,[&]{
            auto deadline=std::chrono::steady_clock::now()+3s;
            if(!group->BeginStop(deadline))return false;
            if(!group->SealWhenIdle([]{return true;},deadline)){group->FinishStop(false);return false;}
            group->JoinOwnedWork();group->FinishStop(true);return true;
        });
        auto deadline=std::chrono::steady_clock::now()+3s;
        while(group->GetState()==TelLifecycle::State::Running && std::chrono::steady_clock::now()<deadline)std::this_thread::yield();
        EXPECT_EQ(group->GetState(),TelLifecycle::State::Stopping);
        EXPECT_EQ(stop.wait_for(0s),std::future_status::timeout);
        release.set_value();EXPECT_TRUE(stop.get());EXPECT_TRUE(weak.expired());EXPECT_TRUE(resourceWeak.expired());
        EXPECT_EQ(group->GetState(),TelLifecycle::State::Stopped);
        SimHost::StopCallingThreadTasks();EXPECT_TRUE(SimHost::AwaitSchedulerStopped(3s));
    }
}
} // namespace
