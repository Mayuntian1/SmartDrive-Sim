#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include "MainWindow.h"
#include "Theme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("SmartDrive-Sim");

    // Fusion 风格 + 深色调色板：各控件在 Win 上表现一致，也避免出现浅色底
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette pal;
    pal.setColor(QPalette::Window, theme::kBg);
    pal.setColor(QPalette::Base, theme::kCard);
    pal.setColor(QPalette::AlternateBase, theme::kPanel);
    pal.setColor(QPalette::Text, theme::kText);
    pal.setColor(QPalette::WindowText, theme::kText);
    pal.setColor(QPalette::ButtonText, theme::kText);
    pal.setColor(QPalette::ToolTipBase, theme::kCard);
    pal.setColor(QPalette::ToolTipText, theme::kText);
    pal.setColor(QPalette::Highlight, theme::kAccent);
    pal.setColor(QPalette::HighlightedText, QColor("#04141D"));
    app.setPalette(pal);

    app.setStyleSheet(theme::styleSheet());

    MainWindow window;
    window.show();

    return app.exec();
}