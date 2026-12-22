#include "annotationcanvas.h"

#include <QGraphicsEllipseItem>
#include <QGraphicsPathItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QInputDialog>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>

namespace {

constexpr int MaxUndoSteps = 20;

void appendHistory(QList<QImage> &history, const QImage &image)
{
    history.append(image);
    if (history.size() > MaxUndoSteps) history.removeFirst();
}

} // namespace

AnnotationCanvas::AnnotationCanvas(QWidget *parent) : QGraphicsView(parent)
{
    setScene(new QGraphicsScene(this));
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    setFrameShape(QFrame::NoFrame);
    setBackgroundBrush(Qt::NoBrush);
    setAttribute(Qt::WA_TranslucentBackground);
    viewport()->setAttribute(Qt::WA_TranslucentBackground);
    viewport()->setAutoFillBackground(false);
    setDragMode(QGraphicsView::NoDrag);
    setAlignment(Qt::AlignCenter);
}

void AnnotationCanvas::drawBackground(QPainter *painter, const QRectF &rect)
{
    Q_UNUSED(rect);
    if (!hasImage()) return;

    const QRectF bounds = scene()->sceneRect();
    painter->save();

    // M3 tonal checkerboard behind the screenshot
    constexpr int tile = 12;
    QPixmap pattern(tile * 2, tile * 2);
    pattern.fill(QColor(29, 32, 36, 210));
    QPainter pp(&pattern);
    pp.fillRect(0, 0, tile, tile, QColor(40, 42, 47, 210));
    pp.fillRect(tile, tile, tile, tile, QColor(40, 42, 47, 210));
    pp.end();

    painter->fillRect(bounds, QBrush(pattern));
    painter->setPen(QPen(QColor(68, 71, 78, 160), 1.0));
    painter->drawRect(bounds);
    painter->restore();
}

void AnnotationCanvas::paintEvent(QPaintEvent *event)
{
    QGraphicsView::paintEvent(event);
    if (hasImage()) return;

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF card(0, 0, 360, 180);
    const QRectF centered = card.translated(
        (viewport()->width() - card.width()) / 2.0,
        (viewport()->height() - card.height()) / 2.0);

    // M3 Outlined / Tonal Card (surfaceContainerHigh + outlineVariant)
    painter.setPen(QPen(QColor(68, 71, 78, 200), 1.0));
    painter.setBrush(QColor(40, 42, 47, 215));
    painter.drawRoundedRect(centered, 24, 24);

    const QPointF center(centered.center().x(), centered.top() + 54);
    painter.setPen(QPen(QColor(168, 199, 250, 240), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolyline(QPolygonF{{center.x() - 16, center.y() - 6},
                                   {center.x() - 16, center.y() - 16},
                                   {center.x() - 6, center.y() - 16}});
    painter.drawPolyline(QPolygonF{{center.x() + 6, center.y() - 16},
                                   {center.x() + 16, center.y() - 16},
                                   {center.x() + 16, center.y() - 6}});
    painter.drawPolyline(QPolygonF{{center.x() - 16, center.y() + 6},
                                   {center.x() - 16, center.y() + 16},
                                   {center.x() - 6, center.y() + 16}});
    painter.drawPolyline(QPolygonF{{center.x() + 6, center.y() + 16},
                                   {center.x() + 16, center.y() + 16},
                                   {center.x() + 16, center.y() + 6}});

    QFont titleFont = painter.font();
    titleFont.setPointSize(12);
    titleFont.setWeight(QFont::Medium);
    painter.setFont(titleFont);
    painter.setPen(QColor(226, 226, 233, 245));
    painter.drawText(QRectF(centered.left() + 16, centered.top() + 88, centered.width() - 32, 26),
                     Qt::AlignCenter, tr("Ready to capture"));

    QFont subFont = painter.font();
    subFont.setPointSize(9);
    subFont.setWeight(QFont::Normal);
    painter.setFont(subFont);
    painter.setPen(QColor(196, 198, 208, 220));
    painter.drawText(QRectF(centered.left() + 24, centered.top() + 118, centered.width() - 48, 40),
                     Qt::AlignHCenter | Qt::TextWordWrap,
                     tr("Click New capture or run justprint --capture to take a screenshot"));
}

void AnnotationCanvas::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    if (hasImage()) fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}

void AnnotationCanvas::showEvent(QShowEvent *event)
{
    QGraphicsView::showEvent(event);
    if (hasImage()) fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}

void AnnotationCanvas::setImage(const QImage &image)
{
    undoStack_.clear();
    redoStack_.clear();
    displayImage(image);
    emitHistoryAvailability();
}

void AnnotationCanvas::displayImage(const QImage &image)
{
    draggingText_ = nullptr;
    dragUndoSnapshot_ = QImage();
    image_ = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    scene()->clear();
    auto *pixmapItem = scene()->addPixmap(QPixmap::fromImage(image_));
    pixmapItem->setZValue(0);
    pixmapItem->setTransformationMode(Qt::SmoothTransformation);
    scene()->setSceneRect(QRectF(QPointF(0, 0), image_.size()));
    fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}

void AnnotationCanvas::rememberUndoState()
{
    appendHistory(undoStack_, renderedImage());
    emitHistoryAvailability();
}

void AnnotationCanvas::commitModification()
{
    redoStack_.clear();
    emitHistoryAvailability();
}

void AnnotationCanvas::emitHistoryAvailability()
{
    emit undoAvailableChanged(canUndo());
    emit redoAvailableChanged(canRedo());
}

bool AnnotationCanvas::undoLastModification()
{
    if (undoStack_.isEmpty()) return false;
    appendHistory(redoStack_, renderedImage());
    displayImage(undoStack_.takeLast());
    emitHistoryAvailability();
    return true;
}

bool AnnotationCanvas::redoLastModification()
{
    if (redoStack_.isEmpty()) return false;
    appendHistory(undoStack_, renderedImage());
    displayImage(redoStack_.takeLast());
    emitHistoryAvailability();
    return true;
}

QPointF AnnotationCanvas::imagePoint(QMouseEvent *event) const
{
    return mapToScene(event->position().toPoint());
}

void AnnotationCanvas::mousePressEvent(QMouseEvent *event)
{
    if (!hasImage() || event->button() != Qt::LeftButton) return;
    start_ = imagePoint(event);

    if (tool_ == Tool::Text || tool_ == Tool::Select) {
        for (QGraphicsItem *hit : items(event->position().toPoint())) {
            if (auto *textItem = qgraphicsitem_cast<QGraphicsTextItem *>(hit)) {
                draggingText_ = textItem;
                dragTextOrigin_ = textItem->pos();
                dragTextOffset_ = start_ - dragTextOrigin_;
                dragUndoSnapshot_ = renderedImage();
                viewport()->setCursor(Qt::ClosedHandCursor);
                event->accept();
                return;
            }
        }
    }

    if (tool_ == Tool::Select) return;

    if (tool_ == Tool::Text) {
        bool accepted = false;
        const QString text = QInputDialog::getText(
            this, tr("Add text"), tr("Text:"), QLineEdit::Normal, QString(), &accepted);
        if (accepted && !text.isEmpty()) {
            rememberUndoState();
            auto *item = scene()->addText(text);
            item->setPos(start_);
            item->setZValue(2);
            item->setCursor(Qt::OpenHandCursor);
            QColor textColor = color_;
            textColor.setAlphaF(opacity_);
            item->setDefaultTextColor(textColor);
            QFont font = item->font();
            font.setPointSizeF(qBound<qreal>(12.0, image_.width() / 40.0, 72.0));
            item->setFont(font);
            commitModification();
        }
        event->accept();
        return;
    }

    rememberUndoState();
    QPen pen(color_);
    pen.setWidthF(qMax(1.0, image_.width() / 500.0));
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    QColor fill = color_; fill.setAlphaF(opacity_);
    pen.setColor(fill);
    if (tool_ == Tool::Pen) {
        penPath_ = QPainterPath(start_);
        auto *path = scene()->addPath(penPath_, pen);
        path->setZValue(1); preview_ = path;
    } else if (tool_ == Tool::Rectangle || tool_ == Tool::Crop) {
        auto *rect = scene()->addRect(QRectF(start_, start_), pen);
        rect->setZValue(1); preview_ = rect;
    } else {
        auto *ellipse = scene()->addEllipse(QRectF(start_, start_), pen);
        ellipse->setZValue(1); preview_ = ellipse;
    }
    event->accept();
}

void AnnotationCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (draggingText_) {
        draggingText_->setPos(imagePoint(event) - dragTextOffset_);
        event->accept();
        return;
    }
    if (!preview_) {
        QGraphicsView::mouseMoveEvent(event);
        return;
    }
    const QPointF end = imagePoint(event);
    if (tool_ == Tool::Pen) {
        penPath_.lineTo(end);
        static_cast<QGraphicsPathItem *>(preview_)->setPath(penPath_);
    } else if (tool_ == Tool::Rectangle || tool_ == Tool::Crop) {
        static_cast<QGraphicsRectItem *>(preview_)->setRect(QRectF(start_, end).normalized());
    } else {
        static_cast<QGraphicsEllipseItem *>(preview_)->setRect(QRectF(start_, end).normalized());
    }
}

void AnnotationCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (draggingText_) {
        if (draggingText_->pos() != dragTextOrigin_) {
            appendHistory(undoStack_, dragUndoSnapshot_);
            commitModification();
        }
        dragUndoSnapshot_ = QImage();
        draggingText_ = nullptr;
        viewport()->unsetCursor();
        event->accept();
        return;
    }
    if (!preview_) return;
    if (tool_ == Tool::Crop) {
        const QRect crop = QRect(start_.toPoint(), imagePoint(event).toPoint()).normalized()
                               .intersected(image_.rect());
        if (crop.width() > 1 && crop.height() > 1) {
            displayImage(image_.copy(crop));
            commitModification();
        } else {
            scene()->removeItem(preview_);
            delete preview_;
            undoStack_.removeLast();
            emitHistoryAvailability();
        }
    } else {
        if (tool_ == Tool::Pen) {
            const QPointF end = imagePoint(event);
            if (penPath_.currentPosition() != end) {
                penPath_.lineTo(end);
                static_cast<QGraphicsPathItem *>(preview_)->setPath(penPath_);
            }
        }
        commitModification();
    }
    preview_ = nullptr;
    penPath_ = QPainterPath();
}

void AnnotationCanvas::saveImage(const QString &path) const
{
    renderedImage().save(path);
}

QImage AnnotationCanvas::renderedImage() const
{
    if (!hasImage()) return {};
    QImage output(image_.size(), QImage::Format_ARGB32_Premultiplied);
    output.fill(Qt::transparent);
    QPainter painter(&output);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    scene()->render(&painter, QRectF(QPointF(0, 0), image_.size()), scene()->sceneRect());
    return output;
}
