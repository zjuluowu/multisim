#include <gtest/gtest.h>
#include "card/state/session_registry.h"
#include "../../shared/physical_card_state_scenario.h"

namespace OHOS::Telephony::MultiSim {
namespace {
using namespace SimGuard;

struct OutputCapture {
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

TEST(MigrationP21T01, PhysicalCardStateProjection)
{
    constexpr RuntimeEpoch epoch {21};
    SessionRegistry registry(epoch);
    SessionRef sources[] {{epoch, {SlotId {0}, "physical-app"}, 1}, {epoch, {SlotId {1}, "physical-app"}, 1}};
    for (const auto &source : sources) {
        EXPECT_FALSE(registry.ReadPhysicalCard(source.application.slot));
    }
    std::array<OutputCapture, 2> outputs;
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
    }, [&](int slot) -> CardStatusRow {
        const auto status = registry.ReadPhysicalCard(SlotId {slot});
        EXPECT_TRUE(status);
        if (!status) { return {}; }
        const auto &output = outputs.at(slot);
        const auto &last = output.lastState;
        if (last) { EXPECT_EQ(status->reason, last->reason); }
        return {status->Present(), static_cast<int>(status->state), static_cast<int>(status->raw),
            static_cast<int>(status->type), output.states, last ? static_cast<int>(last->state) : -1,
            last ? static_cast<int>(last->type) : -1, last ? static_cast<int>(last->reason) : -1,
            output.types};
    });
    RecordProperty("physical_card_state_observation", trace);
}
} // namespace
} // namespace OHOS::Telephony::MultiSim
