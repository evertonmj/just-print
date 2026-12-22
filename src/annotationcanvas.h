#pragma once

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QImage>
#include <QList>
#include <QPainterPath>

class QGraphicsTextItem;

class AnnotationCanvas final : public QGraphicsView
{
    Q_OBJECT
public:
    enum class Tool { Select, Pen, Rectangle, Ellipse, Crop, Text };
    explicit AnnotationCanvas(QWidget *parent = nullptr);
    void setImage(const QImage &image);
    bool canUndo() const { return !undoStack_.isEmpty(); }
    bool undoLastModification();
    bool canRedo() const { return !redoStack_.isEmpty(); }
    bool redoLastModification();
    void setTool(Tool tool) { tool_ = tool; }
    void setColor(const QColor &color) { color_ = color; }
    void setOpacity(qreal opacity) { opacity_ = opacity; }
    void saveImage(const QString &path) const;
    QImage renderedImage() const;
    bool hasImage() const { return !image_.isNull(); }

protected:
    void drawBackground(QPainter *painter, const QRectF &rect) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

signals:
    void undoAvailableChanged(bool available);
    void redoAvailableChanged(bool available);

private:
    QPointF imagePoint(QMouseEvent *event) const;
    void displayImage(const QImage &image);
    void rememberUndoState();
    void commitModification();
    void emitHistoryAvailability();
    QImage image_;
    QList<QImage> undoStack_;
    QList<QImage> redoStack_;
    Tool tool_ = Tool::Pen;
    QColor color_ = Qt::red;
    qreal opacity_ = 1.0;
    QPointF start_;
    QPainterPath penPath_;
    QGraphicsItem *preview_ = nullptr;
    QGraphicsTextItem *draggingText_ = nullptr;
    QPointF dragTextOffset_;
    QPointF dragTextOrigin_;
    QImage dragUndoSnapshot_;
};
