#pragma once
#include <queue>
#include <vector>
#include "Road.h"
#include "IDM.h"
#include "MOBIL.h"
#include "IView.h"

struct Event {
    double time = 0.0;
    int type = 0;     // 0=车辆到达
    int lane = 0;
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

    void seedScenario();                 // 初始演示场景
    void scheduleArrival(double t, int lane);
    void step(double t);                 // 推进一个时间步
    void run(IView& view, double duration);
};
