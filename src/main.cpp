#include "mainwindow.h"
#include "icons.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("JustPrint");
    QApplication::setOrganizationDomain("printlin.org");
    QApplication::setApplicationVersion("0.1.0");
    QApplication::setWindowIcon(makeAppIcon());

    QCommandLineParser parser;
    parser.setApplicationDescription("Capture and annotate screenshots.");
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption captureOption(
        QStringLiteral("capture"),
        QStringLiteral("Open the interactive screenshot area picker on startup (default)."));
    const QCommandLineOption editorOption(
        QStringLiteral("editor"),
        QStringLiteral("Open the annotation editor window directly without capturing."));
    parser.addOption(captureOption);
    parser.addOption(editorOption);
    parser.process(app);

    MainWindow window;
    if (parser.isSet(editorOption) && !parser.isSet(captureOption)) {
        window.show();
    } else {
        window.beginCapture();
    }
    return app.exec();
}
