#include "ControlPanel.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <algorithm>

namespace {
QDoubleSpinBox* makeSpin(double min, double max, double step, int decimals) {
    auto* s = new QDoubleSpinBox;
    s->setRange(min, max);
    s->setSingleStep(step);
    s->setDecimals(decimals);
    return s;
}
}  // namespace

ControlPanel::ControlPanel(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);

    // ---- 运行控制 ----
    auto* grpRun = new QGroupBox("运行控制");
    auto* runLayout = new QVBoxLayout(grpRun);
    auto* btnRow = new QGridLayout;
    auto* btnStart = new QPushButton("开始");
    auto* btnPause = new QPushButton("暂停");
    auto* btnStep = new QPushButton("单步");
    auto* btnReset = new QPushButton("重置");
    btnRow->addWidget(btnStart, 0, 0);
    btnRow->addWidget(btnPause, 0, 1);
    btnRow->addWidget(btnStep, 0, 2);
    btnRow->addWidget(btnReset, 0, 3);
    runLayout->addLayout(btnRow);

    scenario_ = new QComboBox;
    scenario_->addItem("换道演示（默认）");
    scenario_->addItem("跟驰场景");
    scenario_->addItem("自由流场景");
    runLayout->addWidget(new QLabel("场景选择："));
    runLayout->addWidget(scenario_);
    root->addWidget(grpRun);

    connect(btnStart, &QPushButton::clicked, this,
            &ControlPanel::startRequested);
    connect(btnPause, &QPushButton::clicked, this,
            &ControlPanel::pauseRequested);
    connect(btnStep, &QPushButton::clicked, this,
            &ControlPanel::stepRequested);
    connect(btnReset, &QPushButton::clicked, this,
            &ControlPanel::resetRequested);

    // ---- 参数调节 ----
    auto* grpParam = new QGroupBox("参数调节（IDM / MOBIL）");
    auto* grid = new QGridLayout(grpParam);

    spT_ = makeSpin(0.5, 5.0, 0.1, 1);
    spA_ = makeSpin(0.5, 5.0, 0.1, 1);
    spB_ = makeSpin(0.5, 8.0, 0.1, 1);
    spS0_ = makeSpin(0.5, 8.0, 0.1, 1);
    spPolite_ = makeSpin(0.0, 1.0, 0.05, 2);
    spAth_ = makeSpin(0.0, 2.0, 0.05, 2);
    spBSafe_ = makeSpin(0.5, 10.0, 0.1, 1);

    int row = 0;
    grid->addWidget(new QLabel("车头时距 T(s)"), row, 0);
    grid->addWidget(spT_, row, 1);
    ++row;
    grid->addWidget(new QLabel("最大加速度 a(m/s²)"), row, 0);
    grid->addWidget(spA_, row, 1);
    ++row;
    grid->addWidget(new QLabel("舒适减速度 b(m/s²)"), row, 0);
    grid->addWidget(spB_, row, 1);
    ++row;
    grid->addWidget(new QLabel("静止间距 s0(m)"), row, 0);
    grid->addWidget(spS0_, row, 1);
    ++row;
    grid->addWidget(new QLabel("礼貌系数 p"), row, 0);
    grid->addWidget(spPolite_, row, 1);
    ++row;
    grid->addWidget(new QLabel("激励阈值 Δa_th"), row, 0);
    grid->addWidget(spAth_, row, 1);
    ++row;
    grid->addWidget(new QLabel("安全减速度 b_safe"), row, 0);
    grid->addWidget(spBSafe_, row, 1);
    root->addWidget(grpParam);

    for (QDoubleSpinBox* s : {spT_, spA_, spB_, spS0_, spPolite_, spAth_,
                              spBSafe_}) {
        connect(s, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
                &ControlPanel::applyParams);
    }

    // ---- 实时车辆数据 ----
    auto* grpData = new QGroupBox("车辆实时数据");
    auto* dataLayout = new QVBoxLayout(grpData);
    table_ = new QTableWidget(0, 7);
    table_->setHorizontalHeaderLabels(
        {"id", "车道", "x(m)", "v(m/s)", "a(m/s²)", "间距(m)", "状态"});
    table_->horizontalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dataLayout->addWidget(table_);
    root->addWidget(grpData, 3);

    // ---- 结果统计 ----
    auto* grpResult = new QGroupBox("结果统计");
    auto* resultLayout = new QGridLayout(grpResult);
    lblTime_ = new QLabel("0.0 s");
    lblCount_ = new QLabel("0");
    lblLC_ = new QLabel("0");
    lblAvgV_ = new QLabel("0.0 m/s");
    resultLayout->addWidget(new QLabel("仿真时间："), 0, 0);
    resultLayout->addWidget(lblTime_, 0, 1);
    resultLayout->addWidget(new QLabel("在途车辆："), 1, 0);
    resultLayout->addWidget(lblCount_, 1, 1);
    resultLayout->addWidget(new QLabel("换道次数："), 2, 0);
    resultLayout->addWidget(lblLC_, 2, 1);
    resultLayout->addWidget(new QLabel("平均速度："), 3, 0);
    resultLayout->addWidget(lblAvgV_, 3, 1);
    root->addWidget(grpResult);
}

void ControlPanel::bind(Simulation* sim) {
    sim_ = sim;
    laneChanges_ = 0;
    prevChanging_.clear();
    if (sim_ == nullptr) return;

    const QSignalBlocker b1(spT_), b2(spA_), b3(spB_), b4(spS0_),
        b5(spPolite_), b6(spAth_), b7(spBSafe_);
    spT_->setValue(sim_->idmParams.T);
    spA_->setValue(sim_->idmParams.a);
    spB_->setValue(sim_->idmParams.b);
    spS0_->setValue(sim_->idmParams.s0);
    spPolite_->setValue(sim_->mobilParams.politeness);
    spAth_->setValue(sim_->mobilParams.deltaAth);
    spBSafe_->setValue(sim_->mobilParams.bSafe);
}

void ControlPanel::applyParams() {
    if (sim_ == nullptr) return;
    sim_->idmParams.T = spT_->value();
    sim_->idmParams.a = spA_->value();
    sim_->idmParams.b = spB_->value();
    sim_->idmParams.s0 = spS0_->value();
    sim_->mobilParams.politeness = spPolite_->value();
    sim_->mobilParams.deltaAth = spAth_->value();
    sim_->mobilParams.bSafe = spBSafe_->value();
}

int ControlPanel::scenarioIndex() const { return scenario_->currentIndex(); }

void ControlPanel::refresh(double simTime) {
    if (sim_ == nullptr) return;

    // 收集并按 id 排序，保证表格稳定
    std::vector<int> ids;
    ids.reserve(sim_->road.vehicles.size());
    for (const auto& kv : sim_->road.vehicles) ids.push_back(kv.first);
    std::sort(ids.begin(), ids.end());

    table_->setRowCount(static_cast<int>(ids.size()));
    double speedSum = 0.0;
    int r = 0;
    for (int id : ids) {
        const Vehicle& v = sim_->road.vehicles.at(id);
        const Vehicle* lead = sim_->road.leaderInLane(v.lane, v.x);
        double gap = lead ? lead->rearX() - v.x : -1.0;
        speedSum += v.v;

        auto set = [&](int col, const QString& text) {
            table_->setItem(r, col, new QTableWidgetItem(text));
        };
        set(0, QString::number(v.id));
        set(1, QString::number(v.lane));
        set(2, QString::number(v.x, 'f', 1));
        set(3, QString::number(v.v, 'f', 2));
        set(4, QString::number(v.a, 'f', 2));
        set(5, gap >= 0 ? QString::number(gap, 'f', 1) : QString("—"));
        set(6, QString::fromStdString(v.stateTag()));
        ++r;

        // 换道边沿检测（Keep -> Changing 计数一次）
        bool changing = (v.lcState == LaneChangeState::Changing);
        auto it = prevChanging_.find(id);
        if (changing && (it == prevChanging_.end() || !it->second))
            ++laneChanges_;
        prevChanging_[id] = changing;
    }

    int n = static_cast<int>(ids.size());
    lblTime_->setText(QString::number(simTime, 'f', 1) + " s");
    lblCount_->setText(QString::number(n));
    lblLC_->setText(QString::number(laneChanges_));
    lblAvgV_->setText(
        QString::number(n > 0 ? speedSum / n : 0.0, 'f', 2) + " m/s");
}
