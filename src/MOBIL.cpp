#include "MOBIL.h"

// 基线“间隙接受”换道：当前车道有慢前车（自车在逼近），且某相邻车道前后间隙安全。
//
// TODO(换道组/任务3)：升级为完整 MOBIL——用 IDM 计算换道前后各车加速度：
//   安全准则：新后车换道后加速度 a_new >= -bSafe；
//   激励准则：(a'_ego - a_ego)
//             + p * ((a'_new - a_new) + (a'_old - a_old)) > deltaAth。
int MOBIL::decide(const Road& road, const Vehicle& ego,
                  const IDMParams& idm, const MOBILParams& mp) {
    const Vehicle* slowLead = road.leaderInLane(ego.lane, ego.x);
    if (slowLead == nullptr || slowLead->v >= ego.v) return -1;   // 前车不慢，无需换道

    // 优先向左（超车道），再考虑向右
    const int candidates[2] = { ego.lane - 1, ego.lane + 1 };
    for (int target : candidates) {
        if (target < 0 || target >= static_cast<int>(road.lanes.size())) continue;

        const Vehicle* tLead = road.leaderInLane(target, ego.x);
        const Vehicle* tFollow = road.followerInLane(target, ego.x);

        double frontGap = (tLead != nullptr) ? (tLead->rearX() - ego.x) : 1e9;
        double backGap  = (tFollow != nullptr) ? (ego.rearX() - tFollow->x) : 1e9;
        double needGap = idm.s0 + ego.v * idm.T;          // 期望安全间距

        // 安全：前后都留有足够间隙（对后车的 bSafe 约束为简化版，完整 MOBIL 用加速度判定）
        if (frontGap > needGap && backGap > idm.s0) {
            (void)mp;   // 完整 MOBIL 将使用 politeness / deltaAth / bSafe
            return target;
        }
    }
    return -1;
}
