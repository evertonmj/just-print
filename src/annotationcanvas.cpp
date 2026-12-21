#include "annotationcanvas.h"

#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QMouseEvent>
#include <QPainter>

namespace {

constexpr int MaxUndoSteps = 20;

} // namespace

AnnotationCanvas::AnnotationCanvas(QWidget *parent) : QGraphicsView(parent)
{
    setScene(new QGraphicsScene(this));
    setRenderHint(QPainter::Antialiasing);
    setBackgroundBrush(QColor(35, 35, 35));
    setDragMode(QGraphicsView::NoDrag);
    setAlignment(Qt::AlignCenter);
}

void AnnotationCanvas::setImage(const QImage &image)
{
    undoStack_.clear();
    displayImage(image);
    emit undoAvailableChanged(false);
}

void AnnotationCanvas::displayImage(const QImage &image)
{
    image_ = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    scene()->clear();
    scene()->addPixmap(QPixmap::fromImage(image_))->setZValue(0);
    scene()->setSceneRect(QRectF(QPointF(0, 0), image_.size()));
    fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}

void AnnotationCanvas::rememberUndoState()
{
    undoStack_.append(renderedImage());
    if (undoStack_.size() > MaxUndoSteps) undoStack_.removeFirst();
    emit undoAvailableChanged(true);
}

bool AnnotationCanvas::undoLastModification()
{
    if (undoStack_.isEmpty()) return false;
    displayImage(undoStack_.takeLast());
    emit undoAvailableChanged(canUndo());
    return true;
}

QPointF AnnotationCanvas::imagePoint(QMouseEvent *event) const
{
    return mapToScene(event->position().toPoint());
}

void AnnotationCanvas::mousePressEvent(QMouseEvent *event)
{
    if (!hasImage() || event->button() != Qt::LeftButton || tool_ == Tool::Select) return;
    rememberUndoState();
    start_ = imagePoint(event);
    QPen pen(color_);
    pen.setWidthF(qMax(1.0, image_.width() / 500.0));
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    QColor fill = color_; fill.setAlphaF(opacity_);
    pen.setColor(fill);
    if (tool_ == Tool::Pen) {
        auto *line = scene()->addLine(QLineF(start_, start_), pen);
        line->setZValue(1); preview_ = line;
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
    if (!preview_) return;
    const QPointF end = imagePoint(event);
    if (tool_ == Tool::Pen) static_cast<QGraphicsLineItem *>(preview_)->setLine(QLineF(start_, end));
    else if (tool_ == Tool::Rectangle || tool_ == Tool::Crop)
        static_cast<QGraphicsRectItem *>(preview_)->setRect(QRectF(start_, end).normalized());
    else static_cast<QGraphicsEllipseItem *>(preview_)->setRect(QRectF(start_, end).normalized());
}

void AnnotationCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (!preview_) return;
    if (tool_ == Tool::Crop) {
        const QRect crop = QRect(start_.toPoint(), imagePoint(event).toPoint()).normalized()
                               .intersected(image_.rect());
        if (crop.width() > 1 && crop.height() > 1) {
            displayImage(image_.copy(crop));
        } else {
            undoStack_.removeLast();
            emit undoAvailableChanged(canUndo());
        }
    }
    preview_ = nullptr;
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
    scene()->render(&painter, QRectF(QPointF(0, 0), image_.size()), scene()->sceneRect());
    return output;
}
