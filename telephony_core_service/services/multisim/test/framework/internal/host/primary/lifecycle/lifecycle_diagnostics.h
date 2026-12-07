#pragma once
#include "sim_manager.h"
#include "ffrt_runtime.h"
#include <iostream>
#include <map>
#include <mutex>
namespace Sim028Host {
/** @brief Weak lifetime evidence for one production object and address. */
struct TelLifetimeSample { uintptr_t simAddress_; std::string simType_; std::weak_ptr<void> simObject_; };
/**
 * @brief Process-local weak registry used to observe Legacy object release.
 *
 * The registry never retains production objects, and its evidence cannot prove
 * that device work or an executor owned elsewhere has drained.
 */
class TelLifetimeEvidence {
    struct Registry { std::mutex simMutex_; std::map<uintptr_t, TelLifetimeSample> simRecords_; };
    static Registry &Data() { static Registry registry; return registry; }
public:
    static void Remember(const char *type, const std::shared_ptr<void> &object)
    {
        auto &r = Data(); std::lock_guard<std::mutex> lock(r.simMutex_);
        const auto address = reinterpret_cast<uintptr_t>(object.get());
        r.simRecords_[address] = {address, type, object};
    }
    static std::vector<TelLifetimeSample> Live()
    {
        auto &r = Data(); std::lock_guard<std::mutex> lock(r.simMutex_);
        std::vector<TelLifetimeSample> result;
        for (const auto &entry : r.simRecords_)
            if (!entry.second.simObject_.expired()) result.push_back(entry.second);
        return result;
    }
};

// Debugger rendezvous only. No production mutation, extra shared ownership, or cleanup.
void LifecycleCheckpoint(const char *stage, OHOS::Telephony::SimManager *manager,
    OHOS::Telephony::ITelRilManager *ril);
inline void DumpQueues(const char *stage)
{
    for (const auto &q : SimHost::GetQueueEvidence())
        std::cout << "LIFE_QUEUE stage=" << stage << " address=" << q.address << " name=" << q.name
            << " pending=" << q.pending << " running=" << q.running
            << " cancelled=" << q.cancelled << " next_ms=" << q.nextDelayMs << '\n';
}
}
