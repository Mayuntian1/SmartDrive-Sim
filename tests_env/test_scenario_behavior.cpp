// 场景行为验证（何玉，任务4）
// 对每个场景跑一段仿真，检查是否触发了该场景应有的关键行为：
//   自由流   —— ego 保持原车道、速度趋于期望速度、无前车约束
//   跟驰     —— ego 保持原车道、速度被前车压低、间距收敛
//   强制换道 —— ego 换到左侧车道(0)
//   放弃换道 —— 初始间隙不足：ego 在 t=0 决策放弃换道
//              （只保证初始决策，之后间隙张开仍会换道，见 Scenario.cpp 的语义说明）
//
// 运行：cmake -S . -B build -DENABLE_ENV_TESTS=ON
//       cmake --build build --config Release
//       build\Release\env_tests_behavior.exe
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "Road.h"
#include "Vehicle.h"
#include "IDM.h"
#include "MOBIL.h"
#include "Scenario.h"

namespace {

struct Track {
    std::vector<int> laneOfEgo;
    std::vector<double> speedOfEgo;
    std::vector<double> gapOfEgo;
};

int g_passed = 0;
int g_failed = 0;

void check(bool cond, const std::string& what) {
    if (cond) {
        ++g_passed;
        std::printf("  [PASS] %s\n", what.c_str());
    } else {
        ++g_failed;
        std::printf("  [FAIL] %s\n", what.c_str());
    }
}

// 用与 Simulation 相同的推进逻辑跑一段仿真，记录 ego 轨迹
Track runScenario(ScenarioKind kind, double seconds) {
    Road road(2000.0, 3, 3.5);
    Scenario::seed(road, kind);

    const IDMParams idmParams;
    const MOBILParams mobilParams;
    const double dt = 0.2;

    Track tr;
    const int egoId = road.egoId();

    for (double t = 0.0; t < seconds; t += dt) {
        // 换道决策
        std::vector<int> ids;
        ids.reserve(road.vehicles.size());
        for (const auto& kv : road.vehicles) ids.push_back(kv.first);

        for (int id : ids) {
            Vehicle* v = road.get(id);
            if (v == nullptr || v->lcState != LaneChangeState::Keep) continue;
            const int target = MOBIL::decide(road, *v, idmParams, mobilParams);
            if (target >= 0) {
                v->targetLane = target;
                v->lcState = LaneChangeState::Changing;
                v->lcProgress = 0.0;
            }
        }

        // 纵向加速度
        for (int id : ids) {
            Vehicle* v = road.get(id);
            if (v == nullptr) continue;
            const Vehicle* lead = road.leaderInLane(v->lane, v->x, id);
            if (v->lcState == LaneChangeState::Changing &&
                v->targetLane >= 0 && v->targetLane < road.laneCount() &&
                v->targetLane != v->lane) {
                const Vehicle* tLead = road.leaderInLane(v->targetLane, v->x, id);
                if (tLead != nullptr && (lead == nullptr || tLead->x < lead->x))
                    lead = tLead;
            }
            v->a = IDM::acceleration(*v, lead, idmParams);
        }

        // 积分推进
        for (int id : ids) {
            Vehicle* v = road.get(id);
            if (v == nullptr) continue;
            v->v = std::max(0.0, v->v + v->a * dt);
            v->x += v->v * dt;
            if (v->lcCooldown > 0.0) v->lcCooldown = std::max(0.0, v->lcCooldown - dt);
            if (v->lcState == LaneChangeState::Changing) {
                v->lcProgress += dt / 2.0;
                if (v->lcProgress >= 1.0) {
                    v->lane = v->targetLane;
                    v->lcState = LaneChangeState::Keep;
                    v->lcProgress = 0.0;
                    v->lcCooldown = 3.0;
                }
            }
        }

        road.recycleOutOfBounds();
        road.rebuildLaneIndex();

        if (const Vehicle* ego = road.get(egoId)) {
            tr.laneOfEgo.push_back(ego->lane);
            tr.speedOfEgo.push_back(ego->v);
            const Vehicle* lead = road.leaderInLane(ego->lane, ego->x, egoId);
            tr.gapOfEgo.push_back(lead ? lead->rearX() - ego->x : -1.0);
        }
    }
    return tr;
}

bool allSameLane(const std::vector<int>& lanes, int lane) {
    for (int l : lanes) if (l != lane) return false;
    return true;
}

double maxOf(const std::vector<double>& v) {
    double m = -1e18;
    for (double x : v) m = std::max(m, x);
    return m;
}

double minOf(const std::vector<double>& v) {
    double m = 1e18;
    for (double x : v) m = std::min(m, x);
    return m;
}

double lastOf(const std::vector<double>& v) {
    return v.empty() ? 0.0 : v.back();
}

// ---------------------------------------------------------------------------

void testFreeFlow() {
    std::printf("\n== 场景「自由流」 ==\n");
    const Track tr = runScenario(ScenarioKind::FreeFlow, 60.0);

    check(allSameLane(tr.laneOfEgo, 1), "ego 全程保持在车道 1，未换道");
    check(lastOf(tr.speedOfEgo) > 24.0,
          "ego 速度趋近期望速度 25（实测 " + std::to_string(lastOf(tr.speedOfEgo)) + "）");
    check(minOf(tr.gapOfEgo) < 0.0, "ego 全程无前车约束（开阔道路）");
}

void testCarFollowing() {
    std::printf("\n== 场景「跟驰」 ==\n");
    const Track tr = runScenario(ScenarioKind::CarFollowing, 80.0);

    check(allSameLane(tr.laneOfEgo, 1), "ego 全程保持在车道 1，未换道（相邻车道间隙不足）");
    check(lastOf(tr.speedOfEgo) < 20.0,
          "ego 速度被前车压低至 20 以下（实测 " + std::to_string(lastOf(tr.speedOfEgo)) + "）");
    check(maxOf(tr.gapOfEgo) > 0.0, "ego 始终有前车约束（存在跟驰对象）");
    check(lastOf(tr.gapOfEgo) > 0.0 && lastOf(tr.gapOfEgo) < 60.0,
          "末态间距收敛在合理区间（实测 " + std::to_string(lastOf(tr.gapOfEgo)) + " m）");
}

void testForcedLaneChange() {
    std::printf("\n== 场景「强制换道」 ==\n");
    const Track tr = runScenario(ScenarioKind::ForcedLaneChange, 60.0);

    bool reachedLane0 = false;
    for (int l : tr.laneOfEgo) if (l == 0) { reachedLane0 = true; break; }
    check(reachedLane0, "ego 换到了左侧车道 0");
    check(tr.laneOfEgo.back() == 0, "ego 最终稳定在车道 0");
}

void testAbortLaneChange() {
    std::printf("\n== 场景「放弃换道」 ==\n");

    // 判据一：初始决策时刻两侧间隙均不足，MOBIL 应返回 -1（不换道）。
    // 这是"场景可复现"的核心指标：换一个环境组（何玉）提供的场景，
    // 换道组（刘明燕）应能立即复现"两侧都插不进去"。
    Road road(2000.0, 3, 3.5);
    Scenario::seed(road, ScenarioKind::AbortLaneChange);

    const IDMParams idmParams;
    const MOBILParams mobilParams;
    const Vehicle* ego = road.get(road.egoId());
    const int target = MOBIL::decide(road, *ego, idmParams, mobilParams);
    check(target == -1, "初始决策：MOBIL 返回 -1（两侧间隙均不足，不换道）");

    // 判据二：左右相邻车道都应存在后车，且 backGap 小于 s0
    const Vehicle* f0 = road.followerInLane(0, ego->x, ego->id);
    const Vehicle* f2 = road.followerInLane(2, ego->x, ego->id);
    check(f0 != nullptr && f2 != nullptr, "左右相邻车道各存在一辆后车");
    if (f0 && f2) {
        const double bg0 = ego->rearX() - f0->x;
        const double bg2 = ego->rearX() - f2->x;
        check(bg0 < idmParams.s0 && bg2 < idmParams.s0,
              "两侧后车间隙均小于 s0=2m（实测 " + std::to_string(bg0) + " / " +
                  std::to_string(bg2) + " m）");
    }
}

}  // namespace

int main() {
    std::printf("场景行为验证（Road / Scenario / IDM / MOBIL 联动）\n");

    testFreeFlow();
    testCarFollowing();
    testForcedLaneChange();
    testAbortLaneChange();

    std::printf("\n==============================\n");
    std::printf("通过 %d 项，失败 %d 项\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
