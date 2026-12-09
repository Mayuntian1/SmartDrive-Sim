# 测试目录（任务6：冉琪源）

零第三方依赖：只用 C++17 标准库 + `assert` 风格的计数宏，任何一台装了编译器的机器都能跑。
两个测试目标都由根 `CMakeLists.txt` 注册到 ctest。

## 一、怎么跑

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

| 测试 | 目标 | 内容 |
|---|---|---|
| `smartdrive_tests` | `tests/test_main.cpp` | 8 个用例，覆盖 IDM / MOBIL / Road / 车道索引 |
| `smartdrive_csv` | `tests/validate_csv.cpp` | 校验 `data/trajectory.csv`；文件不存在时自动 Skipped |

CSV 校验要先有数据，顺序是：

```powershell
.\build\Release\SmartDriveSim.exe                  # 生成 data/trajectory.csv
.\build\Release\smartdrive_csvcheck.exe data\trajectory.csv
```

## 二、用例清单

| # | 用例 | 断言要点 |
|---|---|---|
| 1 | IDM 开阔道路 | `v=0` 时 `a = a_max`；`v=v0` 时 `a = 0` |
| 2 | IDM 遇慢前车 | 间距 15.5 m、快 10 m/s 时加速度为负 |
| 3 | 跟驰收敛 | 60 s 全程不追尾、速度非负、终速收敛到前车车速、间距稳定在 `s0+v·T` 附近 |
| 4 | MOBIL 安全换道 | 目标车道空且有慢前车 → 返回 0 号车道 |
| 5 | MOBIL 不安全放弃 | 左右后车都贴身 → 返回 -1 |
| 6 | MOBIL 安全准则 bSafe | 后车 25.5 m、35 m/s 逼近 → 应返回 -1（**当前为 XFAIL**） |
| 7 | Road 增删 | 删中间车后前后车查询正确、`get()` 返回空、首尾车无邻居 |
| 8 | 车道索引一致 | 仿真 100 步，`map` 条目数/位置/车道号与 `unordered_map` 完全对应 |

## 三、XFAIL 约定

用例 6 依赖 `feat/lane-change` 分支上的完整 MOBIL（安全准则 `a_new ≥ -bSafe`）。
在它合并前，基线只看“间距 > s0”，会把 -98 m/s² 的急刹场景误判为安全，因此这条写成：

```cpp
CHECK_XFAIL(target == -1, "MOBIL 升级前基线会误判为可换道");
```

- 现在输出 `[XFAIL]`，**不计入失败**，ctest 仍为绿。
- 合并后条件成立会输出 `[XPASS] 限制已解除，请改为 CHECK`，提醒把这条转成正式断言。

## 四、CSV 校验规则

1. 表头必须是 `time,step,id,lane,x,v,a,gap,lcState`
2. 每行 9 列且全部可解析为数字
3. 无 `NaN` / `inf`
4. 速度非负；加速度在 ±100 m/s² 内
5. `gap` 只能是正间距或 `-1`（无前车）
6. `time` / `step` 不得回退，同一步同一辆车不得重复出现
7. `lane` 变化前一条记录必须处于 `Changing`（换道状态机自洽）
8. 同一步同一车道内车体不重叠（间距 > 4.0 m）

返回码：`0` 通过、`1` 有错误、`2` 文件不存在（ctest 记为 Skipped）。

## 五、已知限制

- 现有场景 6 辆车约 54 s 全部驶出 800 m 道路，`trajectory.csv` 之后无数据，出图前需让组长在 `main.cpp` 加定时到达（`Simulation::scheduleArrival`）。