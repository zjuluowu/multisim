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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.2、§8.2、§9.3、§16.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACCOUNT_ROLE_PLANNING_PORT_H
#define OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACCOUNT_ROLE_PLANNING_PORT_H

#include <optional>
#include "role_assignment/assignment_requests.h"

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Narrow Account-to-Role-Assignment contract for discovery and reload.
 *
 * Assembly supplies the implementation after assignment is created. Role
 * reservations and receipts remain owned by Role Assignment; Account never
 * writes role fields directly.
 *
 * @note Returning from a store call alone does not finish an outstanding role
 *       reservation or prove that Account projections were accepted.
 */
class SimAccountRolePlanningPort {
public:
    /** @brief Destroys the borrowed polymorphic port. */
    virtual ~SimAccountRolePlanningPort() = default;
    /**
     * @brief Returns the role projection revision for the selected reload view.
     * @param[in] historicalView True for Historical, false for Current.
     * @return Projection revision captured for reload acceptance.
     */
    virtual uint64_t ReadRoleProjectionRevision(bool historicalView) const = 0;
    /**
     * @brief Delivers role rows from the same completed account-store load.
     * @param[in] delivery Epoch, attempt, expected revision, image, and rows.
     */
    virtual void AcceptReloadedRoleProjectionSet(const SimRoleReloadDelivery &delivery) = 0;
    /** @brief Prepares role fields for @p input. @param[in] input Discovery role inputs. @return Fragment or nullopt. */
    virtual std::optional<SimAccountRoleFragment> PrepareAccountRoleFragment(const SimAccountRolePlanningInput &input) = 0;
    /**
     * @brief Accepts a planned role fragment for the provider identity.
     * @param[in] planned Exact original reservation.
     * @param[in] assigned Provider-assigned subscription.
     * @return True when the original plan still owns the role write.
     */
    virtual bool AcceptDiscoveredRoleProjection(const SimAccountRoleFragment &planned, SimSubscriptionId assigned) = 0;
    /** @brief Checks ownership of original @p planned reservation. @param[in] planned Original reservation. @return True while owned. */
    virtual bool StillOwnsInitialRoleReservation(const SimAccountRoleFragment &planned) const = 0;
    /** @brief Settles an initial-role reservation from its original execution evidence. */
    virtual bool FinalizeInitialRoleReservation(const SimAccountRoleFragment &planned,
        const SimInitialRoleFinalizationEvidence &evidence) = 0;
    /** @brief Optionally acknowledges final @p planned/@p evidence; the default is a no-op. */
    virtual void ConfirmInitialRoleReceipt(const SimAccountRoleFragment &, const SimInitialRoleFinalizationEvidence &) {}
    // 调用结束不等于可释放：已写但观察失效时保留资格直至投影接纳或核对完成。
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_TOPOLOGY_API_ACCOUNT_ROLE_PLANNING_PORT_H
