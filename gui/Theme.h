#pragma once
#include <QColor>
#include <QString>

// 界面统一视觉规范：白蓝浅色智能座舱风格（参考 NOA 车载 HMI）
// 颜色集中在这里，调色只需改一处；QSS 见 Theme.cpp
namespace theme {

inline const QColor kBg{0xEA, 0xF1, 0xF9};        // 窗口底色（浅蓝灰）
inline const QColor kPanel{0xFF, 0xFF, 0xFF};     // 面板/头部（白）
inline const QColor kCard{0xFF, 0xFF, 0xFF};      // 卡片（白）
inline const QColor kStroke{0xDC, 0xE5, 0xF0};    // 描边（浅灰蓝）
inline const QColor kText{0x1C, 0x2B, 0x45};      // 主文字（深蓝灰）
inline const QColor kTextDim{0x6B, 0x7C, 0x96};   // 次要文字
inline const QColor kAccent{0x2F, 0x7C, 0xF6};    // 强调蓝（ego / 主按钮）
inline const QColor kAccentSoft{0xE3, 0xEE, 0xFF}; // 浅蓝底（ego 行/高亮）
inline const QColor kWarn{0xF5, 0x9E, 0x0B};      // 换道中 / 暂停
inline const QColor kOk{0x16, 0xA3, 0x4A};        // 运行中 / 正常
inline const QColor kDanger{0xE5, 0x48, 0x4D};    // 异常

QString styleSheet();

}  // namespace theme
