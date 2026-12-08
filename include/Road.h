#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "Lane.h"
#include "Vehicle.h"

// 道路：管理全部车道与车辆，并提供前后车邻居查询。
//
// 数据结构选型说明（实验报告用）：
//   * std::unordered_map<int,Vehicle> —— 车辆哈希表，按 id 平均 O(1) 取车；
//     车辆表与车道索引"双向一致"是本模块的核心不变量，
//     见 verifyIndexConsistency() 自检接口。
//   * 每条车道用 std::map<double,int> —— 见 Lane.h 的详细说明。
class Road {
public:
    double length = 1000.0;
    std::vector<Lane> lanes;
    std::unordered_map<int, Vehicle> vehicles;   // 哈希表：id -> 车辆
    int nextId = 0;
    Road() = default;
    Road(double len, int laneCount, double laneWidth);

    // 车道总数与车道合法性
    int laneCount() const { return static_cast<int>(lanes.size()); }
    bool validLane(int lane) const { return lane >= 0 && lane < laneCount(); }

    // 添加车辆：自增 id 并同步写入车道索引。
    // lane 越界时返回 -1 且不插入（避免 lanes[lane] 越界访问导致崩溃）。
    int addVehicle(int lane, double x, double v, double desiredSpeed);
    void removeVehicle(int id);
    Vehicle* get(int id);
    const Vehicle* get(int id) const;

    // 标记/查询智能车（ego）：全场景仅有一辆，渲染层用它高亮与跟随。
    void setEgo(int id);
    int egoId() const { return egoId_; }
    Vehicle* ego();
    const Vehicle* ego() const;

    // excludeId：影子索引上线后，查询可能命中自己在相邻车道的影子条目，显式按 id 排除
    Vehicle* leaderInLane(int lane, double x, int excludeId = -1);   // 同车道前车
    Vehicle* followerInLane(int lane, double x, int excludeId = -1); // 同车道后车
    const Vehicle* leaderInLane(int lane, double x, int excludeId = -1) const;
    const Vehicle* followerInLane(int lane, double x, int excludeId = -1) const;
    Vehicle* leader(const Vehicle& ego);
    Vehicle* follower(const Vehicle& ego);

    void rebuildLaneIndex();                     // 由 vehicles 重建各车道有序索引

    // 清空全部车辆与索引，并重置 id 计数器与 ego 标记（场景重置用）
    void clear();

    // 驶出道路的车辆回收：车尾越过道路末端即回收，返回回收数量
    int recycleOutOfBounds();

    // 索引一致性自检：检查车道索引与车辆表是否严格一一对应，
    // 无悬空 id、无遗漏 id、无重复 id。用于单元测试与调试。
    // 失败时把原因写入 reason（可为 nullptr）。
    bool verifyIndexConsistency(std::string* reason = nullptr) const;

private:
    int egoId_ = -1;   // 智能车 id，-1 表示尚未标记
};
