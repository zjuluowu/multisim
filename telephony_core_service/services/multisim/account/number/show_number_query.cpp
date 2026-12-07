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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §8.2、§9.3、§16.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#include "account/number/show_number_query.h"

namespace OHOS::Telephony::MultiSim {
/** @brief Stores the three borrowed query sources for synchronous use. */
SimShowNumberQuery::SimShowNumberQuery(SimTopologyService &topology, SimShowNumberRuntimePort &runtime,
    SimNumberQueryHostPort &host) : simTopologyService_(topology), simRuntimePort_(runtime), simHostPort_(host) {}
/**
 * @brief Reads Card, Account, then IMS while preserving legacy failure precedence.
 *
 * A successful fallback differing from the Account value is submitted through
 * the callback after the target facts are captured; the callback itself is never
 * retained and the function does not wait for persistence.
 */
SimShowNumberRead SimShowNumberQuery::QueryWithConditionalBackwrite(SimSlotTarget origin,
    const SimNumberLegacyErrors &errors, const std::function<void(SimNumberBackwrite)> &submitBackwrite)
{
    const auto session = simTopologyService_.ReadNumberSession(origin.simSlot_);
    if (!session) { return {{}, SimNumberSource::Empty, errors.simNoCard_}; }
    const auto target = simTopologyService_.PrepareNumberTarget(origin, *session);
    if (!target) { return {{}, SimNumberSource::Empty, errors.simInvalidArgument_}; }
    const auto card = simRuntimePort_.ReadMsisdnCache(*session);
    if (!card) { return {{}, SimNumberSource::Empty, errors.simUnavailable_}; }
    const auto account = simTopologyService_.ReadAccount(target->simBinding_.simSubscription_);
    if (!account || account->simIdentityRevision_ != target->simIdentityRevision_) {
        return {{}, SimNumberSource::Empty, errors.simInvalidArgument_};
    }
    const auto result = [&]() -> SimShowNumberRead {
        if (!card->simNumber_.empty()) { return {card->simNumber_, SimNumberSource::CardMsisdnCache, 0}; }
        if (!account->simDisplayNumber_.empty()) { return {account->simDisplayNumber_, SimNumberSource::AccountDisplay, 0}; }
        const auto impu = simHostPort_.ReadImpuNumber(origin.simSlot_);
        if (!impu.simCallFinished_) { return {{}, SimNumberSource::Empty, errors.simUnavailable_}; }
        return {impu.simNumber_, impu.simNumber_.empty() ? SimNumberSource::Empty : SimNumberSource::ImsImpu, impu.simLegacyResult_};
    }();
    if (result.simLegacyResult_ == 0 && !result.simNumber_.empty() && result.simNumber_ != account->simDisplayNumber_) {
        submitBackwrite({target->simBinding_, target->simSession_, target->simIdentityRevision_, target->simNumberRevisions_,
            result.simNumber_, result.simSource_});
    }
    return result;
}

/** @brief Revalidates and stores a previously selected independent backwrite target. */
void SimShowNumberQuery::RunIndependentBackwrite(const SimNumberBackwrite &backwrite)
{
    simTopologyService_.AcceptIndependentNumberBackwrite({backwrite.simBinding_, backwrite.simSourceSession_,
        backwrite.simExpectedIdentityRevision_, backwrite.simExpectedNumberRevisions_}, backwrite.simNumber_);
}
} // namespace OHOS::Telephony::MultiSim
