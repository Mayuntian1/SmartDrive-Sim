# SmartDrive-Sim 智能汽车行为决策仿真系统

> 数据结构与算法综合实验 · 综合型题目 19：**智能体行为模拟——智能汽车**
> 设计单一智能车的行为决策规则与道路环境，实现**跟驰（IDM）**与**换道（MOBIL）**行为的模拟。

## 一、项目简介

本项目用 **C++17** 从零实现一个微观交通仿真：在多车道直道上，唯一的智能车（ego）根据周围车辆，自主完成**跟驰**（保持安全间距、加减速）与**换道**（安全间隙 + 激励判断），并通过控制台输出运行状态、导出完整轨迹 CSV。

- 纵向跟驰模型：**IDM（Intelligent Driver Model）**
- 换道模型：骨架内置间隙接受基线，目标升级为 **MOBIL**
- 渲染：抽象 `IView` 接口，先 `ConsoleView`，后接 EasyX 图形界面
- 零第三方依赖，仅用标准库（STL），Visual Studio / MinGW 均可编译

## 二、目录结构

```
SmartDrive-Sim/
├── include/          # 头文件（接口契约）
├── src/              # 实现 + main.cpp
├── tests/            # 单元测试
├── data/             # 轨迹 CSV 输出
├── docs/             # 文档（Git流程/环境/架构/分工/任务书/参考资料）
├── CMakeLists.txt
└── README.md
```

## 三、快速开始

```powershell
# 1. 克隆
git clone https://github.com/wangyong-mail/SmartDrive-Sim.git
cd SmartDrive-Sim

# 2. 生成并编译（VS2022）
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release

# 3. 运行（在项目根目录执行，CSV 输出到 data/）
.\build\Release\SmartDriveSim.exe
```

## 四、文档导航（新人必读，按顺序）

1. [Git 协作标准流程](docs/00_Git协作标准流程.md)
2. [开发环境搭建](docs/01_开发环境搭建.md)
3. [系统架构与接口契约](docs/02_架构与接口契约.md)
4. [分工与排期](docs/03_分工与排期.md)
5. 个人任务书：`docs/tasks/` 下按角色查阅
6. [参考资料](docs/参考资料.md)
