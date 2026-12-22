#pragma once

#include <QColor>
#include <QIcon>

enum class ToolbarIcon {
    Capture,
    Undo,
    Redo,
    Pen,
    Rectangle,
    Ellipse,
    Crop,
    Text,
    Color,
    Copy,
    Save
};

QIcon makeToolbarIcon(ToolbarIcon icon, const QColor &activeColor = QColor(239, 68, 68));
QIcon makeAppIcon();
