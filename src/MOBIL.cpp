#include "MOBIL.h"

// =====================================================================
//  MOBIL 换道模型（任务3 / 刘明燕；本文件在 env 基础设施上恢复完整准则）
//  Minimizing Overall Braking Induced by Lane changes
//  参考：Kesting, Treiber & Helbing, "General Lane-Changing Model MOBIL"(2007)
//
//  对每一个候选车道都做同一套判定：
//    ① 安全准则：a'_new >= -bSafe            —— 不许把目标车道后车逼得急刹
//    ② 激励准则：(a'_ego - a_ego)
//              + p * [ (a'_new - a_new) + (a'_old - a_old) ] > Δa_th
//  两条同时成立 → 返回该车道号；所有候选都不成立 → 返回 -1（留在原车道）
//
//  与 env 合并的适配：
//    - 换道冷却期（lcCooldown>0）直接放弃决策；
//    - 所有邻居查询传 ego.id，排除自己在目标车道的“影子索引”条目。
// =====================================================================

namespace {

// “前方/后方无车”时使用的占位间距
constexpr double kFarAway = 1e9;

}  // namespace

int MOBIL::decide(const Road& road, const Vehicle& ego,
                  const IDMParams& idm, const MOBILParams& mp) {
    // 换道冷却期内直接放弃决策，抑制密集车流下来回抖动换道
    if (ego.lcCooldown > 0.0) return -1;

    // ---------------- 第 1 步：先摸清自己在原车道的处境 ----------------
    // 同车道前车（严格在 ego 车头之前的第一辆）；excludeId 排除自己的影子条目
    const Vehicle* oldLead = road.leaderInLane(ego.lane, ego.x, ego.id);
    if (oldLead == nullptr) return -1;      // 前方空旷，没有换道动机
    if (oldLead->v >= ego.v) return -1;     // 前车不比自己慢，加速跟住即可

    // 原车道后车：换走之后它会受益，这是激励准则里要补偿给它的一项
    const Vehicle* oldFollow = road.followerInLane(ego.lane, ego.x, ego.id);

    // 换道前：ego 的加速度（受慢前车压制，通常是一个较大的负值）
    const double aEgoNow = IDM::acceleration(ego, oldLead, idm);

    // 换道前：原车道后车的加速度（前车就是 ego）
    const double aOldFollowNow =
        (oldFollow != nullptr) ? IDM::acceleration(*oldFollow, &ego, idm) : 0.0;

    // ---------------- 第 2 步：逐个候选车道评估，先左（超车道）后右 ----------------
    const int laneCount = static_cast<int>(road.lanes.size());
    const int candidates[2] = { ego.lane - 1, ego.lane + 1 };

    for (int target : candidates) {
        if (target < 0 || target >= laneCount) continue;   // 越界车道直接跳过

        // 目标车道在 ego 车头位置的前车 / 后车（传 ego.id 排除自己的影子条目）
        const Vehicle* newLead = road.leaderInLane(target, ego.x, ego.id);
        const Vehicle* newFollow = road.followerInLane(target, ego.x, ego.id);

        const double frontGap = (newLead != nullptr) ? (newLead->rearX() - ego.x) : kFarAway;
        const double backGap = (newFollow != nullptr) ? (ego.rearX() - newFollow->x) : kFarAway;

        // 几何下限（不属于 MOBIL 原文，是本项目补的）：
        // 换道瞬间前后至少保留一个最小间距 s0，防止贴保险杠或挤后车。
        if (frontGap < idm.s0) continue;
        if (backGap < idm.s0) continue;

        // ---------------- 第 3 步：算出六个加速度 ----------------
        // 换道后：ego 的前车换成目标车道前车
        const double aEgoNew = IDM::acceleration(ego, newLead, idm);

        double aNewFollowNow = 0.0;    // 目标车道后车：换道前（前车仍是 newLead）
        double aNewFollowAfter = 0.0;  // 目标车道后车：换道后（前车变成 ego）
        if (newFollow != nullptr) {
            aNewFollowNow = IDM::acceleration(*newFollow, newLead, idm);
            aNewFollowAfter = IDM::acceleration(*newFollow, &ego, idm);
        }

        double aOldFollowAfter = 0.0;  // 原车道后车：ego 走后（前车变成 oldLead）
        if (oldFollow != nullptr) {
            aOldFollowAfter = IDM::acceleration(*oldFollow, oldLead, idm);
        }

        // ---------------- 第 4 步：安全准则 ----------------
        // 目标车道后车被逼出的减速度不能超过 bSafe（否则就是在“别车”）
        if (aNewFollowAfter < -mp.bSafe) continue;

        // ---------------- 第 5 步：激励准则 ----------------
        const double ownGain = aEgoNew - aEgoNow;                        // 自己赚了多少
        const double newLaneEffect = aNewFollowAfter - aNewFollowNow;    // 新车道后车亏了多少
        const double oldLaneEffect = aOldFollowAfter - aOldFollowNow;    // 老车道后车赚了多少

        const double incentive = ownGain + mp.politeness * (newLaneEffect + oldLaneEffect);

        // 收益超过阈值才值得换；相等也算不值（避免无意义抖动）
        if (incentive > mp.deltaAth) return target;
    }

    return -1;   // 所有候选车道都没通过，保持原车道
}
