#include "Scenario.h"

#include <array>

namespace {

// 一辆车的初始状态描述
struct CarSpec {
    int lane;
    double x;            // 车头位置（米）
    double v;            // 初速度（米/秒）
    double desiredSpeed; // 期望速度 v0（米/秒）
};

// ---------------------------------------------------------------------------
// 演示场景：连续超车（GUI 默认）
//   ego 所在车道 1 密集布置 7 辆慢车（v=12~13），超车道 0 保持空旷，
//   ego 一次并入车道 0 后连续超越多辆慢车；车道 2 为正常环境车流。
//   本场景只为界面观感，不参与 tests_env 的行为断言。
// ---------------------------------------------------------------------------
constexpr std::array<CarSpec, 16> kDenseOvertaking = {{
    {1,  10.0, 20.0, 25.0},   // ego（第一个加入，id=0）
    {1,  60.0, 12.0, 12.0},
    {2, 100.0, 22.0, 22.0},
    {1, 135.0, 12.0, 12.0},
    {2, 170.0, 23.0, 23.0},
    {1, 210.0, 13.0, 13.0},
    {2, 250.0, 22.0, 22.0},
    {1, 285.0, 12.0, 12.0},
    {2, 320.0, 23.0, 23.0},
    {1, 360.0, 13.0, 13.0},
    {2, 400.0, 22.0, 22.0},
    {1, 450.0, 12.0, 12.0},
    {2, 490.0, 23.0, 23.0},
    {1, 550.0, 13.0, 13.0},
    {0, 760.0, 26.0, 26.0},
    {2, 640.0, 22.0, 22.0},
}};

// ---------------------------------------------------------------------------
// 场景一：自由流
//   车辆稀疏、间距大、各自按期望速度巡航，ego 前后均无约束，
//   用于验证"开阔道路"下 IDM 只保留自由项、加速度收敛到期望速度。
//   车道 1 仅 ego 一辆，前后车查询均返回 nullptr。
// ---------------------------------------------------------------------------
constexpr std::array<CarSpec, 4> kFreeFlow = {{
    {1,  10.0, 22.0, 25.0},   // ego：中间车道
    {0, 120.0, 24.0, 26.0},   // 左道远车
    {2, 260.0, 23.0, 25.0},   // 右道远车
    {0, 520.0, 26.0, 27.0},   // 更远的左道车
}};

// ---------------------------------------------------------------------------
// 场景二：跟驰
//   ego 同车道前方有一辆慢车（v=12，v0=12），ego 必须减速跟随；
//   相邻两车道各放一辆慢车堵在 ego 前方，使 MOBIL 判定"无处可换"，
//   从而凸显纯纵向跟驰行为。
//
//   跟驰验算（ego 位置 x=10，初速 14m/s，期望 14m/s）：
//     同车道前车 x=70 -> 车头间距 70-4.5-10 = 55.5m
//     期望间距 s0+v*T = 2+14*1.5 = 23m
//     ego 期望速度 14 = 前车期望速度 12 略高 -> 缓慢拉近后稳定跟随，
//     不会反超前车（反超后前车变成后车，场景会失去跟驰语义）。
//
//   换道阻断验算（基线 MOBIL 判据：frontGap > needGap 且 backGap > s0）：
//     对车道0 与车道2，前车均置于 x=30：
//       frontGap = 30-4.5-10 = 15.5m
//       needGap  = s0 + ego.v*T，ego 速度全程 >= 12m/s
//                 -> needGap >= 2+12*1.5 = 20m
//       15.5m < 20m -> 间隙不足，两个相邻车道都不可换，ego 全程保持车道1。
//   实测（tests_env/test_scenario_behavior.cpp）：
//     120s 仿真内 ego 始终在车道1，末速度 12.0m/s，末态车头间距约 29.5m，
//     间距向 s0+v*T 收敛，跟驰特征明确。
// ---------------------------------------------------------------------------
constexpr std::array<CarSpec, 5> kCarFollowing = {{
    {1,  10.0, 14.0, 14.0},   // ego
    {1,  70.0, 12.0, 12.0},   // 同车道慢前车
    {0,  30.0, 12.0, 12.0},   // 左道慢车：堵在 ego 前方，阻断左道换道
    {2,  30.0, 12.0, 12.0},   // 右道慢车：堵在 ego 前方，阻断右道换道
    {2, 300.0, 24.0, 25.0},   // 右道远处车
}};

// ---------------------------------------------------------------------------
// 场景三：强制换道
//   ego（车道1）前方 70m 处有一辆慢车（v=12），逼得 ego 减速；
//   左侧车道0 只在远处有一辆车，中间留出大片空隙，换道间隙安全，
//   ego 得以换道到车道0 绕过慢车。
//
//   换道间隙验算（ego 位置 x=10，初速 20m/s）：
//     目标车道0 前车 x=210 -> frontGap = 210-4.5-10 = 195.5m > needGap(32m) 安全
//     目标车道0 无后车     -> backGap  = 1e9m          > s0(2m)       安全
//   右道2 也有远车、同样安全；但 MOBIL 按 {左, 右} 顺序优先尝试左道，
//   故 ego 换向车道0（左侧超车道），与场景命名一致。
// ---------------------------------------------------------------------------
constexpr std::array<CarSpec, 4> kForcedLaneChange = {{
    {1,  10.0, 20.0, 25.0},   // ego：中间车道
    {1,  80.0, 12.0, 14.0},   // 同车道慢前车，逼 ego 减速
    {0, 210.0, 23.0, 25.0},   // 目标车道前车（远处，留出插入间隙）
    {2, 400.0, 24.0, 25.0},   // 右道远处车
}};

// ---------------------------------------------------------------------------
// 场景四：初始间隙不足（原「放弃换道」，换道组 MOBIL 联调用）
//   ego 前方有一辆略慢的车（v=18 < ego 的 20），构成换道动机；
//   但左右相邻车道各有一辆紧贴 ego 后方的慢车，间隙不安全，故 t=0 决策放弃换道。
//
//   初始决策验算（ego x=30，初速 20m/s；needGap = 2+20*1.5 = 32m，s0 = 2m）：
//     车道0 后车 x=25 -> backGap = (30-4.5) - 25 = 0.5m < s0(2m) -> 间隙不足
//     车道2 后车 x=25 -> 同上 -> 间隙不足
//   故完整 MOBIL 对两个相邻车道在 t=0 都返回 -1，ego 保持原车道。
//
//   ⚠ 语义边界：本场景只保证「t=0 那一次决策返回 -1」。
//     实跑（dt=0.2s，60s）ego 约 9.5s 会决策换道、11.6s 落地——
//     因为 ego 在慢车后减速、两侧后车随即被拉开，间隙迟早张开。
//     静态初始布局无法长期维持"插不进去"：实测 5 组替代参数
//     （后车 25m 的 v=18/20/22、两侧并行 v=20/22）都在 60s 内换道 1 次。
//     因此显示名改为「初始间隙不足」，测试也只断言初始决策。
// ---------------------------------------------------------------------------
constexpr std::array<CarSpec, 5> kAbortLaneChange = {{
    {1,  30.0, 20.0, 25.0},   // ego
    {1,  80.0, 18.0, 20.0},   // 同车道略慢前车，构成换道动机
    {0,  25.0, 18.0, 18.0},   // 左道后车：紧贴 ego 后方，堵住左道间隙
    {0, 250.0, 22.0, 24.0},   // 左道前车
    {2,  25.0, 18.0, 18.0},   // 右道后车：紧贴 ego 后方，堵住右道间隙
}};

template <std::size_t N>
int seedWith(Road& road, const std::array<CarSpec, N>& specs) {
    road.clear();
    int egoId = -1;
    for (const CarSpec& s : specs) {
        const int id = road.addVehicle(s.lane, s.x, s.v, s.desiredSpeed);
        if (id < 0) return -1;          // 车道越界等异常
        if (egoId < 0) egoId = id;      // 第一辆车即 ego
    }
    if (egoId >= 0) road.setEgo(egoId);
    return egoId;
}

}  // namespace

namespace Scenario {

const char* name(ScenarioKind kind) {
    switch (kind) {
        case ScenarioKind::FreeFlow:         return "自由流";
        case ScenarioKind::CarFollowing:     return "跟驰";
        case ScenarioKind::ForcedLaneChange: return "强制换道";
        case ScenarioKind::AbortLaneChange:  return "初始间隙不足";
        case ScenarioKind::DenseOvertaking:  return "连续超车";
    }
    return "未知";
}

int count() { return 5; }

ScenarioKind byIndex(int index) {
    switch (index) {
        case 0:  return ScenarioKind::FreeFlow;
        case 1:  return ScenarioKind::CarFollowing;
        case 2:  return ScenarioKind::ForcedLaneChange;
        case 3:  return ScenarioKind::AbortLaneChange;
        case 4:  return ScenarioKind::DenseOvertaking;
        default: return ScenarioKind::FreeFlow;
    }
}

int seed(Road& road, ScenarioKind kind) {
    switch (kind) {
        case ScenarioKind::FreeFlow:         return seedWith(road, kFreeFlow);
        case ScenarioKind::CarFollowing:     return seedWith(road, kCarFollowing);
        case ScenarioKind::ForcedLaneChange: return seedWith(road, kForcedLaneChange);
        case ScenarioKind::AbortLaneChange:  return seedWith(road, kAbortLaneChange);
        case ScenarioKind::DenseOvertaking:  return seedWith(road, kDenseOvertaking);
    }
    return -1;
}

}  // namespace Scenario
