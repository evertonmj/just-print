#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("JustPrint");
    QApplication::setOrganizationDomain("printlin.org");
    QApplication::setApplicationVersion("0.1.0");
    MainWindow window;
    window.show();
    return app.exec();
}
