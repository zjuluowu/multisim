#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include "ffrt_runtime.h"
#include "tel_event_handler.h"

namespace {
using OHOS::AppExecFwk::InnerEvent;
using OHOS::Telephony::TelEventHandler;
using namespace std::chrono_literals;

TEST(ProductionEventTransport, SolicitedResponseRetainsCorrelationAndPayloadOwnership)
{
    auto request = InnerEvent::Get(71, int64_t{123456});
    auto shared = std::make_shared<int>(7);
    auto response = TelEventHandler::CreateResponseEvent(request, shared);
    EXPECT_EQ(response->GetInnerEventId(), 71u);
    EXPECT_EQ(response->GetParam(), 123456);
    EXPECT_EQ(response->GetSharedObject<int>(), shared);
    auto unique = std::make_unique<int>(9);
    auto moved = TelEventHandler::CreateResponseEvent(request, std::move(unique));
    EXPECT_FALSE(unique);
    EXPECT_EQ(moved->GetParam(), 123456);
    EXPECT_EQ(*moved->GetUniqueObject<int>(), 9);
    auto legacy = InnerEvent::Get(72);
    auto untagged = TelEventHandler::CreateResponseEvent(legacy, shared);
    EXPECT_EQ(untagged->GetInnerEventId(), 72u);
    EXPECT_EQ(untagged->GetParam(), 0);
}

class Completion {
public:
    void Signal()
    {
        std::lock_guard<ffrt::mutex> guard(simRuntimeMutex_);
        simDone_ = true;
        simChanged_.notify_all();
    }
    bool Await()
    {
        std::unique_lock<ffrt::mutex> guard(simRuntimeMutex_);
        return simChanged_.wait_for(guard, 2s, [&] { return simDone_; });
    }
private:
    ffrt::mutex simRuntimeMutex_;
    ffrt::condition_variable simChanged_;
    bool simDone_ = false;
};
class SchedulerRetirement {
public:
    ~SchedulerRetirement()
    {
        if (!SimHost::AwaitSchedulerStopped(2s)) {
            // Stop this process before destroying referenced observers or running another case.
            std::fputs("External scheduler cleanup failed; subsequent cases blocked\n", stderr);
            std::quick_exit(2);
        }
    }
};
class EventObserver {
public:
    MOCK_METHOD(void, Receive, (uint32_t, bool));
};
class RecordingHandler : public TelEventHandler {
public:
    RecordingHandler(EventObserver &observer, Completion &completed)
        : TelEventHandler("synthetic-protocol"), simObserver_(observer), simCompleted_(completed) {}
    void ProcessEvent(const InnerEvent::Pointer &event) override
    {
        auto payload = event->GetSharedObject<int>();
        simObserver_.Receive(event->GetInnerEventId(), payload && *payload == 17);
        simCompleted_.Signal();
    }
private:
    EventObserver &simObserver_;
    Completion &simCompleted_;
};
}

TEST(ProductionEventTransport, DeliversFormalEnvelope)
{
    RecordProperty("case_id", "INFRA-EVENT-004");
    RecordProperty("level", "INFRA");
    RecordProperty("oracle_id", "EVT-PRODUCTION");
    SimHost::ResetSchedulerEvidence();
    testing::StrictMock<EventObserver> observer;
    Completion completed;
    SchedulerRetirement retirement;
    EXPECT_CALL(observer, Receive(23, true)).Times(testing::AtLeast(1));
    auto handler = std::make_shared<RecordingHandler>(observer, completed);
    auto event = InnerEvent::Get(23, std::make_shared<int>(17));
    const bool accepted = handler->SendEvent(event);
    EXPECT_TRUE(accepted) << "EVT-PRODUCTION";
    const bool converged = accepted && completed.Await();
    EXPECT_TRUE(converged) << "EVT-PRODUCTION";
    RecordProperty("converged", converged ? "true" : "false");
    handler.reset();
    // The observer outlives worker retirement, including owner destruction on the worker itself.
    const bool cleaned = SimHost::AwaitSchedulerStopped(2s);
    EXPECT_TRUE(cleaned) << "EVT-PRODUCTION";
    EXPECT_EQ(SimHost::GetSchedulerEvidence().taskFailures, 0u) << "EVT-PRODUCTION";
    RecordProperty("cleanup_completed", cleaned ? "true" : "false");
}

TEST(ProductionEventTransport, CancelsPendingAndReapsWorker)
{
    RecordProperty("case_id", "INFRA-EVENT-005");
    RecordProperty("level", "INFRA");
    RecordProperty("oracle_id", "EVT-CANCEL");
    SimHost::ResetSchedulerEvidence();
    testing::StrictMock<EventObserver> observer;
    Completion completed;
    SchedulerRetirement retirement;
    EXPECT_CALL(observer, Receive(testing::_, testing::_)).Times(0);
    {
        auto handler = std::make_shared<RecordingHandler>(observer, completed);
        auto event = InnerEvent::Get(23, std::make_shared<int>(17));
        EXPECT_TRUE(handler->SendEvent(event, 60000)) << "EVT-CANCEL";
        handler->RemoveAllEvents();
    }
    const bool cleaned = SimHost::AwaitSchedulerStopped(2s);
    EXPECT_TRUE(cleaned) << "EVT-CANCEL";
    EXPECT_EQ(SimHost::GetSchedulerEvidence().taskFailures, 0u) << "EVT-CANCEL";
    RecordProperty("cleanup_completed", cleaned ? "true" : "false");
}

TEST(SchedulerBoundary, RunningTaskCannotBeCancelled)
{
    RecordProperty("case_id", "INFRA-FFRT-001");
    RecordProperty("level", "INFRA");
    RecordProperty("oracle_id", "FFRT-CANCEL-RUNNING");
    SimHost::ResetSchedulerEvidence();
    Completion started;
    Completion release;
    std::atomic<bool> released{false};
    SchedulerRetirement retirement;
    {
        ffrt::queue queue("synthetic-gated-task");
        auto task = queue.submit_h([&] {
            started.Signal();
            released = release.Await();
        });
        const bool running = started.Await();
        EXPECT_TRUE(running) << "FFRT-CANCEL-RUNNING";
        if (running) EXPECT_EQ(queue.cancel(task), 1) << "FFRT-CANCEL-RUNNING";
        release.Signal(); // Always release before wait/destruction, also on assertion failure.
        queue.wait(task);
        EXPECT_TRUE(released.load()) << "FFRT-CANCEL-RUNNING";
    }
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(2s)) << "FFRT-CANCEL-RUNNING";
    EXPECT_EQ(SimHost::GetSchedulerEvidence().taskFailures, 0u) << "FFRT-CANCEL-RUNNING";
}

TEST(SchedulerBoundary, ProductionGeneralTaskWaitsAndCleansUp)
{
    RecordProperty("case_id", "INFRA-FFRT-002");
    RecordProperty("level", "INFRA");
    RecordProperty("oracle_id", "FFRT-GENERAL");
    SimHost::ResetSchedulerEvidence();
    std::atomic<bool> completed{false};
    SchedulerRetirement retirement;
    OHOS::Telephony::TelFFRTUtils::SubmitSync([&completed] { completed = true; });
    EXPECT_TRUE(completed.load()) << "FFRT-GENERAL";
    SimHost::StopCallingThreadTasks();
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(2s)) << "FFRT-GENERAL";
    EXPECT_EQ(SimHost::GetSchedulerEvidence().taskFailures, 0u) << "FFRT-GENERAL";
}

TEST(SchedulerBoundary, IdleWaitDrainsCascadedQueues)
{
    RecordProperty("case_id", "INFRA-FFRT-003");
    RecordProperty("oracle_id", "FFRT-IDLE-CASCADE");
    RecordProperty("level", "INFRA");
    SimHost::ResetSchedulerEvidence();
    std::atomic<unsigned> completed{0};
    {
        ffrt::queue first("cascade-first");
        ffrt::queue second("cascade-second");
        first.submit_h([&] {
            second.submit_h([&] { completed.fetch_add(1); });
            completed.fetch_add(1);
        });
        EXPECT_TRUE(SimHost::AwaitSchedulerIdle(2s));
        EXPECT_EQ(completed.load(), 2u);
    }
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(2s));
}

TEST(SchedulerBoundary, IdleWaitDoesNotIgnoreDelayedOrRunningWork)
{
    RecordProperty("case_id", "INFRA-FFRT-004");
    RecordProperty("oracle_id", "FFRT-IDLE-BOUNDED");
    RecordProperty("level", "INFRA");
    SimHost::ResetSchedulerEvidence();
    Completion started;
    Completion release;
    {
        ffrt::queue queue("bounded-idle");
        auto delayed = queue.submit_h([] {}, ffrt::task_attr().delay(60000000));
        EXPECT_FALSE(SimHost::AwaitSchedulerIdle(5ms));
        EXPECT_EQ(queue.cancel(delayed), 0);
        EXPECT_TRUE(SimHost::AwaitSchedulerIdle(2s));
        queue.submit_h([&] { started.Signal(); release.Await(); });
        const bool running = started.Await();
        EXPECT_TRUE(running);
        if (running) EXPECT_FALSE(SimHost::AwaitSchedulerIdle(5ms));
        release.Signal();
        EXPECT_TRUE(SimHost::AwaitSchedulerIdle(2s));
    }
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(2s));
}

TEST(SchedulerBoundary, IdleWaitExposesTaskFailure)
{
    RecordProperty("case_id", "INFRA-FFRT-005");
    RecordProperty("oracle_id", "FFRT-IDLE-FAILURE");
    RecordProperty("level", "INFRA");
    SimHost::ResetSchedulerEvidence();
    {
        ffrt::queue queue("failure-visibility");
        auto task = queue.submit_h([] { throw std::runtime_error("controlled scheduler fault"); });
        queue.wait(task);
        EXPECT_FALSE(SimHost::AwaitSchedulerIdle(2s));
        EXPECT_EQ(SimHost::GetSchedulerEvidence().taskFailures, 1u);
    }
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(2s));
    SimHost::ResetSchedulerEvidence();
}

TEST(SchedulerBoundary, ReadyIdleLeavesFutureTimersAndDrainsCascades)
{
    RecordProperty("case_id", "INFRA-FFRT-006");
    RecordProperty("oracle_id", "FFRT-READY-CASCADE");
    RecordProperty("level", "INFRA");
    SimHost::ResetSchedulerEvidence();
    std::atomic<unsigned> completed{0};
    {
        ffrt::queue first("init-first"), second("init-second");
        auto future = first.submit_h([&] { ADD_FAILURE() << "FUTURE_TIMER_EXECUTED"; },
                                    ffrt::task_attr().delay(180000000));
        first.submit_h([&] { second.submit_h([&] { ++completed; }); ++completed; });
        EXPECT_TRUE(SimHost::AwaitSchedulerReadyIdle(2s));
        EXPECT_EQ(completed.load(), 2u);
        EXPECT_FALSE(SimHost::AwaitSchedulerIdle(0ms));
        EXPECT_EQ(first.cancel(future), 0);
    }
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(2s));
}

TEST(SchedulerBoundary, ReadyIdleDoesNotAcceptRunningInitialization)
{
    RecordProperty("case_id", "INFRA-FFRT-007");
    RecordProperty("oracle_id", "FFRT-READY-RUNNING");
    RecordProperty("level", "INFRA");
    SimHost::ResetSchedulerEvidence();
    Completion started, release;
    {
        ffrt::queue queue("init-blocked");
        queue.submit_h([&] { started.Signal(); release.Await(); });
        EXPECT_TRUE(started.Await());
        EXPECT_FALSE(SimHost::AwaitSchedulerReadyIdle(0ms));
        release.Signal();
        EXPECT_TRUE(SimHost::AwaitSchedulerReadyIdle(2s));
    }
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(2s));
}

TEST(SchedulerBoundary, DetachedCallableBarrierIncludesCaptureDestruction)
{
    RecordProperty("case_id", "INFRA-FFRT-008");
    RecordProperty("oracle_id", "THREAD-DETACHED-CAPTURE");
    RecordProperty("level", "INFRA");
    auto owner = std::make_shared<int>(7);
    std::weak_ptr<int> retiring = owner;
    Completion entered, release;
    std::thread actor([owner, &entered, &release] { entered.Signal(); release.Await(); });
    actor.detach(); owner.reset();
    EXPECT_TRUE(entered.Await());
    EXPECT_EQ(SimHost::GetDetachedThreadEvidence().active, 1u);
    EXPECT_FALSE(SimHost::AwaitDetachedThreadsIdle(0ms));
    EXPECT_FALSE(retiring.expired());
    release.Signal();
    EXPECT_TRUE(SimHost::AwaitDetachedThreadsIdle(2s));
    EXPECT_TRUE(retiring.expired());
}

TEST(SchedulerBoundary, JoinablePoolWorkerIsNotAnUnfinishedDetachedActor)
{
    RecordProperty("case_id", "INFRA-FFRT-009");
    RecordProperty("oracle_id", "THREAD-POOL-BASELINE");
    RecordProperty("level", "INFRA");
    Completion entered, release;
    {
        ffrt::queue queue("pool-baseline");
        queue.submit_h([&] { entered.Signal(); release.Await(); });
        EXPECT_TRUE(entered.Await());
        EXPECT_TRUE(SimHost::AwaitDetachedThreadsIdle(0ms));
        EXPECT_FALSE(SimHost::AwaitSchedulerReadyIdle(0ms));
        release.Signal();
        EXPECT_TRUE(SimHost::AwaitSchedulerReadyIdle(2s));
    }
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(2s));
}
