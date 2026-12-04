#pragma once
#include "internal/common/sim_types.h"
namespace SimGuard
{
struct CardObservation
{
    int simSlot_;
    bool simPresent_;
    State simState_;
    CardKind simKind_;
    std::string simIccid_;
};
struct StateNotification
{
    int simSlot_;
    State simState_;
    CardKind simKind_;
    Lock simReason_;
};
struct StateSnapshot
{
    std::vector<CardObservation> simCards_;
};

enum class StatusFault { None, Malformed, Drop };
enum class PinFault { None, GenericTransportError, Hold };
struct DeviceCard {
    State simState_=State::Absent;
    CardKind simKind_=CardKind::Unknown;
    std::string simIccid_;
    Lock simReason_=Lock::None;
};
} // namespace SimGuard
