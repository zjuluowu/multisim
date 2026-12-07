// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <memory>
#include <string>
#include <vector>

namespace SimGuard
{
/** @brief Public card state observed by the shared test interface. */
enum class State
{
    Unknown,
    Absent,
    Locked,
    NotReady,
    Ready
};
/** @brief Card technology reported to shared business scenarios. */
enum class CardKind
{
    Unknown,
    Sim,
    Usim
};
/** @brief Card lock reason exposed by the shared test interface. */
enum class Lock
{
    None,
    Pin,
    Puk
};
/** @brief Controlled unlock decision returned by the fake device. */
enum class Unlock
{
    Ok,
    Incorrect,
    Failure
};
/** @brief Error, decision, and remaining-attempt Oracle for an unlock request. */
struct UnlockResult
{
    int simError_;
    Unlock simResult_;
    int simRemaining_;
};
} // namespace SimGuard
