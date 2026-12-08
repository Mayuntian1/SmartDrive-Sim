#pragma once
#include <QWidget>
#include "Road.h"

class QPainter;

// 道路俯视视图：深色仪表盘风格
// 自下而上分层：背景网格 → 路肩 → 沥青路面 → 车道线 → 车辆（含换道横向插值）→ HUD → 暂停遮罩
class RoadView : public QWidget {
    Q_OBJECT
public:
    explicit RoadView(QWidget* parent = nullptr);

    void setRoad(const Road* road);      // 绑定要显示的道路（不持有所有权）
    void setViewLength(double meters);   // 一屏显示的纵向世界长度（米）
    void setPaused(bool paused);         // 暂停时叠加遮罩

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Road* road_ = nullptr;
    double viewLength_ = 180.0;  // 可视窗口长度（米）
    bool paused_ = true;
};