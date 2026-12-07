# 任务3 · 换道 MOBIL（刘明燕）

## 角色目标
让智能车在当前车道受阻时，安全、合理地换到相邻车道，并体现对后车的礼貌。

## 负责文件
- `include/MOBIL.h`、`src/MOBIL.cpp`（骨架已含“间隙接受”基线，你负责升级为完整 MOBIL）

## 你能用的接口
```cpp
const Vehicle* Road::leaderInLane(int lane,double x) const;
const Vehicle* Road::followerInLane(int lane,double x) const;
double IDM::acceleration(const Vehicle&,const Vehicle*,const IDMParams&);
```

## 分步操作

1. **先跑通基线**：理解现有逻辑——当前车道有更慢前车、且目标车道前后间隙足够时返回目标车道，否则返回 -1。
2. **实现 MOBIL 两条准则**（用 IDM 计算各车换道前后加速度）：
   - **安全准则**：换入后目标车道后车的预测加速度 `a'_new ≥ −bSafe`（不能逼后车急刹）。
   - **激励准则**：
     `(a'_ego − a_ego) + p·[(a'_new − a_new) + (a'_old − a_old)] > Δa_th`
     - `p` 礼貌系数，`Δa_th` 激励阈值，`old` 原车道后车，`new` 目标车道后车。
3. **候选顺序**：先左后右，跳过越界车道；换道中（`Changing`）不再重复决策，由 `Simulation` 用约 2 秒推进 `lcProgress`。
4. **场景验证**：慢前车触发主动换道；目标车道有车时因安全准则放弃；`p` 调大后换道更保守。

## 参考资料
- Kesting/Treiber 等 MOBIL 论文（2007）
- HighwayEnv `behavior.py` 中 MOBIL 实现与官方文档 Behavior 页
- 链接见 `docs/参考资料.md`

## 自测
- 安全可换时返回目标车道；不安全时返回 -1；CSV 中能看到 `Keep → Changing → Keep` 且 `lane` 改变。

## 验收标准
- [ ] 安全准则与激励准则均实现，使用 `bSafe/p/deltaAth`
- [ ] 主动换道与放弃换道两类场景都能复现
- [ ] 换道过程不与目标车道车辆重叠
- [ ] 公式与参数在报告中讲清

## 时间节点
D1 读 MOBIL/IDM → D2 完成完整准则 → D3 集成 → D4 多场景调参。
