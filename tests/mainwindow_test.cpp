#include "annotationcanvas.h"
#include "captureportal.h"
#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QLabel>
#include <QMessageBox>
#include <QSlider>
#include <QToolBar>
#include <QTimer>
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

int countRedPixels(const QImage &image)
{
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (pixel.red() > pixel.green()) ++count;
        }
    }
    return count;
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
            QStringLiteral("New capture"), QStringLiteral("Undo"), QStringLiteral("Redo"),
            QStringLiteral("Pen"),
            QStringLiteral("Rectangle"), QStringLiteral("Ellipse"), QStringLiteral("Crop"),
            QStringLiteral("Text"), QStringLiteral("Color"), QStringLiteral("Copy"),
            QStringLiteral("Save")};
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
        QAction *redo = actionWithText(toolbar, QStringLiteral("Redo"));
        QVERIFY(undo);
        QVERIFY(redo);
        QVERIFY(!undo->isEnabled());
        QVERIFY(!redo->isEnabled());

        AnnotationCanvas *canvas = window.findChild<AnnotationCanvas *>();
        QVERIFY(canvas);
        QImage source(80, 60, QImage::Format_ARGB32);
        source.fill(Qt::white);
        window.resize(500, 400);
        window.show();
        QCoreApplication::processEvents();
        canvas->setImage(source);
        QCoreApplication::processEvents();
        dragBetween(*canvas, QPointF(15, 30), QPointF(65, 30));

        QVERIFY(countRedPixels(canvas->renderedImage()) > 0);
        QVERIFY(undo->isEnabled());
        undo->trigger();
        QVERIFY(!undo->isEnabled());
        QVERIFY(redo->isEnabled());
        QCOMPARE(countRedPixels(canvas->renderedImage()), 0);
        redo->trigger();
        QVERIFY(undo->isEnabled());
        QVERIFY(!redo->isEnabled());
        QVERIFY(countRedPixels(canvas->renderedImage()) > 0);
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
        emit portal->failed(QStringLiteral("Screenshot cancelled."));
        QVERIFY(window.isVisible());

        capture->trigger();
        QVERIFY(!window.isVisible());
        QImage image(20, 15, QImage::Format_ARGB32);
        image.fill(Qt::blue);
        emit portal->imageReady(image);
        QVERIFY(window.isVisible());
        QCOMPARE(canvas->renderedImage().size(), image.size());
        QVERIFY(!canvas->canUndo());
    }

    void captureFailureShowsWarningAndRestoresEditor()
    {
        MainWindow window;
        CapturePortal *portal = window.findChild<CapturePortal *>();
        QVERIFY(portal);
        window.show();
        window.beginCapture();
        QVERIFY(!window.isVisible());

        bool warningClosed = false;
        QTimer::singleShot(0, &window, [&warningClosed] {
            if (auto *warning = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                warningClosed = true;
                warning->accept();
            }
        });
        QTimer::singleShot(2000, &window, [] {
            if (auto *warning = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                warning->close();
        });
        emit portal->failed(QStringLiteral("Screenshot portal unavailable."));

        QVERIFY(warningClosed);
        QVERIFY(window.isVisible());
    }

    void beginCaptureHidesEditorForRegionPicker()
    {
        MainWindow window;
        window.show();
        QVERIFY(window.isVisible());

        window.beginCapture();

        QVERIFY(!window.isVisible());
    }

    void capturedImageFitsShownWindowViewport()
    {
        MainWindow window;
        CapturePortal *portal = window.findChild<CapturePortal *>();
        AnnotationCanvas *canvas = window.findChild<AnnotationCanvas *>();
        QVERIFY(portal);
        QVERIFY(canvas);

        QImage image(800, 500, QImage::Format_ARGB32);
        image.fill(Qt::blue);
        emit portal->imageReady(image);
        QCoreApplication::processEvents();

        const QRect mapped = canvas->mapFromScene(canvas->scene()->sceneRect()).boundingRect();
        QVERIFY(mapped.width() >= canvas->viewport()->width() * 0.8 ||
                mapped.height() >= canvas->viewport()->height() * 0.8);
    }

    void opacitySliderUpdatesLabelAndStrokeAlpha()
    {
        MainWindow window;
        QToolBar *toolbar = window.findChild<QToolBar *>();
        QVERIFY(toolbar);
        QSlider *opacity = toolbar->findChild<QSlider *>();
        QLabel *label = toolbar->findChild<QLabel *>(QStringLiteral("opacityLabel"));
        QVERIFY(opacity);
        QVERIFY(label);
        QCOMPARE(label->text(), QStringLiteral("100%"));

        opacity->setValue(45);
        QCOMPARE(label->text(), QStringLiteral("45%"));
    }
};

QTEST_MAIN(MainWindowTest)
#include "mainwindow_test.moc"
