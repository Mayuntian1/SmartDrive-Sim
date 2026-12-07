#include "Simulation.h"
#include <algorithm>
#include <cmath>

Simulation::Simulation(double roadLen, int laneCount, double laneWidth)
    : road(roadLen, laneCount, laneWidth) {}

void Simulation::scheduleArrival(double t, int lane) {
    events.push(Event{t, 0, lane});
}

void Simulation::seedScenario() {
    // id=0 即唯一的“智能车”（ego），位于中间车道
    road.addVehicle(1, 10.0, 20.0, 25.0);
    // 同车道慢前车，用于触发换道
    road.addVehicle(1, 60.0, 12.0, 14.0);
    // 周围环境车辆
    road.addVehicle(0, 40.0, 22.0, 24.0);
    road.addVehicle(2, 90.0, 24.0, 27.0);
    road.addVehicle(2, 150.0, 20.0, 26.0);
    road.addVehicle(0, 180.0, 23.0, 25.0);
}

void Simulation::step(double t) {
    // 1) 处理到期的到达事件（优先队列）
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
        // 换道中按目标车道找前车：提前适配将驶入的间隙，避免“假留在原车道”
        int followLane = (v->lcState == LaneChangeState::Changing)
                             ? v->targetLane
                             : v->lane;
        const Vehicle* lead = road.leaderInLane(followLane, v->x);
        v->a = IDM::acceleration(*v, lead, idmParams);
    }

    // 4) 积分更新速度/位置，并推进换道
    for (int id : ids) {
        Vehicle* v = road.get(id);
        if (v == nullptr) continue;
        v->v = std::max(0.0, v->v + v->a * dt);
        v->x += v->v * dt;

        if (v->lcState == LaneChangeState::Changing) {
            v->lcProgress += dt / 2.0;   // 换道约 2 秒完成
            if (v->lcProgress >= 1.0) {
                v->lane = v->targetLane;
                v->lcState = LaneChangeState::Keep;
                v->lcProgress = 0.0;
            }
        }
    }

    // 5) 移除驶出道路的车辆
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
