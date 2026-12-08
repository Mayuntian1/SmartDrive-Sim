#include "Simulation.h"
#include <algorithm>
#include <cmath>

namespace {
// 换道完成后的冷却时长（秒）：冷却期内 MOBIL 不再决策换道，防止两车道间来回抖动
constexpr double kLaneChangeCooldown = 3.0;
}  // namespace

Simulation::Simulation(double roadLen, int laneCount, double laneWidth)
    : road(roadLen, laneCount, laneWidth) {}

void Simulation::scheduleArrival(double t, int lane) {
    events.push(Event{t, 0, lane});
}

void Simulation::seedScenario() {
    // 默认演示即"主动换道"场景；联调"放弃换道"时把下一行换成 seedLaneChangeAbort()
    seedLaneChangeTrigger();
}

// 场景A 主动换道（固定参数，车长按默认 4.5）
void Simulation::seedLaneChangeTrigger() {
    road.addVehicle(1, 10.0, 20.0, 25.0);   // ego
    road.addVehicle(1, 60.0, 12.0, 14.0);   // 同车道慢前车，逼 ego 换道
    road.addVehicle(0, 40.0, 22.0, 24.0);   // 左道前车
}

// 场景B 放弃换道：两侧后车都在快速逼近，间隙不安全
void Simulation::seedLaneChangeAbort() {
    road.addVehicle(1, 30.0, 20.0, 25.0);   // ego
    road.addVehicle(1, 70.0, 12.0, 14.0);   // 同车道慢前车
    road.addVehicle(0, 15.0, 28.0, 30.0);   // 左道后车
    road.addVehicle(0, 250.0, 22.0, 24.0);  // 左道前车
    road.addVehicle(2, 5.0, 25.0, 28.0);    // 右道后车
}

void Simulation::step(double t) {
    // 1) 处理到期的到达事件（优先队列）；同位置连发多车由 Lane::insertUnique 保证不丢车
    while (!events.empty() && events.top().time <= t + 1e-9) {
        Event e = events.top();
        events.pop();
        road.addVehicle(e.lane, 0.0, 20.0, 24.0);
    }

    // 取 id 快照，避免遍历中修改容器
    std::vector<int> ids;
    ids.reserve(road.vehicles.size());
    for (const auto& kv : road.vehicles) ids.push_back(kv.first);

    // 2) 换道决策
    for (int id : ids) {
        Vehicle* v = road.get(id);
        if (v == nullptr || v->lcState != LaneChangeState::Keep) continue;
        int target = MOBIL::decide(road, *v, idmParams, mobilParams);
        if (target >= 0) {
            v->targetLane = target;
            v->lcState = LaneChangeState::Changing;
            v->lcProgress = 0.0;
        }
    }

    // 3) 纵向：IDM 计算加速度
    for (int id : ids) {
        Vehicle* v = road.get(id);
        if (v == nullptr) continue;
        const Vehicle* lead = road.leaderInLane(v->lane, v->x, id);

        // 换道过渡中同时受目标车道前车约束，取两者中更近者，
        // 避免 2 秒影子期内只盯原车道慢前车而与目标车道前车重叠
        if (v->lcState == LaneChangeState::Changing &&
            v->targetLane >= 0 &&
            v->targetLane < static_cast<int>(road.lanes.size()) &&
            v->targetLane != v->lane) {
            const Vehicle* tLead = road.leaderInLane(v->targetLane, v->x, id);
            if (tLead != nullptr && (lead == nullptr || tLead->x < lead->x))
                lead = tLead;
        }
        v->a = IDM::acceleration(*v, lead, idmParams);
    }

    // 4) 积分更新速度/位置，推进换道与冷却
    for (int id : ids) {
        Vehicle* v = road.get(id);
        if (v == nullptr) continue;
        v->v = std::max(0.0, v->v + v->a * dt);
        v->x += v->v * dt;

        if (v->lcCooldown > 0.0)
            v->lcCooldown = std::max(0.0, v->lcCooldown - dt);

        if (v->lcState == LaneChangeState::Changing) {
            v->lcProgress += dt / 2.0;   // 换道约 2 秒完成
            if (v->lcProgress >= 1.0) {
                v->lane = v->targetLane;
                v->lcState = LaneChangeState::Keep;
                v->lcProgress = 0.0;
                v->lcCooldown = kLaneChangeCooldown;   // 落地后进入冷却
            }
        }
    }

    // 5) 移除驶出道路的车辆（换道中会同时清掉两条车道索引）
    for (int id : ids) {
        Vehicle* v = road.get(id);
        if (v != nullptr && v->rearX() > road.length) road.removeVehicle(id);
    }

    road.rebuildLaneIndex();
}

void Simulation::run(IView& view, double duration) {
    int steps = static_cast<int>(duration / dt);
    double t = 0.0;
    for (int s = 0; s < steps; ++s) {
        step(t);
        view.render(road, t, s);
        t += dt;
    }
}
