#include "Theme.h"

// 全局样式表：只使用 Qt 支持的属性，避免“Unknown property”告警。
// 说明：QDoubleSpinBox 的上下箭头在深色主题下很难看，这里宽度置 0 隐藏，
// 调参统一走滑杆（拖动更直观），键盘上下键仍可微调。
QString theme::styleSheet() {
    return R"QSS(
QWidget {
    color: #E6EDF7;
    font-family: "Microsoft YaHei UI", "Segoe UI", sans-serif;
    font-size: 13px;
}

QMainWindow, QWidget#root {
    background-color: #0B0F14;
}

/* ---------- 顶部标题栏 ---------- */
QFrame#header {
    background-color: #0E141C;
    border: none;
    border-bottom: 1px solid #1C2431;
}
QLabel#appTitle {
    font-size: 17px;
    font-weight: 600;
    color: #F2F7FF;
}
QLabel#appSub {
    font-size: 12px;
    color: #7F8C9E;
}
QLabel#clock {
    font-size: 27px;
    font-weight: 600;
    color: #35C2FF;
}
QLabel#clockUnit {
    font-size: 11px;
    color: #7F8C9E;
}
QLabel#chip {
    font-size: 12px;
    padding: 5px 13px;
    border-radius: 12px;
}
QLabel#chip[state="running"] {
    color: #34D399;
    background-color: rgba(52, 211, 153, 0.12);
    border: 1px solid rgba(52, 211, 153, 0.38);
}
QLabel#chip[state="paused"] {
    color: #FFB020;
    background-color: rgba(255, 176, 32, 0.12);
    border: 1px solid rgba(255, 176, 32, 0.38);
}

/* ---------- 卡片 ---------- */
QFrame#card {
    background-color: #121924;
    border: 1px solid #1E2836;
    border-radius: 12px;
}
QFrame#kpi {
    background-color: #0E1520;
    border: 1px solid #1B2432;
    border-radius: 10px;
}
QLabel#cardTitle {
    font-size: 12px;
    font-weight: 600;
    color: #8A97A8;
}
QLabel#fieldLabel {
    font-size: 12px;
    color: #8A97A8;
}
QLabel#kpiValue {
    font-size: 19px;
    font-weight: 600;
    color: #EAF3FF;
}
QLabel#kpiCaption {
    font-size: 11px;
    color: #7F8C9E;
}
QLabel#viewTitle {
    font-size: 13px;
    font-weight: 600;
    color: #DCE6F2;
}
QLabel#viewHint {
    font-size: 11px;
    color: #7F8C9E;
}

/* ---------- 按钮 ---------- */
QPushButton {
    background-color: #1A2331;
    color: #DCE6F2;
    border: 1px solid #273245;
    border-radius: 8px;
    padding: 6px 12px;
    font-size: 13px;
}
QPushButton:hover {
    background-color: #22303F;
    border-color: #33445C;
}
QPushButton:pressed {
    background-color: #151D28;
}
QPushButton:disabled {
    color: #586475;
    background-color: #141B25;
    border-color: #1D2634;
}
QPushButton#primary {
    background-color: #1FA8E0;
    color: #04141D;
    border: 1px solid #35C2FF;
    font-weight: 600;
}
QPushButton#primary:hover {
    background-color: #41C1F5;
}
QPushButton#primary:pressed {
    background-color: #1789B8;
}
QPushButton#primary:disabled {
    background-color: #14313F;
    color: #4E7E92;
    border-color: #1C4353;
}
QPushButton#tiny {
    padding: 3px 9px;
    font-size: 11px;
    color: #8A97A8;
    background-color: transparent;
    border: 1px solid #273245;
    border-radius: 7px;
}
QPushButton#tiny:hover {
    color: #DCE6F2;
    background-color: #1A2331;
}

/* ---------- 下拉框 ---------- */
QComboBox {
    background-color: #1A2331;
    border: 1px solid #273245;
    border-radius: 8px;
    padding: 6px 10px;
    min-height: 18px;
}
QComboBox:hover {
    border-color: #33445C;
}
QComboBox::drop-down {
    border: none;
    width: 22px;
}
QComboBox QAbstractItemView {
    background-color: #111823;
    border: 1px solid #273245;
    selection-background-color: #1E3A4E;
    selection-color: #EAF3FF;
    outline: none;
    padding: 4px;
}

/* ---------- 数值输入 ---------- */
QDoubleSpinBox {
    background-color: #1A2331;
    border: 1px solid #273245;
    border-radius: 7px;
    padding: 2px 5px;
    selection-background-color: #1FA8E0;
    selection-color: #04141D;
}
QDoubleSpinBox:focus {
    border-color: #35C2FF;
}
QDoubleSpinBox::up-button, QDoubleSpinBox::down-button {
    width: 0px;
    border: none;
}

/* ---------- 滑杆 ---------- */
QSlider::groove:horizontal {
    height: 4px;
    background-color: #212C3B;
    border-radius: 2px;
}
QSlider::sub-page:horizontal {
    background-color: #35C2FF;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    width: 11px;
    height: 11px;
    margin: -5px 0;
    border-radius: 6px;
    background-color: #E6EDF7;
    border: 2px solid #35C2FF;
}
QSlider::handle:horizontal:hover {
    background-color: #FFFFFF;
}

/* ---------- 表格 ---------- */
QTableWidget {
    background-color: #0E1520;
    alternate-background-color: #111A26;
    border: 1px solid #1B2432;
    border-radius: 8px;
    gridline-color: transparent;
    selection-background-color: #1C3A4F;
    selection-color: #EAF3FF;
    outline: none;
}
QTableWidget::item {
    padding: 2px 5px;
    border: none;
}
QHeaderView::section {
    background-color: #0E1520;
    color: #7F8C9E;
    border: none;
    border-bottom: 1px solid #1E2836;
    padding: 6px 6px;
    font-size: 11px;
    font-weight: 600;
}
QTableCornerButton::section {
    background-color: #0E1520;
    border: none;
}

/* ---------- 滚动条 ---------- */
QScrollArea {
    background: transparent;
    border: none;
}
QScrollArea > QWidget > QWidget {
    background: transparent;
}
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background-color: #273245;
    border-radius: 5px;
    min-height: 32px;
}
QScrollBar::handle:vertical:hover {
    background-color: #36485E;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0px;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
}
QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px;
}
QScrollBar::handle:horizontal {
    background-color: #273245;
    border-radius: 5px;
    min-width: 32px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
    width: 0px;
}
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: transparent;
}

/* ---------- 分隔条 ---------- */
QSplitter::handle {
    background: transparent;
    width: 12px;
}

QToolTip {
    background-color: #111823;
    color: #DCE6F2;
    border: 1px solid #273245;
    padding: 6px;
}
)QSS";
}