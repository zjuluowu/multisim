// SPDX-License-Identifier: Apache-2.0
/** @file Common read-only IMS replacement scenario linked to each real Host configuration. */

#include <gtest/gtest.h>
#include <future>
#include <sstream>

#include "core_manager_inner.h"
#include "../../internal/replacement/core_manager_inner_host_lifecycle.h"
#include "telephony_errors.h"
#include "../../internal/replacement/ims_replacement_test_host.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr int32_t INITIAL_OUTPUT = 907;
constexpr auto BOUND_ICCID = "8900000000000000001";

/**
 * @brief Calls the common production consumer and appends the observed result and Provider read delta.
 * @param[in] slotId Legacy slot identifier passed to CMI.
 * @param[in] host Host retaining Provider observations.
 * @param[in,out] trace Ordered JSON tuples of slot, initial out, result, final out and query count.
 * @param[in] expected Legacy result and output after the call.
 * @param[in] expectedReads Exact Provider ICCID predicates expected in this call.
 */
void CheckQuery(int32_t slotId, const ImsReplacementTestHost &host, std::ostringstream &trace,
    std::pair<int32_t, int32_t> expected, const std::vector<std::string> &expectedReads)
{
    const auto before = host.simProviderReads_.size();
    int32_t preference = INITIAL_OUTPUT;
    const auto result = CoreManagerInnerHostLifecycle::QueryImsSwitch(slotId, preference);
    EXPECT_EQ(result, expected.first);
    EXPECT_EQ(preference, expected.second);
    const auto &reads = host.simProviderReads_;
    ASSERT_GE(reads.size(), before);
    EXPECT_EQ((std::vector<std::string>(reads.begin() + before, reads.end())), expectedReads);
    trace << '[' << slotId << ',' << INITIAL_OUTPUT << ',' << result << ',' << preference << ','
          << reads.size() - before << ']';
}

// SIM_TEST_FLOW_BEGIN
// id: ImsReplacement.QueryThroughCoreManagerInner
// business: Real CMI consumer replacement for IMS preference reads
// preconditions: One authoritative SIM graph per ELF, slot 1 bound and slot 0 unbound
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::QueryImsSwitch
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::QueryImsSwitch → ISimManager::QueryImsSwitch ⇢ SimTopologyService::QueryImsPreference
// test_doubles: External Provider, account startup facts, Radio, scheduler and system parameters
// assertions: Per-call result/out, Provider ICCID and query count, exact CD-02 delta, no write side effects
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::QueryImsSwitch
// coverage_boundary: L3 Linux IMS preference read with eSIM off and serial CMI calls
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(ImsReplacement, QueryThroughCoreManagerInner)
{
    auto host = MakeImsReplacementTestHost();
    std::ostringstream common;
    CheckQuery(1, *host, common, {TELEPHONY_ERROR, INITIAL_OUTPUT}, {});
    ASSERT_NO_FATAL_FAILURE(host->Start());

    using Mode = SimGuard::ImsReadMode;
    for (const auto &[mode, value] : {std::pair {Mode::Row, 17}, {Mode::Row, -9}, {Mode::Row, -1},
        {Mode::NoRow, -1}, {Mode::Failure, -1}, {Mode::Row, 22}}) {
        host->SetProviderResponse(mode, value);
        common << ',';
        CheckQuery(1, *host, common, {TELEPHONY_ERR_SUCCESS, value}, {BOUND_ICCID});
    }
    for (int32_t invalid : {-1, 3}) {
        common << ',';
        CheckQuery(invalid, *host, common, {TELEPHONY_ERR_ARGUMENT_INVALID, INITIAL_OUTPUT}, {});
    }

    std::ostringstream unbound;
    host->SetProviderResponse(Mode::NoRow, -1);
    if (host->UsesTargetBindingPolicy()) {
        CheckQuery(0, *host, unbound, {TELEPHONY_ERROR, -1}, {});
    } else {
        CheckQuery(0, *host, unbound, {TELEPHONY_ERR_SUCCESS, -1}, {""});
    }
    ASSERT_TRUE(host->Stop());
    common << ',';
    CheckQuery(1, *host, common, {TELEPHONY_ERR_LOCAL_PTR_NULL, INITIAL_OUTPUT}, {});
    host->ExpectReadOnly();
    RecordProperty("ims_replacement_observation",
        "{\"common\":[" + common.str() + "],\"unbound\":" + unbound.str() + "}");
}

// SIM_TEST_FLOW_BEGIN
// id: ImsReplacement.UnifiedHostLifecycleRebuild
// business: Linux Host assembly publication stop revocation and same-process replacement
// preconditions: One initialized backend graph for each ELF configuration
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::QueryImsSwitch
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::QueryImsSwitch → ISimManager::QueryImsSwitch ⇢ real Legacy/Target business graph
// test_doubles: External Provider, RIL/Radio, scheduler and system parameters
// assertions: Closed and revoked return values remain distinct; old control block expires; new generation is queryable; shared external port survives
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::QueryImsSwitch | infrastructure/assembly/sim_module_factory.cpp#SimModule::StopAcceptingAndDrain
// coverage_boundary: eSIM-off same-process one implementation rebuild for Legacy and Target
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(ImsReplacement, UnifiedHostLifecycleRebuild)
{
    auto host = MakeImsReplacementTestHost();
    int32_t preference = INITIAL_OUTPUT;
    EXPECT_EQ(CoreManagerInnerHostLifecycle::QueryImsSwitch(1, preference), TELEPHONY_ERROR);
    EXPECT_EQ(preference, INITIAL_OUTPUT);

    ASSERT_NO_FATAL_FAILURE(host->Start());
    const auto firstGeneration = host->InstanceGeneration();
    const auto firstManager = host->ManagerLifetime();
    const auto externalIdentity = host->SharedExternalResourceIdentity();
    std::ostringstream firstTrace;
    host->SetProviderResponse(SimGuard::ImsReadMode::Row, 31);
    CheckQuery(1, *host, firstTrace, {TELEPHONY_ERR_SUCCESS, 31}, {BOUND_ICCID});
    ASSERT_TRUE(host->Stop());
    CheckQuery(1, *host, firstTrace, {TELEPHONY_ERR_LOCAL_PTR_NULL, INITIAL_OUTPUT}, {});
    ASSERT_TRUE(host->Release());
    EXPECT_TRUE(firstManager.expired());
    EXPECT_TRUE(host->PreviousInstanceExpired());
    EXPECT_TRUE(host->SharedExternalResourceAlive());
    EXPECT_EQ(host->SharedExternalResourceIdentity(), externalIdentity);
    CheckQuery(1, *host, firstTrace, {TELEPHONY_ERROR, INITIAL_OUTPUT}, {});

    ASSERT_NO_FATAL_FAILURE(host->Start());
    EXPECT_GT(host->InstanceGeneration(), firstGeneration);
    const auto secondManager = host->ManagerLifetime();
    EXPECT_TRUE(host->PreviousGenerationCannotRevoke());
    EXPECT_EQ(host->SharedExternalResourceIdentity(), externalIdentity);
    EXPECT_TRUE(secondManager.lock());
    std::ostringstream secondTrace;
    host->SetProviderResponse(SimGuard::ImsReadMode::Row, 43);
    CheckQuery(1, *host, secondTrace, {TELEPHONY_ERR_SUCCESS, 43}, {BOUND_ICCID});
    ASSERT_TRUE(host->Stop());
    ASSERT_TRUE(host->Release());
}

// SIM_TEST_FLOW_BEGIN
// id: ImsReplacement.FactoryFailureAndPartialPublicationRemainUnready
// business: Target Factory 失败及已创建未发布阶段
// preconditions: eSIM-off Target SO 可加载，缺少必需参数 HostPort
// level: object_graph_integration
// entry_type: host_factory
// production_entry: CreateSimServiceModule
// production_source: infrastructure/assembly/sim_service_module.cpp
// call_chain: CreateSimServiceModule ⇢ BindHostPorts failure or unpublished Manager ⇢ lifecycle Publish
// test_doubles: Host parameter、Provider、账户、Radio 和 scheduler 端口
// assertions: 失败阶段精确且不改变 CMI ready；对象创建不等于发布；发布后才可查询
// breakpoints: infrastructure/assembly/sim_service_module.cpp#CreateSimServiceModule
// coverage_boundary: Target Linux Factory/CMI Host 阶段；Legacy 产品启动失败映射保持既有门禁
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(ImsReplacement, FactoryFailureAndPartialPublicationRemainUnready)
{
    auto host = MakeImsReplacementTestHost();
    if (!host->ProbeStartupFailure()) {
        RecordProperty("startup_failure_scope", "LEGACY_PRODUCT_GATE_UNCHANGED");
        return;
    }
    int32_t preference = INITIAL_OUTPUT;
    EXPECT_EQ(CoreManagerInnerHostLifecycle::QueryImsSwitch(1, preference), TELEPHONY_ERROR);
    EXPECT_EQ(preference, INITIAL_OUTPUT);
    ASSERT_TRUE(host->PrepareWithoutPublication());
    EXPECT_TRUE(host->ManagerLifetime().lock());
    EXPECT_EQ(CoreManagerInnerHostLifecycle::QueryImsSwitch(1, preference), TELEPHONY_ERROR);
    EXPECT_FALSE(host->ConsumerReady());
    EXPECT_FALSE(CoreManagerInner::GetInstance().IsInitFinished());
    ASSERT_TRUE(host->PublishPrepared());
    EXPECT_TRUE(host->ConsumerReady());
    EXPECT_TRUE(CoreManagerInner::GetInstance().IsInitFinished());
    host->SetProviderResponse(SimGuard::ImsReadMode::Row, 37);
    std::ostringstream trace;
    CheckQuery(1, *host, trace, {TELEPHONY_ERR_SUCCESS, 37}, {BOUND_ICCID});
    EXPECT_TRUE(host->Stop());
    EXPECT_FALSE(host->ConsumerReady());
    EXPECT_TRUE(CoreManagerInner::GetInstance().IsInitFinished());
    EXPECT_TRUE(host->Release());
    EXPECT_TRUE(CoreManagerInner::GetInstance().IsInitFinished());
}

// SIM_TEST_FLOW_BEGIN
// id: ImsReplacement.AcceptedProviderCallFinishesBeforePublicationRevocation
// business: CMI 已接纳 IMS 请求在关闭期间完成
// preconditions: Manager 已发布，下一次 Provider 读取可确定性阻塞
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::QueryImsSwitch
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::QueryImsSwitch ⇢ ISimManager::QueryImsSwitch ⇢ external Provider blocked read ⇢ Host Stop/Drain
// test_doubles: Provider、RIL/Radio、scheduler 与参数边界
// assertions: 关闭后新调用被拒绝；已接纳调用保留原输出；撤发等待该调用退出
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::QueryImsSwitch
// coverage_boundary: Linux 串行/可控并发 CMI IMS，产品 IPC 和真实设备另验
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(ImsReplacement, AcceptedProviderCallFinishesBeforePublicationRevocation)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->Start());
    host->SetProviderResponse(SimGuard::ImsReadMode::Row, 59);
    host->BlockNextRead();
    int32_t acceptedOutput = INITIAL_OUTPUT;
    auto accepted = std::async(std::launch::async, [&] {
        return CoreManagerInnerHostLifecycle::QueryImsSwitch(1, acceptedOutput);
    });
    ASSERT_TRUE(host->WaitForBlockedRead(std::chrono::seconds(3)));
    auto stop = std::async(std::launch::async, [&] { return host->Stop(); });
    ASSERT_TRUE(host->WaitForAdmissionClosed(std::chrono::seconds(3)));
    int32_t rejectedOutput = INITIAL_OUTPUT;
    EXPECT_EQ(CoreManagerInnerHostLifecycle::QueryImsSwitch(1, rejectedOutput),
        TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_EQ(rejectedOutput, INITIAL_OUTPUT);
    host->ReleaseBlockedRead();
    EXPECT_EQ(accepted.get(), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(acceptedOutput, 59);
    EXPECT_TRUE(stop.get());
    ASSERT_TRUE(host->Release());
}

// SIM_TEST_FLOW_BEGIN
// id: ImsReplacement.DrainFailureRetainsAndRetriesOriginalModule
// business: Target EF 在途责任阻止排空和重建
// preconditions: Target SO 已发布且二阶段 ICCID 读取进入 ReadBinary
// level: service_integration
// entry_type: direct_service
// production_entry: SimModule::StopAcceptingAndDrain
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StopAcceptingAndDrain ⇢ original EF completion ⇢ next-instance epoch rejection
// test_doubles: EF Host transport、Radio、账户 Store、scheduler、Provider
// assertions: Drain 失败不得撤发/释放；原 EF 完成后可重试；旧 ticket 不能写入新图；Legacy 标记不适用
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StopAcceptingAndDrain
// coverage_boundary: Target 真实共享库 EF 生命周期；真实 RIL/HDI 产品证据仍待验
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(ImsReplacement, DrainFailureRetainsAndRetriesOriginalModule)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->Start());
    if (!host->BeginOutstandingDrainRequest()) {
        ASSERT_TRUE(host->Stop());
        ASSERT_TRUE(host->Release());
        RecordProperty("target_drain_negative", "NOT_APPLICABLE_LEGACY");
        return;
    }
    EXPECT_FALSE(host->Stop());
    EXPECT_FALSE(host->Release());
    EXPECT_TRUE(host->ManagerLifetime().lock());
    int32_t preference = INITIAL_OUTPUT;
    EXPECT_EQ(CoreManagerInnerHostLifecycle::QueryImsSwitch(1, preference),
        TELEPHONY_ERR_LOCAL_PTR_NULL);
    EXPECT_TRUE(host->CompleteOutstandingDrainRequest());
    EXPECT_TRUE(host->Stop());
    EXPECT_TRUE(host->Release());
    ASSERT_NO_FATAL_FAILURE(host->Start());
    EXPECT_TRUE(host->PreviousEvidenceRejectedByCurrent());
    EXPECT_TRUE(host->PreviousGenerationCannotRevoke());
    host->SetProviderResponse(SimGuard::ImsReadMode::Row, 71);
    std::ostringstream trace;
    CheckQuery(1, *host, trace, {TELEPHONY_ERR_SUCCESS, 71}, {BOUND_ICCID});
    EXPECT_TRUE(host->Stop());
    EXPECT_TRUE(host->Release());
}

// SIM_TEST_FLOW_BEGIN
// id: ImsReplacement.ConcurrentStopIsIdempotent
// business: Host 并发 Stop 保持单次排空语义
// preconditions: Legacy 或 Target Manager 已发布
// level: service_integration
// entry_type: direct_service
// production_entry: SimModule::StopAcceptingAndDrain
// production_source: infrastructure/assembly/sim_module_factory.cpp
// call_chain: SimModule::StopAcceptingAndDrain → serialized graph drain ⇢ idempotent revocation
// test_doubles: external Provider and platform ports
// assertions: 并发调用均成功；不重复开放、不死锁、不重复释放
// breakpoints: infrastructure/assembly/sim_module_factory.cpp#SimModule::StopAcceptingAndDrain
// coverage_boundary: Linux Legacy/Target 关闭并发，真实设备停止另验
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(ImsReplacement, ConcurrentStopIsIdempotent)
{
    auto host = MakeImsReplacementTestHost();
    ASSERT_NO_FATAL_FAILURE(host->Start());
    auto first = std::async(std::launch::async, [&] { return host->Stop(); });
    auto second = std::async(std::launch::async, [&] { return host->Stop(); });
    EXPECT_TRUE(first.get());
    EXPECT_TRUE(second.get());
    EXPECT_TRUE(host->Release());
}
}
}
