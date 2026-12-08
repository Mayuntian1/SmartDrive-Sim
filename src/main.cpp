#include <filesystem>
#include <iostream>
#include "Simulation.h"
#include "ConsoleView.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

// 双击运行时 Windows 会为本进程单独开一个控制台（控制台里只有它自己），
// 仿真只要几十毫秒就跑完，窗口会一闪而过，看起来像"没运行"。
// 这里只在"独占控制台"的情况下暂停等回车；在终端里运行（控制台里还有父进程）
// 或设置了环境变量 SMARTDRIVE_NO_PAUSE 时不暂停，避免卡住脚本与 CI。
void pauseIfOwnConsole() {
#ifdef _WIN32
    wchar_t flag[2] = {0, 0};
    if (GetEnvironmentVariableW(L"SMARTDRIVE_NO_PAUSE", flag, 2) > 0) return;
    DWORD pids[2] = {0, 0};
    const DWORD count = GetConsoleProcessList(pids, 2);
    if (count == 1) {
        std::cout << "\n按回车键退出..." << std::flush;
        std::cin.get();
    }
#endif
}

}  // namespace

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

    const std::filesystem::path csv = std::filesystem::absolute("data/trajectory.csv");
    std::cout << "仿真完成，轨迹已写入 " << csv.u8string() << "\n";

    pauseIfOwnConsole();
    return 0;
}
