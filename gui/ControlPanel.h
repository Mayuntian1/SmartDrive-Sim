#pragma once
#include <QWidget>
#include <unordered_map>
#include "Simulation.h"

class QTableWidget;
class QDoubleSpinBox;
class QLabel;
class QComboBox;

// 左侧控制面板：运行控制 + 参数调节 + 车辆实时数据 + 结果统计
class ControlPanel : public QWidget {
    Q_OBJECT
public:
    explicit ControlPanel(QWidget* parent = nullptr);

    void bind(Simulation* sim);     // 绑定仿真对象并以其参数初始化控件
    void refresh(double simTime);   // 每个仿真步刷新表格与统计
    int scenarioIndex() const;      // 当前选择的场景编号

signals:
    void startRequested();
    void pauseRequested();
    void stepRequested();
    void resetRequested();

private slots:
    void applyParams();

private:
    Simulation* sim_ = nullptr;

    QComboBox* scenario_;
    QTableWidget* table_;
    QDoubleSpinBox* spT_;
    QDoubleSpinBox* spA_;
    QDoubleSpinBox* spB_;
    QDoubleSpinBox* spS0_;
    QDoubleSpinBox* spPolite_;
    QDoubleSpinBox* spAth_;
    QDoubleSpinBox* spBSafe_;
    QLabel* lblTime_;
    QLabel* lblCount_;
    QLabel* lblLC_;
    QLabel* lblAvgV_;

    long laneChanges_ = 0;
    std::unordered_map<int, bool> prevChanging_;
};
