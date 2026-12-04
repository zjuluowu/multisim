/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#include <condition_variable>
#include <future>
#include <gtest/gtest.h>
#include "device/resource/resource_radio_runtime.h"
namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr RuntimeEpoch epoch{6,2};
const ResourceKey key{"same-physical-modem"};
const RadioSendQualification kOnlyRadioQualification = [](const RadioPermissionRegistration &permit) {
    return permit([] { return true; });
};
struct RecordingRadioResultSink : RadioResultSink {
    std::vector<uint64_t> deliveries;
    std::function<void()> onDelivery;
    void AcceptRadioStep(const RadioSwitchResult &r) override
    {
        deliveries.push_back(r.step.request.value);
        if (onDelivery) { onDelivery(); }
    }
    void AcceptLateRadioEvidence(const RadioSwitchResult &) override {}
};
struct FakeRadioOwnerDispatchPort : RadioOwnerDispatchPort {
    mutable std::mutex mutex;
    std::condition_variable changed;
    unsigned posts = 0;
    bool releaseFirst = false;
    std::function<void()> second;
    RadioOwnerTaskPost PostRadioOwnerTask(std::function<void()> f) override
    {
        std::unique_lock<std::mutex> lock(mutex);
        if (++posts == 1) {
            changed.notify_all();
            changed.wait(lock,[&] { return releaseFirst; });
            return {RadioOwnerTaskDisposition::ConfirmedNotQueued};
        }
        if (posts == 2) {
            second = std::move(f);
            return {RadioOwnerTaskDisposition::Queued};
        }
        lock.unlock();
        f();
        return {RadioOwnerTaskDisposition::Queued};
    }
    std::optional<bool> RadioOwnerCallbacksDrained() const override
    {
        std::lock_guard<std::mutex> lock(mutex);
        return !second;
    }
};
struct FakeRadioPlatformPort : RadioPlatformPort {
    std::function<RadioSubmitResult(const RadioSwitchRequest &, uint64_t)> onSubmit;
    PrimaryRadioObservation ReadPrimaryRadioObservation(SlotId slot) const override { return {slot}; }
    RadioSubmitResult SubmitPrimaryRadio(const RadioSwitchRequest &request, uint64_t token,
        const RadioSendPermit &permit) override
    {
        if (!permit()) { return {RadioSubmitDisposition::ConfirmedNotSent, std::nullopt}; }
        if (onSubmit) { return onSubmit(request, token); }
        return {RadioSubmitDisposition::HandoffAccepted, static_cast<int32_t>(token)};
    }
    void EndLegacySenseSwitch(const StepRef &, const RadioDomainId &) override {}
};
struct FakeInlineRadioOwnerDispatchPort final : RadioOwnerDispatchPort {
    std::function<void(std::function<void()>)> onPost;
    std::function<bool()> onAudit;
    RadioOwnerTaskPost PostRadioOwnerTask(std::function<void()> task) override
    {
        if (onPost) { onPost(std::move(task)); } else { task(); }
        return {RadioOwnerTaskDisposition::Queued};
    }
    std::optional<bool> RadioOwnerCallbacksDrained() const override
    { return !onAudit || onAudit(); }
};
RadioSwitchRequest Request(uint64_t id)
{
    return {{{id, epoch, RequestOwner::Assignment}, 1, 1}, SlotId{0}, RadioDomainId{"same-domain"},
        PrimarySwitchMode::WithoutModemRestart, std::nullopt, 1, 0, 1};
}
RadioDeviceResult Reply(uint64_t id)
{
    auto req = Request(id);
    return {id, {req.step, req.target, req.expectedBinding, req.protocolSession, req.phase, false,
        EffectKnowledge::ConfirmedApplied, 0}, true, true, true, static_cast<int32_t>(id)};
}
enum class OwnerDrainObservationPath { OBSERVE_CALLBACKS, FLUSH_DELIVERIES, STOP_AND_OBSERVE };
const char *OwnerDrainObservationPathName(OwnerDrainObservationPath path)
{
    switch (path) {
        case OwnerDrainObservationPath::OBSERVE_CALLBACKS:
            return "observe_owner_callbacks";
        case OwnerDrainObservationPath::FLUSH_DELIVERIES:
            return "flush_owner_deliveries";
        case OwnerDrainObservationPath::STOP_AND_OBSERVE:
            return "stop_admission_and_observe_drain";
    }
    return "unknown";
}
} // namespace

// SIM_TEST_FLOW_BEGIN
// id: TargetRadioReceipt.OwnerAuditLetsAnotherThreadReadTheOriginalResource
// business: Radio 回执及 Owner 交付 / Owner Audit Lets Another Thread Read The Original Resource
// preconditions: 受控 Submit 回执和 Owner 队列
// level: component_integration
// entry_type: direct_component
// production_entry: ResourceRadioRuntime::OwnerCallbacksDrained
// production_source: device/resource/resource_radio_runtime.cpp
// call_chain: ResourceRadioRuntime::OwnerCallbacksDrained
// test_doubles: FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
// assertions: EXPECT_TRUE(drained) | EXPECT_TRUE(readBeforeReturning) | EXPECT_EQ(caller.get(), ResourceState::Available)
// breakpoints: device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::OwnerCallbacksDrained
// coverage_boundary: 完整 SimModule、真实 Radio/RIL 和宿主调度
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetRadioReceipt, OwnerAuditLetsAnotherThreadReadTheOriginalResource)
{
    for (const auto path : {OwnerDrainObservationPath::OBSERVE_CALLBACKS,
        OwnerDrainObservationPath::FLUSH_DELIVERIES, OwnerDrainObservationPath::STOP_AND_OBSERVE}) {
        SCOPED_TRACE(OwnerDrainObservationPathName(path));
        ResourceBarrier barrier{epoch};
        FakeRadioPlatformPort device;
        auto sink = std::make_shared<RecordingRadioResultSink>();
        auto dispatch = std::make_shared<FakeInlineRadioOwnerDispatchPort>();
        ResourceRadioRuntime runtime{barrier, device, {key}, ResourceRadioRuntime::Mode::Execute};
        ASSERT_TRUE(barrier.RegisterForInitialCheck(key));
        ASSERT_TRUE(runtime.Initialize(key, {epoch, true, true}));
        runtime.BindResultSink(sink);
        runtime.BindOwnerDispatch(dispatch);
        std::promise<void> read;
        auto start = read.get_future();
        auto caller = std::async(std::launch::async, [&] {
            start.wait();
            return runtime.ReadResourceState(key);
        });
        bool readBeforeReturning = false;
        dispatch->onAudit = [&] {
            read.set_value();
            readBeforeReturning = caller.wait_for(std::chrono::seconds(2)) == std::future_status::ready;
            return true;
        };

        const bool drained = path == OwnerDrainObservationPath::OBSERVE_CALLBACKS ?
            runtime.OwnerCallbacksDrained() :
            path == OwnerDrainObservationPath::FLUSH_DELIVERIES ? runtime.FlushOwnerDeliveries() :
            runtime.StopAcceptingAndObserveDrained();
        EXPECT_TRUE(drained);
        EXPECT_TRUE(readBeforeReturning);
        EXPECT_EQ(caller.get(), ResourceState::Available);
    }
}

// SIM_TEST_FLOW_BEGIN
// id: TargetRadioReceipt.NewDeliveryDuringOwnerAuditPreventsDrainAndRepost
// business: Radio 回执及 Owner 交付 / New Delivery During Owner Audit Prevents Drain And Repost
// preconditions: 受控 Submit 回执和 Owner 队列
// level: component_integration
// entry_type: direct_component
// production_entry: ResourceRadioRuntime::SwitchPrimaryRadio
// production_source: device/resource/resource_radio_runtime.cpp
// call_chain: ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
// test_doubles: FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
// assertions: EXPECT_TRUE(sink->deliveries.empty()) | EXPECT_TRUE(runtime.OwnerCallbacksDrained()) | EXPECT_EQ(sink->deliveries, std::vector<uint64_t> {1})
// breakpoints: device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::SwitchPrimaryRadio
// coverage_boundary: 完整 SimModule、真实 Radio/RIL 和宿主调度
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetRadioReceipt, NewDeliveryDuringOwnerAuditPreventsDrainAndRepost)
{
    for (const bool flush : {false, true}) {
        SCOPED_TRACE(flush);
        ResourceBarrier barrier{epoch};
        FakeRadioPlatformPort device;
        auto sink = std::make_shared<RecordingRadioResultSink>();
        auto dispatch = std::make_shared<FakeInlineRadioOwnerDispatchPort>();
        ResourceRadioRuntime runtime{barrier, device, {key}, ResourceRadioRuntime::Mode::Execute};
        ASSERT_TRUE(barrier.RegisterForInitialCheck(key));
        ASSERT_TRUE(runtime.Initialize(key, {epoch, true, true}));
        runtime.BindResultSink(sink);
        runtime.BindOwnerDispatch(dispatch);
        ASSERT_EQ(runtime.SwitchPrimaryRadio(Request(1), kOnlyRadioQualification),
            RadioSubmitDisposition::HandoffAccepted);
        std::vector<std::function<void()>> posted;
        dispatch->onPost = [&](std::function<void()> task) { posted.push_back(std::move(task)); };
        std::promise<void> entered;
        auto auditing = entered.get_future();
        std::promise<void> release;
        auto mayReturn = release.get_future();
        dispatch->onAudit = [&] {
            entered.set_value();
            mayReturn.wait();
            return true;
        };
        auto audit = std::async(std::launch::async, [&] {
            return flush ? runtime.FlushOwnerDeliveries() : runtime.OwnerCallbacksDrained();
        });
        if (auditing.wait_for(std::chrono::seconds(3)) != std::future_status::ready) {
            release.set_value();
            FAIL() << "The runtime did not query the Owner";
        }
        auto incoming = std::async(std::launch::async, [&] { return runtime.AcceptDeviceResult(Reply(1)); });
        const auto receivedBeforeAuditReturned = incoming.wait_for(std::chrono::seconds(2));
        release.set_value();
        EXPECT_EQ(receivedBeforeAuditReturned, std::future_status::ready);
        EXPECT_TRUE(incoming.get());
        EXPECT_FALSE(audit.get());
        EXPECT_TRUE(runtime.DeviceResourcesDrained());
        ASSERT_EQ(posted.size(), 1u);
        EXPECT_TRUE(sink->deliveries.empty());
        posted.front()();
        dispatch->onAudit = {};
        EXPECT_TRUE(runtime.OwnerCallbacksDrained());
        EXPECT_EQ(sink->deliveries, std::vector<uint64_t> {1});
    }
}

// SIM_TEST_FLOW_BEGIN
// id: TargetRadioReceipt.FinishedDeliveryDuringOwnerAuditInvalidatesTheOriginalObservation
// business: Radio 回执及 Owner 交付 / Finished Delivery During Owner Audit Invalidates The Original Observation
// preconditions: 受控 Submit 回执和 Owner 队列
// level: component_integration
// entry_type: direct_component
// production_entry: ResourceRadioRuntime::SwitchPrimaryRadio
// production_source: device/resource/resource_radio_runtime.cpp
// call_chain: ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
// test_doubles: FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
// assertions: EXPECT_TRUE(runtime.AcceptDeviceResult(Reply(1))) | EXPECT_EQ(runtime.ReadCloseReceipt().ownerActivity, observed)
// breakpoints: device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::SwitchPrimaryRadio
// coverage_boundary: 完整 SimModule、真实 Radio/RIL 和宿主调度
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetRadioReceipt, FinishedDeliveryDuringOwnerAuditInvalidatesTheOriginalObservation)
{
    ResourceBarrier barrier {epoch};
    FakeRadioPlatformPort device;
    const auto sink = std::make_shared<RecordingRadioResultSink>();
    const auto dispatch = std::make_shared<FakeInlineRadioOwnerDispatchPort>();
    ResourceRadioRuntime runtime {barrier, device, {key}, ResourceRadioRuntime::Mode::Execute};
    ASSERT_TRUE(barrier.RegisterForInitialCheck(key));
    ASSERT_TRUE(runtime.Initialize(key, {epoch, true, true}));
    runtime.BindResultSink(sink);
    runtime.BindOwnerDispatch(dispatch);
    ASSERT_EQ(runtime.SwitchPrimaryRadio(Request(1), kOnlyRadioQualification),
        RadioSubmitDisposition::HandoffAccepted);
    const auto earlier = runtime.ReadCloseReceipt().ownerActivity;
    dispatch->onAudit = [&] {
        EXPECT_TRUE(runtime.AcceptDeviceResult(Reply(1)));
        EXPECT_EQ(sink->deliveries, std::vector<uint64_t> {1});
        return true;
    };
    uint64_t observed = earlier;
    EXPECT_FALSE(runtime.OwnerCallbacksDrained(&observed));
    EXPECT_EQ(observed, earlier);
    dispatch->onAudit = {};
    ASSERT_TRUE(runtime.OwnerCallbacksDrained(&observed));
    EXPECT_GT(observed, earlier);
    EXPECT_EQ(runtime.ReadCloseReceipt().ownerActivity, observed);
}

// SIM_TEST_FLOW_BEGIN
// id: TargetRadioReceipt.RefusedPostDoesNotRemoveAnotherRequestsReceipt
// business: Radio 回执及 Owner 交付 / Refused Post Does Not Remove Another Requests Receipt
// preconditions: 受控 Submit 回执和 Owner 队列
// level: component_integration
// entry_type: direct_component
// production_entry: ResourceRadioRuntime::SwitchPrimaryRadio
// production_source: device/resource/resource_radio_runtime.cpp
// call_chain: ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
// test_doubles: FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
// assertions: EXPECT_TRUE(acceptedSecond) | EXPECT_TRUE(runtime.FlushOwnerDeliveries()) | EXPECT_EQ(sink->deliveries, (std::vector<uint64_t> {2, 1}))
// breakpoints: device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::SwitchPrimaryRadio
// coverage_boundary: 完整 SimModule、真实 Radio/RIL 和宿主调度
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetRadioReceipt, RefusedPostDoesNotRemoveAnotherRequestsReceipt)
{
    ResourceBarrier barrier{epoch};
    FakeRadioPlatformPort device;
    auto sink = std::make_shared<RecordingRadioResultSink>();
    auto dispatch = std::make_shared<FakeRadioOwnerDispatchPort>();
    ResourceRadioRuntime runtime{barrier, device, {key}, ResourceRadioRuntime::Mode::Execute};
    ASSERT_TRUE(barrier.RegisterForInitialCheck(key));
    ASSERT_TRUE(runtime.Initialize(key, {epoch, true, true}));
    runtime.BindResultSink(sink);
    runtime.BindOwnerDispatch(dispatch);
    runtime.SwitchPrimaryRadio(Request(1), kOnlyRadioQualification);
    auto first = std::async(std::launch::async, [&]{ return runtime.AcceptDeviceResult(Reply(1)); });
    {
        std::unique_lock<std::mutex> lock(dispatch->mutex);
        if (!dispatch->changed.wait_for(lock,std::chrono::seconds(5),[&]{ return dispatch->posts == 1; })) {
            dispatch->releaseFirst = true;
            dispatch->changed.notify_all();
            FAIL() << "The first completion did not reach the dispatch boundary";
        }
    }
    runtime.SwitchPrimaryRadio(Request(2), kOnlyRadioQualification);
    const bool acceptedSecond = runtime.AcceptDeviceResult(Reply(2));
    std::function<void()> postedSecond;
    {
        std::lock_guard<std::mutex> lock(dispatch->mutex);
        dispatch->releaseFirst = true;
        postedSecond = std::move(dispatch->second);
    }
    dispatch->changed.notify_all();
    EXPECT_FALSE(first.get());
    ASSERT_TRUE(postedSecond);
    EXPECT_TRUE(acceptedSecond);
    postedSecond();
    EXPECT_TRUE(runtime.FlushOwnerDeliveries());
    EXPECT_EQ(sink->deliveries, (std::vector<uint64_t> {2, 1}));
}

// SIM_TEST_FLOW_BEGIN
// id: TargetRadioReceipt.FlushCannotRepostWhileOriginalPostIsStillInFlight
// business: Radio 回执及 Owner 交付 / Flush Cannot Repost While Original Post Is Still In Flight
// preconditions: 受控 Submit 回执和 Owner 队列
// level: component_integration
// entry_type: direct_component
// production_entry: ResourceRadioRuntime::SwitchPrimaryRadio
// production_source: device/resource/resource_radio_runtime.cpp
// call_chain: ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
// test_doubles: FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
// assertions: EXPECT_EQ(sink->deliveries, std::vector<uint64_t> {1}) | EXPECT_TRUE(runtime.OwnerCallbacksDrained()) | EXPECT_TRUE(runtime.StopAcceptingAndObserveDrained())
// breakpoints: device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::SwitchPrimaryRadio
// coverage_boundary: 完整 SimModule、真实 Radio/RIL 和宿主调度
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetRadioReceipt, FlushCannotRepostWhileOriginalPostIsStillInFlight)
{
    ResourceBarrier barrier{epoch};
    FakeRadioPlatformPort device;
    auto sink = std::make_shared<RecordingRadioResultSink>();
    auto dispatch = std::make_shared<FakeRadioOwnerDispatchPort>();
    ResourceRadioRuntime runtime{barrier, device, {key}, ResourceRadioRuntime::Mode::Execute};
    ASSERT_TRUE(barrier.RegisterForInitialCheck(key));
    ASSERT_TRUE(runtime.Initialize(key, {epoch, true, true}));
    runtime.BindResultSink(sink);
    runtime.BindOwnerDispatch(dispatch);
    ASSERT_EQ(runtime.SwitchPrimaryRadio(Request(1), kOnlyRadioQualification), RadioSubmitDisposition::HandoffAccepted);

    auto accept = std::async(std::launch::async, [&] { return runtime.AcceptDeviceResult(Reply(1)); });
    {
        std::unique_lock<std::mutex> lock(dispatch->mutex);
        if (!dispatch->changed.wait_for(lock, std::chrono::seconds(5), [&] { return dispatch->posts == 1; })) {
            dispatch->releaseFirst = true;
            dispatch->changed.notify_all();
            FAIL() << "Original completion did not reach the dispatch boundary";
        }
    }
    EXPECT_TRUE(runtime.DeviceResourcesDrained());
    EXPECT_FALSE(runtime.OwnerCallbacksDrained());
    EXPECT_FALSE(runtime.FlushOwnerDeliveries()) << "A second thread reposted an in-flight Owner receipt";
    std::function<void()> reposted;
    {
        std::lock_guard<std::mutex> lock(dispatch->mutex);
        EXPECT_EQ(dispatch->posts, 1u);
        reposted = std::move(dispatch->second);
        dispatch->releaseFirst = true;
    }
    dispatch->changed.notify_all();
    EXPECT_FALSE(accept.get());
    if (reposted) { reposted(); }

    EXPECT_TRUE(runtime.FlushOwnerDeliveries());
    std::function<void()> retry;
    {
        std::lock_guard<std::mutex> lock(dispatch->mutex);
        retry = std::move(dispatch->second);
    }
    if (retry) { retry(); }
    EXPECT_EQ(sink->deliveries, std::vector<uint64_t> {1});
    EXPECT_TRUE(runtime.OwnerCallbacksDrained());
    EXPECT_TRUE(runtime.StopAcceptingAndObserveDrained());
}

// SIM_TEST_FLOW_BEGIN
// id: TargetRadioReceipt.EarlyDeliveryCannotOverwriteOriginalSubmitResult
// business: Radio 回执及 Owner 交付 / Early Delivery Cannot Overwrite Original Submit Result
// preconditions: 受控 Submit 回执和 Owner 队列
// level: component_integration
// entry_type: direct_component
// production_entry: ResourceRadioRuntime::SwitchPrimaryRadio
// production_source: device/resource/resource_radio_runtime.cpp
// call_chain: ResourceRadioRuntime::SwitchPrimaryRadio ⇢ 后续输入/回执：ResourceRadioRuntime::AcceptDeviceResult
// test_doubles: FakeRadioPlatformPort → RadioPlatformPort；FakeRadioOwnerDispatchPort / FakeInlineRadioOwnerDispatchPort → RadioOwnerDispatchPort；RecordingRadioResultSink → RadioResultSink
// assertions: EXPECT_TRUE(runtime.AcceptDeviceResult(Reply(1))) | EXPECT_EQ(runtime.SubmittedCommands(), 1u) | EXPECT_EQ(runtime.ReadResourceState(key), ResourceState::Available)
// breakpoints: device/resource/resource_radio_runtime.cpp#ResourceRadioRuntime::SwitchPrimaryRadio
// coverage_boundary: 完整 SimModule、真实 Radio/RIL 和宿主调度
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(TargetRadioReceipt, EarlyDeliveryCannotOverwriteOriginalSubmitResult)
{
    ResourceBarrier barrier{epoch};
    FakeRadioPlatformPort device;
    auto sink = std::make_shared<RecordingRadioResultSink>();
    auto dispatch = std::make_shared<FakeInlineRadioOwnerDispatchPort>();
    ResourceRadioRuntime runtime{barrier, device, {key}, ResourceRadioRuntime::Mode::Execute};
    ASSERT_TRUE(barrier.RegisterForInitialCheck(key));
    ASSERT_TRUE(runtime.Initialize(key, {epoch, true, true}));
    runtime.BindResultSink(sink);
    runtime.BindOwnerDispatch(dispatch);
    device.onSubmit = [&](const RadioSwitchRequest &request, uint64_t token) -> RadioSubmitResult {
        if (request.step.request.value == 2) {
            return {RadioSubmitDisposition::ConfirmedNotSent, std::nullopt};
        }
        EXPECT_EQ(token, 1u);
        EXPECT_TRUE(runtime.AcceptDeviceResult(Reply(1)));
        return {RadioSubmitDisposition::HandoffAccepted, static_cast<int32_t>(token)};
    };
    sink->onDelivery = [&] {
        EXPECT_EQ(runtime.SwitchPrimaryRadio(Request(2), kOnlyRadioQualification),
            RadioSubmitDisposition::ConfirmedNotSent);
    };

    EXPECT_EQ(runtime.SwitchPrimaryRadio(Request(1), kOnlyRadioQualification), RadioSubmitDisposition::HandoffAccepted);
    EXPECT_EQ(sink->deliveries, (std::vector<uint64_t>{1}));
    EXPECT_EQ(runtime.SubmittedCommands(), 1u);
    EXPECT_EQ(runtime.ReadResourceState(key), ResourceState::Available);
}
} // namespace OHOS::Telephony::MultiSim
