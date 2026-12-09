// SmartDrive-Sim 内核单元测试
// 设计：零第三方依赖，assert 风格 + 计数宏，失败时打印 文件:行号 与表达式，便于定位。
// 运行：ctest --test-dir build -C Release --output-on-failure
//       或直接执行 build/Release/smartdrive_tests.exe
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "Road.h"
#include "IDM.h"
#include "MOBIL.h"
#include "Simulation.h"

// ---------------- 极简测试框架 ----------------
static int g_pass = 0;
static int g_fail = 0;
static int g_xfail = 0;
static int g_xpass = 0;

// 布尔断言：条件不成立时输出表达式原文
#define CHECK(cond)                                                           \
    do {                                                                      \
        if (cond) {                                                           \
            ++g_pass;                                                         \
        } else {                                                              \
            ++g_fail;                                                         \
            std::printf("[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #cond);     \
        }                                                                     \
    } while (0)

// 浮点断言：|actual - expect| <= eps，失败时打印两个数值，方便看差多少
#define CHECK_NEAR(actual, expect, eps)                                       \
    do {                                                                      \
        const double _a = (actual);                                           \
        const double _e = (expect);                                           \
        if (std::fabs(_a - _e) <= (eps)) {                                    \
            ++g_pass;                                                         \
        } else {                                                              \
            ++g_fail;                                                         \
            std::printf("[FAIL] %s:%d  |%.6f - %.6f| > %.6f\n", __FILE__,     \
                        __LINE__, _a, _e, static_cast<double>(eps));          \
        }                                                                     \
    } while (0)

// 已知限制断言：条件不成立不记为失败（对应实现还在别人的分支上），
// 一旦成立就打印 XPASS，提示把这条改成正式的 CHECK。
#define CHECK_XFAIL(cond, note)                                               \
    do {                                                                      \
        if (!(cond)) {                                                        \
            ++g_xfail;                                                        \
            std::printf("[XFAIL] %s:%d  %s (%s)\n", __FILE__, __LINE__,       \
                        #cond, note);                                         \
        } else {                                                              \
            ++g_xpass;                                                        \
            std::printf("[XPASS] %s:%d  %s (限制已解除，请改为 CHECK)\n",     \
                        __FILE__, __LINE__, #cond);                           \
        }                                                                     \
    } while (0)

// ---------------- 用例 1：IDM 开阔道路 ----------------
// 没有前车时只保留自由项：静止车以最大加速度起步，达到期望速度后不再加速。
static void testIdmFreeRoad() {
    IDMParams p;

    Vehicle stopped(0, 0, 0.0, 0.0, 30.0);   // v=0, v0=30
    CHECK_NEAR(IDM::acceleration(stopped, nullptr, p), p.a, 1e-9);

    Vehicle cruise(1, 0, 0.0, 30.0, 30.0);   // v=v0
    CHECK_NEAR(IDM::acceleration(cruise, nullptr, p), 0.0, 1e-9);
}

// ---------------- 用例 2：IDM 遇到慢前车必须减速 ----------------
// 间距 15.5 m、自车比前车快 10 m/s，制动项占主导，加速度必须为负。
static void testIdmBrakesForSlowLeader() {
    IDMParams p;
    Vehicle ego(0, 0, 10.0, 20.0, 25.0);
    Vehicle leader(1, 0, 30.0, 10.0, 15.0);
    CHECK(IDM::acceleration(ego, &leader, p) < 0.0);
}

// ---------------- 用例 3：跟驰收敛、不碰撞、无负速度 ----------------
// 单车道跑 60 s：自车从 20 m/s 追 15 m/s 的前车，
// 期望全程不追尾、速度收敛到前车车速、间距稳定在动态平衡值附近。
static void testFollowingConverges() {
    Simulation sim(3000.0, 1, 3.5);
    const int egoId = sim.road.addVehicle(0, 10.0, 20.0, 30.0);
    sim.road.addVehicle(0, 120.0, 15.0, 15.0);

    double minGap = 1e9;
    bool negativeSpeed = false;
    for (int s = 0; s < 300; ++s) {          // 300 步 × 0.2 s = 60 s
        sim.step(s * sim.dt);
        for (const auto& kv : sim.road.vehicles) {
            const Vehicle& v = kv.second;
            if (v.v < 0.0) negativeSpeed = true;
            const Vehicle* lead = sim.road.leaderInLane(v.lane, v.x);
            if (lead != nullptr) {
                minGap = std::min(minGap, lead->rearX() - v.x);
            }
        }
    }

    CHECK(!negativeSpeed);                   // 速度不允许积分为负
    CHECK(minGap > 0.0);                     // 全程不追尾

    const Vehicle* ego = sim.road.get(egoId);
    CHECK(ego != nullptr);
    if (ego != nullptr) {
        CHECK_NEAR(ego->v, 15.0, 1.5);       // 收敛到前车车速
        const Vehicle* lead = sim.road.leaderInLane(ego->lane, ego->x);
        CHECK(lead != nullptr);
        if (lead != nullptr) {
            const double gap = lead->rearX() - ego->x;
            CHECK(gap > 15.0 && gap < 45.0); // 稳定在 s0 + v·T 附近（实测约 25.3 m）
        }
    }
}

// ---------------- 用例 4：MOBIL 目标车道空 -> 应该换道 ----------------
// 本车道有慢前车，左车道无车，按“先左后右”候选顺序应返回 0 号车道。
static void testMobilChangesWhenSafe() {
    Road road(500.0, 3, 3.5);
    const int egoId = road.addVehicle(1, 50.0, 20.0, 25.0);
    road.addVehicle(1, 100.0, 10.0, 14.0);

    const int target = MOBIL::decide(road, *road.get(egoId), IDMParams{}, MOBILParams{});
    CHECK(target == 0);
}

// ---------------- 用例 5：MOBIL 两侧都不安全 -> 放弃换道 ----------------
// 左右车道后车都贴得过近，任何一侧都不满足安全间隙，必须返回 -1。
static void testMobilRejectsUnsafe() {
    Road road(500.0, 3, 3.5);
    const int egoId = road.addVehicle(1, 50.0, 20.0, 25.0);
    road.addVehicle(1, 100.0, 10.0, 14.0);
    road.addVehicle(0, 44.0, 30.0, 30.0);    // 左后车 1.5 m 内贴身
    road.addVehicle(2, 44.0, 30.0, 30.0);    // 右后车同样贴身

    const int target = MOBIL::decide(road, *road.get(egoId), IDMParams{}, MOBILParams{});
    CHECK(target == -1);
}

// ---------------- 用例 6：MOBIL 安全准则 bSafe（当前是已知限制） ----------------
// 左右车道各有一辆位于 25.5 m 后方、35 m/s 逼近的后车：基线只看“间距 > s0”，
// 会误判为安全并换道；按 MOBIL 安全准则，自车切入后该后车的预测减速度约 -98 m/s²，
// 远低于 -bSafe(-4)，正确结果应是放弃换道（返回 -1）。
// 等 feat/lane-change 合并后这条会自动变成 XPASS，届时把 CHECK_XFAIL 改成 CHECK。
static void testMobilRejectsBsafeViolation() {
    Road road(500.0, 3, 3.5);
    const int egoId = road.addVehicle(1, 50.0, 20.0, 25.0);
    road.addVehicle(1, 100.0, 10.0, 14.0);
    road.addVehicle(0, 20.0, 35.0, 35.0);
    road.addVehicle(2, 20.0, 35.0, 35.0);

    const int target = MOBIL::decide(road, *road.get(egoId), IDMParams{}, MOBILParams{});
    CHECK_XFAIL(target == -1, "MOBIL 升级前基线会误判为可换道");
}

// ---------------- 用例 7：Road 增删后前后车查询正确 ----------------
// 三辆车 10/50/90 m，删掉中间车后，第一辆车的前车应直接变成第三辆。
static void testRoadIndexAfterRemove() {
    Road road(500.0, 2, 3.5);
    road.addVehicle(0, 10.0, 10.0, 20.0);
    const int b = road.addVehicle(0, 50.0, 10.0, 20.0);
    const int c = road.addVehicle(0, 90.0, 10.0, 20.0);
    CHECK(road.vehicles.size() == 3u);

    Vehicle* leadOfFirst = road.leaderInLane(0, 10.0);
    CHECK(leadOfFirst != nullptr && leadOfFirst->id == b);
    Vehicle* followOfLast = road.followerInLane(0, 90.0);
    CHECK(followOfLast != nullptr && followOfLast->id == b);

    road.removeVehicle(b);
    CHECK(road.vehicles.size() == 2u);
    CHECK(road.get(b) == nullptr);

    leadOfFirst = road.leaderInLane(0, 10.0);
    CHECK(leadOfFirst != nullptr && leadOfFirst->id == c);
    followOfLast = road.followerInLane(0, 90.0);
    CHECK(followOfLast != nullptr && followOfLast->id != b);

    CHECK(road.leaderInLane(0, 90.0) == nullptr);     // 最前车无前车
    CHECK(road.followerInLane(0, 10.0) == nullptr);   // 最后车无后车
}

// ---------------- 用例 8：仿真若干步后车道索引与车辆表一致 ----------------
// 每步核对：map 中的条目数、位置、车道号，必须与 unordered_map 完全对应。
static void testLaneIndexConsistent() {
    Simulation sim(800.0, 3, 3.5);
    sim.seedScenario();

    bool consistent = true;
    for (int s = 0; s < 100; ++s) {
        sim.step(s * sim.dt);
        for (std::size_t li = 0; li < sim.road.lanes.size(); ++li) {
            int inLane = 0;
            for (const auto& kv : sim.road.lanes[li].vehiclesByX) {
                ++inLane;
                const Vehicle* v = sim.road.get(kv.second);
                if (v == nullptr || v->lane != static_cast<int>(li) ||
                    std::fabs(v->x - kv.first) > 1e-6) {
                    consistent = false;
                }
            }
            int expect = 0;
            for (const auto& kv : sim.road.vehicles) {
                if (kv.second.lane == static_cast<int>(li)) ++expect;
            }
            if (inLane != expect) consistent = false;
        }
    }
    CHECK(consistent);
}

int main() {
    std::printf("SmartDrive-Sim unit tests\n");
    testIdmFreeRoad();
    testIdmBrakesForSlowLeader();
    testFollowingConverges();
    testMobilChangesWhenSafe();
    testMobilRejectsUnsafe();
    testMobilRejectsBsafeViolation();
    testRoadIndexAfterRemove();
    testLaneIndexConsistent();

    std::printf("=== %d passed, %d failed, %d xfail, %d xpass ===\n", g_pass, g_fail,
                g_xfail, g_xpass);
    return g_fail == 0 ? 0 : 1;
}