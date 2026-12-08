#pragma once
#include <vector>
#include <unordered_map>
#include "Lane.h"
#include "Vehicle.h"

class Road {
public:
    double length = 1000.0;
    std::vector<Lane> lanes;
    std::unordered_map<int, Vehicle> vehicles;   // 哈希表：id -> 车辆
    int nextId = 0;

    Road() = default;
    Road(double len, int laneCount, double laneWidth);

    int addVehicle(int lane, double x, double v, double desiredSpeed);
    void removeVehicle(int id);
    Vehicle* get(int id);
    const Vehicle* get(int id) const;

    // excludeId：影子索引上线后，查询可能命中自己在相邻车道的影子条目，显式按 id 排除
    Vehicle* leaderInLane(int lane, double x, int excludeId = -1);   // 同车道前车
    Vehicle* followerInLane(int lane, double x, int excludeId = -1); // 同车道后车
    const Vehicle* leaderInLane(int lane, double x, int excludeId = -1) const;
    const Vehicle* followerInLane(int lane, double x, int excludeId = -1) const;
    Vehicle* leader(const Vehicle& ego);
    Vehicle* follower(const Vehicle& ego);

    void rebuildLaneIndex();                     // 由 vehicles 重建各车道有序索引
};
