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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §5.2、§7.1、§14.2～14.3、§22.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_ASSEMBLY_SIM_MODULE_FACTORY_H
#define OHOS_TELEPHONY_MULTISIM_ASSEMBLY_SIM_MODULE_FACTORY_H

#include <memory>
#include <variant>
#include "infrastructure/assembly/slot_catalog.h"
#include "infrastructure/assembly/host_ports.h"
#include "infrastructure/assembly/manager_publication.h"
namespace OHOS::Telephony::MultiSim {
class SimModule;
struct SimExistingBindings;
struct SimCoreModulePorts;
struct SimConfirmedSlotAccount;

using SimCoreModuleHandle = std::shared_ptr<SimModule>;

struct SimModuleDeleter { void operator()(SimModule *module) const; };
using SimModuleHandle = std::unique_ptr<SimModule, SimModuleDeleter>;
struct SimModuleInitFailure {
    enum class Stage {
        ValidateCatalog, BindExistingRuntime, BindHostPorts, RegisterCallbacks,
        CreateLegacyObjects, InitializeEuicc, PublishEuicc, InitializeSim, PublishSim,
        AllocateCore, InitializeResources, SeedAccount
    };
    Stage simStage_;
    int32_t simLegacyResult_;
};
using SimCoreModuleCreationResult = std::variant<SimCoreModuleHandle, SimModuleInitFailure>;
// Returns the first usable handle only after all required bindings and evidence are in place.
SimCoreModuleCreationResult CreateCoreSimModule(SimCoreModulePorts ports,
    std::shared_ptr<const SimSlotCatalog> catalog, const std::vector<SimConfirmedSlotAccount> &accounts);

using SimModuleCreationResult = std::variant<SimModuleHandle, SimModuleInitFailure>;
// 同SO迁移附着契约，无工厂/销毁定义、无生产调用者，不创建第二套活动对象。
// H未来构建并校验SlotCatalog、提供新epoch、沿原初始化发布时点创建模块；
// 返回失败须报告具体初始化阶段，不能用空句柄伪装成功。
SimModuleCreationResult AttachSimModuleToExisting(SimHostPorts host, std::shared_ptr<const SimSlotCatalog> catalog,
    SimRuntimeEpoch epoch, const SimExistingBindings &existing);
// G2b最终创建边界与上述G3迁移附着分开：Core不传store/monitor/radio内部对象。
// 机械拆分不强制先引入SlotCatalog；startup沿每产品旧容量/Feature与首次取值时点。
struct SimLegacyStartup { int32_t simOriginalSlotCount_; bool simEuiccFeatureEnabled_; };
class SimOwnedServices final {
public:
    const std::shared_ptr<ISimManager> &Sim() const { return sim_; }
    const std::shared_ptr<IEsimManager> &Euicc() const { return simEuicc_; }
    const SimManagerPublicationSequence &Publication() const { return simPublication_; }
private:
    friend struct OwnedSimServicesFactoryAccess;
    friend struct SimOwnedServicesDeleter;
    explicit SimOwnedServices(bool hasEuicc) : simPublication_(hasEuicc) {}
    ~SimOwnedServices() = default;
    std::shared_ptr<ISimManager> sim_; // 生产者以具体类型建立控制块，不delete interface*。
    std::shared_ptr<IEsimManager> simEuicc_;
    // 最终创建侧逐阶段记录原OnInit返回和宿主所发布控制块；不升级旧false返回。
    SimManagerPublicationSequence simPublication_;
};
struct SimOwnedServicesDeleter { void operator()(SimOwnedServices *services) const; };
using SimOwnedServicesHandle = std::unique_ptr<SimOwnedServices, SimOwnedServicesDeleter>;
using SimOwnedServicesCreationResult = std::variant<SimOwnedServicesHandle, SimModuleInitFailure>;
SimOwnedServicesCreationResult CreateOwnedSimServices(SimHostPorts host, const SimLegacyStartup &startup,
    SimServicePublicationPort &publication);
// SIM工厂按原顺序创建/Init Euicc -> 交Core发布 -> 创建/Init Sim -> 交Core发布；搜网/CMI仍留Core。
// Stage用于可诊断归因，不把原Core未传播的OnInit false升级为新失败出口；对应行为修正另验。
// 业务导出为本私有创建入口/匹配销毁；工具链必需导出另列，不承诺绝对仅两个ELF符号。
// 常驻SO沿旧生命周期；G2c需Core端口、所有共享句柄及回调代码均排空后才允许卸载。
// 新增排空协议不属于机械拆SO已具备能力：失败不卸载，Core最后才释放共享RIL。
// 不裸delete ISimManager/IEsimManager，不给现有公共虚表追加析构。
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_ASSEMBLY_SIM_MODULE_FACTORY_H
