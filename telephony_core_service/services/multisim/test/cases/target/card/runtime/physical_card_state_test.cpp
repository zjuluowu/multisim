#include <gtest/gtest.h>
#include "card/state/session_registry.h"
#include "../../../shared/physical_card_state_scenario.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
using namespace SimGuard;

/** @brief Oracle sink that records only production-emitted card state/type changes. */
struct RecordingPhysicalCardUpdates {
    int simStates_ = 0;
    int simTypes_ = 0;
    std::optional<SimPhysicalCardStatus> simLastState_;

    void Accept(const SimPhysicalCardUpdate &update)
    {
        simTypes_ += update.simTypeChanged_;
        if (update.simStateChanged_) {
            simLastState_ = update.simStateChanged_;
            ++simStates_;
        }
    }
};

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T01.PhysicalCardStateProjection
// business: 物理卡状态及会话投影 / Physical Card State Projection
// preconditions: 受控物理状态及 SimSessionRef
// level: component_integration
// entry_type: direct_component
// production_entry: SimSessionRegistry::ObservePhysicalCard
// production_source: card/state/session_registry.cpp
// call_chain: SimSessionRegistry::ObservePhysicalCard
// test_doubles: 无；RecordingPhysicalCardUpdates 记录生产更新值
// assertions: EXPECT_FALSE(registry.ObservePhysicalCard(slot, sequence, SimPhysicalIccStatus::Absent, SimPhysicalCardType::Unknown, origin)) | EXPECT_EQ(status.has_value(), observed) | EXPECT_EQ(status->reason, last->reason)
// breakpoints: card/state/session_registry.cpp#SimSessionRegistry::ObservePhysicalCard
// coverage_boundary: 产品可信观察、查询/通知接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T01, PhysicalCardStateProjection)
{
    constexpr SimRuntimeEpoch epoch {21};
    SimSessionRegistry registry(epoch);
    SimSessionRef sources[] {{epoch, {SimSlotId {0}, "physical-app"}, 1}, {epoch, {SimSlotId {1}, "physical-app"}, 1}};
    for (const auto &source : sources) {
        EXPECT_FALSE(registry.ReadPhysicalCard(source.simApplication_.simSlot_));
    }
    std::array<RecordingPhysicalCardUpdates, 2> outputs;
    std::optional<SimSessionRef> held;
    uint64_t heldSequence = 0;
    uint64_t sequence = 0;
    const auto trace = ExercisePhysicalCardState([&](const CardStatusInput &input) {
        SCOPED_TRACE(input.simName_);
        auto &source = sources[input.simSlot_];
        constexpr SimPhysicalIccStatus states[] {SimPhysicalIccStatus::Unknown, SimPhysicalIccStatus::Absent,
            SimPhysicalIccStatus::Ready, SimPhysicalIccStatus::Pin, SimPhysicalIccStatus::Puk};
        constexpr SimPhysicalCardType types[] {SimPhysicalCardType::Unknown, SimPhysicalCardType::Sim, SimPhysicalCardType::Usim};
        const auto raw = states[static_cast<int>(input.simRaw_)];
        const auto type = types[static_cast<int>(input.simType_)];
        using A = CardStatusAction;
        switch (input.simAction_) {
            case A::UnlockPin:
            case A::UnlockPuk:
                EXPECT_EQ(registry.AcceptPinUnlock(source), std::optional<bool>(true));
                return;
            case A::HoldReady:
                held = source;
                heldSequence = ++sequence;
                return;
            case A::ReleaseReady:
                ASSERT_TRUE(held);
                EXPECT_FALSE(registry.ObservePhysicalCard(source.simApplication_.simSlot_, heldSequence, raw, type, held));
                EXPECT_FALSE(registry.ObservePhysicalCard(source.simApplication_.simSlot_, ++sequence, raw, type, held));
                EXPECT_FALSE(registry.ObservePhysicalCard(source.simApplication_.simSlot_, ++sequence,
                    SimPhysicalIccStatus::Absent, SimPhysicalCardType::Unknown, std::nullopt));
                EXPECT_FALSE(registry.AcceptPinUnlock(*held));
                return;
            case A::Replace:
                ++source.simSessionGeneration_;
                ASSERT_TRUE(registry.PublishApplicationSession(source));
                EXPECT_FALSE(registry.ReadPhysicalCard(source.simApplication_.simSlot_));
                break;
            case A::Observe:
                break;
        }
        const auto slot = source.simApplication_.simSlot_;
        if (!registry.StillCurrent(source) && raw != SimPhysicalIccStatus::Absent) {
            ASSERT_TRUE(registry.PublishApplicationSession(source));
        }
        const auto origin = registry.StillCurrent(source) ? std::make_optional(source) : std::nullopt;
        const auto update = registry.ObservePhysicalCard(slot, ++sequence, raw, type, origin);
        ASSERT_TRUE(update);
        outputs.at(input.simSlot_).Accept(*update);
        EXPECT_FALSE(registry.ObservePhysicalCard(slot, sequence, SimPhysicalIccStatus::Absent,
            SimPhysicalCardType::Unknown, origin));
    }, [&](int slot, bool observed) -> CardStatusRow {
        const auto status = registry.ReadPhysicalCard(SimSlotId {slot});
        EXPECT_EQ(status.has_value(), observed);
        const auto &output = outputs.at(slot);
        const auto &last = output.simLastState_;
        if (status && last) { EXPECT_EQ(status->simReason_, last->simReason_); }
        const auto projected = status.value_or(SimPhysicalCardStatus {SimPhysicalIccStatus::Unknown,
            SimPublicCardState::Unknown, SimPhysicalCardType::Unknown, SimPhysicalLockReason::None});
        return {status && status->Present(), static_cast<int>(projected.simState_), static_cast<int>(projected.simRaw_),
            static_cast<int>(projected.simType_), output.simStates_, last ? static_cast<int>(last->simState_) : -1,
            last ? static_cast<int>(last->simType_) : -1, last ? static_cast<int>(last->simReason_) : -1,
            output.simTypes_};
    });
    RecordProperty("physical_card_state_observation", trace);
}

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T01.SameRawReplacementInitializesNewSession
// business: 物理卡状态及会话投影 / Same Raw Replacement Initializes New Session
// preconditions: 受控物理状态及 SimSessionRef
// level: component_integration
// entry_type: direct_component
// production_entry: SimSessionRegistry::ObservePhysicalCard
// production_source: card/state/session_registry.cpp
// call_chain: SimSessionRegistry::ObservePhysicalCard
// test_doubles: 无；RecordingPhysicalCardUpdates 记录生产更新值
// assertions: EXPECT_EQ(unchanged->type, SimPhysicalCardType::Usim) | EXPECT_EQ(unchanged->reason, SimPhysicalLockReason::Puk) | EXPECT_EQ(registry.ReadLockState(adjacent), SimCardLockState::Locked)
// breakpoints: card/state/session_registry.cpp#SimSessionRegistry::ObservePhysicalCard
// coverage_boundary: 产品可信观察、查询/通知接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T01, SameRawReplacementInitializesNewSession)
{
    for (const auto raw : {SimPhysicalIccStatus::Pin, SimPhysicalIccStatus::Puk}) {
        SCOPED_TRACE(static_cast<int>(raw));
        constexpr SimRuntimeEpoch epoch {21};
        constexpr SimSlotId slot {0};
        constexpr SimSlotId neighbor {1};
        const SimSessionRef original {epoch, {slot, "USIM"}, 1};
        const SimSessionRef replacement {epoch, {slot, "USIM"}, 2};
        const SimSessionRef adjacent {epoch, {neighbor, "USIM"}, 1};
        const auto reason = raw == SimPhysicalIccStatus::Pin ? SimPhysicalLockReason::Pin : SimPhysicalLockReason::Puk;
        const auto newType = raw == SimPhysicalIccStatus::Pin ? SimPhysicalCardType::Sim : SimPhysicalCardType::Usim;
        SimSessionRegistry registry(epoch);
        ASSERT_TRUE(registry.PublishApplicationSession(adjacent));
        ASSERT_TRUE(registry.ObservePhysicalCard(neighbor, 1, SimPhysicalIccStatus::Puk, SimPhysicalCardType::Usim, adjacent));
        ASSERT_TRUE(registry.PublishApplicationSession(original));
        ASSERT_TRUE(registry.ObservePhysicalCard(slot, 10, raw, SimPhysicalCardType::Usim, original));
        ASSERT_EQ(registry.AcceptPinUnlock(original), true);
        ASSERT_TRUE(registry.ReadPhysicalCard(slot));
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->simState_, SimPublicCardState::NotReady);
        const auto repeated = registry.ObservePhysicalCard(slot, 11, raw, SimPhysicalCardType::Usim, original);
        ASSERT_TRUE(repeated);
        EXPECT_FALSE(repeated->simStateChanged_);
        EXPECT_FALSE(repeated->simTypeChanged_);
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->simState_, SimPublicCardState::NotReady);
        EXPECT_EQ(registry.ReadLockState(original), SimCardLockState::NotReady);

        registry.InvalidateForVerifiedReplacement(original);
        EXPECT_FALSE(registry.ReadPhysicalCard(slot));
        ASSERT_TRUE(registry.PublishApplicationSession(replacement));
        EXPECT_EQ(registry.ReadLockState(replacement), SimCardLockState::Unknown);
        EXPECT_FALSE(registry.ObservePhysicalCard(slot, 11, raw, newType, replacement));
        const auto update = registry.ObservePhysicalCard(slot, 12, raw, newType, replacement);
        ASSERT_TRUE(update);
        EXPECT_FALSE(update->simStateChanged_);
        EXPECT_EQ(update->simTypeChanged_, newType != SimPhysicalCardType::Usim);

        EXPECT_FALSE(registry.ObservePhysicalCard(slot, 13, SimPhysicalIccStatus::Ready, newType, original));
        EXPECT_FALSE(registry.AcceptPinUnlock(original).has_value());
        EXPECT_FALSE(registry.ObservePhysicalCard(slot, 13, SimPhysicalIccStatus::Absent,
            SimPhysicalCardType::Unknown, std::nullopt));
        const auto current = registry.ReadPhysicalCard(slot);
        ASSERT_TRUE(current);
        EXPECT_TRUE(current->Present());
        EXPECT_EQ(current->simRaw_, raw);
        EXPECT_EQ(current->simType_, newType);
        EXPECT_EQ(current->simReason_, reason);
        EXPECT_EQ(current->simState_, SimPublicCardState::Locked);
        EXPECT_EQ(registry.ReadLockState(replacement), SimCardLockState::Locked);
        EXPECT_EQ(registry.AcceptPinUnlock(replacement), true);
        ASSERT_TRUE(registry.ReadPhysicalCard(slot));
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->simState_, SimPublicCardState::NotReady);
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->simRaw_, raw);
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->simReason_, reason);

        const auto ready = registry.ObservePhysicalCard(slot, 13, SimPhysicalIccStatus::Ready, newType, replacement);
        ASSERT_TRUE(ready && ready->simStateChanged_);
        EXPECT_EQ(ready->simStateChanged_->simState_, SimPublicCardState::Ready);
        EXPECT_EQ(ready->simStateChanged_->simReason_, SimPhysicalLockReason::None);
        EXPECT_FALSE(ready->simTypeChanged_);
        const auto unchanged = registry.ReadPhysicalCard(neighbor);
        ASSERT_TRUE(unchanged);
        EXPECT_TRUE(unchanged->Present());
        EXPECT_EQ(unchanged->simRaw_, SimPhysicalIccStatus::Puk);
        EXPECT_EQ(unchanged->simState_, SimPublicCardState::Locked);
        EXPECT_EQ(unchanged->simType_, SimPhysicalCardType::Usim);
        EXPECT_EQ(unchanged->simReason_, SimPhysicalLockReason::Puk);
        EXPECT_EQ(registry.ReadLockState(adjacent), SimCardLockState::Locked);
    }
}
} // namespace
} // namespace OHOS::Telephony::MultiSim
