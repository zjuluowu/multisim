// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "internal/common/observations.h"
#include <mutex>
namespace SimGuard {
State NormalizeState(int state);
CardKind NormalizeKind(int kind);
struct PlatformSpy {
    std::mutex simMutex_;
    std::vector<StateNotification> simNotifications_;
    unsigned simCommonEvents_ = 0;
    bool simFailNextRegistryUpdate_ = false;
};
void BindPlatformSpy(PlatformSpy *spy);
class ScopedPlatformSpy {
public:
    explicit ScopedPlatformSpy(PlatformSpy &spy) { BindPlatformSpy(&spy); }
    ~ScopedPlatformSpy() { BindPlatformSpy(nullptr); }
    ScopedPlatformSpy(const ScopedPlatformSpy &) = delete;
    ScopedPlatformSpy &operator=(const ScopedPlatformSpy &) = delete;
};
}
