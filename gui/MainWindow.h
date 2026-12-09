#pragma once
#include <QMainWindow>
#include <memory>
#include "Simulation.h"

class RoadView;
class ControlPanel;
class QTimer;
class QLabel;

// 主窗口：顶部状态栏 + 左侧控制面板（可滚动）+ 右侧道路视图
// QTimer 逐帧驱动 Simulation::step；场景切换在界面层重建初始车队
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void tick();
    void toggleRun();
    void start();
    void pause();
    void stepOnce();
    void reset();
    void rebuildScenario(int index);

private:
    std::unique_ptr<Simulation> sim_;
    ControlPanel* panel_ = nullptr;
    RoadView* view_ = nullptr;
    QTimer* timer_ = nullptr;
    QLabel* chip_ = nullptr;
    QLabel* clock_ = nullptr;

    double simTime_ = 0.0;
    int stepIndex_ = 0;
    int scenario_ = 0;
    bool running_ = false;

    void rebuildSimulation();
    void buildScenario();
    void updateClock();
    void setChipState(bool running);
};