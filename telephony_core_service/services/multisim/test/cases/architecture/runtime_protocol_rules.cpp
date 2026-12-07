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
// 主机协议测试：无生产设备/服务成功桩；opaque句柄只检查控制块及发布顺序，不调用平台方法。
#include <cassert>
#include <iostream>
#include "card/records/load_session.h"
#include "infrastructure/assembly/manager_publication.h"
#include "device/resource/resource_barrier.h"
#include "card/state/session_registry.h"
#include "card/runtime/result_sinks.h"

using namespace OHOS::Telephony;
using namespace OHOS::Telephony::MultiSim;

namespace {
SimStepRef Step(uint64_t request, uint32_t attempt = 1) { return {{request, {3, 9}, SimRequestOwner::LocalCard}, 1, attempt}; }

void ExpectedTransitionScenarios()
{
    const SimRuntimeEpoch epoch {3, 9};
    const SimSessionRef old {epoch, {{0}, "euicc-app"}, 1};
    const SimSessionRef next {epoch, {{0}, "euicc-app"}, 2};
    const SimExpectedTransition expected {Step(7), old, {old.simApplication_}, std::string("new-iccid"),
        SimTransitionCause::ProfileSwitch, 100, false};
    SimTransitionEvidence evidence {Step(7), SimTransitionCause::ProfileSwitch, 50, std::string("new-iccid"), true, next};
    SimSessionRegistry sessions(epoch);
    assert(!sessions.RegisterExpectedTransition(expected)); // 旧会话尚不可信。
    assert(sessions.PublishVerifiedSession(old));
    assert(sessions.RegisterExpectedTransition(expected));
    assert(!sessions.RegisterExpectedTransition(expected));
    assert(!sessions.CancelExpectedConfirmedNotSent(Step(7, 2)));
    assert(sessions.CancelExpectedConfirmedNotSent(Step(7)));
    assert(!sessions.AcceptExpectedContinuation(evidence));
    assert(sessions.RegisterExpectedTransition(expected));
    sessions.EndExpectedWait(Step(7), SimEffectKnowledge::Unknown);
    assert(!sessions.AcceptExpectedContinuation(evidence)); // 期望不能自行创建新会话。
    // 模拟R已证实替换并完成T fence的会话发布输入；不模拟设备成功返回。
    sessions.InvalidateForVerifiedReplacement(old);
    assert(!sessions.StillCurrent(old));
    assert(!sessions.PublishVerifiedSession(old)); // 撤销不归零，不复活旧EF资格。
    assert(sessions.PublishVerifiedSession(next));
    assert(!sessions.MayPublishVerifiedSession(old)); // 旧观察在R撤销当前会话之前即被拒绝。
    auto wrongEpoch = next;
    wrongEpoch.simEpoch_ = {4, 9};
    assert(!sessions.MayPublishVerifiedSession(wrongEpoch));
    assert(!sessions.PublishVerifiedSession(wrongEpoch));
    assert(sessions.StillCurrent(next));
    assert(sessions.MayPublishVerifiedSession(next)); // 当前同会话幂等，不制造换卡。
    auto unrelated = evidence;
    unrelated.simProtocolOrCorrelatedRequeryProvesCause_ = false;
    assert(!sessions.AcceptExpectedContinuation(unrelated));
    unrelated = evidence;
    unrelated.simVerifiedIdentity_ = "wrong-profile";
    assert(!sessions.AcceptExpectedContinuation(unrelated));
    const auto accepted = sessions.AcceptExpectedContinuation(evidence);
    assert(accepted && !accepted->simMayAdvanceRequest_ && accepted->simSession_.simSessionGeneration_ == 2);
    assert(!sessions.AcceptExpectedContinuation(evidence)); // 一次消费。
    assert(!sessions.StillCurrent(old));
    auto nextExpected = expected;
    nextExpected.simStep_ = Step(8);
    nextExpected.simOldSession_ = next;
    assert(sessions.RegisterExpectedTransition(nextExpected));
    assert(sessions.ExpireExpectedTransitions(99) == 0);
    assert(sessions.ExpireExpectedTransitions(100) == 1);
    assert(sessions.StillCurrent(next)); // 清理期望不清理有效会话/资源。
    nextExpected.simStep_ = Step(9);
    assert(sessions.RegisterExpectedTransition(nextExpected));
    sessions.EndExpectedWait(Step(9), SimEffectKnowledge::ConfirmedNotApplied);
    assert(sessions.ExpireExpectedTransitions(100) == 0);
}

/**
 * @brief Independent sink Oracle for runtime result routing.
 *
 * It records delivery/late-evidence effects without depending on the producing
 * number, activation, radio, or assignment use case.
 */
struct RecordingSinks final : SimMsisdnResultSink, SimActivationResultSink, SimRadioResultSink, SimCardObservationSink {
    int advances = 0;
    int lateEvidence = 0;
    std::optional<SimMsisdnWriteResult> number;
    std::optional<SimActivationDeviceResult> active;
    std::optional<SimRadioSwitchResult> radio;
    void AcceptMsisdnResult(const SimMsisdnWriteResult &result) override { ++advances; number = result; }
    void AcceptLateEvidence(const SimMsisdnWriteResult &result) override { ++lateEvidence; number = result; }
    void AcceptDeviceResult(const SimActivationDeviceResult &result) override { active = result; }
    void AcceptRadioStep(const SimRadioSwitchResult &result) override { radio = result; }
    void AcceptLateRadioEvidence(const SimRadioSwitchResult &result) override { radio = result; }
    bool RegisterCardDiscoveryObservation(const SimCardDiscoveryObservation &) override { return true; }
    std::optional<bool> MatchesObservedIdentity(const SimSessionRef &, const std::string &) const override
    { return std::nullopt; }
    bool RevokePendingIdentity(const SimSessionRef &, uint64_t) override { return false; }
    SimDiscoveryAcceptance DiscoverAccount(const SimCardDiscoveryObservation &) override { return {}; }
    void AcceptCardDiscoveryObservation(const SimCardDiscoveryObservation &) override {}
    void AcceptCardSessionInvalidation(const SimCardSessionInvalidation &) override {}
};

void ResultSinkScenarios()
{
    RecordingSinks consumer;
    SimRuntimeResultSinks route {consumer, consumer, consumer, consumer};
    const SimSessionRef session {{5, 6}, {{1}, "application"}, 3};
    const SimMsisdnWriteResult completion {Step(11), session, SimEffectKnowledge::Unknown, false};
    route.DeliverMsisdn(completion, true);
    route.DeliverMsisdn(completion, false);
    assert(consumer.advances == 1 && consumer.lateEvidence == 1);
    assert(consumer.number->simStep_.simRequest_.simValue_ == 11 && consumer.number->simSentSession_.simSessionGeneration_ == 3);
    assert(consumer.number->simEffect_ == SimEffectKnowledge::Unknown && !consumer.number->simLegacyWaitSucceeded_);
    route.DeliverActivation({Step(12), session, SimEffectKnowledge::ConfirmedNotApplied, -8});
    route.DeliverRadio({Step(13), {1}, std::nullopt, 17, 2, false, SimEffectKnowledge::Unknown, -9}, true);
    assert(consumer.active->simStep_.simRequest_.simValue_ == 12 && consumer.active->simLegacyResult_ == -8);
    assert(consumer.radio->simStep_.simRequest_.simValue_ == 13 && consumer.radio->simProtocolSession_ == 17);
    assert(consumer.radio->simPhase_ == 2 && consumer.radio->simLegacyResult_ == -9);
    assert(consumer.advances == 1); // 迟到证据不被该R路由转成号码推进出口。
}

void ScopedRecordReadScenarios()
{
    const SimSessionRef first {{5, 6}, {{0}, "USIM"}, 1};
    const SimSessionRef peer {{5, 6}, {{1}, "USIM"}, 1};
    const SimLoadMember read {1, std::nullopt, true, SimLoadAccess::Read, SimLoadMemberState::Pending};
    SimLoadSession oldIccid(first, "ICCID", 1);
    SimLoadSession iccid(first, "ICCID", 2);
    SimLoadSession spn(first, "SPN", 1);
    SimLoadSession peerIccid(peer, "ICCID", 1);
    for (auto *load : {&oldIccid, &iccid, &spn, &peerIccid}) {
        assert(load->AddMember(read));
        assert(!load->AddMember(read));
    }
    oldIccid.InvalidateAffectedReadMembers();
    assert(!oldIccid.TryConsumeRead({first, "ICCID", 1, 1}, true));
    assert(!iccid.TryConsumeRead({first, "ICCID", 1, 1}, true));
    assert(!iccid.TryConsumeRead({peer, "ICCID", 2, 1}, true));
    assert(!spn.TryConsumeRead({first, "ICCID", 1, 1}, true));
    assert(iccid.TryConsumeRead({first, "ICCID", 2, 1}, false));
    assert(!iccid.TryConsumeRead({first, "ICCID", 2, 1}, true));
    assert(spn.TryConsumeRead({first, "SPN", 1, 1}, true));
    assert(peerIccid.TryConsumeRead({peer, "ICCID", 1, 1}, true));
}

/** @brief Opaque allocation used to verify publication ownership and destruction. */
struct OpaqueStorage {
    int &destroyed;
    ~OpaqueStorage() { ++destroyed; }
};

void FactoryPublicationScenarios()
{
    int destroyed = 0;
    {
        auto esimStorage = std::shared_ptr<OpaqueStorage>(new OpaqueStorage {destroyed});
        auto simStorage = std::shared_ptr<OpaqueStorage>(new OpaqueStorage {destroyed});
        std::shared_ptr<IEsimManager> esim(esimStorage, reinterpret_cast<IEsimManager *>(esimStorage.get()));
        std::shared_ptr<ISimManager> sim(simStorage, reinterpret_cast<ISimManager *>(simStorage.get()));
        SimManagerPublicationSequence publication(true);
        assert(!publication.RecordSimInitialization({sim, true}));
        assert(!publication.ConfirmEsimPublished(esim));
        // 原OnInit false只记录；不偷偷改变原Core的检查/发布策略。
        assert(publication.RecordEsimInitialization({esim, false}));
        assert(!publication.Esim().simLegacyOnInitResult_);
        assert(!publication.RecordSimInitialization({sim, true}));
        // 同地址、不同控制块不能冒充原对象；不对无虚析构接口裸delete。
        std::shared_ptr<IEsimManager> unrelatedControlBlock(esim.get(), [](IEsimManager *) {});
        assert(!publication.ConfirmEsimPublished(unrelatedControlBlock));
        assert(publication.ConfirmEsimPublished(esim));
        assert(publication.RecordSimInitialization({sim, true}));
        assert(publication.ConfirmSimPublished(sim));
        assert(publication.Stage() == SimPublicationStage::SimPublished);
        assert(!publication.RecordEsimInitialization({esim, true}));
        esimStorage.reset();
        simStorage.reset();
        esim.reset();
        sim.reset();
        assert(destroyed == 0); // 模块仍拥有原控制块。
    }
    assert(destroyed == 2); // 匹配原对象控制块析构，各一次。
    SimManagerPublicationSequence withoutEsim(false);
    assert(withoutEsim.Stage() == SimPublicationStage::EsimPublished);
}
}

int main()
{
    FactoryPublicationScenarios();
    ExpectedTransitionScenarios();
    ResultSinkScenarios();
    ScopedRecordReadScenarios();
    std::cout << "resource / factory publication scenarios passed\n";
}
