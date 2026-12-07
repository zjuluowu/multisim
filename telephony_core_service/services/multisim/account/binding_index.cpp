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
// Design: docs/SIM_Target_Architecture_Design_v1.2.md §4.3、§10.1。
// 未定义的方法有意仅保留声明；不提供伪成功或可执行设备路径。

#include "account/binding_index.h"
#include <limits>

namespace OHOS::Telephony::MultiSim {
/** @brief Builds one runtime entry for every sparse logical slot in the catalog. */
SimBindingIndex::SimBindingIndex(const SimSlotCatalog &catalog) : simSlotCatalog_(catalog)
{
    for (const auto &descriptor : simSlotCatalog_.Slots()) {
        simSlots_.emplace(descriptor.simSlot_, SimSlotRuntimeEntry {descriptor.simSlot_, false, 0, std::nullopt});
    }
}

/** @brief Reads the accepted binding without creating an entry for an unknown slot. */
std::optional<SimBindingRef> SimBindingIndex::Find(SimSlotId slot) const
{
    auto entry = simSlots_.find(slot);
    return entry == simSlots_.end() ? std::nullopt : entry->second.simAcceptedBinding_;
}

/** @brief Reads the slot generation independently of whether a binding exists. */
std::optional<uint64_t> SimBindingIndex::ReadPositionRevision(SimSlotId slot) const
{
    auto entry = simSlots_.find(slot);
    return entry == simSlots_.end() ? std::nullopt : std::optional<uint64_t>(entry->second.simBindingRevision_);
}

/** @brief Reads the Card source only for a slot with an accepted binding. */
std::optional<SimSessionRef> SimBindingIndex::Source(SimSlotId slot) const
{
    const auto entry = simSlots_.find(slot);
    return entry != simSlots_.end() && entry->second.simAcceptedBinding_ ? entry->second.simSource_ : std::nullopt;
}

/** @brief Rechecks both identity dimensions of a captured binding. */
bool SimBindingIndex::StillMatches(const SimBindingRef &expected) const
{
    auto current = Find(expected.simSlot_);
    return current && current->simSubscription_ == expected.simSubscription_ &&
        current->simBindingRevision_ == expected.simBindingRevision_;
}

/** @brief Updates assembly state without allowing object teardown to erase a binding. */
bool SimBindingIndex::AcceptAssemblyState(SimSlotId slot, bool assembled)
{
    auto entry = simSlots_.find(slot);
    if (entry == simSlots_.end() || (!assembled && entry->second.simAcceptedBinding_)) {
        return false; // 先经T正式解绑；不能靠销毁对象抹掉业务绑定。
    }
    entry->second.simInstanceAssembled_ = assembled;
    return true;
}

/** @brief Checks revision, assembly, and cross-slot subscription uniqueness before advancing. */
std::optional<SimBindingRef> SimBindingIndex::PrepareBinding(SimSlotId slot, SimSubscriptionId subscription,
    uint64_t expectedRevision) const
{
    auto entry = simSlots_.find(slot);
    if (entry == simSlots_.end() || !entry->second.simInstanceAssembled_ || entry->second.simBindingRevision_ != expectedRevision) {
        return std::nullopt;
    }
    if (entry->second.simAcceptedBinding_) {
        return entry->second.simAcceptedBinding_->simSubscription_ == subscription ?
            entry->second.simAcceptedBinding_ : std::nullopt;
    }
    for (const auto &[otherSlot, other] : simSlots_) {
        if (!(otherSlot == slot) && other.simAcceptedBinding_ &&
            other.simAcceptedBinding_->simSubscription_ == subscription) {
            return std::nullopt;
        }
    }
    if (expectedRevision == std::numeric_limits<uint64_t>::max()) { return std::nullopt; }
    return SimBindingRef {subscription, slot, expectedRevision + 1};
}

/** @brief Commits the prepared identity and optional source as one short-domain change. */
void SimBindingIndex::PublishBinding(const SimBindingRef &binding, std::optional<SimSessionRef> source) noexcept
{
    auto &entry = simSlots_.find(binding.simSlot_)->second;
    entry.simBindingRevision_ = binding.simBindingRevision_;
    entry.simAcceptedBinding_ = binding;
    if (source) { entry.simSource_ = std::move(source); }
}

/** @brief Rejects observations from an application that differs from the bound source. */
bool SimBindingIndex::CanObserve(const SimCardApplicationTarget &application) const
{
    const auto entry = simSlots_.find(application.simSlot_);
    return entry != simSlots_.end() && (!entry->second.simSource_ ||
        entry->second.simSource_->simApplication_.simApplicationKey_ == application.simApplicationKey_);
}

/** @brief Removes only the binding originating from the exact invalidated session. */
void SimBindingIndex::InvalidateSource(const SimSessionRef &session)
{
    const auto entry = simSlots_.find(session.simApplication_.simSlot_);
    if (entry == simSlots_.end() || !entry->second.simSource_ || !entry->second.simAcceptedBinding_) { return; }
    const auto &source = *entry->second.simSource_;
    if (source.simEpoch_ == session.simEpoch_ && source.simSessionGeneration_ == session.simSessionGeneration_ &&
        source.simApplication_.simApplicationKey_ == session.simApplication_.simApplicationKey_) {
        (void)RemoveBinding(*entry->second.simAcceptedBinding_);
    }
}

/** @brief Prepares and publishes a binding in one convenience operation. */
bool SimBindingIndex::AcceptBinding(SimSlotId slot, SimSubscriptionId subscription, uint64_t expectedRevision)
{
    const auto binding = PrepareBinding(slot, subscription, expectedRevision);
    if (!binding) { return false; }
    PublishBinding(*binding, std::nullopt);
    return true;
}

/** @brief Advances the empty-slot generation before clearing the binding and source. */
bool SimBindingIndex::RemoveBinding(const SimBindingRef &expected)
{
    if (!StillMatches(expected)) {
        return false;
    }
    auto &entry = simSlots_.find(expected.simSlot_)->second;
    if (entry.simBindingRevision_ == std::numeric_limits<uint64_t>::max()) {
        return false;
    }
    ++entry.simBindingRevision_;
    entry.simSource_.reset();
    entry.simAcceptedBinding_.reset(); // 空位置继续持有递增后的版本。
    return true;
}

/** @brief Copies all entries in sparse slot-key order. */
std::vector<SimSlotRuntimeEntry> SimBindingIndex::ReadRuntimeSlots() const
{
    std::vector<SimSlotRuntimeEntry> result;
    for (const auto &[slot, entry] : simSlots_) {
        (void)slot;
        result.push_back(entry);
    }
    return result;
}
} // namespace OHOS::Telephony::MultiSim
