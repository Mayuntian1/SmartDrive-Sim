#include "Road.h"

Road::Road(double len, int laneCount, double laneWidth) : length(len) {
    lanes.reserve(laneCount);
    for (int i = 0; i < laneCount; ++i) lanes.emplace_back(i, laneWidth);
}

int Road::addVehicle(int lane, double x, double v, double desiredSpeed) {
    int id = nextId++;
    Vehicle veh(id, lane, x, v, desiredSpeed);
    vehicles.emplace(id, veh);
    lanes[lane].insert(x, id);
    return id;
}

void Road::removeVehicle(int id) {
    auto it = vehicles.find(id);
    if (it == vehicles.end()) return;
    lanes[it->second.lane].erase(it->second.x);
    vehicles.erase(it);
}

Vehicle* Road::get(int id) {
    auto it = vehicles.find(id);
    return it == vehicles.end() ? nullptr : &it->second;
}

const Vehicle* Road::get(int id) const {
    auto it = vehicles.find(id);
    return it == vehicles.end() ? nullptr : &it->second;
}

Vehicle* Road::leaderInLane(int lane, double x) {
    auto it = lanes[lane].vehiclesByX.upper_bound(x);
    if (it == lanes[lane].vehiclesByX.end()) return nullptr;
    return get(it->second);
}

Vehicle* Road::followerInLane(int lane, double x) {
    auto it = lanes[lane].vehiclesByX.lower_bound(x);
    if (it == lanes[lane].vehiclesByX.begin()) return nullptr;
    --it;
    return get(it->second);
}

const Vehicle* Road::leaderInLane(int lane, double x) const {
    auto it = lanes[lane].vehiclesByX.upper_bound(x);
    if (it == lanes[lane].vehiclesByX.end()) return nullptr;
    return get(it->second);
}

const Vehicle* Road::followerInLane(int lane, double x) const {
    auto it = lanes[lane].vehiclesByX.lower_bound(x);
    if (it == lanes[lane].vehiclesByX.begin()) return nullptr;
    --it;
    return get(it->second);
}

Vehicle* Road::leader(const Vehicle& ego) { return leaderInLane(ego.lane, ego.x); }
Vehicle* Road::follower(const Vehicle& ego) { return followerInLane(ego.lane, ego.x); }

void Road::rebuildLaneIndex() {
    for (Lane& L : lanes) L.vehiclesByX.clear();
    for (auto& kv : vehicles) {
        Vehicle& v = kv.second;
        lanes[v.lane].insert(v.x, v.id);
    }
}
