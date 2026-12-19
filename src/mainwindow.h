#pragma once

#include <QMainWindow>

class AnnotationCanvas;
class CapturePortal;

class MainWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
private:
    AnnotationCanvas *canvas_;
    CapturePortal *portal_;
    void beginCapture();
    void chooseColor();
    void copyImage();
};
