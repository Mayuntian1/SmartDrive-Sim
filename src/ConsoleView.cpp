#include "ConsoleView.h"
#include <iomanip>
#include <iostream>

ConsoleView::ConsoleView(const std::string& csvPath) {
    csv_.open(csvPath);
}

void ConsoleView::render(const Road& road, double time, int step) {
    if (csv_.is_open() && !headerWritten_) {
        // #016：末尾追加 4 列，使外部可审计换道决策与横向轨迹
        csv_ << "time,step,id,lane,x,v,a,gap,lcState,"
                "targetLane,desiredSpeed,lcProgress,y\n";
        headerWritten_ = true;
    }

    if (step % 25 == 0) {
        std::cout << "t=" << std::fixed << std::setprecision(1) << time
                  << "s  vehicles=" << road.vehicles.size() << "\n";
    }

    for (const auto& kv : road.vehicles) {
        const Vehicle& v = kv.second;
        const Vehicle* lead = road.leaderInLane(v.lane, v.x, v.id);
        double gap = lead ? (lead->rearX() - v.x) : -1.0;
        // Keep 状态没有"目标车道"，此时按当前车道输出，避免写出过期的 targetLane
        const int targetLane =
            (v.lcState == LaneChangeState::Changing) ? v.targetLane : v.lane;
        if (csv_.is_open()) {
            csv_ << std::fixed << std::setprecision(3)
                 << time << "," << step << "," << v.id << "," << v.lane << ","
                 << v.x << "," << v.v << "," << v.a << "," << gap << ","
                 << v.stateTag() << "," << targetLane << "," << v.desiredSpeed << ","
                 << v.lcProgress << "," << v.y << "\n";
        }
    }
}

void ConsoleView::close() {
    if (csv_.is_open()) csv_.close();
}
