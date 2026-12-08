#include "RoadView.h"
#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QRadialGradient>
#include <algorithm>
#include <cmath>
#include <vector>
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

// 真实车尾配色：顶/底金属漆 + 风挡/保险杠深浅
struct CarPaint {
    QColor top;
    QColor mid;
    QColor bottom;
    QColor edge;
};

CarPaint socialPaint(int id) {
    switch (id % 6) {
        case 0:  return {QColor("#E9EEF5"), QColor("#B6C0CE"), QColor("#7E8CA0"),
                         QColor(70, 84, 104, 170)};   // 珍珠白
        case 1:  return {QColor("#C7CFDB"), QColor("#93A0B2"), QColor("#5E6C80"),
                         QColor(52, 64, 82, 180)};     // 银灰
        case 2:  return {QColor("#93A0B0"), QColor("#5F6D80"), QColor("#394454"),
                         QColor(30, 38, 50, 190)};     // 石墨灰
        case 3:  return {QColor("#86A8DC"), QColor("#4E76B4"), QColor("#2C4E85"),
                         QColor(26, 44, 74, 190)};     // 深蓝
        case 4:  return {QColor("#DED2BC"), QColor("#B0A186"), QColor("#7C7058"),
                         QColor(74, 64, 46, 180)};     // 香槟金
        default: return {QColor("#D6888A"), QColor("#B0585C"), QColor("#7E3A3E"),
                         QColor(82, 38, 42, 180)};     // 暗红
    }
}

// 后视角车辆：接触阴影 → 整车金属漆（车顶收窄、车肩外扩）→ C柱/后风挡
// → 高位刹车灯 → 外后视镜 → 尾灯组 → 牌照 recess → 车轮/保险杠，细节按尺寸分级
void drawRearCar(QPainter& p, const QRectF& b, int variant, bool ego,
                 bool changing) {
    const double w = b.width(), h = b.height();
    const bool detailed = w >= 46.0;
    const bool rich = w >= 80.0;
    const double L = b.left(), T = b.top();

    // ---- 接触阴影 ----
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(18, 28, 44, 78));
    p.drawEllipse(QRectF(L - w * 0.08, b.bottom() - h * 0.12,
                         w * 1.16, h * 0.30));

    // ---- 整车轮廓：全曲线圆润车身，拱形车顶、圆滑车肩与圆角车底 ----
    QPainterPath body;
    body.moveTo(L + w * 0.08, b.bottom());
    body.cubicTo(QPointF(L + w * 0.04, T + h * 0.74),
                 QPointF(L + w * 0.09, T + h * 0.30),
                 QPointF(L + w * 0.26, T + h * 0.10));
    body.quadTo(QPointF(L + w * 0.50, T + h * 0.015),
                QPointF(L + w * 0.74, T + h * 0.10));
    body.cubicTo(QPointF(L + w * 0.91, T + h * 0.30),
                 QPointF(L + w * 0.96, T + h * 0.74),
                 QPointF(L + w * 0.92, b.bottom()));
    body.quadTo(QPointF(L + w * 0.5, b.bottom() + h * 0.06),
                QPointF(L + w * 0.08, b.bottom()));
    body.closeSubpath();

    QLinearGradient g(0, T, 0, b.bottom());
    if (ego) {
        g.setColorAt(0.0, QColor("#A9CCFF"));
        g.setColorAt(0.30, QColor("#5C9BFA"));
        g.setColorAt(0.62, QColor("#2F7CF6"));
        g.setColorAt(1.0, QColor("#1754B8"));
    } else {
        const CarPaint cp = socialPaint(variant);
        g.setColorAt(0.0, cp.top);
        g.setColorAt(0.4, cp.mid);
        g.setColorAt(0.75, cp.bottom);
        g.setColorAt(1.0, cp.bottom.darker(112));
    }
    p.setBrush(g);
    QPen out(changing ? theme::kWarn
                      : (ego ? QColor(18, 52, 110, 210)
                             : socialPaint(variant).edge));
    out.setWidthF(changing ? 2.0 : 1.1);
    p.setPen(out);
    p.drawPath(body);

    // 中心金属高光 + 两侧暗部，塑造体积
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 26));
    p.drawRoundedRect(
        QRectF(L + w * 0.30, T + h * 0.12, w * 0.40, h * 0.74),
        8.0, 8.0);
    p.setBrush(QColor(0, 0, 0, 30));
    p.drawRoundedRect(
        QRectF(L + w * 0.08, T + h * 0.20, w * 0.12, h * 0.66),
        7.0, 7.0);
    p.drawRoundedRect(
        QRectF(L + w * 0.80, T + h * 0.20, w * 0.12, h * 0.66),
        7.0, 7.0);

    // ---- C 柱暗部（风挡两侧）----
    p.setBrush(QColor(0, 0, 0, 42));
    p.drawRoundedRect(
        QRectF(L + w * 0.15, T + h * 0.12, w * 0.09, h * 0.30),
        6.0, 6.0);
    p.drawRoundedRect(
        QRectF(L + w * 0.76, T + h * 0.12, w * 0.09, h * 0.30),
        6.0, 6.0);

    // ---- 后风挡 ----
    const QRectF glass(L + w * 0.27, T + h * 0.13, w * 0.46, h * 0.25);
    QLinearGradient gg(0, glass.top(), 0, glass.bottom());
    gg.setColorAt(0.0, QColor(52, 70, 96, 240));
    gg.setColorAt(0.6, QColor(26, 38, 58, 240));
    gg.setColorAt(1.0, QColor(12, 20, 34, 240));
    p.setBrush(gg);
    p.setPen(QPen(QColor(8, 14, 26, 210), 1.0));
    p.drawRoundedRect(glass, 7.0, 7.0);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 60));
    p.drawRoundedRect(
        QRectF(glass.left() + glass.width() * 0.10, glass.top() + 2.0,
               glass.width() * 0.80, glass.height() * 0.20),
        3.0, 3.0);
    if (rich) {
        QPen defog(QColor(190, 206, 230, 70));
        defog.setWidthF(1.0);
        p.setPen(defog);
        for (int i = 1; i <= 2; ++i) {
            const double yy = glass.top() + glass.height() * i / 3.0;
            p.drawLine(QPointF(glass.left() + 4.0, yy),
                       QPointF(glass.right() - 4.0, yy));
        }
    }

    // ---- 高位刹车灯（风挡下沿圆润红条）----
    if (detailed) {
        const QRectF hbl(L + w * 0.36, T + h * 0.395, w * 0.28, h * 0.035);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(240, 70, 78, 230));
        p.drawRoundedRect(hbl, hbl.height() / 2.0, hbl.height() / 2.0);
    }

    // ---- 外后视镜（椭圆镜壳 + 高光）----
    if (detailed) {
        const QRectF ml(L + w * 0.015, T + h * 0.24, w * 0.10, h * 0.12);
        const QRectF mr(L + w * 0.885, T + h * 0.24, w * 0.10, h * 0.12);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(20, 28, 42, 235));
        p.drawEllipse(ml);
        p.drawEllipse(mr);
        p.setBrush(QColor(255, 255, 255, 55));
        p.drawEllipse(QRectF(ml.left() + ml.width() * 0.15, ml.top() + 1.5,
                             ml.width() * 0.7, ml.height() * 0.4));
        p.drawEllipse(QRectF(mr.left() + mr.width() * 0.15, mr.top() + 1.5,
                             mr.width() * 0.7, mr.height() * 0.4));
    }

    // ---- 后备箱盖高光缝线 + 车标 ----
    if (rich) {
        QPen seam(QColor(0, 0, 0, 60));
        seam.setWidthF(1.0);
        p.setPen(seam);
        const double sy = T + h * 0.43;
        p.drawLine(QPointF(L + w * 0.22, sy),
                   QPointF(L + w * 0.78, sy));
    }
    if (detailed) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(225, 232, 244, 235));
        p.drawEllipse(QPointF(L + w * 0.5, T + h * 0.48),
                      w * 0.032, h * 0.045);
    }

    // ---- 尾灯组（圆润胶囊灯腔 + 红色渐变 + 透明倒车段）----
    const double tlw = w * 0.16, tlh = h * 0.14;
    const QRectF tlL(L + w * 0.07, T + h * 0.45, tlw, tlh);
    const QRectF tlR(L + w * 0.77, T + h * 0.45, tlw, tlh);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 56, 66, 55));
    p.drawRoundedRect(tlL.adjusted(-3.0, -3.0, 3.0, 3.0), tlh / 2.0, tlh / 2.0);
    p.drawRoundedRect(tlR.adjusted(-3.0, -3.0, 3.0, 3.0), tlh / 2.0, tlh / 2.0);

    QLinearGradient tl(0, tlL.top(), 0, tlL.bottom());
    tl.setColorAt(0.0, QColor("#FF757C"));
    tl.setColorAt(0.55, QColor("#E2333C"));
    tl.setColorAt(1.0, QColor("#B01E28"));
    p.setBrush(tl);
    p.setPen(QPen(QColor(86, 14, 20, 205), 1.0));
    p.drawRoundedRect(tlL, tlh / 2.0, tlh / 2.0);
    p.drawRoundedRect(tlR, tlh / 2.0, tlh / 2.0);
    if (detailed) {
        const QRectF rvL(tlL.left() + tlw * 0.2, tlL.bottom() - h * 0.05,
                         tlw * 0.6, h * 0.045);
        const QRectF rvR(tlR.left() + tlw * 0.2, tlR.bottom() - h * 0.05,
                         tlw * 0.6, h * 0.045);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 210));
        p.drawRoundedRect(rvL, rvL.height() / 2.0, rvL.height() / 2.0);
        p.drawRoundedRect(rvR, rvR.height() / 2.0, rvR.height() / 2.0);
    }

    // ---- 牌照 recess + 牌照 ----
    if (detailed) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 40));
        p.drawRoundedRect(
            QRectF(L + w * 0.34, T + h * 0.60, w * 0.32, h * 0.15),
            7.0, 7.0);
        const QRectF plate(L + w * 0.37, T + h * 0.63, w * 0.26, h * 0.10);
        p.setBrush(QColor(240, 244, 249));
        p.setPen(QPen(QColor(118, 132, 152), 1.0));
        p.drawRoundedRect(plate, 4.0, 4.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(47, 124, 246, 225));
        p.drawRoundedRect(
            QRectF(plate.left() + 3.0, plate.top() + 2.5,
                   plate.width() - 6.0, plate.height() * 0.34),
            2.0, 2.0);
    }

    // ---- 后轮（车底两侧圆润胎块）----
    p.setBrush(QColor(14, 18, 26, 240));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(
        QRectF(L + w * 0.045, T + h * 0.78, w * 0.14, h * 0.20),
        6.0, 6.0);
    p.drawRoundedRect(
        QRectF(L + w * 0.815, T + h * 0.78, w * 0.14, h * 0.20),
        6.0, 6.0);

    // ---- 下保险杠（深色圆润）+ 两侧反光条 ----
    p.setBrush(QColor(20, 26, 36, 215));
    p.drawRoundedRect(
        QRectF(L + w * 0.10, T + h * 0.82, w * 0.80, h * 0.13),
        6.0, 6.0);
    if (detailed) {
        const QRectF rf1(L + w * 0.14, T + h * 0.86, w * 0.08, h * 0.04);
        const QRectF rf2(L + w * 0.78, T + h * 0.86, w * 0.08, h * 0.04);
        p.setBrush(QColor(245, 180, 90, 200));
        p.drawRoundedRect(rf1, rf1.height() / 2.0, rf1.height() / 2.0);
        p.drawRoundedRect(rf2, rf2.height() / 2.0, rf2.height() / 2.0);
    }
}

// 检测框：四角 L 形括标（HUD 风格，比整圈矩形更精致）
void drawCornerBrackets(QPainter& p, const QRectF& b, const QColor& col,
                        double arm) {
    QPen pen(col);
    pen.setWidthF(1.6);
    pen.setCapStyle(Qt::RoundCap);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    const QPointF corners[4] = {b.topLeft(), b.topRight(),
                                b.bottomLeft(), b.bottomRight()};
    const int sx[4] = {1, -1, 1, -1};
    const int sy[4] = {1, 1, -1, -1};
    for (int i = 0; i < 4; ++i) {
        const QPointF c = corners[i];
        p.drawLine(c, QPointF(c.x() + sx[i] * arm, c.y()));
        p.drawLine(c, QPointF(c.x(), c.y() + sy[i] * arm));
    }
}

// 路径箭头（V 形）
void drawChevron(QPainter& p, const QPointF& c, double s, const QColor& col) {
    QPen pen(col);
    pen.setWidthF(std::max(1.5, s * 0.14));
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    QPainterPath path;
    path.moveTo(c.x() - s, c.y() - s * 0.55);
    path.lineTo(c.x(), c.y() + s * 0.45);
    path.lineTo(c.x() + s, c.y() - s * 0.55);
    p.drawPath(path);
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

        p.setPen(QPen(theme::kStroke, 1.0));
        p.setBrush(QColor(255, 255, 255, 245));
        p.drawRoundedRect(box, height / 2.0, height / 2.0);

        p.setFont(uiFont(10));
        p.setPen(theme::kTextDim);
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

// 单点透视投影：d 为相对相机的纵向深度（米），w 为相对道路中心的横向偏移（米）
// camW 为相机横向位置（跟随 ego 换道），所有世界横向坐标减去 camW 后再投影
struct Proj {
    double cx = 0.0;
    double horizonY = 0.0;
    double K = 0.0;
    double camW = 0.0;
    double yOf(double d) const { return horizonY + K / d; }
    double scale(double d) const { return K / d; }
    double xOf(double d, double w) const { return cx + (w - camW) * scale(d); }
};

// 换道时的平滑横向车道索引（0..n-1，可为小数）
double lateralLane(const Vehicle& v) {
    double lat = static_cast<double>(v.lane);
    if (v.lcState == LaneChangeState::Changing) {
        const double t = std::clamp(v.lcProgress, 0.0, 1.0);
        const double eased = t * t * (3.0 - 2.0 * t);
        lat += static_cast<double>(v.targetLane - v.lane) * eased;
    }
    return lat;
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

    const int W = width(), H = height();

    // 动画时钟：仅在未暂停时累计，暂停时刷新基准避免恢复后跳变
    if (!clockStarted_) {
        animClock_.start();
        lastNanos_ = 0;
        clockStarted_ = true;
    }
    const qint64 nowNanos = animClock_.nsecsElapsed();
    if (!paused_) {
        animTime_ += (nowNanos - lastNanos_) / 1.0e9;
    }
    lastNanos_ = nowNanos;

    if (road_ == nullptr || road_->lanes.empty()) {
        p.fillRect(rect(), theme::kBg);
        p.setPen(theme::kTextDim);
        p.setFont(uiFont(13));
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("等待仿真数据…"));
        return;
    }

    const int laneCount = static_cast<int>(road_->lanes.size());
    const double roadLength = road_->length;
    const double laneWidth = 3.5;
    const double halfRoad = laneCount * laneWidth / 2.0;

    const Vehicle* ego = road_->get(0);

    // 累计 ego 实际行驶里程，用于路面滚动相位
    if (ego) {
        if (hasEgoX_ && ego->x > lastEgoX_) {
            traveled_ += ego->x - lastEgoX_;
        }
        lastEgoX_ = ego->x;
        hasEgoX_ = true;
    }

    // ---------- 投影参数：相机在 ego 后方 10 m ----------
    Proj pr;
    pr.cx = W / 2.0;
    pr.horizonY = H * 0.30;
    const double nearD = 3.0;
    const double farD = 230.0;
    pr.K = (H * 0.96 - pr.horizonY) * nearD;
    const double camX = ego ? ego->x - 10.0 : 0.0;

    // 相机横向 92% 跟随 ego：换道时路面与社会车整体侧移，
    // ego 自身则保留约 8% 的可见横向位移（仍在画面内，不会飞出）
    const double egoWorldW = ego
        ? (lateralLane(*ego) - (laneCount - 1) / 2.0) * laneWidth
        : 0.0;
    pr.camW = 0.92 * egoWorldW;

    // ---------- 天空 ----------
    QLinearGradient sky(0, 0, 0, pr.horizonY + 10);
    sky.setColorAt(0.0, QColor("#CFE2FA"));
    sky.setColorAt(0.7, QColor("#EAF2FE"));
    sky.setColorAt(1.0, QColor("#F6FAFF"));
    p.fillRect(QRectF(0, 0, W, pr.horizonY + 10), sky);

    // 远山（两层固定形状）
    auto ridge = [&](double baseY, double amp, const QColor& col, int seed) {
        QPolygonF poly;
        poly << QPointF(-20, baseY);
        const int peaks = 7;
        for (int i = 0; i <= peaks; ++i) {
            const double x = W * static_cast<double>(i) / peaks;
            const double h = amp * (0.45 + 0.55 * std::sin(seed * 12.9 + i * 2.1));
            poly << QPointF(x, baseY - h);
        }
        poly << QPointF(W + 20, baseY) << QPointF(W + 20, baseY + 30)
             << QPointF(-20, baseY + 30);
        p.setPen(Qt::NoPen);
        p.setBrush(col);
        p.drawPolygon(poly);
    };
    ridge(pr.horizonY + 6, H * 0.075, QColor(180, 202, 230, 150), 1);
    ridge(pr.horizonY + 14, H * 0.05, QColor(198, 216, 238, 170), 4);

    // ---------- 地面 ----------
    QLinearGradient ground(0, pr.horizonY, 0, H);
    ground.setColorAt(0.0, QColor("#E6EEF9"));
    ground.setColorAt(1.0, QColor("#D2DEEC"));
    p.fillRect(QRectF(0, pr.horizonY, W, H - pr.horizonY), ground);

    // ---------- 路肩（比路面略宽的暗带）----------
    QPolygonF shoulder;
    const double shoulderW = halfRoad + 0.75;
    shoulder << QPointF(pr.xOf(nearD, -shoulderW), pr.yOf(nearD))
             << QPointF(pr.xOf(farD, -shoulderW), pr.yOf(farD))
             << QPointF(pr.xOf(farD, shoulderW), pr.yOf(farD))
             << QPointF(pr.xOf(nearD, shoulderW), pr.yOf(nearD));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(108, 126, 150));
    p.drawPolygon(shoulder);

    // ---------- 沥青路面 ----------
    QPolygonF road;
    road << QPointF(pr.xOf(nearD, -halfRoad), pr.yOf(nearD))
         << QPointF(pr.xOf(farD, -halfRoad), pr.yOf(farD))
         << QPointF(pr.xOf(farD, halfRoad), pr.yOf(farD))
         << QPointF(pr.xOf(nearD, halfRoad), pr.yOf(nearD));
    QLinearGradient asphalt(0, pr.yOf(nearD), 0, pr.yOf(farD));
    asphalt.setColorAt(0.0, QColor("#63738A"));
    asphalt.setColorAt(0.55, QColor("#8497AE"));
    asphalt.setColorAt(1.0, QColor("#B7C5D6"));
    p.setBrush(asphalt);
    p.setPen(Qt::NoPen);
    p.drawPolygon(road);

    // 车道虚线：按世界坐标固定在地面上，再换算成相对相机的深度，
    // 相机前进时虚线从远处滚向 ego（近大远小）
    const double dashSpacing = 9.0;
    p.setPen(Qt::NoPen);
    for (int k = 1; k < laneCount; ++k) {
        // 虚线位于车道分界处（两车道中心的中点），ego 在车道中央、左右各一条
        const double w = (static_cast<double>(k) - laneCount / 2.0) * laneWidth;
        const double firstWx = std::floor(camX / dashSpacing) * dashSpacing;
        for (double wx = firstWx; wx < camX + farD; wx += dashSpacing) {
            const double d = wx - camX;
            if (d < nearD) continue;
            const double d2 = std::min(d + 3.0, farD);
            const double half = 0.10;   // 固定世界宽度，透视自然近宽远窄
            QPolygonF dash;
            dash << QPointF(pr.xOf(d, w - half), pr.yOf(d))
                 << QPointF(pr.xOf(d2, w - half), pr.yOf(d2))
                 << QPointF(pr.xOf(d2, w + half), pr.yOf(d2))
                 << QPointF(pr.xOf(d, w + half), pr.yOf(d));
            const int alpha = static_cast<int>(std::clamp(
                235.0 * std::sqrt(nearD / d), 95.0, 235.0));
            p.setBrush(QColor(255, 255, 255, alpha));
            p.drawPolygon(dash);
        }
    }

    // 道路边线
    for (double edge : {-halfRoad, halfRoad}) {
        QPen edgePen(QColor(255, 255, 255, 230));
        edgePen.setWidthF(2.0);
        edgePen.setCapStyle(Qt::RoundCap);
        p.setPen(edgePen);
        p.drawLine(QPointF(pr.xOf(nearD, edge), pr.yOf(nearD)),
                   QPointF(pr.xOf(farD, edge), pr.yOf(farD)));
    }

    // 远处雾化，融入天际
    QLinearGradient haze(0, pr.horizonY, 0, pr.horizonY + H * 0.18);
    haze.setColorAt(0.0, QColor(246, 250, 255, 130));
    haze.setColorAt(1.0, QColor(246, 250, 255, 0));
    p.fillRect(QRectF(0, pr.horizonY, W, H * 0.18), haze);

    // ---------- 路面滚动：柔和周期明暗纹理，随里程平滑滚向 ego ----------
    // 用纵向渐变 + 余弦软脉冲替代硬边光带，避免出现一条条残影
    {
        QPainterPath roadClip;
        roadClip.addPolygon(road);
        p.save();
        p.setClipPath(roadClip, Qt::IntersectClip);

        const double period = 14.0;
        const double pi = 3.14159265358979323846;
        const double yTop = pr.yOf(farD);
        const double yBot = pr.yOf(nearD);
        QLinearGradient smooth(0, yBot, 0, yTop);
        const int stopCount = 48;
        for (int i = 0; i <= stopCount; ++i) {
            const double y = yBot + (yTop - yBot) * i / stopCount;
            const double d = pr.K / (y - pr.horizonY);
            const double phase = std::fmod((d + traveled_) / period, 1.0);
            const double q = 0.5 + 0.5 * std::cos(2.0 * pi * phase);
            const double bell = q * q;                 // 软脉冲，边缘无硬切
            const double fade = std::clamp(nearD / d, 0.0, 1.0);
            const int alpha = static_cast<int>(46.0 * bell * fade);
            smooth.setColorAt(static_cast<double>(i) / stopCount,
                              QColor(255, 255, 255, alpha));
        }
        p.fillRect(QRectF(0, yTop, W, yBot - yTop + 1.0), smooth);
        p.restore();
    }

    // ---------- ego 规划路径：浅蓝带 + 箭头 ----------
    if (ego) {
        const double egoLat = lateralLane(*ego);
        const double w0 = (egoLat - (laneCount - 1) / 2.0) * laneWidth;

        QPolygonF band;
        const int seg = 10;
        for (int i = 0; i <= seg; ++i) {
            const double d = 12.0 + 108.0 * i / seg;
            band << QPointF(pr.xOf(d, w0 - 0.85), pr.yOf(d));
        }
        for (int i = seg; i >= 0; --i) {
            const double d = 12.0 + 108.0 * i / seg;
            band << QPointF(pr.xOf(d, w0 + 0.85), pr.yOf(d));
        }
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(47, 124, 246, 26));
        p.drawPolygon(band);

        for (double d : {18.0, 32.0, 48.0, 66.0, 88.0, 112.0}) {
            const double a = std::clamp(230.0 * (1.0 - (d - 18.0) / 110.0), 70.0, 230.0);
            drawChevron(p, QPointF(pr.xOf(d, w0), pr.yOf(d)),
                        std::clamp(pr.scale(d) * 1.1, 5.0, 22.0),
                        QColor(47, 124, 246, static_cast<int>(a)));
        }
    }

    // ---------- 车辆（远→近，painter 算法）----------
    struct Item {
        const Vehicle* v;
        double d;
    };
    std::vector<Item> items;
    items.reserve(road_->vehicles.size());
    for (const auto& kv : road_->vehicles) {
        if (kv.second.id == 0) continue;
        const double d = kv.second.x - camX;
        if (d > nearD - 1.0 && d < farD) items.push_back({&kv.second, d});
    }
    std::sort(items.begin(), items.end(),
              [](const Item& a, const Item& b) { return a.d > b.d; });

    for (const Item& it : items) {
        const Vehicle& v = *it.v;
        const double lat = lateralLane(v);
        const double w = (lat - (laneCount - 1) / 2.0) * laneWidth;
        const QPointF c(pr.xOf(it.d, w), pr.yOf(it.d));

        const double spriteW = std::clamp(1.8 * pr.scale(it.d), 12.0, 170.0);
        const double spriteH = spriteW * 0.62;
        const QRectF body(c.x() - spriteW / 2.0, c.y() - spriteH / 2.0,
                          spriteW, spriteH);
        const bool changing = (v.lcState == LaneChangeState::Changing);

        // 检测框：四角括标 + 极淡底色
        const QRectF box = body.adjusted(-8.0, -8.0, 8.0, 8.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(47, 124, 246, changing ? 20 : 10));
        p.drawRoundedRect(box, 6.0, 6.0);
        drawCornerBrackets(
            p, box,
            changing ? theme::kWarn : QColor(47, 124, 246, 200),
            std::clamp(spriteW * 0.16, 5.0, 12.0));

        drawRearCar(p, body, v.id, false, changing);

        if (spriteW > 48.0) {
            p.setFont(uiFont(10, true));
            p.setPen(theme::kTextDim);
            p.drawText(QRectF(c.x() - 30.0, body.bottom() + 2.0, 60.0, 14.0),
                       Qt::AlignCenter, QString::number(v.id));
        }
    }

    // ---------- ego 固定尺寸精灵 + 雷达光环 ----------
    const double egoW = std::clamp(W * 0.115, 130.0, 185.0);
    const double egoH = egoW * 0.62;
    // ego 精灵所在深度（y=H*0.80）处的横向比例尺
    const double egoLatScale = H * 0.80 - pr.horizonY;
    const QPointF egoPt(W / 2.0 + (egoWorldW - pr.camW) * egoLatScale,
                        H * 0.80);
    const QRectF egoBody(egoPt.x() - egoW / 2.0, egoPt.y() - egoH / 2.0,
                         egoW, egoH);
    const double egoSpeed = ego ? ego->v : 0.0;

    // ---- 速度线：向车尾两侧掠过的短亮线，强调 ego 正在前进 ----
    if (!paused_ && egoSpeed > 4.0) {
        QPen streak;
        streak.setCapStyle(Qt::RoundCap);
        for (int side : {-1, 1}) {
            for (int i = 0; i < 3; ++i) {
                const double phase =
                    std::fmod(animTime_ * 1.55 + i / 3.0, 1.0);
                const double yy = egoPt.y() + 30.0 + phase * 215.0;
                const double xx =
                    egoPt.x() + side * (egoW * 0.78 + phase * egoW * 1.75);
                const double len = 12.0 + phase * 26.0;
                const int alpha = static_cast<int>((1.0 - phase) * 95);
                streak.setColor(QColor(110, 155, 225, alpha));
                streak.setWidthF(2.0 + phase * 1.6);
                p.setPen(streak);
                p.drawLine(QPointF(xx, yy),
                           QPointF(xx + side * len * 0.35, yy + len));
            }
        }
    }

    // ---- 刹车辉光：减速时车尾泛起红光 ----
    const bool braking = ego && ego->a < -0.12;
    if (braking) {
        QRadialGradient brakeGlow(egoPt, egoW * 1.25);
        brakeGlow.setColorAt(0.0, QColor(235, 60, 70, 85));
        brakeGlow.setColorAt(0.55, QColor(235, 60, 70, 25));
        brakeGlow.setColorAt(1.0, QColor(235, 60, 70, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(brakeGlow);
        p.drawEllipse(egoPt, egoW * 1.25, egoW * 1.25);
    }

    // ---- 悬挂起伏：仅极轻微上下平移，无任何横向/缩放动作 ----
    const double bobFreq = 3.2 + egoSpeed * 0.14;
    const double bobY = std::sin(animTime_ * bobFreq) * 1.2;

    p.save();
    p.translate(0.0, bobY);

    // 径向辉光
    QRadialGradient glow(egoPt, egoW * 1.5);
    glow.setColorAt(0.0, QColor(47, 124, 246, 70));
    glow.setColorAt(0.6, QColor(47, 124, 246, 18));
    glow.setColorAt(1.0, QColor(47, 124, 246, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(egoPt, egoW * 1.5, egoW * 1.5);

    // 雷达环（脉冲呼吸 + 透视压扁）
    for (int k = 0; k < 3; ++k) {
        const double wave = std::sin(animTime_ * 2.3 + k * 1.5);
        const double rx = egoW * (0.75 + 0.55 * k) * (1.0 + 0.045 * wave);
        const double ry = rx * 0.36;
        const int alpha = static_cast<int>(
            std::clamp(95.0 - 22.0 * k + 24.0 * wave, 40.0, 130.0));
        QPen ring(QColor(47, 124, 246, alpha));
        ring.setWidthF(1.5);
        p.setPen(ring);
        p.setBrush(QColor(47, 124, 246, 10));
        p.drawEllipse(egoPt, rx, ry);
    }

    if (ego) {
        drawRearCar(p, egoBody, 0, true,
                    ego->lcState == LaneChangeState::Changing);
        // EGO 徽标
        p.setFont(uiFont(10, true));
        const QString tag = QStringLiteral("EGO");
        const double bw = p.fontMetrics().horizontalAdvance(tag) + 16.0;
        const QRectF badge(egoPt.x() - bw / 2.0, egoBody.top() - 22.0, bw, 17.0);
        p.setPen(Qt::NoPen);
        p.setBrush(theme::kAccent);
        p.drawRoundedRect(badge, 8.0, 8.0);
        p.setPen(QColor("#FFFFFF"));
        p.drawText(badge, Qt::AlignCenter, tag);
    } else {
        p.setPen(theme::kDanger);
        p.setFont(uiFont(13, true));
        p.drawText(QRectF(egoPt.x() - 120, egoPt.y() - 14, 240, 24),
                   Qt::AlignCenter, QStringLiteral("ego 已驶出道路"));
    }

    p.restore();

    // ---------- 顶部 HUD：图例 + 遥测 ----------
    const double hudY = 22.0;
    {
        double lx = 18.0;
        drawLegendItem(p, lx, hudY, theme::kAccent,
                       QStringLiteral("EGO 智能车"));
        drawLegendItem(p, lx, hudY, QColor(0xB9, 0xC6, 0xD8),
                       QStringLiteral("社会车辆"));
        drawLegendItem(p, lx, hudY, theme::kWarn,
                       QStringLiteral("换道中"));

        QVector<Chip> chips;
        if (ego) {
            const Vehicle* lead = road_->leaderInLane(ego->lane, ego->x, ego->id);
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
            chips.push_back({"状态", QStringLiteral("ego 已驶出"),
                             theme::kDanger});
        }
        const double totalW = chipsTotalWidth(p, chips);
        drawChips(p, W - 16.0 - totalW, hudY - 12.0, 28.0, chips);
    }

    // ---------- 底部浮动：全路段概览卡 ----------
    const QRectF miniCard(16.0, H - 66.0, W - 32.0, 52.0);
    p.setPen(QPen(theme::kStroke, 1.0));
    p.setBrush(QColor(255, 255, 255, 238));
    p.drawRoundedRect(miniCard, 12.0, 12.0);

    const double trackY = miniCard.bottom() - 14.0;
    const double x0 = miniCard.left() + 18.0;
    const double x1 = miniCard.right() - 18.0;
    const double trackW = x1 - x0;

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(214, 224, 238));
    p.drawRoundedRect(QRectF(x0, trackY - 3.0, trackW, 6.0), 3.0, 3.0);

    // 视窗高亮
    const double viewLen = std::min(viewLength_, roadLength);
    double viewStart = ego ? ego->x - viewLen * 0.32 : 0.0;
    viewStart = std::clamp(viewStart, 0.0, std::max(0.0, roadLength - viewLen));
    const double vx0 = x0 + std::clamp(viewStart / roadLength, 0.0, 1.0) * trackW;
    const double vx1 =
        x0 + std::clamp((viewStart + viewLen) / roadLength, 0.0, 1.0) * trackW;
    p.setBrush(QColor(47, 124, 246, 60));
    p.drawRoundedRect(QRectF(vx0, trackY - 6.0, std::max(10.0, vx1 - vx0), 12.0),
                      5.0, 5.0);

    for (const auto& kv : road_->vehicles) {
        const Vehicle& v = kv.second;
        const double t = std::clamp(v.x / roadLength, 0.0, 1.0);
        const QPointF d(x0 + t * trackW, trackY);
        if (v.id == 0) {
            p.setPen(QPen(QColor(47, 124, 246, 120), 1.2));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(d, 7.0, 7.0);
            p.setPen(Qt::NoPen);
            p.setBrush(theme::kAccent);
            p.drawEllipse(d, 3.8, 3.8);
        } else {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(150, 166, 188));
            p.drawEllipse(d, 2.3, 2.3);
        }
    }

    p.setFont(uiFont(10));
    p.setPen(theme::kTextDim);
    p.drawText(QPointF(x0, miniCard.top() + 16.0),
               QStringLiteral("全路段 0–%1 m").arg(roadLength, 0, 'f', 0));
    const QString info = QStringLiteral("视窗 %1 m · 起点 %2 m")
                             .arg(viewLen, 0, 'f', 0)
                             .arg(viewStart, 0, 'f', 0);
    p.drawText(QPointF(x1 - p.fontMetrics().horizontalAdvance(info),
                       miniCard.top() + 16.0),
               info);

    // ---------- 暂停遮罩 ----------
    if (paused_) {
        p.fillRect(rect(), QColor(234, 241, 249, 150));

        const QString t1 = QStringLiteral("已暂停");
        const QString t2 = QStringLiteral("按空格或点击「开始」继续仿真");
        p.setFont(uiFont(15, true));
        const int w1 = p.fontMetrics().horizontalAdvance(t1);
        p.setFont(uiFont(11));
        const int w2 = p.fontMetrics().horizontalAdvance(t2);
        const double pw = std::max(w1, w2) + 56.0;
        const QRectF pill(W / 2.0 - pw / 2.0, H * 0.42, pw, 62.0);

        p.setPen(QPen(theme::kStroke, 1.0));
        p.setBrush(QColor(255, 255, 255, 245));
        p.drawRoundedRect(pill, 14.0, 14.0);

        p.setFont(uiFont(15, true));
        p.setPen(theme::kText);
        p.drawText(QRectF(pill.left(), pill.top() + 9.0, pill.width(), 22.0),
                   Qt::AlignCenter, t1);
        p.setFont(uiFont(11));
        p.setPen(theme::kTextDim);
        p.drawText(QRectF(pill.left(), pill.top() + 33.0, pill.width(), 18.0),
                   Qt::AlignCenter, t2);
    }
}
