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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §6.1、§10.2、§11.2。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#ifndef OHOS_TELEPHONY_MULTISIM_RUNTIME_RECORDS_LOAD_SESSION_H
#define OHOS_TELEPHONY_MULTISIM_RUNTIME_RECORDS_LOAD_SESSION_H

#include <map>
#include <optional>
#include <string>
#include "infrastructure/sim_identity.h"

namespace OHOS::Telephony::MultiSim {
struct SimLoadToken {
    SimSessionRef simSession_;
    std::string simScope_;
    uint64_t simRecordsGeneration_;
    uint64_t simMember_;
};
enum class SimLoadMemberState { Pending, Completed, Failed, Invalidated };
enum class SimLoadAccess { Read, Write };
struct SimLoadMember {
    uint64_t simRequest_;
    std::optional<uint64_t> simParent_;
    bool simRequired_;
    SimLoadAccess simAccess_;
    SimLoadMemberState simState_;
};
// R 内部加载协议：保留卡型算法、父子请求/必需可选成员与PBR/ANR/IAP依赖闭包。
// 不是 T 聚合，不走统一业务编排。Refresh只推进受影响scope的代次。
class SimLoadSession final {
public:
    SimLoadSession(SimSessionRef session, std::string scope, uint64_t generation);
    bool AddMember(const SimLoadMember &member);
    bool TryConsumeRead(const SimLoadToken &token, bool decodedSuccessfully);
    void InvalidateAffectedReadMembers();
    // 写入失效不代表设备取消；在途写继续保留原上下文交 R/用例Owner 核对。
    // 原 SIM/USIM/RUIM/ISIM LOADED 条件与事件节点由原 File 类继续裁决，不在此统一计数归零。
private:
    SimSessionRef simSession_;
    std::string simScope_;
    uint64_t simSessionGeneration_;
    std::map<uint64_t, SimLoadMember> simMembers_;
};
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_RUNTIME_RECORDS_LOAD_SESSION_H
