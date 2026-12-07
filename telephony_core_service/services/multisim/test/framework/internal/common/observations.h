#pragma once
#include "internal/common/sim_types.h"
namespace SimGuard
{
/** @brief Public card observation captured at the fixture boundary. */
struct CardObservation
{
    int simSlot_;
    bool simPresent_;
    State simState_;
    CardKind simKind_;
    std::string simIccid_;
};
/** @brief One registry/state notification emitted for a controlled card. */
struct StateNotification
{
    int simSlot_;
    State simState_;
    CardKind simKind_;
    Lock simReason_;
};
/** @brief Complete public card snapshot used by the state Oracle. */
struct StateSnapshot
{
    std::vector<CardObservation> simCards_;
};

/** @brief Fault mode applied to one controlled status reply. */
enum class StatusFault { None, Malformed, Drop };
/** @brief Fault mode applied to one controlled PIN reply. */
enum class PinFault { None, GenericTransportError, Hold };
/** @brief Raw device facts retained at request time by the fake RIL. */
struct DeviceCard {
    State simState_=State::Absent;
    CardKind simKind_=CardKind::Unknown;
    std::string simIccid_;
    Lock simReason_=Lock::None;
};
} // namespace SimGuard
