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
// TARGET ARCHITECTURE SKELETON / PROPOSED: 仅接入 testonly 骨架构建，尚未接入生产，未转移写权。
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §10.1～10.3、§11.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_RUNTIME_SESSION_SESSION_REGISTRY_H
#define OHOS_TELEPHONY_MULTISIM_RUNTIME_SESSION_SESSION_REGISTRY_H

#include <map>
#include <optional>
#include <vector>
#include "infrastructure/request/request_ref.h"

namespace OHOS::Telephony::MultiSim {
enum class SimCardLockState { Unknown, Locked, NotReady };

// Physical SIM observations. UNKNOWN describes the device result and can still
// mean a card is present. Pending (no accepted observation) is represented separately.
enum class SimPhysicalIccStatus { Unknown = -1, Absent = 0, Ready = 1, Pin = 2, Puk = 3 };
enum class SimPhysicalCardType { Unknown, Sim, Usim };
enum class SimPublicCardState { Unknown, Absent, Locked, NotReady, Ready };
enum class SimPhysicalLockReason { None, Pin, Puk };

struct SimPhysicalCardStatus {
    SimPhysicalIccStatus simRaw_;
    SimPublicCardState simState_;
    SimPhysicalCardType simType_;
    SimPhysicalLockReason simReason_;

    bool Present() const { return simRaw_ != SimPhysicalIccStatus::Absent; }
};

struct SimPhysicalCardUpdate {
    bool simTypeChanged_;
    // Payload for the state output when raw ICC changes. Type-only and duplicate
    // observations have no state output.
    std::optional<SimPhysicalCardStatus> simStateChanged_;
};

enum class SimTransitionCause { OrdinaryActivation, ProfileSwitch, RadioSwitch, VerifiedRouteChange };
struct SimExpectedTransition {
    SimStepRef simStep_;
    SimSessionRef simOldSession_;
    std::vector<SimCardApplicationTarget> simAffected_;
    std::optional<std::string> simExpectedIdentity_;
    SimTransitionCause simAllowedCause_;
    uint64_t simMonotonicDeadline_;
    bool simConsumed_;
    bool simWaitEnded_ {false};
    SimEffectKnowledge simEffect_ {SimEffectKnowledge::NotSent};
};
struct SimTransitionEvidence {
    SimStepRef simOrigin_;
    SimTransitionCause simCause_;
    uint64_t simObservedAt_;
    std::optional<std::string> simVerifiedIdentity_;
    bool simProtocolOrCorrelatedRequeryProvesCause_;
    std::optional<SimSessionRef> simObservedSession_; // R已验证且发布的真实新观察；不按期望合成代次。
};
struct SimExpectedContinuation { SimSessionRef simSession_; bool simMayAdvanceRequest_; };
// R 独占 sessionGeneration；换卡/应用替换使旧卡写资格失效，资料修改不递增。
// T/A或具名本地Profile短请求在发设备前登记期望；G3b也须桥接尚未迁入G3c的旧用例。
// 同槽或任意READY不能独自证明合法新会话；期望不是设备效果事实。
class SimSessionRegistry final {
public:
    explicit SimSessionRegistry(SimRuntimeEpoch epoch) : simRuntimeEpoch_(epoch) {}
    std::optional<SimSessionRef> Current(SimCardApplicationTarget target) const;
    bool HasVerifiedSession(SimSlotId slot) const;
    bool StillCurrent(const SimSessionRef &session) const;
    bool MayPublishVerifiedSession(const SimSessionRef &session) const; // 替换前预检，旧观察不得先撤销当前会话。
    bool PublishApplicationSession(const SimSessionRef &session);
    bool IdentityPublished(const SimSessionRef &session) const;
    // Called in the existing serialized Card observation domain. The source
    // supplies a slot-local monotonic observation sequence assigned at request.
    // A verified empty slot can be observed before any application exists.
    std::optional<SimPhysicalCardUpdate> ObservePhysicalCard(SimSlotId slot, uint64_t sequence,
        SimPhysicalIccStatus raw, SimPhysicalCardType type, const std::optional<SimSessionRef> &source);
    std::optional<SimPhysicalCardStatus> ReadPhysicalCard(SimSlotId slot) const;
    bool ObservePinLocked(const SimSessionRef &session);
    std::optional<bool> AcceptPinUnlock(const SimSessionRef &session);
    std::optional<SimCardLockState> ReadLockState(const SimSessionRef &session) const;
    void WithdrawPublishedIdentity(const SimSessionRef &session);
    bool PublishVerifiedSession(const SimSessionRef &session); // 先交T旧会话失效，再正式暴露新会话。
    void InvalidateForVerifiedReplacement(const SimSessionRef &oldSession);
    bool RegisterExpectedTransition(const SimExpectedTransition &expected);
    std::optional<SimExpectedContinuation> AcceptExpectedContinuation(const SimTransitionEvidence &evidence);
    size_t ExpireExpectedTransitions(uint64_t monotonicNow);
    bool CancelExpectedConfirmedNotSent(const SimStepRef &origin);
    void EndExpectedWait(const SimStepRef &origin, SimEffectKnowledge effect);
private:
    SimRuntimeEpoch simRuntimeEpoch_;
    struct ApplicationKey {
        SimSlotId simSlot_;
        std::string simApplication_;
        bool operator<(const ApplicationKey &other) const
        {
            return simSlot_ < other.simSlot_ || (!(other.simSlot_ < simSlot_) && simApplication_ < other.simApplication_);
        }
    };
    struct SessionEntry {
        SimSessionRef simSession_;
        bool simIdentityPublished_;
        SimCardLockState simLockState_ {SimCardLockState::Unknown};
    };
    bool PublishSession(const SimSessionRef &session, bool identityPublished);
    std::map<ApplicationKey, SessionEntry> simSessionRegistry_;
    struct ObservedSlot {
        std::optional<SimSessionRef> simSource_;
        uint64_t simSequence_;
        SimPhysicalCardStatus simStatus_;
    };
    std::map<SimSlotId, ObservedSlot> simPhysicalCards_;
    std::map<ApplicationKey, uint64_t> simGenerations_; // 撤销也保留代次，不复活旧EF。
    std::vector<SimExpectedTransition> simExpected_;
    // EndExpectedWait只结束本次等待；Unknown继续保留必要原关联交R核对，
    // 不签发新Session、不重放原语、不因调用者已返回释放资源或复活原完成出口。
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_RUNTIME_SESSION_SESSION_REGISTRY_H
