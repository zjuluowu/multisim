#ifndef MULTISIM_TEST_PHYSICAL_CARD_STATE_SCENARIO_H
#define MULTISIM_TEST_PHYSICAL_CARD_STATE_SCENARIO_H

#include <array>
#include <string>

namespace SimGuard {
enum class CardStatusAction { Observe, UnlockPin, UnlockPuk, HoldReady, Replace, ReleaseReady };
enum class PhysicalInput { Unknown, Absent, Ready, Pin, Puk };
enum class PhysicalType { Unknown, Sim, Usim };

struct CardStatusInput {
    const char *name;
    int slot;
    CardStatusAction action;
    PhysicalInput raw;
    PhysicalType type;
};

// Two slot observations at each checkpoint, including reads of the unchanged slot.
// Row: present, public state, raw ICC, type, Registry call count, last Registry
// state/type/reason (or -1), type change count (Legacy Observer, Target output intent).
using CardStatusRow = std::array<int, 9>;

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
        observed.at(step.slot) = true;
        trace += std::string(separator) + "[\"" + step.name + "\"";
        for (int slot : {0, 1}) {
            trace += ",[";
            const char *comma = "";
            if (observed.at(slot)) {
                for (int value : read(slot)) {
                    trace += std::string(comma) + std::to_string(value);
                    comma = ",";
                }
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
