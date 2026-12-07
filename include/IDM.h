#pragma once
#include "Vehicle.h"

struct IDMParams {
    double v0 = 33.3;    // 默认期望速度（实际优先取 Vehicle.desiredSpeed）
    double s0 = 2.0;     // 静止最小间距（米）
    double T = 1.5;      // 期望车头时距（秒）
    double a = 1.5;      // 最大加速度（米/秒^2）
    double b = 2.0;      // 舒适减速度（米/秒^2）
    double delta = 4.0;  // 加速度指数
};

// 智能驾驶员模型（跟驰）
class IDM {
public:
    static double acceleration(const Vehicle& ego, const Vehicle* leader, const IDMParams& p);
};
