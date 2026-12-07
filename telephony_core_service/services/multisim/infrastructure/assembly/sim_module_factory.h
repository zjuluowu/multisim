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

/** @brief Delete function paired with the module's private destructor and factory-friend ownership. */
struct SimModuleDeleter { void operator()(SimModule *module) const; };
using SimModuleHandle = std::unique_ptr<SimModule, SimModuleDeleter>;
/**
 * @brief Reports the initialization milestone that failed and the corresponding legacy result observation.
 */
struct SimModuleInitFailure {
    /** @brief Ordered factory/attachment stages used for diagnostic attribution. */
    enum class Stage {
        ValidateCatalog, BindExistingRuntime, BindHostPorts, RegisterCallbacks,
        CreateLegacyObjects, InitializeEuicc, PublishEuicc, InitializeSim, PublishSim,
        AllocateCore, InitializeResources, SeedAccount
    };
    Stage simStage_;
    int32_t simLegacyResult_;
};
/** @brief Shared-owner creation result: a complete module graph or a precise initialization failure. */
using SimCoreModuleCreationResult = std::variant<SimCoreModuleHandle, SimModuleInitFailure>;
/**
 * @brief Constructs and validates one complete Target module object graph.
 * @param[in] ports Required/optional host and platform ports; required pointers must all be present.
 * @param[in] catalog Immutable host-authored sparse slot view.
 * @param[in] accounts Startup-confirmed sessions/accounts to seed after resource recovery.
 * @return First usable shared handle only after all required bindings, resource evidence, and seeds succeed; otherwise
 *         the exact failed initialization stage.
 * @note The module uses shared ownership because asynchronous call frames and pending effects may retain it.
 */
SimCoreModuleCreationResult CreateCoreSimModule(SimCoreModulePorts ports,
    std::shared_ptr<const SimSlotCatalog> catalog, const std::vector<SimConfirmedSlotAccount> &accounts);

using SimModuleCreationResult = std::variant<SimModuleHandle, SimModuleInitFailure>;
/**
 * @brief Planned same-SO attachment boundary for migrating an existing legacy host.
 * @note It is intentionally declaration-only in this architecture slice and must never create a second active graph.
 */
SimModuleCreationResult AttachSimModuleToExisting(SimHostPorts host, std::shared_ptr<const SimSlotCatalog> catalog,
    SimRuntimeEpoch epoch, const SimExistingBindings &existing);
/** @brief Legacy startup inputs preserved when the owned-services factory is attached. */
struct SimLegacyStartup { int32_t simOriginalSlotCount_; bool simEuiccFeatureEnabled_; };
/**
 * @brief Owns the SIM and eSIM manager objects created for one legacy startup sequence.
 *
 * The managers retain their concrete implementation control blocks. Interface pointers are never independently
 * deleted, and the publication record preserves the exact host-published ownership identity.
 */
class SimOwnedServices final {
public:
    /** @return Owned initialized SIM manager object. */
    const std::shared_ptr<ISimManager> &Sim() const { return sim_; }
    /** @return Owned initialized eSIM manager object, or no object for a product without eSIM. */
    const std::shared_ptr<IEsimManager> &Euicc() const { return simEuicc_; }
    /** @return Legacy eSIM-before-SIM initialization/publication sequence record. */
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
/** @brief Delete function paired with the private destructor of the owned-service aggregate. */
struct SimOwnedServicesDeleter { void operator()(SimOwnedServices *services) const; };
using SimOwnedServicesHandle = std::unique_ptr<SimOwnedServices, SimOwnedServicesDeleter>;
using SimOwnedServicesCreationResult = std::variant<SimOwnedServicesHandle, SimModuleInitFailure>;
/**
 * @brief Planned factory for the original eSIM initialization/publication followed by SIM initialization/publication.
 * @note A legacy false `OnInit` observation is recorded but is not promoted to a new hard factory failure.
 */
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
