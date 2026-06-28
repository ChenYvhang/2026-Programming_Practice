#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("PolyMemoryViz");
    app.setApplicationVersion("1.0.0");

    MainWindow window;
    window.setWindowTitle(QString::fromUtf8(
        "C++ 多态与内存可视化工具 — PolyMemoryViz"));
    window.show();

    return app.exec();
}
