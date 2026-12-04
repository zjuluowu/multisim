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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §5.4、§6.1、§16.1～16.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_LEGACY_SIM_FACADE_H
#define OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_LEGACY_SIM_FACADE_H

#include "infrastructure/compatibility/api/legacy_boundary_ports.h"
#include "card/esim/local_card_requests.h"
#include "infrastructure/assembly/slot_catalog.h"
#include "account/legacy_entry.h"
#include "role_assignment/legacy_entry.h"
#include "role_assignment/primary/primary_topology_port.h"
#include "infrastructure/compatibility/events/legacy_completion.h"

namespace OHOS::Telephony::MultiSim {
// 目标 C 私有桥，未来原 CoreServiceSim/SimManager/CMI 委托至此；不替换它们的公开签名。
class SimLegacyFacade final {
public:
    SimLegacyFacade(const SimSlotCatalog &catalog, SimLegacyIngressPort &ingress, SimCallbackHostPort &callbacks,
        SimSetShowNumberUseCase &numbers, SimShowNumberQuery &query, SimActivateUseCase &activation,
        SimAssignmentService &assignment, SimLocalCardRequests &localCards);
    int32_t SetShowNumber(int32_t slotId, const std::u16string &number,
        SimLegacyCallerRef caller, SimLegacyCallbackRef callback);
    void RunQueuedSetShowNumber(const SimSetShowNumberCommand &command);
    SimShowNumberRead GetShowNumberAtExecutionPoint(int32_t slotId);
    int32_t RunOrdinaryActivationAtExecutionPoint(const SimActivateCommand &command);
    // The H lease covers validation, dispatch and taking the original synchronous result.
    struct PrimaryStart {
        SimRequestId simRequest_;
        std::optional<uint64_t> simWaitMilliseconds_;
    };
    static int32_t SetPrimarySlotId(SimSlotId slot, SimLegacyCallerRef caller, const SimSlotCatalog &catalog,
        SimLegacyPrimaryHostPort &host, const SimPrimaryTopologyPort &topology, SimLegacyCompletion &completion,
        const std::function<bool(SimSlotId)> &hasVerifiedCard,
        const std::function<PrimaryStart(const SimSwitchPrimaryCommand &)> &issue,
        const std::function<bool(SimRequestId, uint64_t)> &timeout = {});
    static int32_t SetDefaultCellularDataSlotId(SimSlotId slot, SimLegacyCallerRef caller, const SimSlotCatalog &catalog,
        SimLegacyPrimaryHostPort &host, const SimPrimaryTopologyPort &topology, SimLegacyCompletion &completion,
        SimAssignmentService &assignment, const std::function<bool(SimSlotId)> &hasVerifiedCard);
    static int32_t SetDefaultCallMessageRole(SimDefaultRole role, SimSlotId slot, SimLegacyCallerRef caller,
        const SimSlotCatalog &catalog, SimLegacyPrimaryHostPort &host, const SimPrimaryTopologyPort &topology,
        SimLegacyCompletion &completion, SimAssignmentService &assignment,
        const std::function<bool(SimSlotId)> &hasVerifiedCard);
    static int32_t CheckNumberEntry(SimSlotId slot, SimLegacyCallerRef caller, SimLegacyCallbackRef callback,
        bool writing, bool available, SimLegacyPrimaryHostPort &host);
    static SimNumberLegacyErrors NumberErrors(const SimLegacyPrimaryHostPort &host);
    static int32_t SaveImsSwitch(SimSlotId slot, const SimSlotCatalog &catalog, SimLegacyPrimaryHostPort &host,
        SimLegacyCompletion &completion, const std::function<int32_t(const SimCompletionPlan &)> &issue);
    static int32_t QueryImsSwitch(SimSlotId slot, const SimSlotCatalog &catalog, SimLegacyPrimaryHostPort &host,
        const std::function<int32_t()> &read);
    static int32_t SetShowName(SimSlotId slot, SimLegacyCallerRef caller, const SimSlotCatalog &catalog,
        SimLegacyPrimaryHostPort &host, SimLegacyCompletion &completion, const std::function<bool(SimSlotId)> &hasCard,
        const std::function<SimAccountMetadataResult(const SimCompletionPlan &)> &issue);
    static int32_t SetSimLabelIndexByIccId(SimLegacyPrimaryHostPort &host, SimLegacyCompletion &completion,
        const std::function<SimAccountMetadataResult(const SimCompletionPlan &)> &issue);
    static int32_t GetShowName(SimSlotId slot, SimLegacyCallerRef caller, const SimSlotCatalog &catalog,
        SimLegacyPrimaryHostPort &host, std::u16string &name, const std::function<bool(SimSlotId)> &hasCard,
        const std::function<std::optional<SimAccountView>()> &read);
    SimAssignmentView ReadAssignmentForLegacyProjection() const;
    void VerifyPinAtExecutionPoint(const SimVerifyPinRequest &request);
    SimEuiccPrimitiveResult SwitchLocalProfileAtExecutionPoint(const SimSwitchProfileRequest &request);
    int32_t SwitchLocalProfileAndAssignAtExecutionPoint(const SimSwitchProfileRequest &request, int32_t &enumResult);
private:
    const SimSlotCatalog &simSlotCatalog_;
    SimLegacyIngressPort &simIngress_;
    SimCallbackHostPort &simCallbacks_;
    SimSetShowNumberUseCase &simSetShowNumberUseCase_;
    SimShowNumberQuery &simQuery_;
    SimActivateUseCase &simActivation_;
    SimAssignmentService &simAssignmentService_;
    SimLocalCardRequests &simLocalCards_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_COMPATIBILITY_LEGACY_SIM_FACADE_H
