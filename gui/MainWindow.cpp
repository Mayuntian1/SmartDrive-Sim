#include "MainWindow.h"
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QScrollArea>
#include <QShortcut>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QScreen>
#include <algorithm>
#include "ControlPanel.h"
#include "RoadView.h"
#include "Theme.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("SmartDrive-Sim · 智能汽车行为决策仿真");
    setMinimumSize(1120, 720);

    // 按屏幕可用区域自适应，避免窗口被任务栏/缩放裁掉
    if (const QScreen* scr = screen()) {
        const QRect avail = scr->availableGeometry();
        resize(std::min(1480, avail.width() - 48),
               std::min(940, avail.height() - 48));
    } else {
        resize(1480, 940);
    }

    auto* root = new QWidget;
    root->setObjectName("root");
    auto* outer = new QVBoxLayout(root);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // ---------- 顶部标题栏 ----------
    auto* header = new QFrame;
    header->setObjectName("header");
    header->setFixedHeight(76);
    auto* hlay = new QHBoxLayout(header);
    hlay->setContentsMargins(24, 12, 24, 12);
    hlay->setSpacing(18);

    auto* titleBox = new QVBoxLayout;
    titleBox->setSpacing(3);
    auto* title = new QLabel("SmartDrive-Sim");
    title->setObjectName("appTitle");
    auto* subtitle =
        new QLabel("智能汽车跟驰与换道仿真 · IDM + MOBIL · 3 车道 × 800 m");
    subtitle->setObjectName("appSub");
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    hlay->addLayout(titleBox);
    hlay->addStretch(1);

    chip_ = new QLabel("已暂停");
    chip_->setObjectName("chip");
    chip_->setProperty("state", "paused");
    chip_->setAlignment(Qt::AlignCenter);
    hlay->addWidget(chip_, 0, Qt::AlignVCenter);

    auto* clockBox = new QVBoxLayout;
    clockBox->setSpacing(0);
    auto* clockCaption = new QLabel("仿真时间");
    clockCaption->setObjectName("clockUnit");
    clockCaption->setAlignment(Qt::AlignRight);
    clock_ = new QLabel("0.0 s");
    clock_->setObjectName("clock");
    clock_->setAlignment(Qt::AlignRight);
    clockBox->addWidget(clockCaption);
    clockBox->addWidget(clock_);
    hlay->addLayout(clockBox);

    outer->addWidget(header);

    // ---------- 主体 ----------
    auto* body = new QWidget;
    auto* blay = new QHBoxLayout(body);
    blay->setContentsMargins(16, 14, 16, 16);
    blay->setSpacing(14);

    panel_ = new ControlPanel;
    auto* panelScroll = new QScrollArea;
    panelScroll->setWidget(panel_);
    panelScroll->setWidgetResizable(true);
    panelScroll->setFrameShape(QFrame::NoFrame);
    panelScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    panelScroll->setFixedWidth(446);
    blay->addWidget(panelScroll);

    view_ = new RoadView;

    auto* viewCard = new QFrame;
    viewCard->setObjectName("card");
    auto* vlay = new QVBoxLayout(viewCard);
    vlay->setContentsMargins(16, 12, 16, 12);
    vlay->setSpacing(6);

    auto* vhead = new QHBoxLayout;
    vhead->setSpacing(10);
    auto* vtitle = new QLabel("道路视图");
    vtitle->setObjectName("viewTitle");
    auto* vhint = new QLabel("俯视 · 镜头跟随 ego · 顶部为 ego 遥测读数");
    vhint->setObjectName("viewHint");
    vhead->addWidget(vtitle);
    vhead->addStretch(1);
    vhead->addWidget(vhint);
    vlay->addLayout(vhead);
    vlay->addWidget(view_, 1);

    blay->addWidget(viewCard, 1);
    outer->addWidget(body, 1);

    setCentralWidget(root);

    // ---------- 定时器与信号 ----------
    timer_ = new QTimer(this);
    timer_->setInterval(33);  // 约 30 帧/秒，肉眼平滑
    connect(timer_, &QTimer::timeout, this, &MainWindow::tick);

    connect(panel_, &ControlPanel::startRequested, this, &MainWindow::start);
    connect(panel_, &ControlPanel::pauseRequested, this, &MainWindow::pause);
    connect(panel_, &ControlPanel::stepRequested, this,
            &MainWindow::stepOnce);
    connect(panel_, &ControlPanel::resetRequested, this, &MainWindow::reset);
    connect(panel_, &ControlPanel::scenarioChanged, this,
            &MainWindow::rebuildScenario);

    // 快捷键：空格 开始/暂停，Ctrl+→ 单步，Ctrl+R 重置
    auto* keySpace = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(keySpace, &QShortcut::activated, this, &MainWindow::toggleRun);
    auto* keyStep = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Right), this);
    connect(keyStep, &QShortcut::activated, this, &MainWindow::stepOnce);
    auto* keyReset = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_R), this);
    connect(keyReset, &QShortcut::activated, this, &MainWindow::reset);

    rebuildSimulation();
}

void MainWindow::rebuildSimulation() {
    sim_ = std::make_unique<Simulation>(800.0, 3, 3.5);
    buildScenario();
    panel_->bind(sim_.get());
    view_->setRoad(&sim_->road);
    simTime_ = 0.0;
    stepIndex_ = 0;
    view_->setPaused(!running_);
    view_->update();
    panel_->refresh(0.0);
    updateClock();
}

// 场景构造：默认场景沿用内核 seedScenario()，另外两套在界面层用公开接口组装。
// 密度按高速公路自由流下限取约 6 车/(km·车道)，同车道间距均 ≥160 m，
// 远大于 IDM 期望间距（s0+vT ≈ 40 m），不会触发急刹或连环换道。
// 后续任务4（道路组）给出场景工厂后，把这里替换成调用即可。
void MainWindow::buildScenario() {
    Road& road = sim_->road;
    if (scenario_ == 0) {
        // 换道演示：内核种子（0–180 m 段）原样保留，只在 380 m 以外补车，
        // 不影响 ego 早期的换道触发过程
        sim_->seedScenario();
        road.addVehicle(2, 380.0, 24.0, 25.0);
        road.addVehicle(1, 400.0, 22.0, 23.0);
        road.addVehicle(0, 430.0, 23.0, 24.0);
        road.addVehicle(2, 560.0, 23.0, 24.0);
        road.addVehicle(1, 580.0, 23.0, 24.0);
        road.addVehicle(0, 620.0, 24.0, 25.0);
        road.addVehicle(2, 740.0, 25.0, 26.0);
        road.addVehicle(1, 750.0, 22.0, 23.0);
        return;
    }

    road.vehicles.clear();
    road.nextId = 0;
    road.rebuildLaneIndex();

    if (scenario_ == 1) {
        // 跟驰：ego 所在车道只保留"慢前车"，保证长期稳态跟驰；
        // 两侧车道补成连续车流，营造真实的相邻车道环境
        road.addVehicle(1, 10.0, 20.0, 26.0);   // ego（id=0）
        road.addVehicle(1, 70.0, 13.0, 13.0);   // 慢前车
        road.addVehicle(0, 150.0, 24.0, 24.0);
        road.addVehicle(2, 230.0, 22.0, 22.0);
        road.addVehicle(0, 330.0, 24.0, 24.0);
        road.addVehicle(2, 410.0, 22.0, 22.0);
        road.addVehicle(0, 510.0, 24.0, 24.0);
        road.addVehicle(2, 590.0, 22.0, 22.0);
        road.addVehicle(0, 690.0, 24.0, 24.0);
        road.addVehicle(2, 760.0, 22.0, 22.0);
    } else {
        // 自由流：三车道各 5 车、间距 160 m 且错位排布，速度接近期望速度
        road.addVehicle(1, 10.0, 24.0, 30.0);   // ego（id=0）
        road.addVehicle(0, 60.0, 25.0, 25.0);
        road.addVehicle(2, 120.0, 23.0, 23.0);
        road.addVehicle(1, 170.0, 24.0, 24.0);
        road.addVehicle(0, 220.0, 26.0, 26.0);
        road.addVehicle(2, 280.0, 24.0, 24.0);
        road.addVehicle(1, 330.0, 25.0, 25.0);
        road.addVehicle(0, 380.0, 25.0, 25.0);
        road.addVehicle(2, 440.0, 23.0, 23.0);
        road.addVehicle(1, 490.0, 24.0, 24.0);
        road.addVehicle(0, 540.0, 26.0, 26.0);
        road.addVehicle(2, 600.0, 24.0, 24.0);
        road.addVehicle(1, 650.0, 25.0, 25.0);
        road.addVehicle(0, 700.0, 25.0, 25.0);
        road.addVehicle(2, 760.0, 24.0, 24.0);
    }
}

void MainWindow::tick() {
    if (sim_ == nullptr) return;
    simTime_ += sim_->dt;
    sim_->step(simTime_);
    ++stepIndex_;
    view_->update();
    panel_->refresh(simTime_);
    updateClock();
}

void MainWindow::start() {
    if (running_) return;
    running_ = true;
    timer_->start();
    view_->setPaused(false);
    panel_->setRunning(true);
    setChipState(true);
}

void MainWindow::pause() {
    if (!running_ && !timer_->isActive()) {
        setChipState(false);
        return;
    }
    running_ = false;
    timer_->stop();
    view_->setPaused(true);
    panel_->setRunning(false);
    setChipState(false);
}

void MainWindow::toggleRun() { running_ ? pause() : start(); }

void MainWindow::stepOnce() {
    if (running_) pause();
    tick();
}

void MainWindow::reset() {
    pause();
    rebuildSimulation();
}

void MainWindow::rebuildScenario(int index) {
    if (index == scenario_) return;
    scenario_ = index;
    pause();
    rebuildSimulation();
}

void MainWindow::updateClock() {
    clock_->setText(QString::number(simTime_, 'f', 1) + " s");
}

void MainWindow::setChipState(bool running) {
    chip_->setText(running ? QStringLiteral("运行中")
                           : QStringLiteral("已暂停"));
    chip_->setProperty("state", running ? "running" : "paused");
    chip_->style()->unpolish(chip_);
    chip_->style()->polish(chip_);
}