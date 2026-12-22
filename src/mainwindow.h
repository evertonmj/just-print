#pragma once

#include <QColor>
#include <QMainWindow>

class QAction;
class AnnotationCanvas;
class CapturePortal;

class MainWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    void beginCapture();
private:
    AnnotationCanvas *canvas_;
    CapturePortal *portal_;
    QAction *colorAction_ = nullptr;
    QColor currentColor_ = Qt::red;
    void chooseColor();
    void copyImage();
};
