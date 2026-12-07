#include <QApplication>
#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("SmartDrive-Sim");

    MainWindow window;
    window.resize(1180, 640);
    window.show();

    return app.exec();
}
