#pragma once
#include "Road.h"

// 渲染抽象接口：仿真内核只依赖该接口，不关心具体是控制台还是图形界面
class IView {
public:
    virtual ~IView() = default;
    virtual void render(const Road& road, double time, int step) = 0;
};
