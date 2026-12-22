#include "icons.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>

namespace {

void drawGlyph(QPainter &painter, ToolbarIcon icon, const QColor &stroke,
               const QColor &accent, const QColor &activeColor)
{
    QPen pen(stroke, 1.85, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (icon) {
    case ToolbarIcon::Capture: {
        // Viewfinder corners
        painter.drawPolyline(QPolygonF{{4, 8}, {4, 4}, {8, 4}});
        painter.drawPolyline(QPolygonF{{16, 4}, {20, 4}, {20, 8}});
        painter.drawPolyline(QPolygonF{{4, 16}, {4, 20}, {8, 20}});
        painter.drawPolyline(QPolygonF{{16, 20}, {20, 20}, {20, 16}});
        // Center crosshair / shutter dot
        painter.setPen(QPen(accent, 2.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(12, 8.5), QPointF(12, 15.5));
        painter.drawLine(QPointF(8.5, 12), QPointF(15.5, 12));
        break;
    }
    case ToolbarIcon::Undo: {
        QPainterPath path;
        path.moveTo(9, 14);
        path.lineTo(5, 10);
        path.lineTo(9, 6);
        painter.drawPath(path);

        QPainterPath arc;
        arc.moveTo(5.5, 10);
        arc.lineTo(14, 10);
        arc.cubicTo(17.5, 10, 19.5, 12, 19.5, 14.75);
        arc.cubicTo(19.5, 17.5, 17.5, 19, 14, 19);
        arc.lineTo(10, 19);
        painter.drawPath(arc);
        break;
    }
    case ToolbarIcon::Redo: {
        QPainterPath path;
        path.moveTo(15, 14);
        path.lineTo(19, 10);
        path.lineTo(15, 6);
        painter.drawPath(path);

        QPainterPath arc;
        arc.moveTo(18.5, 10);
        arc.lineTo(10, 10);
        arc.cubicTo(6.5, 10, 4.5, 12, 4.5, 14.75);
        arc.cubicTo(4.5, 17.5, 6.5, 19, 10, 19);
        arc.lineTo(14, 19);
        painter.drawPath(arc);
        break;
    }
    case ToolbarIcon::Pen: {
        QPainterPath body;
        body.moveTo(16.5, 4.2);
        body.lineTo(19.8, 7.5);
        body.lineTo(9.2, 18.1);
        body.lineTo(4.8, 19.2);
        body.lineTo(5.9, 14.8);
        body.closeSubpath();
        painter.drawPath(body);
        painter.drawLine(QPointF(14.0, 6.7), QPointF(17.3, 10.0));
        break;
    }
    case ToolbarIcon::Rectangle: {
        painter.drawRoundedRect(QRectF(4.5, 5.5, 15, 13), 2.2, 2.2);
        break;
    }
    case ToolbarIcon::Ellipse: {
        painter.drawEllipse(QRectF(4.5, 5.5, 15, 13));
        break;
    }
    case ToolbarIcon::Crop: {
        painter.drawPolyline(QPolygonF{{7, 3.5}, {7, 17}, {20.5, 17}});
        painter.drawPolyline(QPolygonF{{3.5, 7}, {17, 7}, {17, 20.5}});
        break;
    }
    case ToolbarIcon::Text: {
        painter.drawLine(QPointF(5.5, 5.5), QPointF(18.5, 5.5));
        painter.drawLine(QPointF(5.5, 5.5), QPointF(5.5, 7.5));
        painter.drawLine(QPointF(18.5, 5.5), QPointF(18.5, 7.5));
        painter.drawLine(QPointF(12, 5.5), QPointF(12, 18.5));
        painter.drawLine(QPointF(9.5, 18.5), QPointF(14.5, 18.5));
        break;
    }
    case ToolbarIcon::Color: {
        // Outer subtle ring + active color swatch
        painter.setPen(QPen(stroke, 1.6));
        painter.setBrush(activeColor);
        painter.drawEllipse(QRectF(5, 5, 14, 14));
        painter.setPen(QPen(QColor(255, 255, 255, 160), 1.2));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QRectF(7.2, 7.2, 9.6, 9.6));
        break;
    }
    case ToolbarIcon::Copy: {
        painter.drawRoundedRect(QRectF(8.5, 4.5, 11, 12.5), 2.0, 2.0);
        QPainterPath back;
        back.moveTo(6.5, 8.5);
        back.lineTo(5.5, 8.5);
        back.arcTo(QRectF(4.5, 8.5, 3, 3), 90, 90);
        back.lineTo(4.5, 18.5);
        back.arcTo(QRectF(4.5, 17, 3, 3), 180, 90);
        back.lineTo(14.0, 20.0);
        back.arcTo(QRectF(12.5, 17, 3, 3), 270, 90);
        painter.drawPath(back);
        break;
    }
    case ToolbarIcon::Save: {
        QPainterPath tray;
        tray.moveTo(4.5, 14.5);
        tray.lineTo(4.5, 18.0);
        tray.arcTo(QRectF(4.5, 16.5, 3, 3), 180, 90);
        tray.lineTo(18.0, 19.5);
        tray.arcTo(QRectF(16.5, 16.5, 3, 3), 270, 90);
        tray.lineTo(19.5, 14.5);
        painter.drawPath(tray);

        painter.setPen(QPen(accent, 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(QPointF(12, 4.5), QPointF(12, 14.5));
        painter.drawPolyline(QPolygonF{{8.2, 11.2}, {12, 15.0}, {15.8, 11.2}});
        break;
    }
    }
}

QPixmap renderToolbarPixmap(ToolbarIcon icon, int logicalSize, qreal dpr,
                            const QColor &stroke, const QColor &accent,
                            const QColor &activeColor)
{
    QPixmap pixmap(qRound(logicalSize * dpr), qRound(logicalSize * dpr));
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.scale(logicalSize / 24.0, logicalSize / 24.0);
    drawGlyph(painter, icon, stroke, accent, activeColor);
    painter.end();
    return pixmap;
}

} // namespace

QIcon makeToolbarIcon(ToolbarIcon icon, const QColor &activeColor)
{
    const QColor normalStroke(226, 226, 233);    // M3 onSurface (#E2E2E9)
    const QColor normalAccent(168, 199, 250);    // M3 primary (#A8C7FA)
    const QColor disabledStroke(94, 96, 102);    // M3 onSurface ~38%
    const QColor disabledAccent(68, 71, 78);     // M3 outlineVariant (#44474E)

    QIcon qicon;
    for (qreal dpr : {1.0, 2.0}) {
        qicon.addPixmap(
            renderToolbarPixmap(icon, 24, dpr, normalStroke, normalAccent, activeColor),
            QIcon::Normal, QIcon::Off);
        qicon.addPixmap(
            renderToolbarPixmap(icon, 24, dpr, disabledStroke, disabledAccent, activeColor),
            QIcon::Disabled, QIcon::Off);
    }
    return qicon;
}

QIcon makeAppIcon()
{
    QIcon icon;
    for (int size : {32, 64, 128}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.scale(size / 128.0, size / 128.0);

        QLinearGradient bg(0, 0, 128, 128);
        bg.setColorAt(0.0, QColor(29, 32, 36));
        bg.setColorAt(1.0, QColor(17, 19, 24));
        p.setPen(Qt::NoPen);
        p.setBrush(bg);
        p.drawRoundedRect(QRectF(8, 8, 112, 112), 28, 28);

        p.setPen(QPen(QColor(196, 198, 208), 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(QPolygonF{{28, 46}, {28, 32}, {42, 32}});
        p.drawPolyline(QPolygonF{{86, 32}, {100, 32}, {100, 46}});
        p.drawPolyline(QPolygonF{{28, 82}, {28, 96}, {42, 96}});
        p.drawPolyline(QPolygonF{{86, 96}, {100, 96}, {100, 82}});

        QLinearGradient accent(38, 42, 90, 86);
        accent.setColorAt(0.0, QColor(168, 199, 250));
        accent.setColorAt(1.0, QColor(208, 188, 255));
        p.setPen(QPen(accent, 3));
        p.setBrush(QColor(40, 42, 47));
        p.drawRoundedRect(QRectF(38, 42, 52, 44), 10, 10);

        QPainterPath arc;
        arc.moveTo(46, 72);
        arc.quadTo(60, 54, 78, 60);
        p.setPen(QPen(QColor(168, 199, 250), 5, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawPath(arc);

        p.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}
