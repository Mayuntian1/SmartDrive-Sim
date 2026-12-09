// 轨迹 CSV 校验器（任务6）
// 只用标准库，逐行检查仿真输出是否自洽；发现问题打印 行号 + 原因，便于定位。
//
// 返回码：0 = 全部通过；1 = 发现数据错误；2 = 文件打不开（ctest 里会被标记为 Skipped）
// 用法：smartdrive_csvcheck data/trajectory.csv
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

const char* kHeader =
    "time,step,id,lane,x,v,a,gap,lcState,targetLane,desiredSpeed,lcProgress,y";
const int kMaxErrors = 20;   // 最多打印 20 条，避免刷屏

// 状态机的合法取值（与 Types.h 的 LaneChangeState 一致）
bool isKnownState(const std::string& s) {
    return s == "Keep" || s == "WantLeft" || s == "WantRight" || s == "Changing" ||
           s == "Abort";
}

struct Row {
    double time = 0.0;
    int step = 0;
    int id = -1;
    int lane = -1;
    double x = 0.0;
    double v = 0.0;
    double a = 0.0;
    double gap = 0.0;
    std::string state;
    // #016 追加的 4 列
    int targetLane = -1;
    double desiredSpeed = 0.0;
    double lcProgress = 0.0;
    double y = 0.0;
};

int g_errors = 0;

void report(int lineNo, const std::string& msg) {
    ++g_errors;
    if (g_errors <= kMaxErrors) {
        std::cout << "[ERROR] line " << lineNo << ": " << msg << "\n";
    }
}

bool toDouble(const std::string& s, double& out) {
    try {
        std::size_t used = 0;
        out = std::stod(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

bool toInt(const std::string& s, int& out) {
    try {
        std::size_t used = 0;
        out = std::stoi(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> parts;
    std::string cell;
    std::istringstream ss(line);
    while (std::getline(ss, cell, ',')) parts.push_back(cell);
    return parts;
}

bool finiteAll(const Row& r) {
    return std::isfinite(r.time) && std::isfinite(r.x) && std::isfinite(r.v) &&
           std::isfinite(r.a) && std::isfinite(r.gap);
}

}  // namespace

int main(int argc, char** argv) {
    const std::string path = (argc > 1) ? argv[1] : "data/trajectory.csv";
    std::ifstream in(path);
    if (!in.is_open()) {
        std::cout << "[SKIP] cannot open " << path << " (run SmartDriveSim first)\n";
        return 2;
    }

    std::string line;
    if (!std::getline(in, line)) {
        std::cout << "[ERROR] empty file\n";
        return 1;
    }
    if (line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);  // 去 BOM
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != kHeader) {
        std::cout << "[ERROR] bad header: " << line << "\n";
        return 1;
    }

    int lineNo = 1;
    int rows = 0;
    int prevStep = -1;
    double prevTime = -1.0;
    std::map<int, int> lastLane;                 // id -> 上一条记录的 lane
    std::map<int, std::string> lastState;        // id -> 上一条记录的状态
    std::map<int, double> lastChange;            // id -> 上一次换道落地时刻（冷却校验）
    std::set<std::pair<int, int>> seenStepId;    // (step, id) 去重
    std::map<std::pair<int, int>, std::vector<Row>> laneRows;  // (step, lane) -> 该步该车道所有车

    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        std::vector<std::string> f = split(line);
        if (f.size() != 13) {
            report(lineNo, "expected 13 fields, got " + std::to_string(f.size()));
            continue;
        }

        Row r;
        const bool ok = toDouble(f[0], r.time) && toInt(f[1], r.step) && toInt(f[2], r.id) &&
                        toInt(f[3], r.lane) && toDouble(f[4], r.x) && toDouble(f[5], r.v) &&
                        toDouble(f[6], r.a) && toDouble(f[7], r.gap) &&
                        toInt(f[9], r.targetLane) && toDouble(f[10], r.desiredSpeed) &&
                        toDouble(f[11], r.lcProgress) && toDouble(f[12], r.y);
        r.state = f[8];
        if (!ok) {
            report(lineNo, "non-numeric field: " + line);
            continue;
        }
        ++rows;

        // 规则 1：不允许 NaN / inf
        if (!finiteAll(r)) report(lineNo, "NaN or inf detected");
        // 规则 2：速度非负、加速度在物理量级内
        if (r.v < 0.0) report(lineNo, "negative speed " + std::to_string(r.v));
        if (std::fabs(r.a) > 100.0) report(lineNo, "unreasonable acceleration " + std::to_string(r.a));
        // 规则 3：id 与 lane 合法
        if (r.id < 0) report(lineNo, "invalid id " + std::to_string(r.id));
        if (r.lane < 0 || r.lane > 2) report(lineNo, "lane out of range " + std::to_string(r.lane));
        // 规则 4：gap 只能是正间距或 -1（表示无前车）
        if (r.gap < -1.0 - 1e-9) report(lineNo, "gap < -1");
        // 规则 5：time 与 step 不得回退
        if (r.time < prevTime - 1e-9) report(lineNo, "time decreases");
        if (r.step < prevStep) report(lineNo, "step decreases");
        prevTime = r.time;
        prevStep = r.step;
        // 规则 6：同一步内同一辆车只能出现一次
        if (!seenStepId.insert({r.step, r.id}).second) {
            report(lineNo, "duplicate row for id " + std::to_string(r.id) +
                               " at step " + std::to_string(r.step));
        }
        // 规则 7：状态机取值合法，且 lane 变化前一条记录必须处于 Changing
        if (!isKnownState(r.state)) report(lineNo, "unknown lcState " + r.state);
        // 规则 7b（#016 新列）：换道进度必须落在 [0,1]；Changing 时目标车道必须不同
        if (r.lcProgress < -1e-9 || r.lcProgress > 1.0 + 1e-9) {
            report(lineNo, "lcProgress out of [0,1] " + std::to_string(r.lcProgress));
        }
        if (r.state == "Changing" && r.targetLane == r.lane) {
            report(lineNo, "Changing but targetLane == lane");
        }
        if (r.targetLane < 0 || r.targetLane > 2) {
            report(lineNo, "targetLane out of range " + std::to_string(r.targetLane));
        }
        if (r.desiredSpeed <= 0.0) {
            report(lineNo, "non-positive desiredSpeed " + std::to_string(r.desiredSpeed));
        }

        auto it = lastLane.find(r.id);
        if (it != lastLane.end() && it->second != r.lane) {
            if (lastState[r.id] != "Changing") {
                report(lineNo, "lane changed without Changing state (id " +
                                   std::to_string(r.id) + ")");
            }
            // 规则 8：换道落地后冷却 3 s，同一辆车两次换道不得过于密集
            auto ct = lastChange.find(r.id);
            if (ct != lastChange.end() && r.time - ct->second < 3.0 - 1e-6) {
                report(lineNo, "lane change within cooldown (id " + std::to_string(r.id) + ")");
            }
            lastChange[r.id] = r.time;
        }
        lastLane[r.id] = r.lane;
        lastState[r.id] = r.state;

        laneRows[{r.step, r.lane}].push_back(r);
    }

    // 规则 9：同一步同一车道内车体不许重叠（车长 4.5 m，留 0.5 m 余量）
    for (auto& kv : laneRows) {
        std::vector<Row>& v = kv.second;
        for (std::size_t i = 1; i < v.size(); ++i) {          // 插入排序，行数很少
            for (std::size_t j = i; j > 0 && v[j - 1].x > v[j].x; --j) {
                std::swap(v[j - 1], v[j]);
            }
        }
        for (std::size_t i = 1; i < v.size(); ++i) {
            if (v[i].x - v[i - 1].x <= 4.0) {
                report(lineNo, "vehicles overlap at step " + std::to_string(kv.first.first) +
                                   " lane " + std::to_string(kv.first.second));
                break;
            }
        }
    }

    std::cout << "rows=" << rows << " lastStep=" << prevStep << " errors=" << g_errors << "\n";
    if (g_errors == 0) std::cout << "CSV OK\n";
    return g_errors == 0 ? 0 : 1;
}