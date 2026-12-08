// 环境模块（Road / Lane / Vehicle / Scenario）单元测试
// 作者：何玉（任务4 道路环境与数据结构）
//
// 说明：仓库根的 tests/ 目录归任务6（冉琪源）统一管理，
//       本文件放在 tests_env/ 独立目录，避免与其用例冲突；
//       两者最终可由组长在 CMake 中统一注册。
//
// 运行：cmake -S . -B build -DENABLE_ENV_TESTS=ON
//       cmake --build build --config Release
//       build\Release\env_tests_module.exe
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "Road.h"
#include "Lane.h"
#include "Vehicle.h"
#include "Scenario.h"

namespace {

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

bool nearly(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) < eps;
}

void section(const char* title) {
    std::printf("\n== %s ==\n", title);
}

// ---------------------------------------------------------------------------
// 1. 车道索引：插入 / 查询 / 删除的基本正确性
// ---------------------------------------------------------------------------
void testLaneBasic() {
    section("车道索引基础操作");

    Lane lane(0, 3.5);
    const double ka = lane.insertUnique(10.0, 100);
    const double kb = lane.insertUnique(20.0, 101);
    const double kc = lane.insertUnique(30.0, 102);

    check(nearly(ka, 10.0) && nearly(kb, 20.0) && nearly(kc, 30.0),
          "insertUnique 返回实际落库的 key（位置）");
    check(lane.size() == 3, "车道内车辆数为 3");
    check(lane.contains(100) && lane.contains(101) && lane.contains(102),
          "三个车辆 id 均已入索引");

    // 删除中间一辆
    check(lane.eraseById(101), "eraseById 成功删除 id=101");
    check(lane.size() == 2, "删除后车道车辆数为 2");
    check(!lane.contains(101), "删除后反向索引不再含 id=101");
    check(lane.eraseById(101) == false, "重复删除同一 id 返回 false");
}

// ---------------------------------------------------------------------------
// 2. 同位置冲突：多辆车挤在同一 x 上不能互相覆盖
// ---------------------------------------------------------------------------
void testSamePositionConflict() {
    section("同位置 key 冲突");

    Lane lane(0, 3.5);
    lane.insertUnique(50.0, 1);
    lane.insertUnique(50.0, 2);
    lane.insertUnique(50.0, 3);

    check(lane.size() == 3, "同位置插入 3 辆后仍为 3 辆（未被覆盖）");
    check(lane.contains(1) && lane.contains(2) && lane.contains(3), "三辆车均在索引中");

    // 删除中间那辆，另外两辆必须还在
    check(lane.eraseById(2), "可精确删除同位置中的 id=2");
    check(lane.size() == 2, "删除后剩 2 辆");
    check(lane.contains(1) && lane.contains(3), "删除未误伤同位置的其他车辆");
}

// ---------------------------------------------------------------------------
// 3. 前后车查询正确性
// ---------------------------------------------------------------------------
void testNeighborQuery() {
    section("前后车邻居查询");

    Road road(1000.0, 3, 3.5);
    const int a = road.addVehicle(1, 10.0, 20.0, 25.0);
    const int b = road.addVehicle(1, 50.0, 20.0, 25.0);
    const int c = road.addVehicle(1, 90.0, 20.0, 25.0);

    const Vehicle* va = road.get(a);
    const Vehicle* vb = road.get(b);
    const Vehicle* vc = road.get(c);

    // 前车：x 更大者
    check(road.leaderInLane(1, va->x) == vb, "a 的前车是 b");
    check(road.leaderInLane(1, vb->x) == vc, "b 的前车是 c");
    check(road.leaderInLane(1, vc->x) == nullptr, "c 无前车（返回 nullptr）");

    // 后车：x 更小者
    check(road.followerInLane(1, vb->x) == va, "b 的后车是 a");
    check(road.followerInLane(1, vc->x) == vb, "c 的后车是 b");
    check(road.followerInLane(1, va->x) == nullptr, "a 无后车（返回 nullptr）");

    // excludeId：排除自身条目
    check(road.leaderInLane(1, va->x, a) == vb, "excludeId 生效：a 的前车仍是 b");

    // const 版本结果一致
    const Road& constRoad = road;
    check(constRoad.leaderInLane(1, va->x) == vb, "const 版 leaderInLane 结果一致");
    check(constRoad.followerInLane(1, vc->x) == vb, "const 版 followerInLane 结果一致");

    // 不同车道互不干扰
    const int d = road.addVehicle(2, 30.0, 20.0, 25.0);
    check(road.leaderInLane(1, va->x) == vb, "加入其它车道车辆后，a 的前车不变");
    check(road.leaderInLane(2, road.get(d)->x) == nullptr, "车道2 该车无前车");
}

// ---------------------------------------------------------------------------
// 4. 增删后索引一致性（任务书核心验收项）
// ---------------------------------------------------------------------------
void testIndexConsistency() {
    section("增删后索引一致性");

    Road road(1000.0, 3, 3.5);
    for (int i = 0; i < 10; ++i) {
        road.addVehicle(i % 3, 20.0 * i + 5.0, 20.0, 25.0);
    }
    std::string reason;
    check(road.verifyIndexConsistency(&reason), "批量插入后索引一致: " + reason);

    // 删除一半
    for (int id = 0; id < 10; id += 2) road.removeVehicle(id);
    check(road.verifyIndexConsistency(&reason), "删除一半后索引一致: " + reason);
    check(road.vehicles.size() == 5, "删除后车辆表剩 5 辆");

    // 全部删除
    for (int id = 1; id < 10; id += 2) road.removeVehicle(id);
    check(road.verifyIndexConsistency(&reason), "全部删除后索引一致: " + reason);
    check(road.vehicles.empty(), "车辆表已清空");
    for (const Lane& L : road.lanes) {
        check(L.size() == 0, "车道 " + std::to_string(L.index) + " 索引已清空");
    }
}

// ---------------------------------------------------------------------------
// 5. 位置漂移后删除：曾导致悬空 id 的场景
// ---------------------------------------------------------------------------
void testRemoveAfterPositionDrift() {
    section("位置漂移后删除车辆");

    Road road(1000.0, 3, 3.5);
    const int a = road.addVehicle(1, 100.0, 20.0, 25.0);
    const int b = road.addVehicle(1, 200.0, 20.0, 25.0);

    // 模拟一个时间步的积分：车辆前进，索引 key 尚未更新
    road.get(a)->x += 4.0;
    road.get(b)->x += 4.0;

    road.removeVehicle(a);
    check(road.lanes[1].size() == 1, "位置漂移后删除，车道索引剩 1 条（原为 2）");

    std::string reason;
    check(road.verifyIndexConsistency(&reason), "位置漂移后删除无悬空 id: " + reason);

    // 索引中不应再出现已删除的 id
    bool hasGhost = false;
    for (const auto& kv : road.lanes[1].vehiclesByX) {
        if (kv.second == a) hasGhost = true;
    }
    check(!hasGhost, "已删除车辆不再残留在车道索引中");
}

// ---------------------------------------------------------------------------
// 6. 车道越界保护
// ---------------------------------------------------------------------------
void testLaneBounds() {
    section("车道越界保护");

    Road road(1000.0, 3, 3.5);
    check(road.addVehicle(5, 10.0, 20.0, 25.0) == -1, "越界车道 addVehicle 返回 -1");
    check(road.addVehicle(-1, 10.0, 20.0, 25.0) == -1, "负车道号 addVehicle 返回 -1");
    check(road.vehicles.empty(), "越界添加未污染车辆表");

    check(road.leaderInLane(99, 10.0) == nullptr, "越界车道查前车返回 nullptr");
    check(road.followerInLane(99, 10.0) == nullptr, "越界车道查后车返回 nullptr");
}

// ---------------------------------------------------------------------------
// 7. 换道影子索引：挂载与清理
// ---------------------------------------------------------------------------
void testLaneChangeShadowIndex() {
    section("换道影子索引");

    Road road(1000.0, 3, 3.5);
    const int v = road.addVehicle(1, 100.0, 20.0, 25.0);

    Vehicle* veh = road.get(v);
    veh->lcState = LaneChangeState::Changing;
    veh->targetLane = 0;
    road.rebuildLaneIndex();

    check(road.lanes[1].contains(v), "换道中：原车道有影子");
    check(road.lanes[0].contains(v), "换道中：目标车道有影子");

    // 换道完成后状态复位
    veh->lane = 0;
    veh->lcState = LaneChangeState::Keep;
    road.rebuildLaneIndex();

    check(!road.lanes[1].contains(v), "换道完成：原车道影子已清除");
    check(road.lanes[0].contains(v), "换道完成：目标车道保留条目");

    std::string reason;
    check(road.verifyIndexConsistency(&reason), "换道全过程索引一致: " + reason);
}

// ---------------------------------------------------------------------------
// 8. 驶出道路回收
// ---------------------------------------------------------------------------
void testRecycleOutOfBounds() {
    section("驶出道路回收");

    Road road(500.0, 2, 3.5);
    road.addVehicle(0, 100.0, 20.0, 25.0);   // 在路上
    road.addVehicle(0, 495.0, 20.0, 25.0);  // 车尾 490.5 < 500，尚在路内
    road.addVehicle(1, 600.0, 20.0, 25.0);  // 车尾 595.5 > 500，应被回收

    const int removed = road.recycleOutOfBounds();
    check(removed == 1, "回收 1 辆驶出道路的车辆");
    check(road.vehicles.size() == 2, "回收后剩 2 辆");

    std::string reason;
    check(road.verifyIndexConsistency(&reason), "回收后索引一致: " + reason);
}

// ---------------------------------------------------------------------------
// 9. 场景生成：三类场景可一键生成
// ---------------------------------------------------------------------------
void testScenarios() {
    section("三类场景生成");

    // 契约：前三类（任务书要求）必须固定占住 0/1/2，便于 CLI 按序号取场景；
    // 其后可以继续追加联调 / 演示场景（放弃换道、连续超车），不影响这三项。
    check(Scenario::count() >= 4, "场景数量不少于 4（三类必需 + 放弃换道联调场景）");

    // 任务书要求的三类场景必须齐备
    check(Scenario::byIndex(0) == ScenarioKind::FreeFlow &&
          Scenario::byIndex(1) == ScenarioKind::CarFollowing &&
          Scenario::byIndex(2) == ScenarioKind::ForcedLaneChange,
          "自由流 / 跟驰 / 强制换道 三类场景齐备");

    // 演示场景（连续超车）注册在末尾，供 GUI 默认使用
    check(Scenario::byIndex(Scenario::count() - 1) == ScenarioKind::DenseOvertaking,
          "演示场景「连续超车」注册在列表末尾");

    for (int i = 0; i < Scenario::count(); ++i) {
        const ScenarioKind kind = Scenario::byIndex(i);
        Road road(800.0, 3, 3.5);

        const int egoId = Scenario::seed(road, kind);
        check(egoId == 0, std::string("场景「") + Scenario::name(kind) + "」ego id 为 0");
        check(road.ego() != nullptr && road.ego()->isEgo, "ego 标记正确");
        check(!road.vehicles.empty(), "场景已放置车辆");

        std::string reason;
        check(road.verifyIndexConsistency(&reason),
              std::string("场景「") + Scenario::name(kind) + "」索引一致: " + reason);
    }

    // 重复生成同一场景应完全重置，不叠加车辆
    Road road(800.0, 3, 3.5);
    Scenario::seed(road, ScenarioKind::FreeFlow);
    const std::size_t first = road.vehicles.size();
    Scenario::seed(road, ScenarioKind::FreeFlow);
    check(road.vehicles.size() == first, "重复生成场景不叠加车辆");
    check(road.egoId() == 0, "重复生成后 ego 标记仍正确");
}

// ---------------------------------------------------------------------------
// 10. ego 标记随车辆删除而失效
// ---------------------------------------------------------------------------
void testEgoLifetime() {
    section("ego 标记生命周期");

    Road road(800.0, 3, 3.5);
    const int egoId = road.addVehicle(0, 10.0, 20.0, 25.0);
    road.setEgo(egoId);
    check(road.egoId() == egoId, "ego 已标记");

    road.removeVehicle(egoId);
    check(road.egoId() == -1, "ego 被删除后标记失效");
    check(road.ego() == nullptr, "ego 被删除后 ego() 返回 nullptr");
}

}  // namespace

int main() {
    std::printf("环境模块单元测试（Road / Lane / Vehicle / Scenario）\n");

    testLaneBasic();
    testSamePositionConflict();
    testNeighborQuery();
    testIndexConsistency();
    testRemoveAfterPositionDrift();
    testLaneBounds();
    testLaneChangeShadowIndex();
    testRecycleOutOfBounds();
    testScenarios();
    testEgoLifetime();

    std::printf("\n==============================\n");
    std::printf("通过 %d 项，失败 %d 项\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
