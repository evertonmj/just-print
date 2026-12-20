#include "annotationcanvas.h"

#include <QColor>
#include <QImage>
#include <QTemporaryDir>
#include <QtTest>

namespace {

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

class AnnotationCanvasTest final : public QObject
{
    Q_OBJECT

private slots:
    void emptyCanvasHasNoImage()
    {
        AnnotationCanvas canvas;
        QVERIFY(!canvas.hasImage());
        QVERIFY(!canvas.canUndo());
        QVERIFY(!canvas.undoLastModification());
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

        dragBetween(canvas, QPointF(25, 50), QPointF(75, 50));

        const QImage rendered = canvas.renderedImage();
        QVERIFY(countRedPixels(rendered) >= 30);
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

        dragBetween(canvas, QPointF(25, 25), QPointF(75, 75));

        const QImage rendered = canvas.renderedImage();
        QVERIFY(countRedPixels(rendered) > 0);
    }

    void undoRestoresEachPreviousModification()
    {
        AnnotationCanvas canvas;
        QImage source(100, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        dragBetween(canvas, QPointF(20, 30), QPointF(50, 30));
        dragBetween(canvas, QPointF(20, 70), QPointF(50, 70));
        QCOMPARE(countRedPixels(canvas.renderedImage()) > 0, true);
        QVERIFY(canvas.canUndo());

        QVERIFY(canvas.undoLastModification());
        QVERIFY(canvas.canUndo());
        QVERIFY(countRedPixels(canvas.renderedImage()) > 0);

        QVERIFY(canvas.undoLastModification());
        QVERIFY(!canvas.canUndo());
        QCOMPARE(countRedPixels(canvas.renderedImage()), 0);
        QVERIFY(!canvas.undoLastModification());
    }

    void undoHistoryRetainsTheMostRecentTwentyChanges()
    {
        AnnotationCanvas canvas;
        QImage source(20, 20, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.resize(160, 160);
        canvas.show();
        QCoreApplication::processEvents();
        const QPoint point = canvas.mapFromScene(QPointF(10, 10));

        for (int change = 0; change < 21; ++change) {
            QTest::mouseClick(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, point);
        }

        int undoCount = 0;
        while (canvas.undoLastModification()) ++undoCount;
        QCOMPARE(undoCount, 20);
        QVERIFY(!canvas.canUndo());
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

        dragBetween(canvas, QPointF(20, 15), QPointF(70, 60));

        QVERIFY(canvas.hasImage());
        QCOMPARE(canvas.renderedImage().size(), QSize(51, 46));
        QVERIFY(canvas.canUndo());
        QVERIFY(canvas.undoLastModification());
        QCOMPARE(canvas.renderedImage().size(), QSize(100, 80));
        QVERIFY(!canvas.canUndo());
    }

    void rejectedCropDoesNotCreateUndoStep()
    {
        AnnotationCanvas canvas;
        QImage source(100, 80, QImage::Format_ARGB32);
        source.fill(Qt::blue);
        canvas.setImage(source);
        canvas.setTool(AnnotationCanvas::Tool::Crop);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        const QPoint point = canvas.mapFromScene(QPointF(40, 40));
        QTest::mousePress(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, point);
        QTest::mouseRelease(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, point);

        QCOMPARE(canvas.renderedImage().size(), QSize(100, 80));
        QVERIFY(!canvas.canUndo());
    }

    void loadingNewImageClearsUndoHistory()
    {
        AnnotationCanvas canvas;
        QImage first(100, 100, QImage::Format_ARGB32);
        first.fill(Qt::white);
        canvas.setImage(first);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();
        dragBetween(canvas, QPointF(20, 30), QPointF(50, 30));
        QVERIFY(canvas.canUndo());

        QImage second(50, 40, QImage::Format_ARGB32);
        second.fill(Qt::blue);
        canvas.setImage(second);

        QVERIFY(!canvas.canUndo());
        QCOMPARE(canvas.renderedImage().size(), QSize(50, 40));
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
