#include "RoadView.h"
#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRandomGenerator>
#include <QRadialGradient>
#include <algorithm>
#include <cmath>
#include "Theme.h"

namespace {

QFont uiFont(int pixelSize, bool bold = false) {
    QFont f;
    f.setPixelSize(pixelSize);
    f.setBold(bold);
    return f;
}

QString stateText(LaneChangeState s) {
    switch (s) {
        case LaneChangeState::Keep:      return QStringLiteral("车道保持");
        case LaneChangeState::Changing:  return QStringLiteral("换道执行中");
        case LaneChangeState::WantLeft:  return QStringLiteral("拟向左换道");
        case LaneChangeState::WantRight: return QStringLiteral("拟向右换道");
        case LaneChangeState::Abort:     return QStringLiteral("换道中止");
    }
    return QStringLiteral("—");
}

// 一辆车的俯视图标：车体渐变 + 前后风挡 + 四轮 + 阴影，ego 额外发光并挂 EGO 徽标
void drawCar(QPainter& p, const QRectF& body, bool ego, bool changing,
             int id, bool badgeAbove) {
    const double radius = body.height() * 0.34;

    // 投影
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 95));
    p.drawRoundedRect(body.translated(0.0, 3.0), radius, radius);

    // ego 光晕
    if (ego) {
        const QPointF c = body.center();
        const double r = body.width() * 1.15;
        QRadialGradient halo(c, r);
        halo.setColorAt(0.0, QColor(53, 194, 255, 70));
        halo.setColorAt(0.55, QColor(53, 194, 255, 26));
        halo.setColorAt(1.0, QColor(53, 194, 255, 0));
        p.setBrush(halo);
        p.drawEllipse(c, r, r);
    }

    // 车身
    QLinearGradient grad(body.topLeft(), body.bottomLeft());
    if (ego) {
        grad.setColorAt(0.0, QColor("#9BEBFF"));
        grad.setColorAt(0.5, QColor("#35C2FF"));
        grad.setColorAt(1.0, QColor("#1789B8"));
    } else {
        grad.setColorAt(0.0, QColor("#F6FAFF"));
        grad.setColorAt(0.5, QColor("#D3DCEB"));
        grad.setColorAt(1.0, QColor("#A9B6C8"));
    }
    p.setBrush(grad);
    QPen outline(changing ? theme::kWarn : QColor(0, 0, 0, 100));
    outline.setWidthF(changing ? 2.0 : 1.0);
    p.setPen(outline);
    p.drawRoundedRect(body, radius, radius);

    // 车顶与风挡：只做轻微暗示，避免看起来像"两块电池"
    const double inset = body.height() * 0.24;
    const double glassH = body.height() - 2.0 * inset;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(12, 24, 36, ego ? 110 : 70));
    p.drawRoundedRect(QRectF(body.right() - body.width() * 0.29,
                             body.top() + inset, body.width() * 0.15, glassH),
                      1.5, 1.5);
    p.drawRoundedRect(QRectF(body.left() + body.width() * 0.17,
                             body.top() + inset * 0.9, body.width() * 0.09,
                             body.height() - 2.0 * inset * 0.9),
                      1.0, 1.0);
    // 车顶高光
    p.setBrush(QColor(255, 255, 255, ego ? 34 : 70));
    p.drawRoundedRect(QRectF(body.left() + body.width() * 0.32,
                             body.top() + body.height() * 0.22,
                             body.width() * 0.34, body.height() * 0.56),
                      1.5, 1.5);

    // 车轮
    const double wheelW = body.width() * 0.17;
    const double wheelH = std::max(2.0, body.height() * 0.09);
    p.setBrush(QColor(18, 24, 32, 220));
    for (double fx : {0.20, 0.63}) {
        p.drawRoundedRect(QRectF(body.left() + body.width() * fx,
                                 body.top() - wheelH * 0.5, wheelW, wheelH),
                          1.0, 1.0);
        p.drawRoundedRect(QRectF(body.left() + body.width() * fx,
                                 body.bottom() - wheelH * 0.5, wheelW, wheelH),
                          1.0, 1.0);
    }

    if (ego) {
        // EGO 徽标
        p.setFont(uiFont(9, true));
        const QString tag = QStringLiteral("EGO");
        const double w = p.fontMetrics().horizontalAdvance(tag) + 12.0;
        const double y = badgeAbove ? body.top() - 20.0 : body.bottom() + 5.0;
        const QRectF badge(body.center().x() - w / 2.0, y, w, 15.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(53, 194, 255, 240));
        p.drawRoundedRect(badge, 7.0, 7.0);
        p.setPen(QColor("#04141D"));
        p.drawText(badge, Qt::AlignCenter, tag);
    } else {
        // 车号
        p.setFont(uiFont(9, true));
        p.setPen(QColor(70, 84, 102));
        p.drawText(body, Qt::AlignCenter, QString::number(id));
    }
}

void drawLegendItem(QPainter& p, double& x, double centerY,
                    const QColor& dotColor, const QString& text) {
    p.setPen(Qt::NoPen);
    p.setBrush(dotColor);
    p.drawEllipse(QPointF(x + 4.0, centerY), 4.0, 4.0);
    p.setPen(theme::kTextDim);
    p.setFont(uiFont(11));
    const int w = p.fontMetrics().horizontalAdvance(text);
    p.drawText(QPointF(x + 14.0, centerY + 4.0), text);
    x += 14.0 + w + 18.0;
}

struct Chip {
    QString label;
    QString value;
    QColor valueColor;
};

// 右对齐的一排指标胶囊，返回总宽度
double chipsTotalWidth(QPainter& p, const QVector<Chip>& chips) {
    double total = 0.0;
    p.setFont(uiFont(10));
    const QFontMetrics fmLabel = p.fontMetrics();
    p.setFont(uiFont(12, true));
    const QFontMetrics fmValue = p.fontMetrics();
    for (const Chip& c : chips) {
        total += 12.0 + fmLabel.horizontalAdvance(c.label) + 7.0 +
                 fmValue.horizontalAdvance(c.value) + 12.0 + 8.0;
    }
    return total - 8.0;
}

void drawChips(QPainter& p, double left, double top, double height,
               const QVector<Chip>& chips) {
    double x = left;
    for (const Chip& c : chips) {
        p.setFont(uiFont(10));
        const QFontMetrics fmLabel = p.fontMetrics();
        p.setFont(uiFont(12, true));
        const QFontMetrics fmValue = p.fontMetrics();
        const double w = 12.0 + fmLabel.horizontalAdvance(c.label) + 7.0 +
                         fmValue.horizontalAdvance(c.value) + 12.0;
        const QRectF box(x, top, w, height);

        p.setPen(QPen(QColor(255, 255, 255, 22), 1.0));
        p.setBrush(QColor(16, 23, 33, 235));
        p.drawRoundedRect(box, height / 2.0, height / 2.0);

        p.setFont(uiFont(10));
        p.setPen(QColor(0x7F, 0x8C, 0x9E));
        p.drawText(QRectF(x + 12.0, top, box.width(), height),
                   Qt::AlignLeft | Qt::AlignVCenter, c.label);

        p.setFont(uiFont(12, true));
        p.setPen(c.valueColor);
        p.drawText(
            QRectF(x + 12.0 + fmLabel.horizontalAdvance(c.label) + 7.0, top,
                   fmValue.horizontalAdvance(c.value), height),
            Qt::AlignLeft | Qt::AlignVCenter, c.value);

        x += w + 8.0;
    }
}

}  // namespace

RoadView::RoadView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(560, 360);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void RoadView::setRoad(const Road* road) {
    road_ = road;
    update();
}

void RoadView::setViewLength(double meters) {
    viewLength_ = meters;
    update();
}

void RoadView::setPaused(bool paused) {
    paused_ = paused;
    update();
}

void RoadView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    // ---------- 背景：竖向渐变 + 极淡技术网格 ----------
    QLinearGradient bg(0, 0, 0, height());
    bg.setColorAt(0.0, QColor(0x0E, 0x15, 0x1F));
    bg.setColorAt(0.55, QColor(0x0C, 0x11, 0x19));
    bg.setColorAt(1.0, QColor(0x09, 0x0D, 0x13));
    p.fillRect(rect(), bg);

    p.setPen(QPen(QColor(255, 255, 255, 9), 1.0));
    for (int x = 0; x < width(); x += 48) p.drawLine(x, 0, x, height());
    for (int y = 0; y < height(); y += 48) p.drawLine(0, y, width(), y);

    if (road_ == nullptr || road_->lanes.empty()) {
        p.setPen(theme::kTextDim);
        p.setFont(uiFont(13));
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("等待仿真数据…"));
        return;
    }

    const int laneCount = static_cast<int>(road_->lanes.size());
    const double roadLength = road_->length;
    const double viewLen = std::min(viewLength_, roadLength);

    // ego（id=0）决定视窗位置
    const Vehicle* ego = road_->get(0);
    double viewStart = 0.0;
    if (ego != nullptr) viewStart = ego->x - viewLen * 0.32;
    if (roadLength > viewLen)
        viewStart = std::clamp(viewStart, 0.0, roadLength - viewLen);
    else
        viewStart = 0.0;

    // ---------- 版面：上下留 HUD 区，中间放路面 ----------
    const double sidePad = 26.0;
    const double bandH = std::clamp(height() - 220.0, 260.0, 560.0);
    const double roadTop = (height() - bandH) * 0.5 - 6.0;
    const double laneH = bandH / laneCount;
    const double sx = (width() - 2.0 * sidePad) / viewLen;
    const auto toX = [&](double worldX) {
        return sidePad + (worldX - viewStart) * sx;
    };
    const auto laneCenterY = [&](double lane) {
        return roadTop + (lane + 0.5) * laneH;
    };

    // 路肩上下的暗向渐变，把路面"压"出来
    QLinearGradient upShadow(0, roadTop - 46, 0, roadTop);
    upShadow.setColorAt(0.0, QColor(0, 0, 0, 0));
    upShadow.setColorAt(1.0, QColor(0, 0, 0, 110));
    p.fillRect(QRectF(0, roadTop - 46, width(), 46), upShadow);
    QLinearGradient downShadow(0, roadTop + bandH, 0, roadTop + bandH + 46);
    downShadow.setColorAt(0.0, QColor(0, 0, 0, 110));
    downShadow.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(QRectF(0, roadTop + bandH, width(), 46), downShadow);

    // ---------- 沥青路面 ----------
    const QRectF roadRect(sidePad - 10.0, roadTop, width() - 2.0 * sidePad + 20.0,
                          bandH);
    QLinearGradient asphalt(0, roadTop, 0, roadTop + bandH);
    asphalt.setColorAt(0.0, QColor(0x1A, 0x23, 0x2E));
    asphalt.setColorAt(0.45, QColor(0x24, 0x2F, 0x3B));
    asphalt.setColorAt(1.0, QColor(0x18, 0x21, 0x2B));
    p.setPen(Qt::NoPen);
    p.setBrush(asphalt);
    p.drawRect(roadRect);

    // 沥青颗粒（固定种子，避免每帧闪烁）
    QRandomGenerator rng(20250601u);
    for (int i = 0; i < 240; ++i) {
        const double px = roadRect.left() +
                          static_cast<double>(rng.bounded(
                              static_cast<quint32>(roadRect.width())));
        const double py = roadTop + static_cast<double>(rng.bounded(
                                         static_cast<quint32>(bandH)));
        p.setBrush(QColor(255, 255, 255, 5 + static_cast<int>(rng.bounded(9))));
        p.drawEllipse(QPointF(px, py), 1.1, 1.1);
    }

    // 车道分隔虚线
    QPen dashPen(QColor(236, 244, 255, 165));
    dashPen.setWidthF(2.0);
    dashPen.setCapStyle(Qt::RoundCap);
    dashPen.setDashPattern({6.0, 7.0});
    p.setPen(dashPen);
    for (int k = 1; k < laneCount; ++k) {
        const double y = roadTop + k * laneH;
        p.drawLine(QPointF(sidePad - 4.0, y),
                   QPointF(width() - sidePad + 4.0, y));
    }

    // 道路外边界实线（带一点荧光）
    QPen edgePen(QColor(226, 236, 248, 205));
    edgePen.setWidthF(2.6);
    p.setPen(edgePen);
    p.drawLine(QPointF(sidePad - 6.0, roadTop + 4.0),
               QPointF(width() - sidePad + 6.0, roadTop + 4.0));
    p.drawLine(QPointF(sidePad - 6.0, roadTop + bandH - 4.0),
               QPointF(width() - sidePad + 6.0, roadTop + bandH - 4.0));

    // 路面外框，让路带从背景里"立"起来
    p.setPen(QPen(QColor(255, 255, 255, 16), 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawRect(roadRect);

    // ---------- 车辆 ----------
    const double carL = std::clamp(laneH * 0.58, 62.0, 96.0);
    const double carW = carL * 0.44;

    // 先画环境车，再画 ego，保证 ego 在上层
    std::vector<const Vehicle*> order;
    order.reserve(road_->vehicles.size());
    for (const auto& kv : road_->vehicles) {
        if (kv.second.id != 0) order.push_back(&kv.second);
    }
    if (ego != nullptr) order.push_back(ego);

    for (const Vehicle* v : order) {
        if (v->x < viewStart - 20.0 || v->rearX() > viewStart + viewLen + 20.0)
            continue;

        // 换道时按 lcProgress 做横向平滑插值，避免"瞬移换道"
        double lateral = static_cast<double>(v->lane);
        const bool changing = (v->lcState == LaneChangeState::Changing);
        if (changing) {
            const double t = std::clamp(v->lcProgress, 0.0, 1.0);
            const double eased = t * t * (3.0 - 2.0 * t);  // smoothstep
            lateral += (v->targetLane - v->lane) * eased;
        }

        const double cx = toX(v->x - v->length * 0.5);
        const double cy = laneCenterY(lateral);
        const QRectF body(cx - carL / 2.0, cy - carW / 2.0, carL, carW);

        const bool badgeAbove = (body.top() - 22.0) > roadTop + 2.0;
        drawCar(p, body, v->id == 0, changing, v->id, badgeAbove);
    }

    // ---------- 顶部 HUD：图例 + ego 遥测 ----------
    const double hudY = 26.0;
    {
        double lx = sidePad;
        drawLegendItem(p, lx, hudY, theme::kAccent,
                       QStringLiteral("EGO 智能车"));
        drawLegendItem(p, lx, hudY, QColor(0xE7, 0xEE, 0xF8),
                       QStringLiteral("社会车辆"));
        drawLegendItem(p, lx, hudY, theme::kWarn,
                       QStringLiteral("换道中"));

        QVector<Chip> chips;
        if (ego != nullptr) {
            const Vehicle* lead = road_->leaderInLane(ego->lane, ego->x);
            const double gap = lead ? lead->rearX() - ego->x : -1.0;
            chips.push_back({"车速", QString::number(ego->v, 'f', 1) + " m/s",
                             theme::kAccent});
            chips.push_back({"加速度",
                             QString::number(ego->a, 'f', 2) + " m/s²",
                             ego->a < -0.05 ? theme::kWarn : theme::kText});
            chips.push_back({"前车间距",
                             gap >= 0 ? QString::number(gap, 'f', 1) + " m"
                                      : QStringLiteral("—"),
                             gap >= 0 && gap < 12 ? theme::kWarn : theme::kText});
            chips.push_back({"状态", stateText(ego->lcState),
                             ego->lcState == LaneChangeState::Changing
                                 ? theme::kWarn
                                 : theme::kTextDim});
        } else {
            chips.push_back({"状态", QStringLiteral("ego 已驶出"), theme::kDanger});
        }

        const double totalW = chipsTotalWidth(p, chips);
        drawChips(p, width() - sidePad - totalW, hudY - 14.0, 28.0, chips);
    }

    // ---------- 底部：全路段概览 + 视窗刻度尺 ----------
    const double mapX0 = sidePad;
    const double mapX1 = width() - sidePad;
    const double mapW = mapX1 - mapX0;
    const double mapY = height() - 92.0;

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 20));
    p.drawRoundedRect(QRectF(mapX0, mapY, mapW, 6.0), 3.0, 3.0);

    // 当前视窗对应整条路的哪一段
    if (roadLength > 0.0) {
        const double vx0 =
            mapX0 + std::clamp(viewStart / roadLength, 0.0, 1.0) * mapW;
        const double vx1 = mapX0 + std::clamp((viewStart + viewLen) / roadLength,
                                              0.0, 1.0) *
                                      mapW;
        p.setBrush(QColor(53, 194, 255, 40));
        p.drawRoundedRect(
            QRectF(vx0, mapY - 5.0, std::max(8.0, vx1 - vx0), 16.0), 5.0, 5.0);
    }

    // 每辆车在全路段上的位置（ego 单独放大 + 光环）
    for (const auto& kv : road_->vehicles) {
        const Vehicle& v = kv.second;
        const double t =
            roadLength > 0.0 ? std::clamp(v.x / roadLength, 0.0, 1.0) : 0.0;
        const QPointF dot(mapX0 + t * mapW, mapY + 3.0);
        if (v.id == 0) {
            p.setPen(QPen(QColor(53, 194, 255, 110), 1.2));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(dot, 7.5, 7.5);
            p.setPen(Qt::NoPen);
            p.setBrush(theme::kAccent);
            p.drawEllipse(dot, 4.0, 4.0);
        } else {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0xC9, 0xD5, 0xE4, 195));
            p.drawEllipse(dot, 2.4, 2.4);
        }
    }

    p.setFont(uiFont(10));
    p.setPen(QColor(0x6E, 0x7B, 0x8D));
    p.drawText(QPointF(mapX0, mapY - 12.0),
               QStringLiteral("全路段 0–%1 m").arg(roadLength, 0, 'f', 0));
    const QString windowInfo =
        QStringLiteral("视窗 %1 m · 起点 %2 m")
            .arg(viewLen, 0, 'f', 0)
            .arg(viewStart, 0, 'f', 0);
    p.drawText(QPointF(mapX1 - p.fontMetrics().horizontalAdvance(windowInfo),
                       mapY - 12.0),
               windowInfo);

    // ---------- 视窗内刻度尺 ----------
    const double rulerY = height() - 34.0;
    p.setPen(QPen(QColor(255, 255, 255, 30), 1.0));
    p.drawLine(QPointF(sidePad, rulerY),
               QPointF(width() - sidePad, rulerY));

    p.setFont(uiFont(10));
    const double tickStart = std::ceil(viewStart / 20.0) * 20.0;
    for (double wx = tickStart; wx <= viewStart + viewLen + 0.5; wx += 20.0) {
        const double x = toX(wx);
        if (x < sidePad - 1.0 || x > width() - sidePad + 1.0) continue;
        const bool major = std::fmod(wx, 60.0) < 1e-6;
        p.setPen(QPen(QColor(255, 255, 255, major ? 70 : 38), 1.0));
        p.drawLine(QPointF(x, rulerY), QPointF(x, rulerY + (major ? 6.0 : 3.0)));
        if (major) {
            p.setPen(QColor(0x7F, 0x8C, 0x9E));
            p.drawText(QPointF(x + 3.0, rulerY + 19.0),
                       QString::number(static_cast<int>(wx)) + " m");
        }
    }

    // ---------- 暂停遮罩 ----------
    if (paused_) {
        p.fillRect(rect(), QColor(5, 9, 14, 105));

        const QString t1 = QStringLiteral("已暂停");
        const QString t2 = QStringLiteral("按空格或点击「开始」继续仿真");
        p.setFont(uiFont(15, true));
        const int w1 = p.fontMetrics().horizontalAdvance(t1);
        p.setFont(uiFont(11));
        const int w2 = p.fontMetrics().horizontalAdvance(t2);
        const double pw = std::max(w1, w2) + 56.0;
        const double ph = 62.0;
        const QRectF pill(width() / 2.0 - pw / 2.0,
                          height() / 2.0 - ph / 2.0, pw, ph);

        p.setPen(QPen(QColor(255, 255, 255, 26), 1.0));
        p.setBrush(QColor(11, 17, 25, 228));
        p.drawRoundedRect(pill, 14.0, 14.0);

        p.setFont(uiFont(15, true));
        p.setPen(QColor(0xF2, 0xF7, 0xFF));
        p.drawText(QRectF(pill.left(), pill.top() + 9.0, pill.width(), 22.0),
                   Qt::AlignCenter, t1);
        p.setFont(uiFont(11));
        p.setPen(theme::kTextDim);
        p.drawText(QRectF(pill.left(), pill.top() + 33.0, pill.width(), 18.0),
                   Qt::AlignCenter, t2);
    }
}