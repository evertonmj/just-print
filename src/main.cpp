#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("JustPrint");
    QApplication::setOrganizationDomain("printlin.org");
    QApplication::setApplicationVersion("0.1.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("Capture and annotate screenshots.");
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption captureOption(
        QStringLiteral("capture"),
        QStringLiteral("Open the interactive screenshot area picker on startup."));
    parser.addOption(captureOption);
    parser.process(app);

    MainWindow window;
    window.show();
    if (parser.isSet(captureOption)) window.beginCapture();
    return app.exec();
}
