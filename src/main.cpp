#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("QtCalc"));
    QCoreApplication::setApplicationName(QStringLiteral("QtCalc"));

    MainWindow window;
    window.show();

    return app.exec();
}
