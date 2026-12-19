#include "annotationcanvas.h"

#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QMouseEvent>
#include <QPainter>

AnnotationCanvas::AnnotationCanvas(QWidget *parent) : QGraphicsView(&scene_, parent)
{
    setRenderHint(QPainter::Antialiasing);
    setBackgroundBrush(QColor(35, 35, 35));
    setDragMode(QGraphicsView::NoDrag);
    setAlignment(Qt::AlignCenter);
}

void AnnotationCanvas::setImage(const QImage &image)
{
    image_ = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    scene_.clear();
    scene_.addPixmap(QPixmap::fromImage(image_))->setZValue(0);
    scene_.setSceneRect(QRectF(QPointF(0, 0), image_.size()));
    fitInView(scene_.sceneRect(), Qt::KeepAspectRatio);
}

QPointF AnnotationCanvas::imagePoint(QMouseEvent *event) const
{
    return mapToScene(event->position().toPoint());
}

void AnnotationCanvas::mousePressEvent(QMouseEvent *event)
{
    if (!hasImage() || event->button() != Qt::LeftButton || tool_ == Tool::Select) return;
    start_ = imagePoint(event);
    QPen pen(color_);
    pen.setWidthF(qMax(1.0, image_.width() / 500.0));
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    QColor fill = color_; fill.setAlphaF(opacity_);
    pen.setColor(fill);
    if (tool_ == Tool::Pen) {
        auto *line = scene_.addLine(QLineF(start_, start_), pen);
        line->setZValue(1); preview_ = line;
    } else if (tool_ == Tool::Rectangle || tool_ == Tool::Crop) {
        auto *rect = scene_.addRect(QRectF(start_, start_), pen);
        rect->setZValue(1); preview_ = rect;
    } else {
        auto *ellipse = scene_.addEllipse(QRectF(start_, start_), pen);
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
        if (crop.width() > 1 && crop.height() > 1) setImage(image_.copy(crop));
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
    scene_.render(&painter, QRectF(QPointF(0, 0), image_.size()), scene_.sceneRect());
    return output;
}
