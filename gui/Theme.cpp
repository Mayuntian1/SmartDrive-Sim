#include "Theme.h"

// 全局样式表：白蓝浅色智能座舱风格，只使用 Qt 支持的属性。
// QDoubleSpinBox 箭头隐藏，调参统一走滑杆；键盘上下键仍可微调。
QString theme::styleSheet() {
    return R"QSS(
QWidget {
    color: #1C2B45;
    font-family: "Microsoft YaHei UI", "Segoe UI", sans-serif;
    font-size: 13px;
}

QMainWindow, QWidget#root {
    background-color: #EAF1F9;
}

/* ---------- 顶部标题栏 ---------- */
QFrame#header {
    background-color: #FFFFFF;
    border: none;
    border-bottom: 1px solid #DCE5F0;
}
QLabel#appTitle {
    font-size: 17px;
    font-weight: 600;
    color: #1C2B45;
}
QLabel#appSub {
    font-size: 12px;
    color: #6B7C96;
}
QLabel#clock {
    font-size: 27px;
    font-weight: 600;
    color: #2F7CF6;
}
QLabel#clockUnit {
    font-size: 11px;
    color: #6B7C96;
}
QLabel#chip {
    font-size: 12px;
    padding: 5px 13px;
    border-radius: 12px;
}
QLabel#chip[state="running"] {
    color: #16A34A;
    background-color: rgba(22, 163, 74, 0.10);
    border: 1px solid rgba(22, 163, 74, 0.35);
}
QLabel#chip[state="paused"] {
    color: #D97706;
    background-color: rgba(245, 158, 11, 0.12);
    border: 1px solid rgba(245, 158, 11, 0.40);
}

/* ---------- 卡片 ---------- */
QFrame#card {
    background-color: #FFFFFF;
    border: 1px solid #DCE5F0;
    border-radius: 12px;
}
QFrame#kpi {
    background-color: #F5F8FE;
    border: 1px solid #E1E9F5;
    border-radius: 10px;
}
QLabel#cardTitle {
    font-size: 12px;
    font-weight: 600;
    color: #6B7C96;
}
QLabel#fieldLabel {
    font-size: 12px;
    color: #556680;
}
QLabel#kpiValue {
    font-size: 19px;
    font-weight: 600;
    color: #1C2B45;
}
QLabel#kpiCaption {
    font-size: 11px;
    color: #6B7C96;
}
QLabel#viewTitle {
    font-size: 13px;
    font-weight: 600;
    color: #1C2B45;
}
QLabel#viewHint {
    font-size: 11px;
    color: #6B7C96;
}

/* ---------- 按钮 ---------- */
QPushButton {
    background-color: #FFFFFF;
    color: #33445F;
    border: 1px solid #CFDAEA;
    border-radius: 8px;
    padding: 6px 12px;
    font-size: 13px;
}
QPushButton:hover {
    background-color: #F2F6FC;
    border-color: #A9C2E8;
}
QPushButton:pressed {
    background-color: #E6EEF9;
}
QPushButton:disabled {
    color: #A6B3C6;
    background-color: #F4F7FB;
    border-color: #E2E8F2;
}
QPushButton#primary {
    background-color: #2F7CF6;
    color: #FFFFFF;
    border: 1px solid #2F7CF6;
    font-weight: 600;
}
QPushButton#primary:hover {
    background-color: #4A8FF8;
}
QPushButton#primary:pressed {
    background-color: #1F66DD;
}
QPushButton#primary:disabled {
    background-color: #B9D2FA;
    color: #F2F7FF;
    border-color: #B9D2FA;
}
QPushButton#tiny {
    padding: 3px 9px;
    font-size: 11px;
    color: #6B7C96;
    background-color: transparent;
    border: 1px solid #CFDAEA;
    border-radius: 7px;
}
QPushButton#tiny:hover {
    color: #33445F;
    background-color: #F2F6FC;
}

/* ---------- 下拉框 ---------- */
QComboBox {
    background-color: #FFFFFF;
    border: 1px solid #CFDAEA;
    border-radius: 8px;
    padding: 6px 10px;
    min-height: 18px;
}
QComboBox:hover {
    border-color: #A9C2E8;
}
QComboBox::drop-down {
    border: none;
    width: 22px;
}
QComboBox QAbstractItemView {
    background-color: #FFFFFF;
    border: 1px solid #CFDAEA;
    selection-background-color: #E3EEFF;
    selection-color: #1C2B45;
    outline: none;
    padding: 4px;
}

/* ---------- 数值输入 ---------- */
QDoubleSpinBox {
    background-color: #FFFFFF;
    border: 1px solid #CFDAEA;
    border-radius: 7px;
    padding: 2px 5px;
    selection-background-color: #2F7CF6;
    selection-color: #FFFFFF;
}
QDoubleSpinBox:focus {
    border-color: #2F7CF6;
}
QDoubleSpinBox::up-button, QDoubleSpinBox::down-button {
    width: 0px;
    border: none;
}

/* ---------- 滑杆 ---------- */
QSlider::groove:horizontal {
    height: 4px;
    background-color: #D8E2F0;
    border-radius: 2px;
}
QSlider::sub-page:horizontal {
    background-color: #2F7CF6;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    width: 13px;
    height: 13px;
    margin: -6px 0;
    border-radius: 7px;
    background-color: #FFFFFF;
    border: 2px solid #2F7CF6;
}
QSlider::handle:horizontal:hover {
    background-color: #EAF2FF;
}

/* ---------- 表格 ---------- */
QTableWidget {
    background-color: #FFFFFF;
    alternate-background-color: #F6F9FE;
    border: 1px solid #E1E9F5;
    border-radius: 8px;
    gridline-color: transparent;
    selection-background-color: #E3EEFF;
    selection-color: #1C2B45;
    outline: none;
}
QTableWidget::item {
    padding: 2px 5px;
    border: none;
}
QHeaderView::section {
    background-color: #FFFFFF;
    color: #6B7C96;
    border: none;
    border-bottom: 1px solid #DCE5F0;
    padding: 6px 6px;
    font-size: 11px;
    font-weight: 600;
}
QTableCornerButton::section {
    background-color: #FFFFFF;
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
    background-color: #C3D1E6;
    border-radius: 5px;
    min-height: 32px;
}
QScrollBar::handle:vertical:hover {
    background-color: #A9BEDC;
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
    background-color: #C3D1E6;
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
    background-color: #FFFFFF;
    color: #1C2B45;
    border: 1px solid #CFDAEA;
    padding: 6px;
}
)QSS";
}
