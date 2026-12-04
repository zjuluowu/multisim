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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §10.2、§11.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#include "card/records/load_session.h"
#include <utility>

namespace OHOS::Telephony::MultiSim {
SimLoadSession::SimLoadSession(SimSessionRef session, std::string scope, uint64_t generation)
    : simSession_(std::move(session)), simScope_(std::move(scope)), simSessionGeneration_(generation) {}

bool SimLoadSession::AddMember(const SimLoadMember &member)
{
    if (member.simState_ != SimLoadMemberState::Pending ||
        (member.simParent_ && simMembers_.find(*member.simParent_) == simMembers_.end())) {
        return false;
    }
    return simMembers_.emplace(member.simRequest_, member).second;
}

bool SimLoadSession::TryConsumeRead(const SimLoadToken &token, bool decodedSuccessfully)
{
    // 纯资格示例；未来调用方须在 R 同一 FFRT 短提交域内消费并接纳对应 Records。
    if (token.simSession_.simEpoch_ != simSession_.simEpoch_ ||
        !(token.simSession_.simApplication_.simSlot_ == simSession_.simApplication_.simSlot_) ||
        token.simSession_.simApplication_.simApplicationKey_ != simSession_.simApplication_.simApplicationKey_ ||
        token.simSession_.simSessionGeneration_ != simSession_.simSessionGeneration_ ||
        token.simScope_ != simScope_ || token.simRecordsGeneration_ != simSessionGeneration_) {
        return false;
    }
    auto member = simMembers_.find(token.simMember_);
    if (member == simMembers_.end() || member->second.simAccess_ != SimLoadAccess::Read ||
        member->second.simState_ != SimLoadMemberState::Pending) {
        return false;
    }
    member->second.simState_ = decodedSuccessfully ? SimLoadMemberState::Completed : SimLoadMemberState::Failed;
    return true;
}

void SimLoadSession::InvalidateAffectedReadMembers()
{
    for (auto &[id, member] : simMembers_) {
        if (member.simAccess_ == SimLoadAccess::Read && member.simState_ == SimLoadMemberState::Pending) {
            member.simState_ = SimLoadMemberState::Invalidated;
        }
    }
}
} // namespace OHOS::Telephony::MultiSim
