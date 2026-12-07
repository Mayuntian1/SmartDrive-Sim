#include "MainWindow.h"
#include <QTimer>
#include <QSplitter>
#include "ControlPanel.h"
#include "RoadView.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("SmartDrive-Sim 智能汽车跟驰与换道仿真");

    panel_ = new ControlPanel;
    view_ = new RoadView;

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(panel_);
    splitter->addWidget(view_);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({360, 820});
    setCentralWidget(splitter);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &MainWindow::tick);
    connect(panel_, &ControlPanel::startRequested, this, &MainWindow::start);
    connect(panel_, &ControlPanel::pauseRequested, this, &MainWindow::pause);
    connect(panel_, &ControlPanel::stepRequested, this,
            &MainWindow::stepOnce);
    connect(panel_, &ControlPanel::resetRequested, this, &MainWindow::reset);

    rebuildSimulation();
    panel_->refresh(0.0);
}

void MainWindow::rebuildSimulation() {
    sim_ = std::make_unique<Simulation>(800.0, 3, 3.5);
    sim_->seedScenario();
    panel_->bind(sim_.get());
    view_->setRoad(&sim_->road);
    simTime_ = 0.0;
    stepIndex_ = 0;
}

void MainWindow::tick() {
    simTime_ += sim_->dt;
    sim_->step(simTime_);
    ++stepIndex_;
    view_->update();
    panel_->refresh(simTime_);
}

void MainWindow::start() {
    timer_->start(50);   // 约 20 帧/秒
}

void MainWindow::pause() {
    timer_->stop();
}

void MainWindow::stepOnce() {
    tick();
}

void MainWindow::reset() {
    timer_->stop();
    rebuildSimulation();
    view_->update();
    panel_->refresh(0.0);
}
