#include "internal/common/lifecycle_fixture.h"
#include "internal/host/primary/primary_environment.h"
#include <future>
#include <atomic>

namespace {
using namespace Sim028Host;
using namespace std::chrono_literals;

/**
 * @brief Fixture for production runner lifetime and stop/drain tests.
 *
 * Teardown stops the runner, even after partial assertions, so worker closures
 * and captured owners cannot escape into the next test.
 */
class RunnerLifetime : public testing::Test {
protected:
    std::shared_ptr<AppExecFwk::EventHandler> simHandler_ = std::make_shared<AppExecFwk::EventHandler>();
    void SetUp() override { ASSERT_TRUE(StartExternalRunner()); }
    void TearDown() override
    {
        EXPECT_TRUE(StopExternalRunner());
        simHandler_.reset();
        EXPECT_TRUE(SimHost::AwaitSchedulerStopped(3s));
        EXPECT_EQ(SimHost::GetSchedulerEvidence().taskFailures, 0u);
    }
};
TEST_F(RunnerLifetime, NormalCompletionAndRepeatedStop)
{
    std::promise<void> completed;
    ASSERT_TRUE(simHandler_->PostTask([&] { completed.set_value(); }, "complete", 0));
    ASSERT_EQ(completed.get_future().wait_for(3s), std::future_status::ready);
    EXPECT_TRUE(StopExternalRunner());
    EXPECT_TRUE(StopExternalRunner());
    EXPECT_EQ(ExternalRunnerState(), RunnerState::Stopped);
    EXPECT_FALSE(simHandler_->PostTask([] { ADD_FAILURE() << "LATE_CALLBACK"; }, "late", 0));
}
TEST_F(RunnerLifetime, PendingTaskCancelledAndCapturedOwnerReleased)
{
    auto owner = std::make_shared<int>(7);
    std::weak_ptr<int> retiring = owner;
    std::atomic<unsigned> calls{0};
    ASSERT_TRUE(simHandler_->PostTask([owner, &calls] { ++calls; }, "pending", 180000));
    owner.reset();
    EXPECT_FALSE(retiring.expired());
    EXPECT_TRUE(StopExternalRunner());
    EXPECT_TRUE(retiring.expired());
    EXPECT_EQ(calls, 0u);
    EXPECT_FALSE(simHandler_->PostTask([&] { ++calls; }, "late", 0));
}
TEST_F(RunnerLifetime, InFlightStopJoinsAndRejectsCallbackRepost)
{
    std::promise<void> entered, release;
    auto gate = release.get_future().share();
    std::atomic<bool> repostAccepted{true};
    ASSERT_TRUE(simHandler_->PostTask([&, gate] {
        entered.set_value(); gate.wait();
        repostAccepted = simHandler_->PostTask(
            [] { ADD_FAILURE() << "POST_DURING_STOP"; }, "repost", 0);
    }, "in-flight", 0));
    // Release the callback even when a check fails: no assertion leaves a worker blocked.
    auto enteredStatus = entered.get_future().wait_for(3s);
    EXPECT_EQ(enteredStatus, std::future_status::ready);
    auto stopping = std::async(std::launch::async, [] { return StopExternalRunner(); });
    const auto deadline = std::chrono::steady_clock::now() + 3s;
    while (ExternalRunnerState() != RunnerState::Stopping && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    EXPECT_EQ(ExternalRunnerState(), RunnerState::Stopping);
    EXPECT_EQ(stopping.wait_for(0s), std::future_status::timeout);
    EXPECT_FALSE(StartExternalRunner());
    EXPECT_FALSE(simHandler_->PostTask([] { ADD_FAILURE(); }, "rejected", 0));
    release.set_value();
    EXPECT_TRUE(stopping.get());
    EXPECT_FALSE(repostAccepted);
}
TEST_F(RunnerLifetime, ConcurrentStopIsIdempotent)
{
    std::promise<void> entered, release;
    auto gate = release.get_future().share();
    ASSERT_TRUE(simHandler_->PostTask([&, gate] { entered.set_value(); gate.wait(); }, "in-flight", 0));
    EXPECT_EQ(entered.get_future().wait_for(3s), std::future_status::ready);
    auto first = std::async(std::launch::async, [] { return StopExternalRunner(); });
    auto second = std::async(std::launch::async, [] { return StopExternalRunner(); });
    release.set_value();
    EXPECT_TRUE(first.get()); EXPECT_TRUE(second.get());
    EXPECT_EQ(ExternalRunnerState(), RunnerState::Stopped);
}
TEST_F(RunnerLifetime, CallbackCannotSynchronouslyJoinItself)
{
    std::promise<bool> result;
    ASSERT_TRUE(simHandler_->PostTask([&] { result.set_value(StopExternalRunner()); }, "self-stop", 0));
    auto future = result.get_future();
    ASSERT_EQ(future.wait_for(3s), std::future_status::ready);
    EXPECT_FALSE(future.get());
    EXPECT_EQ(ExternalRunnerState(), RunnerState::Running);
}

TEST(RealCardLifetime, MissingRilInitializationReleasesState)
{
    auto state = std::make_shared<SimStateManager>(nullptr);
    std::weak_ptr<SimStateManager> retiring = state;
    state->Init(0); // real initialization exits before allocating its handler
    state.reset();
    EXPECT_TRUE(retiring.expired());
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(3s));
}

TEST(RealCardLifetime, InitializedStateUnregistersRilAndReleases)
{
    PrimaryEnvironment environment;
    auto state = std::make_shared<SimStateManager>(environment.simRil_);
    std::weak_ptr<SimStateManager> retiring = state;
    state->Init(0);
    state.reset();
    EXPECT_TRUE(retiring.expired());
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(3s));
    EXPECT_EQ(environment.simRil_.use_count(), 1);
    std::lock_guard<std::mutex> lock(environment.simMutex_);
    EXPECT_TRUE(environment.simNotifications_.empty());
}

TEST(RealCardLifetime, PublicDetachReleasesRealStateFileAndRil)
{
    PrimaryEnvironment environment;
    OwnedCardGraph graph(environment.simRil_);
    ASSERT_NE(graph.simRecords_, nullptr);
    std::weak_ptr<SimStateManager> state = graph.simState_;
    std::weak_ptr<SimFileManager> files = graph.simFiles_;
    std::weak_ptr<IccFile> records = graph.simRecords_;
    std::weak_ptr<IccFileController> controller = graph.simFiles_->GetIccFileController();
    graph.Stop(); graph.Stop();
    EXPECT_TRUE(state.expired()); EXPECT_TRUE(files.expired());
    EXPECT_TRUE(records.expired()); EXPECT_TRUE(controller.expired());
    EXPECT_TRUE(SimHost::AwaitSchedulerStopped(3s));
    EXPECT_EQ(environment.simRil_.use_count(), 1);
    {
        std::lock_guard<std::mutex> lock(environment.simMutex_);
        EXPECT_TRUE(environment.simNotifications_.empty());
    }
    testing::Test::RecordProperty("real_card_lifetime", testing::Test::HasFailure() ? "FAIL" : "PASS");
}
} // namespace
