#pragma once
#include <queue>
#include <vector>
#include "Road.h"
#include "IDM.h"
#include "MOBIL.h"
#include "IView.h"
#include "Scenario.h"

struct Event {
    double time = 0.0;
    int type = 0;     // 0=车辆到达
    int lane = 0;
    int retries = 0;  // 入口被占用导致顺延的次数（#012 防护）
    bool operator>(const Event& o) const { return time > o.time; }
};

class Simulation {
public:
    Road road;
    IDMParams idmParams;
    MOBILParams mobilParams;
    double dt = 0.2;  // 仿真步长（秒）
    std::priority_queue<Event, std::vector<Event>, std::greater<Event>> events;

    Simulation(double roadLen, int laneCount, double laneWidth);

    void seedScenario();                 // 初始演示场景（默认即场景A，便于联调切换）
    void seedLaneChangeTrigger();        // 场景A 主动换道：1 号道 → 0 号道
    void seedLaneChangeAbort();          // 场景B 放弃换道：两侧都插不进去
    // 按场景类型一键生成（自由流 / 跟驰 / 强制换道 / 放弃换道）
    void seedScenarioOf(ScenarioKind kind);
    void scheduleArrival(double t, int lane);
    void step(double t);                 // 推进一个时间步
    void run(IView& view, double duration);

    // 因入口被占用、重试耗尽而放弃的到达次数（正常应保持 0；#012 回归用）
    int blockedArrivals() const { return blockedArrivals_; }

private:
    int blockedArrivals_ = 0;
};
