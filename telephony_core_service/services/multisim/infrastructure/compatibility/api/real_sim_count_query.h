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

#ifndef OHOS_TELEPHONY_MULTISIM_INTEGRATION_API_REAL_SIM_COUNT_QUERY_H
#define OHOS_TELEPHONY_MULTISIM_INTEGRATION_API_REAL_SIM_COUNT_QUERY_H

#include <cstdint>

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Read-only seam for the legacy Manager's real-SIM count.
 *
 * The host remains the source of the value and result; this port must not derive capacity or add a cache.
 */
class SimRealCountHostPort {
public:
    virtual ~SimRealCountHostPort() = default;
    /** @return Exact legacy real-SIM count, including its existing failure/sentinel semantics. */
    virtual int32_t ReadLegacyRealSimCount() = 0;
};

/** @brief Applies the original third-slot visibility policy to the host-owned count. */
class SimRealCountQuery final {
public:
    /** @brief Borrows the immutable read source for the query lifetime. */
    explicit SimRealCountQuery(SimRealCountHostPort &host) : simHostPort_(host) {}
    /** @return Unmodified value from the historical Manager read source. */
    int32_t Read();
    /**
     * @brief Applies legacy caller visibility to the raw three-slot count.
     * @param[in] mayAccessThirdSlot Whether the caller has the original third-slot capability.
     * @return Raw count, except a visible count of three becomes two when third-slot access is denied.
     */
    int32_t ReadForCaller(bool mayAccessThirdSlot);

private:
    SimRealCountHostPort &simHostPort_;
};
#ifdef SIM_G2A_REFERENCE_COMPAT
// Frozen Host reference source is immutable; the alias is not part of Target production.
using RealSimCountHostPort = SimRealCountHostPort;
using RealSimCountQuery = SimRealCountQuery;
#endif
} // namespace OHOS::Telephony::MultiSim

#endif // OHOS_TELEPHONY_MULTISIM_INTEGRATION_API_REAL_SIM_COUNT_QUERY_H
