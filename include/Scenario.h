#pragma once
#include "Road.h"

// 场景定义：任务书要求三类可一键生成的场景。
//   自由流   —— 稀疏车辆，互不干扰，ego 自由巡航
//   跟驰     —— 同车道慢前车 + 相邻车道被慢车占住，ego 只能减速跟随
//   强制换道 —— 慢车 + 相邻车道存在可插入间隙，ego 被迫换道
//
// 另有 AbortLaneChange（放弃换道）场景，沿用原有联调场景的参数，
// 供换道组（MOBIL）验证"两侧都插不进去"时返回 -1。
//
// 场景只描述"初始布局"（谁在第几道、多快、多远），
// 属于本模块（道路环境）的职责范围；仿真推进逻辑在 Simulation 中。
enum class ScenarioKind {
    FreeFlow,         // 自由流
    CarFollowing,     // 跟驰
    ForcedLaneChange, // 强制换道
    AbortLaneChange   // 放弃换道（换道组联调用）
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
