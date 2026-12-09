#pragma once
#include "Road.h"

// 场景定义：任务书要求三类可一键生成的场景。
//   自由流   —— 稀疏车辆，互不干扰，ego 自由巡航
//   跟驰     —— 同车道慢前车 + 相邻车道被慢车占住，ego 只能减速跟随
//   强制换道 —— 慢车 + 相邻车道存在可插入间隙，ego 被迫换道
//
// 场景分两类用途：
//   A. 语义场景（测试 / 控制台用）：FreeFlow / CarFollowing / ForcedLaneChange / AbortLaneChange
//      参数经 tests_env 的 12 项行为断言校验，改参数会破坏测试，慎动。
//   B. 演示场景（GUI 默认）：DenseOvertaking（连续超车）
//      只为界面观感：ego 所在车道密集慢车、超车道空旷，一次并入后连续超越。
//      不参与行为断言，可自由调参。
//
// 命名说明（重要）：原「放弃换道」AbortLaneChange 在完整 MOBIL 下只保证 t=0 决策返回 -1；
// 之后 ego 在慢车后减速、两侧间隙必然张开，约 9.5 s 会真实换道（11.6 s 落地）。
// 静态初始布局无法长期维持"插不进去"，因此显示名改为「初始间隙不足」，
// 避免答辩时场景名与画面对不上；枚举名保留 AbortLaneChange，不影响既有测试与分支。
//
// 场景只描述"初始布局"（谁在第几道、多快、多远），
// 属于本模块（道路环境）的职责范围；仿真推进逻辑在 Simulation 中。
enum class ScenarioKind {
    FreeFlow,         // 语义：自由流
    CarFollowing,     // 语义：跟驰
    ForcedLaneChange, // 语义：强制换道
    AbortLaneChange,  // 语义：初始间隙不足（原「放弃换道」，仅 t=0 决策有效）
    DenseOvertaking   // 演示：连续超车（GUI 默认，不参与行为断言）
};

namespace Scenario {

// 场景名称（供 CLI / GUI 显示）
const char* name(ScenarioKind kind);

// 场景数量与按序号取场景（序号从 0 开始，便于命令行参数选择）
int count();
ScenarioKind byIndex(int index);

// 在给定道路上生成场景：
//   1) 清空道路现有车辆与索引（可重复调用，实现"一键重置"）
//   2) 按场景定义放置车辆，返回 ego（智能车）的 id；失败返回 -1
//
// 说明：ego 固定为第一个加入的车（id 0），与渲染层"id==0 即 ego"的约定一致，
//      同时在 Vehicle::isEgo 上打标记，便于渲染层按语义取用。
int seed(Road& road, ScenarioKind kind);

}  // namespace Scenario
