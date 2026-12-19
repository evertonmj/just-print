#pragma once

#include <QObject>
#include <QImage>
#include <QVariantMap>

class CapturePortal final : public QObject
{
    Q_OBJECT
public:
    explicit CapturePortal(QObject *parent = nullptr);
    void captureInteractive();

signals:
    void imageReady(const QImage &image);
    void failed(const QString &message);

private slots:
    void onResponse(uint response, const QVariantMap &results);

private:
    QString requestPath_;
};
