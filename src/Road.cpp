#include "Road.h"

Road::Road(double len, int laneCount, double laneWidth) : length(len) {
    lanes.reserve(laneCount);
    for (int i = 0; i < laneCount; ++i) lanes.emplace_back(i, laneWidth);
}

int Road::addVehicle(int lane, double x, double v, double desiredSpeed) {
    int id = nextId++;
    Vehicle veh(id, lane, x, v, desiredSpeed);
    vehicles.emplace(id, veh);
    lanes[lane].insertUnique(x, id);
    return id;
}

void Road::removeVehicle(int id) {
    auto it = vehicles.find(id);
    if (it == vehicles.end()) return;
    const Vehicle& v = it->second;

    lanes[v.lane].erase(v.x, id);
    // 换道中的车在目标车道还挂有影子索引，必须一并清除，否则留下指向已删车辆的悬空 id
    if (v.lcState == LaneChangeState::Changing &&
        v.targetLane >= 0 &&
        v.targetLane < static_cast<int>(lanes.size()) &&
        v.targetLane != v.lane) {
        lanes[v.targetLane].erase(v.x, id);
    }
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

Vehicle* Road::leaderInLane(int lane, double x, int excludeId) {
    auto it = lanes[lane].vehiclesByX.upper_bound(x);
    while (it != lanes[lane].vehiclesByX.end() && it->second == excludeId)
        ++it;   // 跳过自己的影子条目
    if (it == lanes[lane].vehiclesByX.end()) return nullptr;
    return get(it->second);
}

Vehicle* Road::followerInLane(int lane, double x, int excludeId) {
    auto it = lanes[lane].vehiclesByX.lower_bound(x);
    if (it == lanes[lane].vehiclesByX.begin()) return nullptr;
    --it;
    while (it->second == excludeId) {
        if (it == lanes[lane].vehiclesByX.begin()) return nullptr;
        --it;
    }
    return get(it->second);
}

const Vehicle* Road::leaderInLane(int lane, double x, int excludeId) const {
    auto it = lanes[lane].vehiclesByX.upper_bound(x);
    while (it != lanes[lane].vehiclesByX.end() && it->second == excludeId)
        ++it;
    if (it == lanes[lane].vehiclesByX.end()) return nullptr;
    return get(it->second);
}

const Vehicle* Road::followerInLane(int lane, double x, int excludeId) const {
    auto it = lanes[lane].vehiclesByX.lower_bound(x);
    if (it == lanes[lane].vehiclesByX.begin()) return nullptr;
    --it;
    while (it->second == excludeId) {
        if (it == lanes[lane].vehiclesByX.begin()) return nullptr;
        --it;
    }
    return get(it->second);
}

Vehicle* Road::leader(const Vehicle& ego) {
    return leaderInLane(ego.lane, ego.x, ego.id);
}
Vehicle* Road::follower(const Vehicle& ego) {
    return followerInLane(ego.lane, ego.x, ego.id);
}

void Road::rebuildLaneIndex() {
    for (Lane& L : lanes) L.vehiclesByX.clear();

    for (auto& kv : vehicles) {
        Vehicle& v = kv.second;
        lanes[v.lane].insertUnique(v.x, v.id);

        // 影子索引：换道执行期间同时挂到目标车道，
        // 目标车道后车算 IDM 时就能看见正在插入的车并提前减速，保证过渡 2 秒不重叠。
        if (v.lcState == LaneChangeState::Changing &&
            v.targetLane >= 0 &&
            v.targetLane < static_cast<int>(lanes.size()) &&
            v.targetLane != v.lane) {
            lanes[v.targetLane].insertUnique(v.x, v.id);
        }
    }
}
