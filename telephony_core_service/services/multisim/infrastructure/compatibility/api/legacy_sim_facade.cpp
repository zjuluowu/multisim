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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §5.4、§9.3、§16.1～16.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#include "infrastructure/compatibility/api/legacy_sim_facade.h"
#include "card/esim/legacy_profile_result.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Binds borrowed compatibility, Account, Assignment, and Card ports.
 * @note The facade creates no ownership edge and no second lifecycle domain.
 */
SimLegacyFacade::SimLegacyFacade(const SimSlotCatalog &catalog, SimLegacyIngressPort &ingress,
    SimCallbackHostPort &callbacks, SimSetShowNumberUseCase &numbers, SimShowNumberQuery &query,
    SimActivateUseCase &activation, SimAssignmentService &assignment, SimLocalCardRequests &localCards)
    : simSlotCatalog_(catalog), simIngress_(ingress), simCallbacks_(callbacks), simSetShowNumberUseCase_(numbers), simQuery_(query),
      simActivation_(activation), simAssignmentService_(assignment), simLocalCards_(localCards) {}

/** @brief Runs activation and blocks only on the retained original host waiter. */
int32_t SimLegacyFacade::RunOrdinaryActivationAtExecutionPoint(const SimActivateCommand &command)
{
    auto issued = command;
    const auto waiter = simCallbacks_.RetainSynchronousWaiter(SimLegacySynchronousCall::SimActivation);
    issued.simCompletion_.simRoute_ = SimSynchronousCompletionRoute {waiter};
    StartLegacyOrdinaryActivation(simActivation_, issued);
    return simCallbacks_.AwaitOriginalIntResult(waiter);
}

/** @brief Delegates local-profile switching to the Card Owner at execution time. */
SimEuiccPrimitiveResult SimLegacyFacade::SwitchLocalProfileAtExecutionPoint(const SimSwitchProfileRequest &request)
{
    return simLocalCards_.SwitchLocalProfile(request);
}

/** @brief Maps a local-profile primitive into the legacy API's integer and enum-result outputs. */
int32_t SimLegacyFacade::SwitchLocalProfileAndAssignAtExecutionPoint(const SimSwitchProfileRequest &request,
    int32_t &enumResult)
{
    const auto result = SwitchLocalProfileAtExecutionPoint(request);
    return AssignLocalProfileLegacyResult(result, enumResult);
}
/* 伪代码，命令/查询有意仅声明：
 * SetShowNumber(slot, number, caller, callback)：
 *   simIngress_.CheckSetShowNumberEntry，保留 SystemApp -> SET_TELEPHONY_STATE
 *   -> simManager/callback空值 -> 调用者槽能力 的原检查优先级；
 *   simCallbacks_.RetainCallback，构造带 slot/number/SimCompletionPlan 的命令；
 *   simIngress_.QueueSetShowNumberTask(command)，按原受理出口返回，不等待业务完成。
 *   Core 原队列将任务回调 RunQueuedSetShowNumber -> simSetShowNumberUseCase_.StartAtExecutionPoint。
 *   工作线程可能立即执行；不能保证IPC受理reply必早于业务callback。
 * GetShowNumberAtExecutionPoint -> simQuery_.QueryWithConditionalBackwrite；
 * RunOrdinaryActivation/PrimarySwitch：在宿主保留对应SynchronousWaitRef，构造SynchronousCompletionRoute；
 * 调用T/A Start后离开其短提交域，simCallbacks_.AwaitOriginalIntResult按原方法预算取回原int。
 * 完成可先于Await；第三卡等原早返回节点仍交付原结果，不将同步返回升级为设备全部完成。
 * 内部子请求使用InternalCompletionRoute和parent，不持跨Owner资格嵌套同步等。
 * VerifyPin/SwitchLocalProfile -> simLocalCards_ 的对应具名方法，不通过万能Execute。
 *
 * 不在C预写userPreferPrimarySlot：交 A AcceptEntryPrimaryPreference，在原适用入口节点调用。
 * 槽种类/可见性读静态catalog_；第三卡Voice翻译仍由C按旧规则解释A的动态Radio视图，
 * 不把当前Modem分配写入目录，也不由A接管调用者权限投影。
 * 所有方法均为私有骨架，未追加 ISimManager/IEsimManager/IDL/ABI。
 */
} // namespace OHOS::Telephony::MultiSim
