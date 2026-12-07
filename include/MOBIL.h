#pragma once
#include "Road.h"
#include "IDM.h"

struct MOBILParams {
    double politeness = 0.3;   // 礼貌系数 p
    double deltaAth = 0.2;     // 换道激励阈值（米/秒^2）
    double bSafe = 4.0;        // 目标车道后车允许的最大安全减速度（米/秒^2）
};

// 换道模型：骨架内置“间隙接受”基线，换道组在此升级为完整 MOBIL
class MOBIL {
public:
    static int decide(const Road& road, const Vehicle& ego,
                      const IDMParams& idm, const MOBILParams& mp);
};
