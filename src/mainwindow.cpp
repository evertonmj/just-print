#include "mainwindow.h"
#include "annotationcanvas.h"
#include "captureportal.h"
#include "icons.h"

#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QColorDialog>
#include <QFileDialog>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QSlider>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

namespace {

QAction *addIconAction(QToolBar *bar, const QString &label, ToolbarIcon icon,
                       const QColor &activeColor = QColor(239, 68, 68))
{
    auto *action = bar->addAction(makeToolbarIcon(icon, activeColor), label);
    action->setToolTip(label);
    action->setStatusTip(label);
    return action;
}

const QString kWindowStyleSheet = QStringLiteral(R"(
QWidget#rootBackdrop {
    background-color: rgba(17, 19, 24, 232);
}
QToolBar {
    background-color: rgba(29, 32, 36, 240);
    border: none;
    border-bottom: 1px solid #44474e;
    padding: 8px 12px;
    spacing: 6px;
}
QToolBar::separator {
    background-color: #44474e;
    width: 1px;
    margin: 6px 8px;
}
QToolButton {
    background-color: transparent;
    border: none;
    border-radius: 18px;
    padding: 8px;
    min-width: 20px;
    min-height: 20px;
}
QToolButton:hover {
    background-color: rgba(226, 226, 233, 20);
}
QToolButton:pressed {
    background-color: rgba(226, 226, 233, 32);
}
QToolButton:checked {
    background-color: #3b4858;
}
QToolButton:checked:hover {
    background-color: #465568;
}
QToolButton:disabled {
    background-color: transparent;
}
QSlider::groove:horizontal {
    height: 4px;
    background: #33353a;
    border-radius: 2px;
}
QSlider::sub-page:horizontal {
    background: #a8c7fa;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    background: #a8c7fa;
    border: 2px solid #1d2024;
    width: 14px;
    height: 14px;
    margin: -7px 0;
    border-radius: 9px;
}
QSlider::handle:horizontal:hover {
    background: #d3e3fd;
    border-color: #3b4858;
}
QLabel#opacityLabel {
    color: #c4c6d0;
    font-size: 12px;
    font-weight: 500;
    min-width: 38px;
    padding-right: 4px;
}
QToolTip {
    background-color: #282a2f;
    color: #e2e2e9;
    border: 1px solid #44474e;
    border-radius: 8px;
    padding: 5px 10px;
}
)");

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), canvas_(new AnnotationCanvas(this)), portal_(new CapturePortal(this))
{
    setWindowTitle(tr("JustPrint"));
    setWindowIcon(makeAppIcon());
    setAttribute(Qt::WA_TranslucentBackground, true);
    resize(1000, 700);
    setStyleSheet(kWindowStyleSheet);

    auto *backdrop = new QWidget(this);
    backdrop->setObjectName(QStringLiteral("rootBackdrop"));
    auto *layout = new QVBoxLayout(backdrop);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(canvas_);
    setCentralWidget(backdrop);

    auto *bar = addToolBar(tr("Markup"));
    bar->setMovable(false);
    bar->setIconSize(QSize(20, 20));
    bar->setToolButtonStyle(Qt::ToolButtonIconOnly);

    auto *capture = addIconAction(bar, tr("New capture"), ToolbarIcon::Capture);
    connect(capture, &QAction::triggered, this, &MainWindow::beginCapture);
    auto *undo = addIconAction(bar, tr("Undo"), ToolbarIcon::Undo);
    undo->setShortcut(QKeySequence::Undo);
    undo->setEnabled(canvas_->canUndo());
    connect(undo, &QAction::triggered, canvas_, &AnnotationCanvas::undoLastModification);
    connect(canvas_, &AnnotationCanvas::undoAvailableChanged, undo, &QAction::setEnabled);
    auto *redo = addIconAction(bar, tr("Redo"), ToolbarIcon::Redo);
    redo->setShortcut(QKeySequence::Redo);
    redo->setEnabled(canvas_->canRedo());
    connect(redo, &QAction::triggered, canvas_, &AnnotationCanvas::redoLastModification);
    connect(canvas_, &AnnotationCanvas::redoAvailableChanged, redo, &QAction::setEnabled);

    bar->addSeparator();
    auto *toolGroup = new QActionGroup(bar);
    toolGroup->setExclusive(true);
    auto addTool = [bar, this, toolGroup](const QString &label, AnnotationCanvas::Tool tool,
                                           ToolbarIcon icon) {
        auto *action = addIconAction(bar, label, icon);
        action->setCheckable(true);
        toolGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, tool] { canvas_->setTool(tool); });
        return action;
    };
    addTool(tr("Pen"), AnnotationCanvas::Tool::Pen, ToolbarIcon::Pen)->setChecked(true);
    addTool(tr("Rectangle"), AnnotationCanvas::Tool::Rectangle, ToolbarIcon::Rectangle);
    addTool(tr("Ellipse"), AnnotationCanvas::Tool::Ellipse, ToolbarIcon::Ellipse);
    addTool(tr("Crop"), AnnotationCanvas::Tool::Crop, ToolbarIcon::Crop);
    addTool(tr("Text"), AnnotationCanvas::Tool::Text, ToolbarIcon::Text);

    bar->addSeparator();
    colorAction_ = addIconAction(bar, tr("Color"), ToolbarIcon::Color, currentColor_);
    connect(colorAction_, &QAction::triggered, this, &MainWindow::chooseColor);

    auto *opacity = new QSlider(Qt::Horizontal);
    opacity->setRange(5, 100);
    opacity->setValue(100);
    opacity->setFixedWidth(104);
    opacity->setToolTip(tr("Opacity"));
    opacity->setAccessibleName(tr("Opacity"));
    bar->addWidget(opacity);

    auto *opacityLabel = new QLabel(QStringLiteral("100%"), bar);
    opacityLabel->setObjectName(QStringLiteral("opacityLabel"));
    opacityLabel->setAlignment(Qt::AlignCenter);
    bar->addWidget(opacityLabel);

    connect(opacity, &QSlider::valueChanged, this, [this, opacityLabel](int value) {
        canvas_->setOpacity(value / 100.0);
        opacityLabel->setText(QStringLiteral("%1%").arg(value));
    });

    bar->addSeparator();
    auto *copy = addIconAction(bar, tr("Copy"), ToolbarIcon::Copy);
    connect(copy, &QAction::triggered, this, &MainWindow::copyImage);
    auto *save = addIconAction(bar, tr("Save"), ToolbarIcon::Save);
    connect(save, &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getSaveFileName(
            this, tr("Save screenshot"), "screenshot.png", tr("PNG image (*.png)"));
        if (!path.isEmpty()) canvas_->saveImage(path);
    });

    connect(portal_, &CapturePortal::imageReady, this, [this](const QImage &image) {
        showNormal();
        raise();
        activateWindow();
        canvas_->setImage(image);
    });
    connect(portal_, &CapturePortal::failed, this, [this](const QString &error) {
        showNormal();
        raise();
        activateWindow();
        if (!error.contains("cancel", Qt::CaseInsensitive))
            QMessageBox::warning(this, tr("Capture failed"), error);
    });
}

void MainWindow::beginCapture() { hide(); QTimer::singleShot(300, portal_, &CapturePortal::captureInteractive); }

void MainWindow::chooseColor()
{
    const QColor c = QColorDialog::getColor(currentColor_, this, tr("Annotation color"));
    if (c.isValid()) {
        currentColor_ = c;
        canvas_->setColor(c);
        if (colorAction_) colorAction_->setIcon(makeToolbarIcon(ToolbarIcon::Color, currentColor_));
    }
}

void MainWindow::copyImage() { if (canvas_->hasImage()) QApplication::clipboard()->setImage(canvas_->renderedImage()); }
