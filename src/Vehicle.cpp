#include "Vehicle.h"

Vehicle::Vehicle(int id_, int lane_, double x_, double v_, double v0_)
    : id(id_), lane(lane_), x(x_), v(v_), desiredSpeed(v0_) {}

std::string Vehicle::stateTag() const {
    switch (lcState) {
        case LaneChangeState::Keep:      return "Keep";
        case LaneChangeState::WantLeft:  return "WantLeft";
        case LaneChangeState::WantRight: return "WantRight";
        case LaneChangeState::Changing:  return "Changing";
        case LaneChangeState::Abort:     return "Abort";
    }
    return "Unknown";
}
