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
        : requestStopFromCallback_(requestStopFromCallback) {}
    CoreServiceSim *core {nullptr};
    void Transfer(std::function<void(MessageParcel &)> writer, MessageParcel &data) override
    {
        entered.set_value();
        ++transfers;
        try { writer(data); } catch (...) { ++transferErrors; }
        if (requestStopFromCallback_ && core) { core->StopAccepting(); }
        release.wait();
    }
    std::atomic<unsigned> transfers {0};
    std::atomic<unsigned> transferErrors {0};
    std::promise<void> entered;
    std::promise<void> go;
    std::shared_future<void> release=go.get_future().share();
private:
    bool requestStopFromCallback_;
};

TEST(AccountProviderHost, AdapterMatchDistinguishesFailureFromConfirmedNoRow)
{
    using namespace testing;
    ControlledSimRdb failureRdb;
    EXPECT_CALL(failureRdb,QueryDataByIccId("failure",_)).WillOnce(Return(-1));
    AccountStoreAdapter failureAdapter(failureRdb);
    const auto failed=failureAdapter.MatchAccountByIccid("failure");
    EXPECT_FALSE(failed.callFinished);
    EXPECT_EQ(failed.legacyResult,-1);

    ControlledSimRdb emptyRdb;
    EXPECT_CALL(emptyRdb,QueryDataByIccId("empty",_)).WillOnce(Return(TELEPHONY_ERR_SUCCESS));
    AccountStoreAdapter emptyAdapter(emptyRdb);
    const auto empty=emptyAdapter.MatchAccountByIccid("empty");
    EXPECT_TRUE(empty.callFinished);
    EXPECT_FALSE(empty.existing.has_value());

    ControlledSimRdb knownRdb;
    EXPECT_CALL(knownRdb,QueryDataByIccId("known",_)).WillOnce(Invoke(
        [](const std::string &, SimRdbInfo &row) {
            row.simId=7;row.iccId="known";row.slotIndex=1;row.isActive=1;return TELEPHONY_ERR_SUCCESS;
        }));
    AccountStoreAdapter knownAdapter(knownRdb);
    const auto known=knownAdapter.MatchAccountByIccid("known");
    EXPECT_TRUE(known.callFinished);
    ASSERT_TRUE(known.existing.has_value());
    EXPECT_EQ(known.existing->subscription.legacySimId,7);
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
    AccountStoreAdapter adapter(rdb);
    const auto current=adapter.LoadAccounts({AccountReadView::Current,3});
    const auto historical=adapter.LoadAccounts({AccountReadView::Historical,4});
    ASSERT_TRUE(current.complete); ASSERT_EQ(current.rows.size(),1u);
    ASSERT_EQ(current.storedRoles.size(),1u);
    EXPECT_TRUE(current.storedRoles.front().voice);
    EXPECT_EQ(current.request.loadAttempt,3u);
    ASSERT_TRUE(historical.complete); EXPECT_EQ(historical.request.loadAttempt,4u);
}

TEST(AccountProviderHost, LoadAccountsFailureIsNotReplaceableEmptySuccess)
{
    using namespace testing;
    ControlledSimRdb rdb;
    EXPECT_CALL(rdb,QueryAllValidData(_)).WillOnce(Return(-1));
    EXPECT_CALL(rdb,QueryAllData(_)).WillOnce(Invoke([](std::vector<SimRdbInfo> &) {
        return TELEPHONY_ERR_SUCCESS;
    }));
    AccountStoreAdapter adapter(rdb);
    const auto failed=adapter.LoadAccounts({AccountReadView::Current,1});
    const auto empty=adapter.LoadAccounts({AccountReadView::Historical,1});
    EXPECT_FALSE(failed.complete); EXPECT_FALSE(failed.legacyReturn);
    EXPECT_TRUE(empty.complete); EXPECT_TRUE(empty.rows.empty());
}

TEST(AccountProviderHost, AdapterUsesOneInsertThenReadBackIdentity)
{
    using namespace testing;
    ControlledSimRdb rdb;
    EXPECT_CALL(rdb,InsertData(_,Truly([](const DataShare::DataShareValuesBucket &values) {
        bool valid=false; auto iccid=values.Get(SimData::ICC_ID,valid); return valid &&
            std::get<std::string>(iccid.value)=="new-iccid";
    }))).WillOnce([](int64_t &id, const auto &) { id=41; return 41; });
    AccountStoreAdapter adapter(rdb);
    const AccountDiscoveryWritePlan plan {
        {{RuntimeEpoch{5,9},{SlotId{1},"USIM"},4},1,"new-iccid"}, 0,
        std::nullopt, {{1},"new-iccid",std::nullopt,true,false},
        {std::nullopt, {1,0}, false,false,false,false,true}};
    AccountDiscoveryStoreResult result;
    EXPECT_CALL(rdb,QueryDataByIccId("new-iccid",_)).WillOnce(Invoke(
        [&](const std::string &, SimRdbInfo &row) {
            row.simId=41;row.iccId="new-iccid";row.slotIndex=1;row.isActive=1;row.isEsim=0;
            return TELEPHONY_ERR_SUCCESS;
        }));
    result=adapter.WriteDiscoveredAccount(plan);
    EXPECT_TRUE(result.writeConfirmed);
    EXPECT_EQ(result.effect,EffectKnowledge::ConfirmedApplied);
    ASSERT_TRUE(result.assignedSubscription.has_value());
    EXPECT_EQ(result.assignedSubscription->legacySimId,41);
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
    AccountStoreAdapter adapter(rdb);
    const AccountDiscoveryWritePlan plan {
        {{RuntimeEpoch{5,9},{SlotId{1},"USIM"},4},1,"known-iccid"}, 0,
        SubscriptionId{7}, {{1},"known-iccid",std::nullopt,true,false},
        {SubscriptionId{7}, {1,0}, false,false,false,false,false}};
    const auto result=adapter.WriteDiscoveredAccount(plan);
    EXPECT_EQ(result.legacyResult,0);
    EXPECT_TRUE(result.assignedSubscription.has_value());
    EXPECT_FALSE(result.writeConfirmed);
    EXPECT_EQ(result.effect,EffectKnowledge::Unknown);
}

TEST(AccountProviderHost, AdapterDoesNotTurnUnknownReadBackIntoSuccess)
{
    using namespace testing;
    ControlledSimRdb rdb;
    EXPECT_CALL(rdb,UpdateDataByIccId("known-iccid",_)).WillOnce(Return(TELEPHONY_ERR_SUCCESS));
    EXPECT_CALL(rdb,QueryDataByIccId("known-iccid",_)).WillOnce(Return(-1));
    AccountStoreAdapter adapter(rdb);
    const AccountDiscoveryWritePlan plan {
        {{RuntimeEpoch{5,9},{SlotId{1},"USIM"},4},1,"known-iccid"}, 0,
        SubscriptionId{7}, {{1},"known-iccid",std::nullopt,true,false},
        {SubscriptionId{7}, {1,0}, false,false,false,false,false}};
    const auto result=adapter.WriteDiscoveredAccount(plan);
    EXPECT_TRUE(result.callFinished);
    EXPECT_FALSE(result.writeConfirmed);
    EXPECT_FALSE(result.assignedSubscription.has_value());
    EXPECT_EQ(result.effect,EffectKnowledge::Unknown);
}

TEST(PairingReview, AllThreeSlotsPublicDetach)
{
    PrimaryEnvironment environment;
    QueueBaseline baseline;
    std::vector<std::unique_ptr<OwnedCardGraph>> graphs;
    std::vector<std::weak_ptr<SimStateManager>> states;
    for (int slot = 0; slot < 3; ++slot) {
        graphs.push_back(std::make_unique<OwnedCardGraph>(environment.ril, slot));
        states.push_back(graphs.back()->state);
    }
    for (auto &g : graphs) { g->Stop(); g->Stop(); }
    for (const auto &s : states) EXPECT_TRUE(s.expired());
    baseline.ExpectNoOwnedWork();
    EXPECT_EQ(environment.ril.use_count(), 1);
    std::lock_guard<std::mutex> lock(environment.mutex);
    EXPECT_TRUE(environment.notifications.empty());
}
TEST(PairingReview, IccidObserverUnregisterReleasesSubscriber)
{
    PrimaryEnvironment environment;
    QueueBaseline baseline;
    auto state = std::make_shared<SimStateManager>(environment.ril);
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
    EXPECT_EQ(environment.ril.use_count(), 1);
}

TEST(PairingReview, PartialInitializationAndRepeatedUnregister)
{
    PrimaryEnvironment environment;
    QueueBaseline baseline;
    auto state = std::make_shared<SimStateManager>(environment.ril); state->Init(0);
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
    EXPECT_EQ(environment.ril.use_count(), 1);
}
TEST(PairingReview, DestroyThenReinitializeCardGraph)
{
    PrimaryEnvironment environment;
    QueueBaseline baseline;
    for (int generation = 0; generation < 2; ++generation) {
        OwnedCardGraph g(environment.ril);
        std::weak_ptr<SimStateManager> state = g.state;
        std::weak_ptr<IccFile> records = g.records;
        g.Stop(); EXPECT_TRUE(state.expired()); EXPECT_TRUE(records.expired());
        baseline.ExpectNoOwnedWork(); EXPECT_EQ(environment.ril.use_count(), 1);
    }
}
TEST(PairingReview, UnrelatedRuntimeWorkerIsBaseline)
{
    PrimaryEnvironment environment;
    auto unrelated = std::make_unique<ffrt::queue>("unrelated-runtime-worker");
    QueueBaseline baseline;
    EXPECT_GT(SimHost::GetSchedulerEvidence().workers, 0u);
    auto state = std::make_shared<SimStateManager>(environment.ril); state->Init(0);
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
            s.manager = std::make_shared<M>(nullptr);
            ASSERT_TRUE(s.manager->OnInit(3));
            s.lifetimeSamples=TelLifetimeEvidence::Live();
        }
        auto manager = std::static_pointer_cast<M>(s.manager);
        body(s, manager, baseline);
    } else {
        ShutdownContract([](auto) {});
    }
}
TEST(ShutdownContract, ANormalPrimaryThenStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        s.ClearObservations(); s.Permit();
        EXPECT_CALL(*s.ril, SetPrimarySlot(1, testing::_)).WillOnce([](int slot, const auto &event) {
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
            std::lock_guard<std::mutex> lock(s.mutex);
            std::set<int> slots;
            for (const auto &r : s.registrationLedger)
                if (r.active && r.event == RadioEvent::RADIO_SIM_STATE_CHANGE) slots.insert(r.slot);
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
        EXPECT_CALL(*s.ril, UnlockPuk(1, "12345678", "2468", _))
            .WillOnce(testing::Return(TELEPHONY_ERR_LOCAL_PTR_NULL));
        LockStatusResponse response {};
        const auto unavailable = manager->UnlockPuk(1, "2468", "12345678", response);
        EXPECT_EQ(unavailable, CORE_ERR_SIM_CARD_UPDATE_FAILED);
        RecordProperty("device_unavailable", unavailable);

        EXPECT_CALL(*s.ril, GetSimStatus(1, _)).WillRepeatedly([](int slot, const auto &event) {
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
    EXPECT_CALL(*s.ril, SetPrimarySlot(1, testing::_)).WillOnce([&](int slot, const auto &event) {
        std::lock_guard<std::mutex> lock(s.mutex);
        request = PrimaryEnvironment::Pending{slot, event->GetOwner(), event->GetInnerEventId()};
        s.changed.notify_all(); return 0;
    });
    auto caller = std::async(std::launch::async, [&] { return s.SetPrimarySlotId(1); });
    {
        std::unique_lock<std::mutex> lock(s.mutex);
        EXPECT_TRUE(s.changed.wait_for(lock, 3s, [&] { return request.has_value(); }));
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
        { std::lock_guard<std::mutex> lock(s.mutex); writes = s.writes.size(); }
        for (auto &action : delayed) action(); // committed-before-cancel late-dispatch race
        { std::lock_guard<std::mutex> lock(s.mutex); EXPECT_EQ(s.writes.size(), writes); }
        baseline.ExpectNoOwnedWork();
        testing::Test::RecordProperty("business", "NOT_RUN");
    });
}
TEST(ShutdownContract, HDestroyAndCreateNewGraph)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        EXPECT_TRUE(manager->Stop()); VerifyStopped(s, manager, baseline);
        std::weak_ptr<SimManager> old = manager;
        s.core.SetSimManager(nullptr); CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
        s.manager.reset(); manager.reset(); EXPECT_TRUE(old.expired());
        // A new instance is supported; re-OnInit of a stopped instance is a separate contract.
        {
            std::lock_guard<std::mutex> lock(s.mutex);
            s.accountLoaded = false; s.autoStatus = false; s.statusRequests.clear(); s.updates = 0;
        }
        s.accountObserver.reset();
        ASSERT_TRUE(s.StartLockedCard());
        auto replacement = std::static_pointer_cast<typename std::decay_t<decltype(manager)>::element_type>(s.manager);
        EXPECT_TRUE(replacement->Stop()); VerifyStopped(s, replacement, baseline);
        testing::Test::RecordProperty("business", "NOT_RUN");
    });
}

TEST(ShutdownExtra, CoreLegacyHostCoordinatesRealManagerStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        auto unrelatedRilConsumer=s.ril;
        CoreLegacyHostStop host(s.core,manager);
        EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::Drained);
        EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::Drained);
        EXPECT_EQ(unrelatedRilConsumer.get(),s.ril.get());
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
    CoreLegacyHostStop host(s.core,std::static_pointer_cast<SimManager>(s.manager));
    FailWatcherRemoval(true);
    EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::ManagerStopFailed);
    EXPECT_TRUE(std::static_pointer_cast<SimManager>(s.manager)->IsStopping());
    EXPECT_EQ(s.core.AcceptedCallsDrained(),true);
    FailWatcherRemoval(false);
    EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::Drained);
    VerifyStopped(s,s.manager,baseline);
}

TEST(ShutdownExtra, CoreEntrySealDrainsAcceptedIpcBeforeLegacyStop)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        auto callback=sptr<BlockingRawCallback>(new BlockingRawCallback());
        EXPECT_EQ(s.core.HasSimCard(0,callback),TELEPHONY_ERR_SUCCESS);
        ASSERT_EQ(callback->entered.get_future().wait_for(3s),std::future_status::ready);
        CoreLegacyHostStop host(s.core,manager);
        s.core.StopAccepting();
        auto drain=std::async(std::launch::async,[&] { return host.StopAndDrain(); });
        ASSERT_TRUE(host.WaitUntilStopping());
        EXPECT_EQ(host.StopAndDrain(),CoreLegacyHostStop::Result::AlreadyStopping);
        EXPECT_FALSE(s.core.AcceptedCallsDrained());
        EXPECT_EQ(s.core.SetPrimarySlotId(1),TELEPHONY_ERR_LOCAL_PTR_NULL);
        callback->go.set_value();
        EXPECT_EQ(drain.get(),CoreLegacyHostStop::Result::Drained);
        EXPECT_EQ(callback->transfers.load(),1u);
        EXPECT_EQ(callback->transferErrors.load(),1u);
        EXPECT_TRUE(StopExternalRunner());
        VerifyStopped(s,manager,baseline);
    });
}

TEST(ShutdownExtra, CoreCallbackMayRequestSealWithoutWaitingForSelf)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        auto callback=sptr<BlockingRawCallback>(new BlockingRawCallback(true));
        callback->core=&s.core;
        EXPECT_EQ(s.core.HasSimCard(0,callback),TELEPHONY_ERR_SUCCESS);
        ASSERT_EQ(callback->entered.get_future().wait_for(3s),std::future_status::ready);
        EXPECT_FALSE(s.core.AcceptedCallsDrained());
        callback->go.set_value();
        EXPECT_TRUE(s.core.WaitForAcceptedCallsDrained(3s));
        EXPECT_TRUE(manager->Stop());
        EXPECT_EQ(callback->transferErrors.load(),1u);
        EXPECT_TRUE(StopExternalRunner());
        VerifyStopped(s,manager,baseline);
    });
}

TEST(ShutdownExtra, CorePostTaskFailureReturnsNoCompletionOwnership)
{
    WithRealGraph([](auto &s, auto &manager, const auto &baseline) {
        EXPECT_TRUE(StopExternalRunner());
        auto callback=sptr<BlockingRawCallback>(new BlockingRawCallback());
        EXPECT_EQ(s.core.HasSimCard(0,callback),TELEPHONY_ERR_LOCAL_PTR_NULL);
        EXPECT_EQ(callback->transfers.load(),0u);
        EXPECT_TRUE(s.core.AcceptedCallsDrained());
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
        EXPECT_CALL(*environment.ril, GetImsi(1, _)).WillRepeatedly(testing::Return(TELEPHONY_ERR_RIL_CMD_FAIL));
        EXPECT_CALL(*environment.ril, GetSimIO(1, _, _)).WillRepeatedly([](int slot, const auto &info, const auto &event) {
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
        EXPECT_CALL(*environment.ril, GetSimStatus(1, _))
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
        for(auto &callback:callbacks)callback.invoke(); // real registered callback while Running
        EXPECT_TRUE(s.manager->Stop());VerifyStopped(s,s.manager,baseline);
        EXPECT_EQ(ActiveWatchers(),0u);
        for(auto &callback:callbacks)callback.invoke(); // closed context while root still alive
    }
    for(auto &callback:callbacks)callback.invoke(); // stale service copy after all actors destroyed
}
TEST(ShutdownExtra, PartialWatcherRegistration)
{
    WatchBoundaryScope watchers;FailWatcherRegistration(1);
    PrimaryEnvironment s(true);ffrt::submit([]{});ffrt::wait();QueueBaseline baseline;
    ASSERT_TRUE(s.StartLockedCard());ASSERT_EQ(ActiveWatchers(),4u);
    EXPECT_TRUE(s.manager->Stop());VerifyStopped(s,s.manager,baseline);
}
TEST(ShutdownExtra, FailedWatcherRemovalKeepsStoppingAndRetries)
{
    WatchBoundaryScope watchers;
    PrimaryEnvironment s(true);ffrt::submit([]{});ffrt::wait();QueueBaseline baseline;
    ASSERT_TRUE(s.StartLockedCard());auto callbacks=WatchCallbacks();ASSERT_EQ(callbacks.size(),5u);
    FailWatcherRemoval(true);EXPECT_FALSE(s.manager->Stop());
    EXPECT_TRUE(s.manager->IsStopping());EXPECT_FALSE(s.manager->IsStopped());EXPECT_EQ(ActiveWatchers(),5u);
    unsigned writes;{std::lock_guard<std::mutex> lock(s.mutex);writes=s.writes.size();}
    for(auto &callback:callbacks)callback.invoke(); // service still registered, actor access is fenced
    {std::lock_guard<std::mutex> lock(s.mutex);EXPECT_EQ(s.writes.size(),writes);}
    FailWatcherRemoval(false);EXPECT_TRUE(s.manager->Stop());VerifyStopped(s,s.manager,baseline);
}
TEST(ShutdownExtra, ObserverReleaseOutsideLockAllowsReentrantDestruction)
{
    ObserverHandler observers;
    struct Reentrant final:TelEventHandler {
        ObserverHandler &owner;bool &destroyed;
        Reentrant(ObserverHandler &o,bool &d):TelEventHandler("reentrant-subscriber"),owner(o),destroyed(d){}
        ~Reentrant(){owner.RemoveAll();destroyed=true;}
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
    EXPECT_CALL(*s.ril,SetPrimarySlot(testing::_,testing::_)).Times(0);
    EXPECT_CALL(*s.ril,GetRadioProtocol(testing::_,testing::_)).Times(2).WillRepeatedly([](int slot,const auto &event){
        auto value=std::make_shared<RadioProtocol>();value->slotId=slot;value->modemId=slot;value->technology=slot?0x22:0x11;
        PrimaryEnvironment::Reply({slot,event->GetOwner(),event->GetInnerEventId()},value);return 0;
    });
    s.manager->GetRadioProtocol(0);s.manager->GetRadioProtocol(1);
    auto deadline=std::chrono::steady_clock::now()+3s;
    while(s.manager->GetRadioProtocolSlotIdByModemId(1)!=1 && std::chrono::steady_clock::now()<deadline)std::this_thread::yield();
    ASSERT_EQ(s.manager->GetRadioProtocolSlotIdByModemId(1),1);
    struct Request {PrimaryEnvironment::Pending transport;RadioProtocol value;};std::vector<Request> requests;
    EXPECT_CALL(*s.ril,SetRadioProtocol(testing::_,testing::_,testing::_)).Times(6).WillRepeatedly([&](int slot,RadioProtocol value,const auto &event){
        EXPECT_EQ(value.slotId,slot);EXPECT_TRUE(std::dynamic_pointer_cast<RadioProtocolController>(event->GetOwner()));
        std::lock_guard<std::mutex> lock(s.mutex);requests.push_back({{slot,event->GetOwner(),event->GetInnerEventId()},value});s.changed.notify_all();return 0;
    });
    auto caller=std::async(std::launch::async,[&]{return s.core.SetPrimarySlotId(1);});std::future<bool> stopper;int session=-1;
    for(unsigned stage=0;stage<3;++stage){
        std::vector<Request> pair;
        {std::unique_lock<std::mutex> lock(s.mutex);
         ASSERT_TRUE(s.changed.wait_for(lock,3s,[&]{return requests.size()>=(stage+1)*2;}));
         pair.assign(requests.begin()+stage*2,requests.begin()+stage*2+2);
         EXPECT_EQ(caller.wait_for(0s),std::future_status::timeout);
         // C1 saves tentative parameters before CHECK and restores them on failure.
         // A successful MAIN/DATA broadcast must still wait for COMPLETE.
         for(const auto &want:s.broadcasts)
             EXPECT_NE(want.GetAction(),EventFwk::CommonEventSupport::COMMON_EVENT_SIM_CARD_DEFAULT_MAIN_SUBSCRIPTION_CHANGED);}
        if(stage==stopStage){
            stopper=std::async(std::launch::async,[&]{return s.manager->Stop();});auto limit=std::chrono::steady_clock::now()+3s;
            while(!s.manager->IsStopping()&&!s.manager->IsStopped()&&std::chrono::steady_clock::now()<limit)std::this_thread::yield();
            ASSERT_TRUE(s.manager->IsStopping());EXPECT_EQ(stopper.wait_for(0s),std::future_status::timeout);
            EXPECT_EQ(s.manager->SetPrimarySlotId(0,true),TELEPHONY_ERR_LOCAL_PTR_NULL)<<"NEW_REQUEST_REJECTED_WHILE_STOPPING";
        }
        for(auto &request:pair){
            auto reply=std::make_shared<RadioProtocol>(request.value);
            if(session<0)session=reply->sessionId;EXPECT_EQ(reply->sessionId,session);
            EXPECT_EQ(static_cast<int>(reply->phase),stage==0?1:stage==1?2:4);
            EXPECT_EQ(reply->modemId,stage==0?request.transport.slot:1-request.transport.slot);
            std::cout<<"STOP_C1 stage="<<stage<<" session="<<session<<" slot="<<request.transport.slot<<"\n";
            PrimaryEnvironment::Reply(request.transport,reply);
            if(stage==1){
                reply=std::make_shared<RadioProtocol>(*reply);reply->phase=RadioProtocolPhase::RADIO_PROTOCOL_PHASE_NOTIFY;
                reply->status=RadioProtocolStatus::RADIO_PROTOCOL_STATUS_SUCCESS;
                std::weak_ptr<AppExecFwk::EventHandler> owner;
                {std::lock_guard<std::mutex> lock(s.mutex);owner=s.notifications.at({request.transport.slot,RADIO_SIM_RADIO_PROTOCOL_NOTIFY});}
                PrimaryEnvironment::Reply({request.transport.slot,owner,RADIO_SIM_RADIO_PROTOCOL_NOTIFY},reply);
            }
        }
    }
    ASSERT_EQ(caller.wait_for(3s),std::future_status::ready);EXPECT_EQ(caller.get(),TELEPHONY_ERR_SUCCESS);
    ASSERT_EQ(stopper.wait_for(3s),std::future_status::ready);EXPECT_TRUE(stopper.get());
    {std::lock_guard<std::mutex> lock(s.mutex);EXPECT_EQ(s.parametersDb["persist.telephony.MainSlotId"],"1");s.ExpectNotifications(true,1,false);}
    testing::Test::RecordProperty("business","PASS");VerifyStopped(s,s.manager,baseline);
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
    s.beforeParameterRead=[&](const char *key){
        if(std::string(key)!="persist.ril.reboot_detect_sim0" || !intercept.exchange(false))return;
        EXPECT_FALSE(s.manager->Stop())<<"CALLBACK_MUST_NOT_WAIT_FOR_ITSELF";
        EXPECT_FALSE(s.manager->IsStopping());entered.set_value();released.wait();
    };
    ASSERT_TRUE(s.StartLockedCard());auto callbacks=WatchCallbacks();
    auto it=std::find_if(callbacks.begin(),callbacks.end(),[](const auto &c){return c.key=="persist.ril.reboot_detect_sim0";});ASSERT_NE(it,callbacks.end());
    intercept=true;
    auto callback=std::async(std::launch::async,[&]{it->invoke();});
    ASSERT_EQ(entered.get_future().wait_for(3s),std::future_status::ready);
    auto stopper=std::async(std::launch::async,[&]{return s.manager->Stop();});auto deadline=std::chrono::steady_clock::now()+3s;
    while(!s.manager->IsStopping() && std::chrono::steady_clock::now()<deadline)std::this_thread::yield();
    EXPECT_TRUE(s.manager->IsStopping());EXPECT_EQ(stopper.wait_for(0s),std::future_status::timeout);
    release.set_value();callback.get();EXPECT_TRUE(stopper.get());VerifyStopped(s,s.manager,baseline);
    s.beforeParameterRead={};
}

TEST(ShutdownExtra, OwnedTaskClosureDestructionIsPartOfStopBarrier)
{
    for(bool threadMode:{false,true}) {
        auto group=std::make_shared<TelLifecycle>();
        std::promise<void> entered,release,start;auto released=release.get_future().share();auto started=start.get_future().share();
        struct ExitLatch {
            std::promise<void> &entered;std::shared_future<void> released;
            ExitLatch(std::promise<void> &e,std::shared_future<void> r):entered(e),released(std::move(r)){}
            ~ExitLatch(){entered.set_value();released.wait();}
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
