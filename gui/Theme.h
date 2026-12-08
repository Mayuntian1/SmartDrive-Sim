#pragma once
#include <QColor>
#include <QString>

// 界面统一视觉规范：深色遥测仪表盘风格（背景分层 + 青色强调色）
// 颜色集中在这里，调色只需改一处；QSS 见 Theme.cpp
namespace theme {

inline const QColor kBg{0x0B, 0x0F, 0x14};        // 窗口底色
inline const QColor kPanel{0x0E, 0x14, 0x1C};     // 面板/头部
inline const QColor kCard{0x12, 0x19, 0x24};      // 卡片
inline const QColor kStroke{0x1E, 0x28, 0x36};    // 描边
inline const QColor kText{0xE6, 0xED, 0xF7};      // 主文字
inline const QColor kTextDim{0x8A, 0x97, 0xA8};   // 次要文字
inline const QColor kAccent{0x35, 0xC2, 0xFF};    // 强调色（ego / 主按钮）
inline const QColor kWarn{0xFF, 0xB0, 0x20};      // 换道中 / 暂停
inline const QColor kOk{0x34, 0xD3, 0x99};        // 运行中
inline const QColor kDanger{0xF8, 0x71, 0x71};    // 异常

QString styleSheet();

}  // namespace theme