#pragma once
#include <QWidget>
#include "Road.h"

// 道路俯视视图：用 QPainter 绘制多车道、车道线、车辆与智能车
class RoadView : public QWidget {
    Q_OBJECT
public:
    explicit RoadView(QWidget* parent = nullptr);

    void setRoad(const Road* road);          // 绑定要显示的道路（不持有所有权）
    void setViewLength(double meters);       // 一屏显示的纵向世界长度（米）

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Road* road_ = nullptr;
    double viewLength_ = 180.0;              // 可视窗口长度（米）
};
