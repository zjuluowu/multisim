// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "internal/common/observations.h"
#include <mutex>
namespace SimGuard {
State NormalizeState(int state);
CardKind NormalizeKind(int kind);
/** @brief Thread-safe recorder for fixture-visible platform notifications. */
struct PlatformSpy {
    std::mutex simMutex_;
    std::vector<StateNotification> simNotifications_;
    unsigned simCommonEvents_ = 0;
    bool simFailNextRegistryUpdate_ = false;
};
void BindPlatformSpy(PlatformSpy *spy);
/**
 * @brief Installs a state-platform spy for exactly one fixture scope.
 *
 * Destruction restores the null binding; this is process-local test state and
 * must not overlap another spy scope.
 */
class ScopedPlatformSpy {
public:
    explicit ScopedPlatformSpy(PlatformSpy &spy) { BindPlatformSpy(&spy); }
    ~ScopedPlatformSpy() { BindPlatformSpy(nullptr); }
    ScopedPlatformSpy(const ScopedPlatformSpy &) = delete;
    ScopedPlatformSpy &operator=(const ScopedPlatformSpy &) = delete;
};
}
