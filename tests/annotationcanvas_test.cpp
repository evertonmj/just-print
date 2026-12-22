#include "annotationcanvas.h"

#include <QColor>
#include <QApplication>
#include <QGraphicsPathItem>
#include <QGraphicsTextItem>
#include <QImage>
#include <QInputDialog>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QTimer>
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

int countNonWhitePixels(const QImage &image)
{
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y) != QColor(Qt::white)) ++count;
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

    void penTracksFreehandPoints()
    {
        AnnotationCanvas canvas;
        QImage source(100, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        const QPoint start = canvas.mapFromScene(QPointF(15, 20));
        const QPoint corner = canvas.mapFromScene(QPointF(55, 20));
        const QPoint end = canvas.mapFromScene(QPointF(55, 75));
        QTest::mousePress(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(canvas.viewport(), corner);
        QTest::mouseMove(canvas.viewport(), end);
        QTest::mouseRelease(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, end);

        const auto items = canvas.scene()->items();
        auto *pathItem = qgraphicsitem_cast<QGraphicsPathItem *>(items.first());
        QVERIFY(pathItem);
        const QPainterPath path = pathItem->path();
        QCOMPARE(path.elementCount(), 3);
        QCOMPARE(QPointF(path.elementAt(1)), canvas.mapToScene(corner));
        QCOMPARE(QPointF(path.elementAt(2)), canvas.mapToScene(end));
    }

    void textToolAddsKeyboardEnteredTextAndSupportsUndoRedo()
    {
        AnnotationCanvas canvas;
        QImage source(160, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.setTool(AnnotationCanvas::Tool::Text);
        canvas.resize(300, 220);
        canvas.show();
        QCoreApplication::processEvents();

        bool enteredText = false;
        QTimer::singleShot(0, [&enteredText] {
            auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            if (!dialog) return;
            auto *lineEdit = dialog->findChild<QLineEdit *>();
            if (!lineEdit) return;
            QTest::keyClicks(lineEdit, "Typed note");
            dialog->accept();
            enteredText = true;
        });
        QTimer::singleShot(2000, &canvas, [] {
            if (auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget()))
                dialog->close();
        });
        const QPoint position = canvas.mapFromScene(QPointF(30, 30));
        QTest::mouseClick(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, position);

        QVERIFY(enteredText);
        QGraphicsTextItem *textItem = nullptr;
        for (QGraphicsItem *item : canvas.scene()->items()) {
            if (auto *candidate = qgraphicsitem_cast<QGraphicsTextItem *>(item)) {
                textItem = candidate;
                break;
            }
        }
        QVERIFY(textItem);
        QCOMPARE(textItem->toPlainText(), QStringLiteral("Typed note"));
        QVERIFY(canvas.canUndo());
        QVERIFY(canvas.undoLastModification());
        QVERIFY(canvas.canRedo());
        QCOMPARE(countNonWhitePixels(canvas.renderedImage()), 0);
        QVERIFY(canvas.redoLastModification());
        QVERIFY(countNonWhitePixels(canvas.renderedImage()) > 0);
    }

    void textItemCanBeDraggedAndUndone()
    {
        AnnotationCanvas canvas;
        QImage source(240, 160, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.setTool(AnnotationCanvas::Tool::Text);
        canvas.resize(360, 240);
        canvas.show();
        QCoreApplication::processEvents();

        QTimer::singleShot(0, [] {
            if (auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
                if (auto *lineEdit = dialog->findChild<QLineEdit *>())
                    QTest::keyClicks(lineEdit, "Move me");
                dialog->accept();
            }
        });
        QTimer::singleShot(2000, &canvas, [] {
            if (auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget()))
                dialog->close();
        });
        QTest::mouseClick(canvas.viewport(), Qt::LeftButton, Qt::NoModifier,
                          canvas.mapFromScene(QPointF(20, 20)));

        QGraphicsTextItem *textItem = nullptr;
        for (QGraphicsItem *item : canvas.scene()->items()) {
            if (auto *candidate = qgraphicsitem_cast<QGraphicsTextItem *>(item)) {
                textItem = candidate;
                break;
            }
        }
        QVERIFY(textItem);
        const QPointF initialPos = textItem->pos();
        const QPointF grabPoint = textItem->sceneBoundingRect().center();
        const QPointF dropPoint = grabPoint + QPointF(60, 40);

        dragBetween(canvas, grabPoint, dropPoint);

        QVERIFY(textItem->pos().x() > initialPos.x() + 40);
        QVERIFY(textItem->pos().y() > initialPos.y() + 25);
        QVERIFY(canvas.canUndo());
        QVERIFY(canvas.undoLastModification());
        QVERIFY(countNonWhitePixels(canvas.renderedImage()) > 0);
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

    void newModificationClearsRedoHistory()
    {
        AnnotationCanvas canvas;
        QImage source(100, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        dragBetween(canvas, QPointF(20, 30), QPointF(50, 30));
        QVERIFY(canvas.undoLastModification());
        QVERIFY(canvas.canRedo());

        dragBetween(canvas, QPointF(20, 70), QPointF(50, 70));

        QVERIFY(!canvas.canRedo());
        QVERIFY(canvas.canUndo());
    }

    void rejectedCropPreservesRedoHistory()
    {
        AnnotationCanvas canvas;
        QImage source(100, 80, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();
        dragBetween(canvas, QPointF(20, 30), QPointF(50, 30));
        QVERIFY(canvas.undoLastModification());
        QVERIFY(canvas.canRedo());

        canvas.setTool(AnnotationCanvas::Tool::Crop);
        const QPoint point = canvas.mapFromScene(QPointF(40, 40));
        QTest::mousePress(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, point);
        QTest::mouseRelease(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, point);

        QVERIFY(canvas.canRedo());
        QVERIFY(canvas.redoLastModification());
        QVERIFY(countRedPixels(canvas.renderedImage()) > 0);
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

    void rectangleAddsVisibleMark()
    {
        AnnotationCanvas canvas;
        QImage source(100, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.setTool(AnnotationCanvas::Tool::Rectangle);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        dragBetween(canvas, QPointF(20, 20), QPointF(80, 80));

        QVERIFY(countRedPixels(canvas.renderedImage()) > 0);
    }

    void opacityControlsStrokeAlpha()
    {
        AnnotationCanvas canvas;
        QImage source(100, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.setColor(Qt::red);
        canvas.setOpacity(0.5);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        dragBetween(canvas, QPointF(20, 50), QPointF(80, 50));

        const QImage rendered = canvas.renderedImage();
        bool foundTranslucentRed = false;
        for (int y = 0; y < rendered.height() && !foundTranslucentRed; ++y) {
            for (int x = 0; x < rendered.width(); ++x) {
                const QColor pixel = rendered.pixelColor(x, y);
                if (pixel.red() > pixel.green() && pixel.green() > 80) {
                    foundTranslucentRed = true;
                    break;
                }
            }
        }
        QVERIFY(foundTranslucentRed);
    }

    void selectToolDoesNotDrawOnEmptySpace()
    {
        AnnotationCanvas canvas;
        QImage source(100, 100, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.setTool(AnnotationCanvas::Tool::Select);
        canvas.resize(300, 300);
        canvas.show();
        QCoreApplication::processEvents();

        dragBetween(canvas, QPointF(20, 20), QPointF(80, 80));

        QCOMPARE(countNonWhitePixels(canvas.renderedImage()), 0);
        QVERIFY(!canvas.canUndo());
    }

    void clickingTextWithoutMovingDoesNotCreateUndoStep()
    {
        AnnotationCanvas canvas;
        QImage source(240, 160, QImage::Format_ARGB32);
        source.fill(Qt::white);
        canvas.setImage(source);
        canvas.setTool(AnnotationCanvas::Tool::Text);
        canvas.resize(360, 240);
        canvas.show();
        QCoreApplication::processEvents();

        QTimer::singleShot(0, [] {
            if (auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
                if (auto *lineEdit = dialog->findChild<QLineEdit *>())
                    QTest::keyClicks(lineEdit, "Stay put");
                dialog->accept();
            }
        });
        QTimer::singleShot(2000, &canvas, [] {
            if (auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget()))
                dialog->close();
        });
        QTest::mouseClick(canvas.viewport(), Qt::LeftButton, Qt::NoModifier,
                          canvas.mapFromScene(QPointF(20, 20)));

        QGraphicsTextItem *textItem = nullptr;
        for (QGraphicsItem *item : canvas.scene()->items()) {
            if (auto *candidate = qgraphicsitem_cast<QGraphicsTextItem *>(item)) {
                textItem = candidate;
                break;
            }
        }
        QVERIFY(textItem);

        const QPoint center = canvas.mapFromScene(textItem->sceneBoundingRect().center());
        QTest::mouseClick(canvas.viewport(), Qt::LeftButton, Qt::NoModifier, center);

        QVERIFY(canvas.undoLastModification());
        QVERIFY(!canvas.canUndo());
    }

    void resizeRescalesImageToFitViewport()
    {
        AnnotationCanvas canvas;
        QImage source(400, 200, QImage::Format_ARGB32);
        source.fill(Qt::blue);
        canvas.setImage(source);
        canvas.resize(200, 200);
        canvas.show();
        QCoreApplication::processEvents();

        const QRect smallMapped = canvas.mapFromScene(canvas.scene()->sceneRect()).boundingRect();
        canvas.resize(600, 400);
        QCoreApplication::processEvents();
        const QRect largeMapped = canvas.mapFromScene(canvas.scene()->sceneRect()).boundingRect();

        QVERIFY(largeMapped.width() > smallMapped.width());
    }
};

QTEST_MAIN(AnnotationCanvasTest)
#include "annotationcanvas_test.moc"
