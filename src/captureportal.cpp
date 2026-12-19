#include "captureportal.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QImage>
#include <QDateTime>
#include <QUrl>

static constexpr auto portalService = "org.freedesktop.portal.Desktop";
static constexpr auto portalPath = "/org/freedesktop/portal/desktop";
static constexpr auto portalInterface = "org.freedesktop.portal.Screenshot";

CapturePortal::CapturePortal(QObject *parent) : QObject(parent) {}

void CapturePortal::captureInteractive()
{
    const QString token = QStringLiteral("justprint_%1").arg(QString::number(QDateTime::currentMSecsSinceEpoch()));
    QVariantMap options;
    options.insert(QStringLiteral("handle_token"), token);
    options.insert(QStringLiteral("interactive"), true);

    QDBusMessage call = QDBusMessage::createMethodCall(portalService, portalPath,
                                                        portalInterface, QStringLiteral("Screenshot"));
    call << QString() << options;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<QDBusObjectPath> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            emit failed(reply.error().message());
            return;
        }
        requestPath_ = reply.value().path();
        QDBusConnection::sessionBus().connect(portalService, requestPath_,
            QStringLiteral("org.freedesktop.portal.Request"), QStringLiteral("Response"),
            this, SLOT(onResponse(uint,QVariantMap)));
    });
}

void CapturePortal::onResponse(uint response, const QVariantMap &results)
{
    QDBusConnection::sessionBus().disconnect(portalService, requestPath_,
        QStringLiteral("org.freedesktop.portal.Request"), QStringLiteral("Response"),
        this, SLOT(onResponse(uint,QVariantMap)));
    if (response != 0) {
        if (response == 1) emit failed(tr("Screenshot cancelled."));
        else emit failed(tr("The screenshot request failed."));
        return;
    }
    QVariant uriValue = results.value(QStringLiteral("uri"));
    if (uriValue.canConvert<QDBusVariant>()) uriValue = uriValue.value<QDBusVariant>().variant();
    const QUrl uri = uriValue.toUrl();
    QImage image(uri.toLocalFile());
    if (image.isNull()) emit failed(tr("Could not read the screenshot returned by the desktop."));
    else emit imageReady(image);
}
