#ifndef MULTISIM_TEST_PHYSICAL_CARD_STATE_SCENARIO_H
#define MULTISIM_TEST_PHYSICAL_CARD_STATE_SCENARIO_H

#include <array>
#include <string>

namespace SimGuard {
/** @brief Driver actions available at one physical-card observation checkpoint. */
enum class CardStatusAction { Observe, UnlockPin, UnlockPuk, HoldReady, Replace, ReleaseReady };
/** @brief Raw ICC condition supplied by the controlled physical observation. */
enum class PhysicalInput { Unknown, Absent, Ready, Pin, Puk };
/** @brief Raw card-application type supplied by the controlled observation. */
enum class PhysicalType { Unknown, Sim, Usim };

/** @brief One named backend-adapted physical-state transition. */
struct CardStatusInput {
    const char *simName_;
    int simSlot_;
    CardStatusAction simAction_;
    PhysicalInput simRaw_;
    PhysicalType simType_;
};

/**
 * @brief Canonical two-slot snapshot returned at each physical-state checkpoint.
 *
 * Each row contains presence, public state, raw ICC/type facts, Registry
 * delivery counts, final Registry projection, and type-change count.
 */
using CardStatusRow = std::array<int, 9>;

/**
 * @brief Runs the shared physical-card trace for Legacy and Target.
 *
 * Backend callbacks perform the scheduled action and snapshot both slots. This
 * scenario owns the transition order and trace as the comparison Oracle.
 *
 * @param[in] act Applies one scheduled physical-state transition.
 * @param[in] read Captures a slot row after each transition.
 * @return Complete JSON trace used by Legacy/Target comparison.
 */
template<class Act, class Read>
std::string ExercisePhysicalCardState(Act act, Read read)
{
    using A = CardStatusAction;
    using I = PhysicalInput;
    using T = PhysicalType;
    constexpr CardStatusInput steps[] = {
        {"absent", 0, A::Observe, I::Absent, T::Unknown},
        {"neighbor-pin", 1, A::Observe, I::Pin, T::Sim},
        {"ready", 0, A::Observe, I::Ready, T::Usim},
        {"physical-unknown", 0, A::Observe, I::Unknown, T::Usim},
        {"pin", 0, A::Observe, I::Pin, T::Usim},
        {"pin-success", 0, A::UnlockPin, I::Pin, T::Usim},
        {"repeat-pin", 0, A::Observe, I::Pin, T::Usim},
        {"pin-ready", 0, A::Observe, I::Ready, T::Usim},
        {"pin-again", 0, A::Observe, I::Pin, T::Usim},
        {"puk", 0, A::Observe, I::Puk, T::Usim},
        {"repeat-puk", 0, A::Observe, I::Puk, T::Usim},
        {"puk-success", 0, A::UnlockPuk, I::Puk, T::Usim},
        {"puk-ready", 0, A::Observe, I::Ready, T::Usim},
        {"type-only", 0, A::Observe, I::Ready, T::Sim},
        {"hold-ready", 0, A::HoldReady, I::Ready, T::Sim},
        {"replacement", 0, A::Replace, I::Pin, T::Usim},
        {"late-ready", 0, A::ReleaseReady, I::Ready, T::Sim},
        {"removed", 0, A::Observe, I::Absent, T::Unknown},
    };
    std::string trace = "{\"trace\":[";
    const char *separator = "";
    std::array<bool, 2> observed {};
    for (const auto &step : steps) {
        act(step);
        observed.at(step.simSlot_) = true;
        trace += std::string(separator) + "[\"" + step.simName_ + "\"";
        for (int slot : {0, 1}) {
            trace += ",[";
            const char *comma = "";
            for (int value : read(slot, observed.at(slot))) {
                trace += std::string(comma) + std::to_string(value);
                comma = ",";
            }
            trace += "]";
        }
        trace += "]";
        separator = ",";
    }
    return trace + "]}";
}
} // namespace SimGuard
#endif
