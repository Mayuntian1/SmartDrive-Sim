#pragma once
#include <map>

// 车道：用红黑树 std::map 按车头位置有序存放车辆 id，支持 O(log n) 前后车查询
class Lane {
public:
    int index = 0;
    double width = 3.5;
    std::map<double, int> vehiclesByX;   // key=车头位置 x, value=车辆 id

    Lane() = default;
    Lane(int idx, double w) : index(idx), width(w) {}

    void insert(double x, int id) { vehiclesByX[x] = id; }
    void erase(double x) { vehiclesByX.erase(x); }
};
