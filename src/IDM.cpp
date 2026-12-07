#include "IDM.h"
#include <cmath>

double IDM::acceleration(const Vehicle& ego, const Vehicle* leader, const IDMParams& p) {
    double v0 = ego.desiredSpeed > 0.0 ? ego.desiredSpeed : p.v0;
    double freeTerm = std::pow(ego.v / v0, p.delta);

    if (leader == nullptr) {
        return p.a * (1.0 - freeTerm);   // 开阔道路，仅趋向期望速度
    }

    double gap = leader->rearX() - ego.x;                 // 实际车头间距
    if (gap < 1e-6) gap = 1e-6;
    double dv = ego.v - leader->v;                        // 速度差
    double sStar = p.s0 + ego.v * p.T
                 + (ego.v * dv) / (2.0 * std::sqrt(p.a * p.b));
    double brakeTerm = (sStar / gap) * (sStar / gap);
    return p.a * (1.0 - freeTerm - brakeTerm);
}
