#include <gtest/gtest.h>
#include "card/state/session_registry.h"
#include "../../../shared/physical_card_state_scenario.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
using namespace SimGuard;

struct RecordingPhysicalCardUpdates {
    int states = 0;
    int types = 0;
    std::optional<PhysicalCardStatus> lastState;

    void Accept(const PhysicalCardUpdate &update)
    {
        types += update.typeChanged;
        if (update.stateChanged) {
            lastState = update.stateChanged;
            ++states;
        }
    }
};

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T01.PhysicalCardStateProjection
// business: 物理卡状态及会话投影 / Physical Card State Projection
// preconditions: 受控物理状态及 SessionRef
// level: component_integration
// entry_type: direct_component
// production_entry: SessionRegistry::ObservePhysicalCard
// production_source: card/state/session_registry.cpp
// call_chain: SessionRegistry::ObservePhysicalCard
// test_doubles: 无；RecordingPhysicalCardUpdates 记录生产更新值
// assertions: EXPECT_FALSE(registry.ObservePhysicalCard(slot, sequence, PhysicalIccStatus::Absent, PhysicalCardType::Unknown, origin)) | EXPECT_EQ(status.has_value(), observed) | EXPECT_EQ(status->reason, last->reason)
// breakpoints: card/state/session_registry.cpp#SessionRegistry::ObservePhysicalCard
// coverage_boundary: 产品可信观察、查询/通知接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T01, PhysicalCardStateProjection)
{
    constexpr RuntimeEpoch epoch {21};
    SessionRegistry registry(epoch);
    SessionRef sources[] {{epoch, {SlotId {0}, "physical-app"}, 1}, {epoch, {SlotId {1}, "physical-app"}, 1}};
    for (const auto &source : sources) {
        EXPECT_FALSE(registry.ReadPhysicalCard(source.application.slot));
    }
    std::array<RecordingPhysicalCardUpdates, 2> outputs;
    std::optional<SessionRef> held;
    uint64_t heldSequence = 0;
    uint64_t sequence = 0;
    const auto trace = ExercisePhysicalCardState([&](const CardStatusInput &input) {
        SCOPED_TRACE(input.name);
        auto &source = sources[input.slot];
        constexpr PhysicalIccStatus states[] {PhysicalIccStatus::Unknown, PhysicalIccStatus::Absent,
            PhysicalIccStatus::Ready, PhysicalIccStatus::Pin, PhysicalIccStatus::Puk};
        constexpr PhysicalCardType types[] {PhysicalCardType::Unknown, PhysicalCardType::Sim, PhysicalCardType::Usim};
        const auto raw = states[static_cast<int>(input.raw)];
        const auto type = types[static_cast<int>(input.type)];
        using A = CardStatusAction;
        switch (input.action) {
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
                EXPECT_FALSE(registry.ObservePhysicalCard(source.application.slot, heldSequence, raw, type, held));
                EXPECT_FALSE(registry.ObservePhysicalCard(source.application.slot, ++sequence, raw, type, held));
                EXPECT_FALSE(registry.ObservePhysicalCard(source.application.slot, ++sequence,
                    PhysicalIccStatus::Absent, PhysicalCardType::Unknown, std::nullopt));
                EXPECT_FALSE(registry.AcceptPinUnlock(*held));
                return;
            case A::Replace:
                ++source.bindingGeneration;
                ASSERT_TRUE(registry.PublishApplicationSession(source));
                EXPECT_FALSE(registry.ReadPhysicalCard(source.application.slot));
                break;
            case A::Observe:
                break;
        }
        const auto slot = source.application.slot;
        if (!registry.StillCurrent(source) && raw != PhysicalIccStatus::Absent) {
            ASSERT_TRUE(registry.PublishApplicationSession(source));
        }
        const auto origin = registry.StillCurrent(source) ? std::make_optional(source) : std::nullopt;
        const auto update = registry.ObservePhysicalCard(slot, ++sequence, raw, type, origin);
        ASSERT_TRUE(update);
        outputs.at(input.slot).Accept(*update);
        EXPECT_FALSE(registry.ObservePhysicalCard(slot, sequence, PhysicalIccStatus::Absent,
            PhysicalCardType::Unknown, origin));
    }, [&](int slot, bool observed) -> CardStatusRow {
        const auto status = registry.ReadPhysicalCard(SlotId {slot});
        EXPECT_EQ(status.has_value(), observed);
        const auto &output = outputs.at(slot);
        const auto &last = output.lastState;
        if (status && last) { EXPECT_EQ(status->reason, last->reason); }
        const auto projected = status.value_or(PhysicalCardStatus {PhysicalIccStatus::Unknown,
            PublicCardState::Unknown, PhysicalCardType::Unknown, PhysicalLockReason::None});
        return {status && status->Present(), static_cast<int>(projected.state), static_cast<int>(projected.raw),
            static_cast<int>(projected.type), output.states, last ? static_cast<int>(last->state) : -1,
            last ? static_cast<int>(last->type) : -1, last ? static_cast<int>(last->reason) : -1,
            output.types};
    });
    RecordProperty("physical_card_state_observation", trace);
}

// SIM_TEST_FLOW_BEGIN
// id: MigrationP21T01.SameRawReplacementInitializesNewSession
// business: 物理卡状态及会话投影 / Same Raw Replacement Initializes New Session
// preconditions: 受控物理状态及 SessionRef
// level: component_integration
// entry_type: direct_component
// production_entry: SessionRegistry::ObservePhysicalCard
// production_source: card/state/session_registry.cpp
// call_chain: SessionRegistry::ObservePhysicalCard
// test_doubles: 无；RecordingPhysicalCardUpdates 记录生产更新值
// assertions: EXPECT_EQ(unchanged->type, PhysicalCardType::Usim) | EXPECT_EQ(unchanged->reason, PhysicalLockReason::Puk) | EXPECT_EQ(registry.ReadLockState(adjacent), CardLockState::Locked)
// breakpoints: card/state/session_registry.cpp#SessionRegistry::ObservePhysicalCard
// coverage_boundary: 产品可信观察、查询/通知接线
// binary_target: sim_test_target_host
// SIM_TEST_FLOW_END
TEST(MigrationP21T01, SameRawReplacementInitializesNewSession)
{
    for (const auto raw : {PhysicalIccStatus::Pin, PhysicalIccStatus::Puk}) {
        SCOPED_TRACE(static_cast<int>(raw));
        constexpr RuntimeEpoch epoch {21};
        constexpr SlotId slot {0};
        constexpr SlotId neighbor {1};
        const SessionRef original {epoch, {slot, "USIM"}, 1};
        const SessionRef replacement {epoch, {slot, "USIM"}, 2};
        const SessionRef adjacent {epoch, {neighbor, "USIM"}, 1};
        const auto reason = raw == PhysicalIccStatus::Pin ? PhysicalLockReason::Pin : PhysicalLockReason::Puk;
        const auto newType = raw == PhysicalIccStatus::Pin ? PhysicalCardType::Sim : PhysicalCardType::Usim;
        SessionRegistry registry(epoch);
        ASSERT_TRUE(registry.PublishApplicationSession(adjacent));
        ASSERT_TRUE(registry.ObservePhysicalCard(neighbor, 1, PhysicalIccStatus::Puk, PhysicalCardType::Usim, adjacent));
        ASSERT_TRUE(registry.PublishApplicationSession(original));
        ASSERT_TRUE(registry.ObservePhysicalCard(slot, 10, raw, PhysicalCardType::Usim, original));
        ASSERT_EQ(registry.AcceptPinUnlock(original), true);
        ASSERT_TRUE(registry.ReadPhysicalCard(slot));
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->state, PublicCardState::NotReady);
        const auto repeated = registry.ObservePhysicalCard(slot, 11, raw, PhysicalCardType::Usim, original);
        ASSERT_TRUE(repeated);
        EXPECT_FALSE(repeated->stateChanged);
        EXPECT_FALSE(repeated->typeChanged);
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->state, PublicCardState::NotReady);
        EXPECT_EQ(registry.ReadLockState(original), CardLockState::NotReady);

        registry.InvalidateForVerifiedReplacement(original);
        EXPECT_FALSE(registry.ReadPhysicalCard(slot));
        ASSERT_TRUE(registry.PublishApplicationSession(replacement));
        EXPECT_EQ(registry.ReadLockState(replacement), CardLockState::Unknown);
        EXPECT_FALSE(registry.ObservePhysicalCard(slot, 11, raw, newType, replacement));
        const auto update = registry.ObservePhysicalCard(slot, 12, raw, newType, replacement);
        ASSERT_TRUE(update);
        EXPECT_FALSE(update->stateChanged);
        EXPECT_EQ(update->typeChanged, newType != PhysicalCardType::Usim);

        EXPECT_FALSE(registry.ObservePhysicalCard(slot, 13, PhysicalIccStatus::Ready, newType, original));
        EXPECT_FALSE(registry.AcceptPinUnlock(original).has_value());
        EXPECT_FALSE(registry.ObservePhysicalCard(slot, 13, PhysicalIccStatus::Absent,
            PhysicalCardType::Unknown, std::nullopt));
        const auto current = registry.ReadPhysicalCard(slot);
        ASSERT_TRUE(current);
        EXPECT_TRUE(current->Present());
        EXPECT_EQ(current->raw, raw);
        EXPECT_EQ(current->type, newType);
        EXPECT_EQ(current->reason, reason);
        EXPECT_EQ(current->state, PublicCardState::Locked);
        EXPECT_EQ(registry.ReadLockState(replacement), CardLockState::Locked);
        EXPECT_EQ(registry.AcceptPinUnlock(replacement), true);
        ASSERT_TRUE(registry.ReadPhysicalCard(slot));
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->state, PublicCardState::NotReady);
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->raw, raw);
        EXPECT_EQ(registry.ReadPhysicalCard(slot)->reason, reason);

        const auto ready = registry.ObservePhysicalCard(slot, 13, PhysicalIccStatus::Ready, newType, replacement);
        ASSERT_TRUE(ready && ready->stateChanged);
        EXPECT_EQ(ready->stateChanged->state, PublicCardState::Ready);
        EXPECT_EQ(ready->stateChanged->reason, PhysicalLockReason::None);
        EXPECT_FALSE(ready->typeChanged);
        const auto unchanged = registry.ReadPhysicalCard(neighbor);
        ASSERT_TRUE(unchanged);
        EXPECT_TRUE(unchanged->Present());
        EXPECT_EQ(unchanged->raw, PhysicalIccStatus::Puk);
        EXPECT_EQ(unchanged->state, PublicCardState::Locked);
        EXPECT_EQ(unchanged->type, PhysicalCardType::Usim);
        EXPECT_EQ(unchanged->reason, PhysicalLockReason::Puk);
        EXPECT_EQ(registry.ReadLockState(adjacent), CardLockState::Locked);
    }
}
} // namespace
} // namespace OHOS::Telephony::MultiSim
