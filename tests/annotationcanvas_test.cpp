#include "annotationcanvas.h"

#include <QColor>
#include <QImage>
#include <QTemporaryDir>
#include <QtTest>

class AnnotationCanvasTest final : public QObject
{
    Q_OBJECT

private slots:
    void emptyCanvasHasNoImage()
    {
        AnnotationCanvas canvas;
        QVERIFY(!canvas.hasImage());
        QVERIFY(canvas.renderedImage().isNull());
    }

    void setImagePreservesPixels()
    {
        AnnotationCanvas canvas;
        QImage source(32, 24, QImage::Format_ARGB32);
        source.fill(QColor(20, 80, 140));

        canvas.setImage(source);

        QVERIFY(canvas.hasImage());
        const QImage rendered = canvas.renderedImage();
        QCOMPARE(rendered.size(), source.size());
        QCOMPARE(rendered.pixelColor(10, 10), source.pixelColor(10, 10));
    }

    void penAddsVisibleMark()
    {
        AnnotationCanvas canvas;
        QImage source(100, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.setColor(Qt::red);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        const QPoint start = canvas.mapFromScene(QPointF(25, 50));
        const QPoint end = canvas.mapFromScene(QPointF(75, 50));
        QTest::mousePress(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(canvas.viewport(), end);
        QTest::mouseRelease(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, end);

        const QImage rendered = canvas.renderedImage();
        int redPixels = 0;
        for (int y = 0; y < rendered.height(); ++y) {
            for (int x = 0; x < rendered.width(); ++x) {
                const QColor pixel = rendered.pixelColor(x, y);
                if (pixel.red() > pixel.green()) {
                    ++redPixels;
                }
            }
        }
        QVERIFY(redPixels >= 30);
    }

    void ellipseAddsVisibleMark()
    {
        AnnotationCanvas canvas;
        QImage source(100, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.setTool(AnnotationCanvas::Tool::Ellipse);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        const QPoint start = canvas.mapFromScene(QPointF(25, 25));
        const QPoint end = canvas.mapFromScene(QPointF(75, 75));
        QTest::mousePress(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(canvas.viewport(), end);
        QTest::mouseRelease(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, end);

        const QImage rendered = canvas.renderedImage();
        int redPixels = 0;
        for (int y = 0; y < rendered.height(); ++y) {
            for (int x = 0; x < rendered.width(); ++x) {
                const QColor pixel = rendered.pixelColor(x, y);
                if (pixel.red() > pixel.green()) {
                    ++redPixels;
                }
            }
        }
        QVERIFY(redPixels > 0);
    }

    void cropChangesImageBounds()
    {
        AnnotationCanvas canvas;
        QImage source(100, 80, QImage::Format_ARGB32);
        source.fill(Qt::blue);
        canvas.setImage(source);
        canvas.setTool(AnnotationCanvas::Tool::Crop);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        const QPoint start = canvas.mapFromScene(QPointF(20, 15));
        const QPoint end = canvas.mapFromScene(QPointF(70, 60));
        QTest::mousePress(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(canvas.viewport(), end);
        QTest::mouseRelease(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, end);

        QVERIFY(canvas.hasImage());
        QCOMPARE(canvas.renderedImage().size(), QSize(51, 46));
    }

    void saveWritesRenderedPng()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        AnnotationCanvas canvas;
        QImage source(16, 12, QImage::Format_ARGB32);
        source.fill(Qt::green);
        canvas.setImage(source);
        const QString path = directory.filePath(QStringLiteral("capture.png"));

        canvas.saveImage(path);

        const QImage saved(path);
        QVERIFY(!saved.isNull());
        QCOMPARE(saved.size(), source.size());
        QCOMPARE(saved.pixelColor(3, 3), source.pixelColor(3, 3));
    }
};

QTEST_MAIN(AnnotationCanvasTest)
#include "annotationcanvas_test.moc"
