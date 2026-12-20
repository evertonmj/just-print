# JustPrint

A lightweight Linux screenshot and markup app built with Qt 6 Widgets and CMake.

## Build

Dependencies: Qt 6 Widgets, Qt 6 D-Bus, CMake 3.21+, and a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Install system-wide

After building, install the app and desktop launcher under `/usr/local`:

```sh
sudo cmake --install build --prefix /usr/local
```

This installs `justprint` to `/usr/local/bin` and adds JustPrint to the system applications menu.

## Wayland capture and Print Screen

Capture uses `org.freedesktop.portal.Screenshot` with interactive mode. The desktop provides the area picker and grants the app access to the resulting image. A portal backend that implements interactive screenshots is required.

Wayland does not let ordinary applications globally intercept arbitrary keys. Bind `justprint --capture` to Print Screen in your desktop's keyboard shortcut settings (on Ubuntu: Settings → Keyboard → View and Customize Shortcuts → Custom Shortcuts). This opens the desktop's interactive rectangle picker immediately. Remove or change the existing Print Screen binding first.

Markup currently includes freehand pen, rectangle, ellipse, crop, color, opacity, copy, and PNG save.
