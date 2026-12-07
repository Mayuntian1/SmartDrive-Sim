#include "RoadView.h"
#include <QPainter>
#include <QPen>
#include <algorithm>

RoadView::RoadView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(640, 360);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void RoadView::setRoad(const Road* road) {
    road_ = road;
    update();
}

void RoadView::setViewLength(double meters) {
    viewLength_ = meters;
    update();
}

void RoadView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // 沥青底色
    p.fillRect(rect(), QColor("#262a2e"));
    if (road_ == nullptr || road_->lanes.empty()) return;

    const int laneCount = static_cast<int>(road_->lanes.size());
    const double laneWidth = road_->lanes[0].width;
    const double worldRoadWidth = laneCount * laneWidth;
    const double roadLength = road_->length;
    const double viewLen = std::min(viewLength_, roadLength);

    // 跟随智能车（id=0）确定可视窗口
    double egoX = 0.0;
    auto itEgo = road_->vehicles.find(0);
    if (itEgo != road_->vehicles.end()) egoX = itEgo->second.x;

    double viewStart = egoX - viewLen * 0.35;
    if (roadLength > viewLen) {
        viewStart = std::clamp(viewStart, 0.0, roadLength - viewLen);
    } else {
        viewStart = 0.0;
    }

    const double sx = width() / viewLen;
    const double sy = height() / worldRoadWidth;
    auto toX = [&](double wx) { return (wx - viewStart) * sx; };
    auto toY = [&](double wy) { return wy * sy; };

    // 车道分隔线（内部虚线）
    QPen dashPen(QColor(255, 255, 255, 190));
    dashPen.setStyle(Qt::DashLine);
    dashPen.setWidthF(2.0);
    p.setPen(dashPen);
    for (int k = 1; k < laneCount; ++k) {
        double wy = k * laneWidth;
        p.drawLine(QPointF(0, toY(wy)), QPointF(width(), toY(wy)));
    }

    // 道路外边界（实线）
    QPen edgePen(QColor(255, 255, 255, 230));
    edgePen.setStyle(Qt::SolidLine);
    edgePen.setWidthF(3.0);
    p.setPen(edgePen);
    p.drawLine(QPointF(0, toY(0)), QPointF(width(), toY(0)));
    p.drawLine(QPointF(0, toY(worldRoadWidth)),
               QPointF(width(), toY(worldRoadWidth)));

    // 车辆
    QFont font = p.font();
    font.setPointSize(9);
    p.setFont(font);

    for (const auto& kv : road_->vehicles) {
        const Vehicle& v = kv.second;
        if (v.x < viewStart || v.rearX() > viewStart + viewLen) continue;

        double topWorldY = v.lane * laneWidth + (laneWidth - v.width) / 2.0;
        QRectF rect(toX(v.rearX()), toY(topWorldY),
                    toX(v.x) - toX(v.rearX()),
                    toY(topWorldY + v.width) - toY(topWorldY));

        QColor fill = (v.id == 0) ? QColor("#35c2ff") : QColor("#e9e9ec");
        QPen outline(v.lcState == LaneChangeState::Changing
                         ? QColor("#ffb020")
                         : QColor("#3a3a3a"));
        outline.setWidthF(v.lcState == LaneChangeState::Changing ? 2.5 : 1.2);

        p.setPen(outline);
        p.setBrush(fill);
        p.drawRoundedRect(rect, 3.0, 3.0);

        p.setPen(QColor("#161616"));
        p.drawText(rect, Qt::AlignCenter,
                   v.id == 0 ? QString("ego#%1").arg(v.id)
                             : QString::number(v.id));
    }

    // 左下角视窗说明
    p.setPen(QColor(255, 255, 255, 170));
    QFont small = p.font();
    small.setPointSize(8);
    p.setFont(small);
    p.drawText(8, height() - 10,
               QString("可视范围 %1 m  ·  窗口起点 %2 m")
                   .arg(viewLen, 0, 'f', 0)
                   .arg(viewStart, 0, 'f', 0));
}
