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

    ConsoleView view("data/trajectory.csv");
    sim.run(view, 120.0);
    view.close();

    std::cout << "仿真完成，轨迹已写入 data/trajectory.csv\n";
    return 0;
}
