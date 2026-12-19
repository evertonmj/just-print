#pragma once

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QImage>

class AnnotationCanvas final : public QGraphicsView
{
    Q_OBJECT
public:
    enum class Tool { Select, Pen, Rectangle, Ellipse, Crop };
    explicit AnnotationCanvas(QWidget *parent = nullptr);
    void setImage(const QImage &image);
    void setTool(Tool tool) { tool_ = tool; }
    void setColor(const QColor &color) { color_ = color; }
    void setOpacity(qreal opacity) { opacity_ = opacity; }
    void saveImage(const QString &path) const;
    QImage renderedImage() const;
    bool hasImage() const { return !image_.isNull(); }

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QPointF imagePoint(QMouseEvent *event) const;
    QGraphicsScene scene_;
    QImage image_;
    Tool tool_ = Tool::Pen;
    QColor color_ = Qt::red;
    qreal opacity_ = 1.0;
    QPointF start_;
    QGraphicsItem *preview_ = nullptr;
};
