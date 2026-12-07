#pragma once
#include <cmath>
#include <limits>
#include <map>

// 车道：用红黑树 std::map 按车头位置有序存放车辆 id，支持 O(log n) 前后车查询
class Lane {
public:
    int index = 0;
    double width = 3.5;
    std::map<double, int> vehiclesByX;   // key=车头位置 x（同位置冲突时含极小偏移）, value=车辆 id

    Lane() = default;
    Lane(int idx, double w) : index(idx), width(w) {}

    // 插入车辆并保证 key 唯一：同位置已存在时，用 std::nextafter 向 +∞ 做机器级微偏移，
    // 避免同位置多辆车互相覆盖（否则哈希表在、索引里消失，成为无人让行的幽灵车）。
    // 返回实际落库的 key。
    double insertUnique(double x, int id) {
        double key = x;
        while (vehiclesByX.find(key) != vehiclesByX.end())
            key = std::nextafter(key, std::numeric_limits<double>::infinity());
        vehiclesByX.emplace(key, id);
        return key;
    }

    // 按车辆 id 删除 x 附近（含 nextafter 微偏移，容差 1e-6 米）的条目，
    // 不按裸 key 删，防止微偏移后 erase 不到、或误删同位置其他车辆。
    bool erase(double x, int id) {
        auto it = vehiclesByX.lower_bound(x);
        while (it != vehiclesByX.end() && it->first <= x + 1e-6) {
            if (it->second == id) {
                vehiclesByX.erase(it);
                return true;
            }
            ++it;
        }
        return false;
    }
};
