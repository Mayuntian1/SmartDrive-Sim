// 轨迹独立审计（任务6 · D3 集成回归）
//
// 设计原则：**不链接 smartdrive_core**，只用 CSV 里的数按物理关系反算。
// 单元测试只能证明“我调用的接口行为符合预期”，而审计证明“整条链路跑出来的数自洽”，
// 两者互补：内核改了公式但测试没同步时，审计会先报警。
//
// 覆盖的独立关系（全部来自定义，不来自实现）：
//   A1 gap         = 前车车尾 - 自车车头（同一步、同车道、紧邻）
//   A2 位置积分     x_k = x_{k-1} + v_k * dt
//     速度积分     v_k = v_{k-1} + a_k * dt（v 被 0 截断时跳过）
//   A3 加速度限幅   |a| <= 12 m/s^2（IDM 紧急制动下限）
//   A4 速度非负且不超过场景设定的最高期望车速
//   A5 到达事件     新 id 首次出现时位于起点附近、速度接近 20 m/s、id 单调递增
//   A6 换道时序     Changing 连续 10 步（2 s / dt），落地后车道立即变更，随后冷却 >= 3 s
//   A7 时刻对齐     time = step * dt
//
// 用法：smartdrive_audit [csv 路径]（缺省 data/trajectory.csv）
// 返回码：0 通过 / 1 有不一致 / 2 文件不存在或表头错误（ctest 记为 Skipped）

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr double kDt = 0.2;            // 仿真步长
constexpr double kVehicleLength = 4.5; // 车长（Scenario/Vehicle 默认值）
constexpr double kMaxDecel = 12.0;     // IDM 紧急制动下限
constexpr double kMaxSpeed = 30.0;     // 场景表里最高期望车速 27，留余量
constexpr int kChangeSteps = 10;       // 换道过渡 2 s / 0.2 s
constexpr double kCooldown = 3.0;      // 换道落地冷却

// 数值容差：CSV 只保留 3 位小数，单个数误差 5e-4，组合后放到 3e-3
constexpr double kTol = 3e-3;

int g_errors = 0;
std::vector<std::string> g_report;
const std::size_t kMaxReport = 40;

void fail(const std::string& msg) {
    ++g_errors;
    if (g_report.size() < kMaxReport) g_report.push_back(msg);
}

struct Row {
    double time = 0.0;
    int step = -1;
    int id = -1;
    int lane = -1;
    double x = 0.0, v = 0.0, a = 0.0, gap = 0.0;
    std::string state;
    int line = 0;
};

std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> out;
    std::string cell;
    std::istringstream ss(s);
    while (std::getline(ss, cell, ',')) out.push_back(cell);
    return out;
}

bool parseRow(const std::string& line, Row& r) {
    std::vector<std::string> f = split(line);
    // #016 起表头追加了 targetLane/desiredSpeed/lcProgress/y，这里只要求
    // 至多 13 列、至少 9 列；A1–A7 只用前 9 列的物理量。
    if (f.size() < 9 || f.size() > 13) return false;
    try {
        r.time = std::stod(f[0]);
        r.step = std::stoi(f[1]);
        r.id = std::stoi(f[2]);
        r.lane = std::stoi(f[3]);
        r.x = std::stod(f[4]);
        r.v = std::stod(f[5]);
        r.a = std::stod(f[6]);
        r.gap = std::stod(f[7]);
    } catch (...) {
        return false;
    }
    r.state = f[8];
    return true;
}

std::string fmt(double v) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(3) << v;
    return o.str();
}

}  // namespace

int main(int argc, char** argv) {
    const std::string path = (argc > 1) ? argv[1] : "data/trajectory.csv";
    std::ifstream in(path);
    if (!in) {
        std::cout << "SKIP: 打不开 " << path << "（先运行 SmartDriveSim 生成）\n";
        return 2;
    }

    std::string line;
    if (!std::getline(in, line)) {
        std::cout << "SKIP: 文件为空\n";
        return 2;
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    // 只要求表头前 9 列与既有约定一致；#016 起允许在后面追加列
    const std::string kBaseHeader = "time,step,id,lane,x,v,a,gap,lcState";
    if (line.compare(0, kBaseHeader.size(), kBaseHeader) != 0) {
        std::cout << "表头不符: " << line << "\n";
        return 2;
    }

    std::vector<Row> rows;
    std::map<int, std::vector<std::size_t>> byStep;   // step -> 行下标
    std::map<int, std::vector<std::size_t>> byId;     // id -> 行下标（按文件顺序，即时间顺序）
    int lineNo = 1;

    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        Row r;
        if (!parseRow(line, r)) {
            fail("行 " + std::to_string(lineNo) + " 字段数或格式不对: " + line);
            continue;
        }
        r.line = lineNo;
        const std::size_t idx = rows.size();
        rows.push_back(r);
        byStep[r.step].push_back(idx);
        byId[r.id].push_back(idx);
    }

    if (rows.empty()) {
        std::cout << "SKIP: 没有数据行\n";
        return 2;
    }

    // ---- A3 / A4 / A7 / gap 值域：逐行标量检查 ----
    std::map<int, int> maxIdSeen;   // step -> 该步出现的最大 id（用于 A5 单调性）
    for (const Row& r : rows) {
        if (std::fabs(r.time - r.step * kDt) > 1e-6)
            fail("A7 行 " + std::to_string(r.line) + " time 与 step 不对齐: time=" +
                 fmt(r.time) + " step=" + std::to_string(r.step));
        if (std::fabs(r.a) > kMaxDecel + 1e-6)
            fail("A3 行 " + std::to_string(r.line) + " 加速度越界: a=" + fmt(r.a));
        if (r.v < -1e-9)
            fail("A4 行 " + std::to_string(r.line) + " 速度为负: v=" + fmt(r.v));
        if (r.v > kMaxSpeed)
            fail("A4 行 " + std::to_string(r.line) + " 速度超过场景上限: v=" + fmt(r.v));
        if (r.gap < -1.0 - 1e-9)
            fail("gap 值非法: " + fmt(r.gap) + "（行 " + std::to_string(r.line) + "）");
        if (r.lane < 0 || r.lane > 2)
            fail("车道号越界: " + std::to_string(r.lane) + "（行 " + std::to_string(r.line) + "）");
    }

    // ---- A1：gap 必须等于“前车车尾 - 自车车头” ----
    for (const auto& kv : byStep) {
        std::map<int, std::vector<std::size_t>> perLane;   // lane -> 行下标
        for (std::size_t i : kv.second) perLane[rows[i].lane].push_back(i);

        for (auto& lk : perLane) {
            std::vector<std::size_t>& idx = lk.second;
            std::sort(idx.begin(), idx.end(),
                      [&](std::size_t a, std::size_t b) { return rows[a].x < rows[b].x; });
            for (std::size_t i = 0; i < idx.size(); ++i) {
                const Row& r = rows[idx[i]];
                if (i + 1 == idx.size()) {
                    // 车道内最后一辆车（最靠前）不应有前车
                    if (std::fabs(r.gap + 1.0) > 1e-9)
                        fail("A1 step=" + std::to_string(r.step) + " 车道 " +
                             std::to_string(r.lane) + " 最前车 id=" + std::to_string(r.id) +
                             " 却记录了 gap=" + fmt(r.gap));
                    continue;
                }
                const Row& lead = rows[idx[i + 1]];
                const double expect = lead.x - kVehicleLength - r.x;
                if (std::fabs(r.gap - expect) > kTol)
                    fail("A1 step=" + std::to_string(r.step) + " id=" + std::to_string(r.id) +
                         " gap 与位置差矛盾: csv=" + fmt(r.gap) + " 复算=" + fmt(expect));
            }
        }
    }

    // ---- A2：位置/速度积分一致性（同 id 相邻两行）----
    for (const auto& kv : byId) {
        const std::vector<std::size_t>& idx = kv.second;
        for (std::size_t i = 1; i < idx.size(); ++i) {
            const Row& prev = rows[idx[i - 1]];
            const Row& cur = rows[idx[i]];
            if (cur.step - prev.step != 1) continue;   // 中间被回收过，跳过

            const double expectDx = cur.v * kDt;
            if (std::fabs((cur.x - prev.x) - expectDx) > kTol)
                fail("A2 id=" + std::to_string(cur.id) + " step=" + std::to_string(cur.step) +
                     " 位移与速度不符: 实测=" + fmt(cur.x - prev.x) +
                     " 复算=" + fmt(expectDx));

            // v 在 0 处被截断的情况：a 为负但 v 已经是 0，不是错误
            if (cur.v <= 1e-9 && cur.a < 0.0) continue;
            const double expectDv = cur.a * kDt;
            if (std::fabs((cur.v - prev.v) - expectDv) > kTol)
                fail("A2 id=" + std::to_string(cur.id) + " step=" + std::to_string(cur.step) +
                     " 速度变化与加速度不符: 实测=" + fmt(cur.v - prev.v) +
                     " 复算=" + fmt(expectDv));
        }
    }

    // ---- A5：到达事件（id 首次出现在 step > 0 的行） ----
    int arrivalCount = 0;
    int lastNewId = -1;
    for (const auto& kv : byId) {
        const Row& first = rows[kv.second.front()];
        if (first.step == 0) continue;                 // 初始场景车
        ++arrivalCount;
        if (kv.first <= lastNewId)
            fail("A5 到达车辆 id 未递增: 新 id=" + std::to_string(kv.first) +
                 " 上次=" + std::to_string(lastNewId));
        lastNewId = std::max(lastNewId, kv.first);

        // 起点插入后先做一步积分：x ≈ v * dt，v ≈ 20（被 IDM 修正过一点）
        if (first.x < 0.5 || first.x > 6.0)
            fail("A5 到达车 id=" + std::to_string(kv.first) + " 起点位置异常: x=" + fmt(first.x));
        if (first.v < 10.0 || first.v > 21.0)
            fail("A5 到达车 id=" + std::to_string(kv.first) + " 初始速度异常: v=" + fmt(first.v));
    }

    // ---- A6：换道时序与冷却 ----
    int episodes = 0, incomplete = 0;
    for (const auto& kv : byId) {
        const std::vector<std::size_t>& idx = kv.second;
        std::size_t i = 0;
        while (i < idx.size()) {
            if (rows[idx[i]].state != "Changing") { ++i; continue; }

            const std::size_t begin = i;
            while (i < idx.size() && rows[idx[i]].state == "Changing") ++i;
            const std::size_t len = i - begin;
            ++episodes;

            if (i == idx.size()) {          // 车辆在换道途中被回收/数据结束
                ++incomplete;
                continue;
            }

            const Row& land = rows[idx[i]];
            const Row& startRow = rows[idx[begin]];
            if (static_cast<int>(len) != kChangeSteps)
                fail("A6 id=" + std::to_string(kv.first) + " 换道过渡步数=" +
                     std::to_string(len) + "（应为 " + std::to_string(kChangeSteps) + "）");
            if (land.lane == startRow.lane)
                fail("A6 id=" + std::to_string(kv.first) + " 换道结束但车道未变: lane=" +
                     std::to_string(land.lane));

            // 冷却：本次落地到下一条 Changing 起点的时间间隔
            std::size_t j = i;
            while (j < idx.size() && rows[idx[j]].state != "Changing") ++j;
            if (j < idx.size()) {
                const double gapTime = rows[idx[j]].time - land.time;
                if (gapTime < kCooldown - 1e-6)
                    fail("A6 id=" + std::to_string(kv.first) + " 冷却不足: 两次换道间隔 " +
                         fmt(gapTime) + " s（应 >= 3 s）");
            }
        }
    }

    // ---- 汇总 ----
    const int steps = byStep.rbegin()->first + 1;
    std::cout << "rows=" << rows.size() << " steps=" << steps
              << " vehicles=" << byId.size() << " arrivals=" << arrivalCount
              << " laneChanges=" << episodes;
    if (incomplete) std::cout << "(" << incomplete << " 段中途回收)";
    std::cout << "\n";
    for (const std::string& m : g_report) std::cout << "[FAIL] " << m << "\n";
    if (g_errors == 0) {
        std::cout << "审计通过：A1-A7 全部自洽\n";
        return 0;
    }
    std::cout << "审计发现 " << g_errors << " 项不一致";
    if (static_cast<std::size_t>(g_errors) > g_report.size())
        std::cout << "（仅显示前 " << g_report.size() << " 条）";
    std::cout << "\n";
    return 1;
}