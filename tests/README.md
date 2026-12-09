# 测试目录（任务6：冉琪源）

零第三方依赖：只用 C++17 标准库 + `assert` 风格的计数宏，MSVC / GCC 都能跑。
四套测试全部注册进 ctest，默认构建即可一键运行；环境模块与 MOBIL 自测需打开对应 CMake 选项。

## 一、怎么跑

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
      -DENABLE_ENV_TESTS=ON -DENABLE_MOBIL_TEST=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

| ctest 名称 | 目标 | 内容 | 依赖选项 |
|---|---|---|---|
| `smartdrive_tests` | `tests/test_main.cpp` | 13 个用例，IDM / MOBIL / Road / Scenario / 到达事件 / 影子索引 / 冷却 / 多场景不变量 | 默认 |
| `smartdrive_csv` | `tests/validate_csv.cpp` | 校验 `data/trajectory.csv`；文件不存在时自动 Skipped | 默认 |
| `env_tests_module` | `tests_env/test_env_module.cpp` | Lane / Road / Scenario 模块级 75 项 | `ENABLE_ENV_TESTS` |
| `env_tests_behavior` | `tests_env/test_scenario_behavior.cpp` | 四类语义场景的行为 12 项 | `ENABLE_ENV_TESTS` |
| `mobil_selftest` | `tests/mobil_selftest.cpp` | MOBIL 四组场景（含礼貌系数 p 扫描） | `ENABLE_MOBIL_TEST` |

CSV 校验要先有数据：

```powershell
.\build\Release\SmartDriveSim.exe                  # 生成 data/trajectory.csv（120 s）
.\build\Release\smartdrive_csvcheck.exe data\trajectory.csv
```

## 二、`smartdrive_tests` 用例清单

| # | 用例 | 断言要点 |
|---|---|---|
| 1 | IDM 开阔道路 | `v=0` 时 `a = a_max`；`v=v0` 时 `a = 0` |
| 2 | IDM 遇慢前车 | 间距 15.5 m、快 10 m/s 时加速度为负 |
| 3 | 跟驰收敛 | 60 s 全程不追尾、速度非负、终速收敛到前车车速、间距稳定在 `s0+v·T` 附近 |
| 4 | MOBIL 安全换道 | 目标车道空且有慢前车 → 返回 0 号车道 |
| 5 | MOBIL 几何间隙不足 | 左右后车都贴身 → 返回 -1 |
| 6 | MOBIL 安全准则 bSafe | 后车 25.5 m、35 m/s 逼近（预测 -98 m/s²）→ 返回 -1 |
| 7 | 换道冷却 | `lcCooldown > 0` 时 MOBIL 直接返回 -1；冷却结束后恢复决策 |
| 8 | Road 增删 | 删中间车后前后车查询正确、`get()` 返回空、首尾车无邻居、索引仍自洽 |
| 9 | 越界与 ego 标记 | 车道 -1/3 返回 -1；`setEgo` 后 `ego()` 正确；回收后标记清空 |
| 10 | 场景工厂 | 五个场景均可生成、清空上一次布局、`ego` 标记正确、`nextId` 归零 |
| 11 | 到达事件 | 到期车辆从起点驶入；同一时刻同车道两车不丢车（`insertUnique` 微偏移） |
| 12 | 换道影子索引 | 过渡期原车道与目标车道各有一条索引；`excludeId` 不会查到自己；落地后原车道摘除 |
| 13 | 五场景仿真不变量 | 每个场景 30 s：`verifyIndexConsistency()`、速度非负、同车道不追尾 |

第 6 条曾在 MOBIL 基线阶段写成 `CHECK_XFAIL`（当时基线只看几何间隙，会误判为可换道）；
完整 MOBIL 合并后已转为正式 `CHECK`，可作为“先红后绿”的过程证据。

第 13 条不再手写遍历 `map` 比对——影子索引上线后，换道中的车辆会同时存在于两条车道，
旧的“每条索引都必须等于自车 lane”判据必然误报。改为调用 `Road::verifyIndexConsistency()`，
把“一车两索引”的约定交给 Road 自己维护。

## 三、CSV 校验规则

1. 表头必须是 `time,step,id,lane,x,v,a,gap,lcState`
2. 每行 9 列且全部可解析为数字
3. 无 `NaN` / `inf`
4. 速度非负；加速度在 ±100 m/s² 内
5. `gap` 只能是正间距或 `-1`（无前车）
6. `time` / `step` 不得回退，同一步同一辆车不得重复出现
7. `lcState` 只能是 `Keep / WantLeft / WantRight / Changing / Abort`
8. `lane` 变化前一条记录必须处于 `Changing`（换道状态机自洽）
9. 同一辆车两次换道间隔 ≥ 3 s（冷却机制）
10. 同一步同一车道内车体不重叠（间距 > 4.0 m）

返回码：`0` 通过、`1` 有错误、`2` 文件不存在（ctest 记为 Skipped）。

## 四、数据现状

到达事件接入后（`main.cpp` 每 6 s 从起点放一辆车），120 s 仿真共 599 步、约 3500 行，
全程稳定 6 辆车，不再出现早期“54 s 后道路跑空、曲线断掉”的问题。

## 五、维护约定

- 只改 `tests/`、`tests_env/`、`docs/`；内核文件由对应负责人改。
- 新增用例优先补在覆盖缺口上：先看 `tests_env` 与 `mobil_selftest` 有没有重复覆盖。
- 提交前必须本地 `ctest` 全绿；接口变动（如 `leaderInLane` 新增参数）要在用例里同步。