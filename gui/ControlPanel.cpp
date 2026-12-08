#include "ControlPanel.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include "Scenario.h"
#include "Theme.h"

namespace {

// 卡片：标题行（可放右侧小按钮）+ 内容区
QFrame* makeCard(const QString& title, QVBoxLayout*& bodyOut,
                 QWidget* headerExtra = nullptr) {
    auto* card = new QFrame;
    card->setObjectName("card");

    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(12, 10, 12, 12);
    outer->setSpacing(8);

    auto* head = new QHBoxLayout;
    head->setContentsMargins(0, 0, 0, 0);
    head->setSpacing(8);
    auto* titleLabel = new QLabel(title);
    titleLabel->setObjectName("cardTitle");
    head->addWidget(titleLabel);
    head->addStretch(1);
    if (headerExtra != nullptr) head->addWidget(headerExtra);
    outer->addLayout(head);

    bodyOut = outer;
    return card;
}

// 指标块：大数字 + 小标题
QFrame* makeKpiTile(const QString& caption, QLabel** valueOut) {
    auto* tile = new QFrame;
    tile->setObjectName("kpi");

    auto* lay = new QVBoxLayout(tile);
    lay->setContentsMargins(10, 5, 10, 6);
    lay->setSpacing(0);

    auto* value = new QLabel("—");
    value->setObjectName("kpiValue");
    auto* cap = new QLabel(caption);
    cap->setObjectName("kpiCaption");

    lay->addWidget(value);
    lay->addWidget(cap);
    *valueOut = value;
    return tile;
}

// 状态机标签 → 中文短标签
QString stateText(LaneChangeState s) {
    switch (s) {
        case LaneChangeState::Keep:      return QStringLiteral("保持");
        case LaneChangeState::Changing:  return QStringLiteral("换道中");
        case LaneChangeState::WantLeft:  return QStringLiteral("想左");
        case LaneChangeState::WantRight: return QStringLiteral("想右");
        case LaneChangeState::Abort:     return QStringLiteral("中止");
    }
    return QStringLiteral("—");
}

}  // namespace

ControlPanel::ControlPanel(QWidget* parent) : QWidget(parent) {
    setMinimumWidth(400);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 4, 0);
    root->setSpacing(10);

    // ---------- 运行控制 ----------
    QVBoxLayout* runBody = nullptr;
    auto* runCard = makeCard("运行控制", runBody);

    auto* btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    btnStart_ = new QPushButton("开始");
    btnStart_->setObjectName("primary");
    btnPause_ = new QPushButton("暂停");
    auto* btnStep = new QPushButton("单步");
    auto* btnReset = new QPushButton("重置");
    for (QPushButton* b : {btnStart_, btnPause_, btnStep, btnReset}) {
        b->setCursor(Qt::PointingHandCursor);
        btnRow->addWidget(b);
    }
    btnStart_->setToolTip("启动仿真（空格）");
    btnPause_->setToolTip("暂停仿真（空格）");
    btnStep->setToolTip("单步推进一个时间步（Ctrl+→）");
    btnReset->setToolTip("回到初始状态并清空计时（Ctrl+R）");
    runBody->addLayout(btnRow);

    auto* sceneRow = new QHBoxLayout;
    sceneRow->setSpacing(8);
    auto* sceneLabel = new QLabel("场景");
    sceneLabel->setObjectName("fieldLabel");
    scenario_ = new QComboBox;
    // 场景列表来自 Scenario 工厂（内核），界面不再自己罗列/维护场景名
    for (int i = 0; i < Scenario::count(); ++i)
        scenario_->addItem(QString::fromUtf8(Scenario::name(Scenario::byIndex(i))));
    scenario_->setToolTip("场景布局由内核 Scenario 模块统一定义（道路环境组维护）");
    sceneRow->addWidget(sceneLabel);
    sceneRow->addWidget(scenario_, 1);
    runBody->addLayout(sceneRow);
    root->addWidget(runCard);

    // ---------- 运行指标 ----------
    QVBoxLayout* kpiBody = nullptr;
    auto* kpiCard = makeCard("运行指标", kpiBody);
    auto* kpiGrid = new QGridLayout;
    kpiGrid->setHorizontalSpacing(8);
    kpiGrid->setVerticalSpacing(6);
    kpiGrid->addWidget(makeKpiTile("在途车辆 / 辆", &lblCount_), 0, 0);
    kpiGrid->addWidget(makeKpiTile("平均速度 / m·s⁻¹", &lblAvgV_), 0, 1);
    kpiGrid->addWidget(makeKpiTile("换道次数", &lblLC_), 1, 0);
    kpiGrid->addWidget(makeKpiTile("仿真时间 / s", &lblTime_), 1, 1);
    kpiBody->addLayout(kpiGrid);
    root->addWidget(kpiCard);

    // ---------- 参数调节 ----------
    auto* btnDefault = new QPushButton("恢复默认");
    btnDefault->setObjectName("tiny");
    btnDefault->setCursor(Qt::PointingHandCursor);
    QVBoxLayout* prmBody = nullptr;
    auto* prmCard = makeCard("IDM / MOBIL 参数", prmBody, btnDefault);

    auto* prmGrid = new QGridLayout;
    prmGrid->setHorizontalSpacing(10);
    prmGrid->setVerticalSpacing(4);
    prmGrid->setColumnStretch(1, 1);
    int r = 0;
    addParamRow(prmGrid, r++, pT_, "车头时距 T",
                "IDM：期望车头时距，越大跟车越远（秒）", 0.5, 5.0, 0.1, 1, 1.5);
    addParamRow(prmGrid, r++, pA_, "最大加速度 a",
                "IDM：起步与加速能力上限（m/s²）", 0.5, 5.0, 0.1, 1, 1.5);
    addParamRow(prmGrid, r++, pB_, "舒适减速度 b",
                "IDM：常规制动强度，越大跟车越激进（m/s²）", 0.5, 8.0, 0.1, 1,
                2.0);
    addParamRow(prmGrid, r++, pS0_, "静止间距 s0",
                "IDM：完全停下时与前车保留的最小距离（米）", 0.5, 8.0, 0.1,
                1, 2.0);
    addParamRow(prmGrid, r++, pPolite_, "礼貌系数 p",
                "MOBIL：0 = 完全自私，越大越照顾目标车道后车", 0.0, 1.0, 0.05,
                2, 0.3);
    addParamRow(prmGrid, r++, pAth_, "激励阈值 Δa_th",
                "MOBIL：换道收益必须超过该阈值才执行（m/s²）", 0.0, 2.0, 0.05,
                2, 0.2);
    addParamRow(prmGrid, r++, pBSafe_, "安全减速度 b_safe",
                "MOBIL：不允许让目标车道后车的减速度超过此值（m/s²）", 0.5,
                10.0, 0.1, 1, 4.0);
    prmBody->addLayout(prmGrid);
    root->addWidget(prmCard);

    // ---------- 车辆实时数据 ----------
    QVBoxLayout* tblBody = nullptr;
    auto* tblCard = makeCard("车辆实时数据", tblBody);

    table_ = new QTableWidget(0, 6);
    table_->setHorizontalHeaderLabels(
        {"ID", "车道", "x(m)", "v(m/s)", "间距", "状态"});
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(26);
    table_->setShowGrid(false);
    table_->setAlternatingRowColors(true);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table_->setFocusPolicy(Qt::NoFocus);

    QHeaderView* hh = table_->horizontalHeader();
    hh->setSectionResizeMode(QHeaderView::Fixed);
    hh->setSectionResizeMode(5, QHeaderView::Stretch);
    hh->setHighlightSections(false);
    table_->setColumnWidth(0, 42);
    table_->setColumnWidth(1, 52);
    table_->setColumnWidth(2, 66);
    table_->setColumnWidth(3, 66);
    table_->setColumnWidth(4, 62);
    table_->setMinimumHeight(236);  // 约 9 行可见，车多时靠内部滚动
    table_->setToolTip("蓝色行 = 智能车 ego（id 0）");
    tblBody->addWidget(table_);
    root->addWidget(tblCard, 1);

    // ---------- 信号 ----------
    connect(btnStart_, &QPushButton::clicked, this,
            &ControlPanel::startRequested);
    connect(btnPause_, &QPushButton::clicked, this,
            &ControlPanel::pauseRequested);
    connect(btnStep, &QPushButton::clicked, this,
            &ControlPanel::stepRequested);
    connect(btnReset, &QPushButton::clicked, this,
            &ControlPanel::resetRequested);
    connect(btnDefault, &QPushButton::clicked, this,
            &ControlPanel::restoreDefaults);
    connect(scenario_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &ControlPanel::scenarioChanged);

    setRunning(false);
}

void ControlPanel::addParamRow(QGridLayout* grid, int row, ParamRow& rowRef,
                               const QString& text, const QString& tip,
                               double min, double max, double step,
                               int decimals, double value) {
    auto* label = new QLabel(text);
    label->setObjectName("fieldLabel");
    label->setToolTip(tip);

    auto* slider = new QSlider(Qt::Horizontal);
    slider->setRange(static_cast<int>(std::lround(min * 100.0)),
                     static_cast<int>(std::lround(max * 100.0)));
    slider->setSingleStep(static_cast<int>(std::lround(step * 100.0)));
    slider->setPageStep(static_cast<int>(std::lround(step * 100.0)) * 5);
    slider->setValue(static_cast<int>(std::lround(value * 100.0)));
    slider->setToolTip(tip);
    slider->setCursor(Qt::SizeHorCursor);

    auto* spin = new QDoubleSpinBox;
    spin->setRange(min, max);
    spin->setSingleStep(step);
    spin->setDecimals(decimals);
    spin->setValue(value);
    spin->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    spin->setFixedWidth(64);
    spin->setButtonSymbols(QAbstractSpinBox::NoButtons);  // 箭头隐藏，靠滑杆拖

    grid->addWidget(label, row, 0);
    grid->addWidget(slider, row, 1);
    grid->addWidget(spin, row, 2);

    rowRef.slider = slider;
    rowRef.spin = spin;
    rowRef.defaultValue = value;

    connect(slider, &QSlider::valueChanged, this,
            [this, spin](int v) {
                const QSignalBlocker block(spin);
                spin->setValue(v / 100.0);
                applyParams();
            });
    connect(spin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            [this, slider](double v) {
                const QSignalBlocker block(slider);
                slider->setValue(static_cast<int>(std::lround(v * 100.0)));
                applyParams();
            });
}

void ControlPanel::bind(Simulation* sim) {
    sim_ = sim;
    laneChanges_ = 0;
    prevChanging_.clear();
    if (sim_ == nullptr) return;

    struct Pair {
        ParamRow* row;
        double value;
    };
    const Pair pairs[] = {
        {&pT_, sim_->idmParams.T},
        {&pA_, sim_->idmParams.a},
        {&pB_, sim_->idmParams.b},
        {&pS0_, sim_->idmParams.s0},
        {&pPolite_, sim_->mobilParams.politeness},
        {&pAth_, sim_->mobilParams.deltaAth},
        {&pBSafe_, sim_->mobilParams.bSafe},
    };
    for (const Pair& p : pairs) {
        const QSignalBlocker b1(p.row->slider);
        const QSignalBlocker b2(p.row->spin);
        p.row->spin->setValue(p.value);
        p.row->slider->setValue(static_cast<int>(std::lround(p.value * 100.0)));
    }
}

void ControlPanel::applyParams() {
    if (sim_ == nullptr) return;
    sim_->idmParams.T = pT_.spin->value();
    sim_->idmParams.a = pA_.spin->value();
    sim_->idmParams.b = pB_.spin->value();
    sim_->idmParams.s0 = pS0_.spin->value();
    sim_->mobilParams.politeness = pPolite_.spin->value();
    sim_->mobilParams.deltaAth = pAth_.spin->value();
    sim_->mobilParams.bSafe = pBSafe_.spin->value();
}

void ControlPanel::restoreDefaults() {
    for (ParamRow* row : {&pT_, &pA_, &pB_, &pS0_, &pPolite_, &pAth_,
                          &pBSafe_}) {
        const QSignalBlocker b1(row->slider);
        const QSignalBlocker b2(row->spin);
        row->spin->setValue(row->defaultValue);
        row->slider->setValue(
            static_cast<int>(std::lround(row->defaultValue * 100.0)));
    }
    applyParams();
}

int ControlPanel::scenarioIndex() const { return scenario_->currentIndex(); }

// 由主窗口设定默认场景：只改显示，不触发 scenarioChanged（避免重建两次仿真）
void ControlPanel::setScenarioIndex(int index) {
    if (scenario_ == nullptr || index < 0 || index >= scenario_->count()) return;
    const QSignalBlocker blocker(scenario_);
    scenario_->setCurrentIndex(index);
}

void ControlPanel::setRunning(bool running) {
    btnStart_->setEnabled(!running);
    btnPause_->setEnabled(running);
}

void ControlPanel::refresh(double simTime) {
    if (sim_ == nullptr) return;

    // 收集并按 id 排序，保证表格行稳定
    std::vector<int> ids;
    ids.reserve(sim_->road.vehicles.size());
    for (const auto& kv : sim_->road.vehicles) ids.push_back(kv.first);
    std::sort(ids.begin(), ids.end());

    table_->setRowCount(static_cast<int>(ids.size()));
    double speedSum = 0.0;
    int r = 0;
    for (int id : ids) {
        const Vehicle& v = sim_->road.vehicles.at(id);
        const Vehicle* lead = sim_->road.leaderInLane(v.lane, v.x, v.id);
        const double gap = lead ? lead->rearX() - v.x : -1.0;
        speedSum += v.v;

        const bool isEgo = (v.id == 0);
        auto set = [&](int col, const QString& text,
                       const QColor& color = QColor()) {
            auto* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            if (color.isValid()) item->setForeground(color);
            if (isEgo) {
                QFont f = item->font();
                f.setBold(true);
                item->setFont(f);
                item->setBackground(theme::kAccentSoft);
            }
            table_->setItem(r, col, item);
        };

        set(0, isEgo ? QStringLiteral("0 ★") : QString::number(v.id),
            isEgo ? theme::kAccent : theme::kText);
        set(1, QString::number(v.lane));
        set(2, QString::number(v.x, 'f', 1));
        set(3, QString::number(v.v, 'f', 2));
        set(4, gap >= 0 ? QString::number(gap, 'f', 1) : QStringLiteral("—"));
        set(5, stateText(v.lcState),
            v.lcState == LaneChangeState::Changing ? theme::kWarn
            : v.lcState == LaneChangeState::Abort  ? theme::kDanger
                                                   : theme::kTextDim);
        ++r;

        // 换道边沿检测（Keep -> Changing 计数一次）
        const bool changing = (v.lcState == LaneChangeState::Changing);
        auto it = prevChanging_.find(id);
        if (changing && (it == prevChanging_.end() || !it->second))
            ++laneChanges_;
        prevChanging_[id] = changing;
    }

    const int n = static_cast<int>(ids.size());
    lblTime_->setText(QString::number(simTime, 'f', 1));
    lblCount_->setText(QString::number(n));
    lblLC_->setText(QString::number(laneChanges_));
    lblAvgV_->setText(QString::number(n > 0 ? speedSum / n : 0.0, 'f', 2));
}