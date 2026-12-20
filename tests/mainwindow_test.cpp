#include "annotationcanvas.h"
#include "captureportal.h"
#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QSlider>
#include <QToolBar>
#include <QtTest>

namespace {

QAction *actionWithText(QToolBar *toolbar, const QString &text)
{
    for (QAction *action : toolbar->actions()) {
        if (action->text() == text) return action;
    }
    return nullptr;
}

void dragBetween(AnnotationCanvas &canvas, const QPointF &from, const QPointF &to)
{
    const QPoint start = canvas.mapFromScene(from);
    const QPoint end = canvas.mapFromScene(to);
    QTest::mousePress(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(canvas.viewport(), end);
    QTest::mouseRelease(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, end);
}

} // namespace

class MainWindowTest final : public QObject
{
    Q_OBJECT

private slots:
    void toolbarUsesIconsWithAccessibleLabels()
    {
        MainWindow window;
        QToolBar *toolbar = window.findChild<QToolBar *>();
        QVERIFY(toolbar);
        QCOMPARE(toolbar->toolButtonStyle(), Qt::ToolButtonIconOnly);

        const QStringList labels = {
            QStringLiteral("New capture"), QStringLiteral("Undo"), QStringLiteral("Pen"),
            QStringLiteral("Rectangle"), QStringLiteral("Ellipse"), QStringLiteral("Crop"),
            QStringLiteral("Color"), QStringLiteral("Copy"), QStringLiteral("Save")};
        for (const QString &label : labels) {
            QAction *action = actionWithText(toolbar, label);
            QVERIFY2(action, qPrintable(label));
            QVERIFY2(!action->icon().isNull(), qPrintable(label));
            QCOMPARE(action->toolTip(), label);
        }

        QSlider *opacity = toolbar->findChild<QSlider *>();
        QVERIFY(opacity);
        QCOMPARE(opacity->accessibleName(), QStringLiteral("Opacity"));
    }

    void undoToolbarActionTracksCanvasHistory()
    {
        MainWindow window;
        QToolBar *toolbar = window.findChild<QToolBar *>();
        QVERIFY(toolbar);
        QAction *undo = actionWithText(toolbar, QStringLiteral("Undo"));
        QVERIFY(undo);
        QVERIFY(!undo->isEnabled());

        AnnotationCanvas *canvas = window.findChild<AnnotationCanvas *>();
        QVERIFY(canvas);
        QImage source(80, 60, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas->setImage(source);
        canvas->resize(300, 250);
        canvas->show();
        QCoreApplication::processEvents();
        dragBetween(*canvas, QPointF(15, 30), QPointF(65, 30));

        QCOMPARE(canvas->scene()->items().size(), 2);
        QVERIFY(undo->isEnabled());
        undo->trigger();
        QVERIFY(!undo->isEnabled());
        QCOMPARE(canvas->scene()->items().size(), 1);
    }

    void copyActionCopiesCurrentImage()
    {
        MainWindow window;
        QToolBar *toolbar = window.findChild<QToolBar *>();
        QVERIFY(toolbar);
        QAction *copy = actionWithText(toolbar, QStringLiteral("Copy"));
        QVERIFY(copy);
        AnnotationCanvas *canvas = window.findChild<AnnotationCanvas *>();
        QVERIFY(canvas);

        QImage source(12, 9, QImage::Format_ARGB32);
        source.fill(Qt::green);
        canvas->setImage(source);
        copy->trigger();

        const QImage clipboardImage = QApplication::clipboard()->image();
        QCOMPARE(clipboardImage.size(), source.size());
        QCOMPARE(clipboardImage.pixelColor(3, 3), QColor(Qt::green));
    }

    void captureActionAndPortalSignalsAreConnected()
    {
        MainWindow window;
        QToolBar *toolbar = window.findChild<QToolBar *>();
        QVERIFY(toolbar);
        QAction *capture = actionWithText(toolbar, QStringLiteral("New capture"));
        QVERIFY(capture);
        CapturePortal *portal = window.findChild<CapturePortal *>();
        QVERIFY(portal);
        AnnotationCanvas *canvas = window.findChild<AnnotationCanvas *>();
        QVERIFY(canvas);

        window.show();
        capture->trigger();
        QVERIFY(!window.isVisible());

        QImage image(20, 15, QImage::Format_ARGB32);
        image.fill(Qt::blue);
        emit portal->imageReady(image);
        QVERIFY(window.isVisible());
        QCOMPARE(canvas->renderedImage().size(), image.size());

        emit portal->failed(QStringLiteral("Screenshot cancelled."));
        QVERIFY(!canvas->canUndo());
    }

    void beginCaptureHidesEditorForRegionPicker()
    {
        MainWindow window;
        window.show();
        QVERIFY(window.isVisible());

        window.beginCapture();

        QVERIFY(!window.isVisible());
    }
};

QTEST_MAIN(MainWindowTest)
#include "mainwindow_test.moc"
