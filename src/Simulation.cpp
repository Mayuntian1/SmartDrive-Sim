#include "Simulation.h"
#include <algorithm>
#include <cmath>

namespace {
// 换道完成后的冷却时长（秒）：冷却期内 MOBIL 不再决策换道，防止两车道间来回抖动
constexpr double kLaneChangeCooldown = 3.0;
// 到达事件入口被占用时的重试策略（#012）：顺延 1 秒再试，最多 3 次，仍占用则丢弃并计数
constexpr double kArrivalRetryDelay = 1.0;
constexpr int kMaxArrivalRetries = 3;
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
// 场景布局定义集中在 Scenario 模块（环境组维护），此处仅作转发。
void Simulation::seedLaneChangeTrigger() {
    Scenario::seed(road, ScenarioKind::ForcedLaneChange);
}

// 场景B 放弃换道：两侧后车都在快速逼近，间隙不安全
void Simulation::seedLaneChangeAbort() {
    Scenario::seed(road, ScenarioKind::AbortLaneChange);
}

// 按场景类型一键生成：自由流 / 跟驰 / 强制换道 / 放弃换道
void Simulation::seedScenarioOf(ScenarioKind kind) {
    Scenario::seed(road, kind);
}

void Simulation::step(double t) {
    // 1) 处理到期的到达事件（优先队列）
    //    入口区（x < 车长 + 静止间距）已被占用时不能直接放车，否则两车车身会物理重叠
    //    （#012：同刻同车道到达曾产生 gap=-3.99、后车 -12 m/s² 急刹）。此处把事件顺延重试。
    while (!events.empty() && events.top().time <= t + 1e-9) {
        Event e = events.top();
        events.pop();

        const Vehicle* head = road.leaderInLane(e.lane, -1.0);   // 该车道最靠近起点的一辆
        const double entryClearance = Vehicle().length + idmParams.s0;
        if (head != nullptr && head->x < entryClearance) {
            if (e.retries >= kMaxArrivalRetries) {
                ++blockedArrivals_;   // 排队入口始终被占：放弃这次到达并计数，不制造重叠
                continue;
            }
            e.retries += 1;
            e.time = t + kArrivalRetryDelay;
            events.push(e);
            continue;
        }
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
            v->targetLane < road.laneCount() &&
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
    //    回收逻辑由 Road 提供（环境组维护），按 id 精确摘除，不会残留悬空 id
    road.recycleOutOfBounds();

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
