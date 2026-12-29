#include "ui/MainWindow.h"

#include <QApplication>
#include <QFile>
#include <QMessageBox>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("PCBVisionCNC"));
    QApplication::setOrganizationName(QStringLiteral("PCBVisionCNC"));
    QFile theme(QStringLiteral(":/style/theme.qss"));
    if (theme.open(QIODevice::ReadOnly)) app.setStyleSheet(QString::fromUtf8(theme.readAll()));
    MainWindow window;
    window.show();
    return app.exec();
}
