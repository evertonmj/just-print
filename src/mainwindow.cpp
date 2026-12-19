#include "mainwindow.h"
#include "annotationcanvas.h"
#include "captureportal.h"

#include <QApplication>
#include <QColorDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QSlider>
#include <QToolBar>
#include <QClipboard>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), canvas_(new AnnotationCanvas(this)), portal_(new CapturePortal(this))
{
    setWindowTitle(tr("JustPrint")); resize(1000, 700); setCentralWidget(canvas_);
    auto *bar = addToolBar(tr("Markup")); bar->setMovable(false);
    auto addTool = [bar, this](const QString &label, AnnotationCanvas::Tool tool) {
        auto *button = bar->addAction(label);
        connect(button, &QAction::triggered, this, [this, tool] { canvas_->setTool(tool); });
    };
    auto *capture = bar->addAction(tr("New capture")); connect(capture, &QAction::triggered, this, &MainWindow::beginCapture);
    addTool(tr("Pen"), AnnotationCanvas::Tool::Pen);
    addTool(tr("Rectangle"), AnnotationCanvas::Tool::Rectangle);
    addTool(tr("Ellipse"), AnnotationCanvas::Tool::Ellipse);
    addTool(tr("Crop"), AnnotationCanvas::Tool::Crop);
    auto *color = bar->addAction(tr("Color")); connect(color, &QAction::triggered, this, &MainWindow::chooseColor);
    auto *opacity = new QSlider(Qt::Horizontal); opacity->setRange(5, 100); opacity->setValue(100); opacity->setFixedWidth(110);
    bar->addWidget(opacity); connect(opacity, &QSlider::valueChanged, this, [this](int v) { canvas_->setOpacity(v / 100.0); });
    auto *copy = bar->addAction(tr("Copy")); connect(copy, &QAction::triggered, this, &MainWindow::copyImage);
    auto *save = bar->addAction(tr("Save")); connect(save, &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, tr("Save screenshot"), "screenshot.png", tr("PNG image (*.png)"));
        if (!path.isEmpty()) canvas_->saveImage(path);
    });
    connect(portal_, &CapturePortal::imageReady, this, [this](const QImage &image) { canvas_->setImage(image); showNormal(); raise(); activateWindow(); });
    connect(portal_, &CapturePortal::failed, this, [this](const QString &error) { if (!error.contains("cancel", Qt::CaseInsensitive)) QMessageBox::warning(this, tr("Capture failed"), error); });
}

void MainWindow::beginCapture() { hide(); QTimer::singleShot(300, portal_, &CapturePortal::captureInteractive); }
void MainWindow::chooseColor() { const QColor c = QColorDialog::getColor(Qt::red, this, tr("Annotation color")); if (c.isValid()) canvas_->setColor(c); }
void MainWindow::copyImage() { if (canvas_->hasImage()) QApplication::clipboard()->setImage(canvas_->renderedImage()); }
