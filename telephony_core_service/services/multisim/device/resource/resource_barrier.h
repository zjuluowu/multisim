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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §12.3～12.5、§17.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_RUNTIME_RESOURCE_RESOURCE_BARRIER_H
#define OHOS_TELEPHONY_MULTISIM_RUNTIME_RESOURCE_RESOURCE_BARRIER_H

#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>
#include "infrastructure/request/request_ref.h"

namespace OHOS::Telephony::MultiSim {
enum class SimResourceState { Checking, Available, InFlight, Quarantined };
enum class SimEffectRequirement { NoBusinessWrite, VerifyWriteEffect };
struct SimResourceKey {
    std::string simVerifiedPhysicalDomain_; // 真实共享Modem/eUICC；普通/低优先级对象共域。
    bool operator<(const SimResourceKey &other) const { return simVerifiedPhysicalDomain_ < other.simVerifiedPhysicalDomain_; }
};
struct SimResourceLease {
    SimRuntimeEpoch simEpoch_;
    std::vector<SimResourceKey> simResources_;
    SimStepRef simHolder_;
    uint64_t simFence_;
    SimEffectRequirement simEffectRequirement_;
};
struct SimInitialRecoveryEvidence {
    SimRuntimeEpoch simEpoch_;
    bool simNoPriorExecutionCanContinue_;
    bool simResourceReusable_;
};
struct SimCompletionEvidence {
    SimStepRef simOriginal_;
    SimEffectKnowledge simEffect_;
    bool simCommandEnded_;
    bool simResourceReusable_; // 包括该命令所需的真实通道关闭证据，不是本地channel=0。
};
struct SimRecoveryEvidence {
    SimStepRef simOriginal_;
    SimEffectKnowledge simEffect_;
    bool simOldCommandEnded_;
    bool simCurrentStateVerified_;
    bool simResourceReusable_; // 包含真实通道结束；事实相符不等于设备已可复用。
};
struct SimResourceRecord {
    SimResourceState simState_;
    uint64_t simFence_;
    std::shared_ptr<const SimResourceLease> simLease_;
    SimEffectKnowledge simEffect_;
    bool simSent_;
};
// R SimCardRuntime 使用，R 统一维护真实资源租约，A 的仲裁规则不替代设备屏障。
// H 拥有实例，各设备适配共享。每次操作在短域原子执行。
class SimResourceBarrier final {
public:
    explicit SimResourceBarrier(SimRuntimeEpoch epoch) : simRuntimeEpoch_(epoch) {}
    bool RegisterForInitialCheck(const SimResourceKey &key);
    bool AcceptInitialRecoveryEvidence(const SimResourceKey &key, const SimInitialRecoveryEvidence &evidence);
    std::optional<SimResourceLease> Acquire(const std::vector<SimResourceKey> &keys, SimStepRef requester,
        SimEffectRequirement requirement = SimEffectRequirement::VerifyWriteEffect);
    bool MarkSent(const SimResourceLease &lease);
    bool CancelConfirmedNotSent(const SimResourceLease &lease);
    bool Complete(const SimResourceLease &lease, const SimCompletionEvidence &evidence);
    bool Quarantine(const SimResourceLease &lease, SimEffectKnowledge effect);
    bool AcceptRecoveryEvidence(const SimResourceLease &lease, const SimRecoveryEvidence &evidence);
    std::optional<SimResourceState> ReadState(const SimResourceKey &key) const;
private:
    bool MatchesAll(const SimResourceLease &lease, SimResourceState state) const;
    void Release(const SimResourceLease &lease, SimEffectKnowledge effect);
    mutable std::mutex simStateMutex_;
    const SimRuntimeEpoch simRuntimeEpoch_;
    uint64_t simNextResourceFence_ {1}; // 本R实例内唯一；模块重建还须匹配epoch。
    std::map<SimResourceKey, SimResourceRecord> simResourceBarrier_; // 新实例先Checking；超时不自动Available。
    // 不调用平台；适配器在实际交接处维护原步骤与 transport 关联。
    // 证据由命令适配提供；这些bool本身不证明硬件能力，未闭合命令不得启用屏障。
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_RUNTIME_RESOURCE_RESOURCE_BARRIER_H
