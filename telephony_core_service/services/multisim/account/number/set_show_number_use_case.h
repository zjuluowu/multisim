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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§5.3、§9.3 SIM-023.b、§11～12、§16.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。
/** @file Defines the Account-owned show-number Card/runtime and store-acceptance use case. */

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_PROFILE_SET_SHOW_NUMBER_USE_CASE_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_PROFILE_SET_SHOW_NUMBER_USE_CASE_H

#include "infrastructure/request/runtime_operation_store.h"
#include <mutex>
#include "account/topology_service.h"
#include "account/number/show_number_plan.h"
#include "account/number/show_number_runtime_port.h"
#include "account/number/show_number_completion_port.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Owns the legacy show-number Card-write and Account-acceptance flow.
 *
 * The operation store supplies request/effect correlation only. The use case
 * fixes the target at execution, preserves card-protocol ownership in Runtime,
 * and prevents late evidence from replaying the Account write or completion.
 *
 * @note @c simStateMutex_ protects pending requests and operation-store state.
 */
class SimSetShowNumberUseCase final : public SimMsisdnResultSink {
public:
    /** @brief Constructs the use case over borrowed topology, runtime, and completion ports. */
    SimSetShowNumberUseCase(SimTopologyService &topology, SimShowNumberRuntimePort &runtime,
        SimShowNumberCompletionPort &completion, SimRuntimeEpoch epoch);
    /**
     * @brief Starts a show-number write at the original asynchronous execution point.
     * @param[in] command Original slot target, requested number, and completion route.
     * @param[in] errors Legacy error-code mapping for this execution.
     * @note Target resolution occurs here rather than at IPC ingress.
     */
    void StartAtExecutionPoint(const SimSetShowNumberCommand &command, const SimNumberLegacyErrors &errors);
    /** @brief Accepts ordinary Card @p result and conditionally performs Account acceptance. */
    void AcceptMsisdnResult(const SimMsisdnWriteResult &result) override;
    /** @brief Settles retained late @p result without replaying the original success path. */
    void AcceptLateEvidence(const SimMsisdnWriteResult &result) override; // 不复活账户写入/原成功完成。
private:
    /** @brief Original target, requested number, and legacy failure mapping. */
    struct PendingNumber {
        SimNumberExecutionTarget simTarget_;
        std::u16string simNumber_;
        SimNumberLegacyErrors simErrors_;
    };

    /** @brief Borrowed Account owner. */
    SimTopologyService &simTopologyService_;
    /** @brief Borrowed Card runtime port. */
    SimShowNumberRuntimePort &simRuntimePort_;
    /** @brief Borrowed compatibility completion port. */
    SimShowNumberCompletionPort &simCompletionPort_;
    /** @brief Serializes the pending map and operation-store transitions. */
    std::mutex simStateMutex_;
    /** @brief Request/effect lifecycle state; not a business coordinator. */
    SimRuntimeOperationStore simRuntimeOperationStore_;
    /** @brief Original request inputs retained until normal result acceptance. */
    std::map<uint64_t, PendingNumber> simPending_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_PROFILE_SET_SHOW_NUMBER_USE_CASE_H
