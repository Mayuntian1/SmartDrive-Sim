#include "IDM.h"
#include <algorithm>
#include <cmath>

double IDM::acceleration(const Vehicle& ego, const Vehicle* leader, const IDMParams& p) {
    // 【与教材不同】原因：题目要求处理极小间距。仿真紧急制动限幅为 12 m/s²。
    constexpr double minAcceleration = -12.0;
    double v0 = ego.desiredSpeed > 0.0 ? ego.desiredSpeed : p.v0;
    double freeTerm = std::pow(ego.v / v0, p.delta);

    if (leader == nullptr) {
        return std::max(minAcceleration, p.a * (1.0 - freeTerm));
    }

    double gap = leader->rearX() - ego.x;                 // 实际车头间距
    if (gap <= 0.0) return minAcceleration;              // 已接触或重叠
    double dv = ego.v - leader->v;                        // 速度差
    double sStar = p.s0 + ego.v * p.T
                 + (ego.v * dv) / (2.0 * std::sqrt(p.a * p.b));
    double brakeTerm = (sStar / gap) * (sStar / gap);
    return std::max(minAcceleration, p.a * (1.0 - freeTerm - brakeTerm));
}
