#include <filesystem>
#include <iostream>
#include "Simulation.h"
#include "ConsoleView.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // 控制台按 UTF-8 输出，避免中文乱码
#endif
    std::cout << "SmartDrive-Sim: 智能汽车跟驰与换道仿真\n";

    // 保证输出目录存在（无论从哪个工作目录运行）
    std::filesystem::create_directories("data");

    Simulation sim(800.0, 3, 3.5);
    sim.seedScenario();

    // 到达事件演示：周期从道路起点驶入车辆，验证 step 第①步的「到达事件」（最小时间堆）
    // 与同位置 nextafter 处理（不同车道/同一时刻到车互不覆盖）
    for (double t = 5.0; t < 120.0; t += 6.0)
        sim.scheduleArrival(t, static_cast<int>(t / 6.0) % 3);

    ConsoleView view("data/trajectory.csv");
    sim.run(view, 120.0);
    view.close();

    std::cout << "仿真完成，轨迹已写入 data/trajectory.csv\n";
    return 0;
}
