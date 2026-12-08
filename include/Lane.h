#pragma once
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <unordered_map>

// 车道：用红黑树 std::map 按车头位置有序存放车辆 id，支持 O(log n) 前后车查询。
//
// 数据结构选型说明（实验报告用）：
//   * std::map<double,int>（红黑树）—— key 为车头位置 x，保证同车道车辆严格有序。
//     查前车用 upper_bound(x)、查后车用 lower_bound(x) 后回退，均为 O(log n)；
//     相比 vector + 线性扫描 O(n)，在密集车流下优势明显，且插入/删除不触发元素搬移。
//   * std::unordered_map<int,double>（哈希表）—— 反向索引，key 为车辆 id，
//     value 为该车在红黑树中实际落库的 key。用途是"按 id 精确摘除节点"：
//     车辆在时间步内会积分前进，位置漂移后已无法按 x 反查回原 key，
//     若只靠位置删除就会残留指向已删车辆的悬空 id。哈希表把定位降到平均 O(1)，
//     再由红黑树 O(log n) 摘除，整体仍是 O(log n)。
class Lane {
public:
    int index = 0;
    double width = 3.5;
    std::map<double, int> vehiclesByX;   // key=车头位置 x（同位置冲突时含极小偏移）, value=车辆 id

    Lane() = default;
    Lane(int idx, double w) : index(idx), width(w) {}

    // 插入车辆并保证 key 唯一：同位置已存在时，用 std::nextafter 向 +∞ 做机器级微偏移，
    // 避免同位置多辆车互相覆盖（否则哈希表在、索引里消失，成为无人让行的幽灵车）。
    // 重复插入同一 id 时先摘除旧条目，保证两个索引始终一一对应。
    // 返回实际落库的 key。
    double insertUnique(double x, int id) {
        eraseById(id);   // 幂等：同一 id 重复插入时覆盖旧条目

        double key = x;
        while (vehiclesByX.find(key) != vehiclesByX.end())
            key = std::nextafter(key, std::numeric_limits<double>::infinity());
        vehiclesByX.emplace(key, id);
        keyById[id] = key;
        return key;
    }

    // 按车辆 id 精确删除：先由反向索引 O(1) 定位 key，再从红黑树 O(log n) 摘除。
    // 与"按位置反查"相比，车辆在时间步内位置漂移（积分前进）后依然能删干净，
    // 不会在索引里留下指向已删车辆的悬空 id。
    bool eraseById(int id) {
        auto kit = keyById.find(id);
        if (kit == keyById.end()) return false;
        const double key = kit->second;
        keyById.erase(kit);
        return vehiclesByX.erase(key) > 0;
    }

    // 按 id 删除；x 仅用于反向索引缺失时的兜底反查（正常路径不会走到）。
    bool erase(double x, int id) {
        if (eraseById(id)) return true;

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

    bool contains(int id) const { return keyById.find(id) != keyById.end(); }
    std::size_t size() const { return vehiclesByX.size(); }
    bool empty() const { return vehiclesByX.empty(); }

    // 清空车道索引（红黑树与反向索引必须同步清，否则二者失配）
    void clear() {
        vehiclesByX.clear();
        keyById.clear();
    }

private:
    std::unordered_map<int, double> keyById;   // 车辆 id -> 红黑树中实际落库的 key
};
