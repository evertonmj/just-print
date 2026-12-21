#include "mainwindow.h"
#include "annotationcanvas.h"
#include "captureportal.h"

#include <QApplication>
#include <QActionGroup>
#include <QColorDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QSlider>
#include <QToolBar>
#include <QPainter>
#include <QPolygon>
#include <QClipboard>
#include <QKeySequence>
#include <QPixmap>
#include <QTimer>

namespace {

enum class ToolbarIcon { Capture, Undo, Pen, Rectangle, Ellipse, Crop, Color, Copy, Save };

QIcon makeToolbarIcon(const QWidget *widget, ToolbarIcon icon)
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(widget->palette().color(QPalette::ButtonText), 2, Qt::SolidLine,
             Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (icon) {
    case ToolbarIcon::Capture:
        painter.drawRect(QRect(3, 3, 18, 14));
        painter.drawLine(9, 21, 15, 21);
        painter.drawLine(12, 17, 12, 21);
        painter.drawLine(12, 7, 12, 13);
        painter.drawLine(9, 10, 15, 10);
        break;
    case ToolbarIcon::Undo:
        painter.drawArc(QRect(5, 5, 14, 14), -45 * 16, 270 * 16);
        painter.drawLine(4, 5, 4, 11);
        painter.drawLine(4, 5, 10, 5);
        break;
    case ToolbarIcon::Pen: {
        const QPolygon points{QPoint(5, 18), QPoint(17, 6), QPoint(21, 10),
                              QPoint(9, 22), QPoint(5, 18)};
        painter.drawPolyline(points);
        painter.drawLine(7, 16, 11, 20);
        painter.drawLine(4, 22, 8, 21);
        break;
    }
    case ToolbarIcon::Rectangle:
        painter.drawRect(QRect(4, 5, 16, 14));
        break;
    case ToolbarIcon::Ellipse:
        painter.drawEllipse(QRect(4, 5, 16, 14));
        break;
    case ToolbarIcon::Crop:
        painter.drawLine(5, 10, 5, 5);
        painter.drawLine(5, 5, 10, 5);
        painter.drawLine(14, 5, 19, 5);
        painter.drawLine(19, 5, 19, 10);
        painter.drawLine(5, 14, 5, 19);
        painter.drawLine(5, 19, 10, 19);
        painter.drawLine(14, 19, 19, 19);
        painter.drawLine(19, 14, 19, 19);
        break;
    case ToolbarIcon::Color:
        painter.setBrush(QColor(235, 91, 91));
        painter.drawEllipse(QRect(4, 4, 8, 8));
        painter.setBrush(QColor(245, 197, 66));
        painter.drawEllipse(QRect(12, 4, 8, 8));
        painter.setBrush(QColor(77, 164, 112));
        painter.drawEllipse(QRect(4, 12, 8, 8));
        painter.setBrush(QColor(82, 139, 205));
        painter.drawEllipse(QRect(12, 12, 8, 8));
        break;
    case ToolbarIcon::Copy:
        painter.drawRect(QRect(7, 4, 13, 15));
        painter.drawRect(QRect(4, 7, 13, 15));
        break;
    case ToolbarIcon::Save:
        painter.drawRect(QRect(4, 3, 16, 18));
        painter.drawRect(QRect(8, 3, 8, 6));
        painter.drawRect(QRect(8, 14, 8, 7));
        break;
    }
    painter.end();
    return QIcon(pixmap);
}

QAction *addIconAction(QToolBar *bar, const QWidget *iconContext,
                       const QString &label, ToolbarIcon icon)
{
    auto *action = bar->addAction(makeToolbarIcon(iconContext, icon), label);
    action->setToolTip(label);
    action->setStatusTip(label);
    return action;
}

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), canvas_(new AnnotationCanvas(this)), portal_(new CapturePortal(this))
{
    setWindowTitle(tr("JustPrint")); resize(1000, 700); setCentralWidget(canvas_);
    auto *bar = addToolBar(tr("Markup"));
    bar->setMovable(false);
    bar->setToolButtonStyle(Qt::ToolButtonIconOnly);

    auto *capture = addIconAction(bar, this, tr("New capture"), ToolbarIcon::Capture);
    connect(capture, &QAction::triggered, this, &MainWindow::beginCapture);
    auto *undo = addIconAction(bar, this, tr("Undo"), ToolbarIcon::Undo);
    undo->setShortcut(QKeySequence::Undo);
    undo->setEnabled(canvas_->canUndo());
    connect(undo, &QAction::triggered, canvas_, &AnnotationCanvas::undoLastModification);
    connect(canvas_, &AnnotationCanvas::undoAvailableChanged, undo, &QAction::setEnabled);

    bar->addSeparator();
    auto *toolGroup = new QActionGroup(bar);
    toolGroup->setExclusive(true);
    auto addTool = [bar, this, toolGroup](const QString &label, AnnotationCanvas::Tool tool,
                                           ToolbarIcon icon) {
        auto *action = addIconAction(bar, this, label, icon);
        action->setCheckable(true);
        toolGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, tool] { canvas_->setTool(tool); });
        return action;
    };
    addTool(tr("Pen"), AnnotationCanvas::Tool::Pen, ToolbarIcon::Pen)->setChecked(true);
    addTool(tr("Rectangle"), AnnotationCanvas::Tool::Rectangle, ToolbarIcon::Rectangle);
    addTool(tr("Ellipse"), AnnotationCanvas::Tool::Ellipse, ToolbarIcon::Ellipse);
    addTool(tr("Crop"), AnnotationCanvas::Tool::Crop, ToolbarIcon::Crop);

    bar->addSeparator();
    auto *color = addIconAction(bar, this, tr("Color"), ToolbarIcon::Color);
    connect(color, &QAction::triggered, this, &MainWindow::chooseColor);
    auto *opacity = new QSlider(Qt::Horizontal);
    opacity->setRange(5, 100);
    opacity->setValue(100);
    opacity->setFixedWidth(110);
    opacity->setToolTip(tr("Opacity"));
    opacity->setAccessibleName(tr("Opacity"));
    bar->addWidget(opacity);
    connect(opacity, &QSlider::valueChanged, this,
            [this](int value) { canvas_->setOpacity(value / 100.0); });

    auto *copy = addIconAction(bar, this, tr("Copy"), ToolbarIcon::Copy);
    connect(copy, &QAction::triggered, this, &MainWindow::copyImage);
    auto *save = addIconAction(bar, this, tr("Save"), ToolbarIcon::Save);
    connect(save, &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getSaveFileName(
            this, tr("Save screenshot"), "screenshot.png", tr("PNG image (*.png)"));
        if (!path.isEmpty()) canvas_->saveImage(path);
    });

    connect(portal_, &CapturePortal::imageReady, this, [this](const QImage &image) {
        canvas_->setImage(image);
        showNormal();
        raise();
        activateWindow();
    });
    connect(portal_, &CapturePortal::failed, this, [this](const QString &error) {
        if (!error.contains("cancel", Qt::CaseInsensitive))
            QMessageBox::warning(this, tr("Capture failed"), error);
    });
}

void MainWindow::beginCapture() { hide(); QTimer::singleShot(300, portal_, &CapturePortal::captureInteractive); }
void MainWindow::chooseColor() { const QColor c = QColorDialog::getColor(Qt::red, this, tr("Annotation color")); if (c.isValid()) canvas_->setColor(c); }
void MainWindow::copyImage() { if (canvas_->hasImage()) QApplication::clipboard()->setImage(canvas_->renderedImage()); }
