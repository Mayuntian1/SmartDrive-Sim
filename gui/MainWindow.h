#pragma once
#include <QMainWindow>
#include <memory>
#include "Simulation.h"

class RoadView;
class ControlPanel;
class QTimer;

// 主窗口：左侧控制面板 + 右侧道路视图，QTimer 驱动仿真逐帧推进
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void tick();
    void start();
    void pause();
    void stepOnce();
    void reset();

private:
    std::unique_ptr<Simulation> sim_;
    ControlPanel* panel_;
    RoadView* view_;
    QTimer* timer_;
    double simTime_ = 0.0;
    int stepIndex_ = 0;

    void rebuildSimulation();
};
