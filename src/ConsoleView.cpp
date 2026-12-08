#include "ConsoleView.h"
#include <iomanip>
#include <iostream>

ConsoleView::ConsoleView(const std::string& csvPath) {
    csv_.open(csvPath);
}

void ConsoleView::render(const Road& road, double time, int step) {
    if (csv_.is_open() && !headerWritten_) {
        csv_ << "time,step,id,lane,x,v,a,gap,lcState\n";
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
        if (csv_.is_open()) {
            csv_ << std::fixed << std::setprecision(3)
                 << time << "," << step << "," << v.id << "," << v.lane << ","
                 << v.x << "," << v.v << "," << v.a << "," << gap << ","
                 << v.stateTag() << "\n";
        }
    }
}

void ConsoleView::close() {
    if (csv_.is_open()) csv_.close();
}
