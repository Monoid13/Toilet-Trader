#pragma once

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QWindow>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QScreen;

// The desktop window (Windows, macOS, Linux): its size and place on screen, remembered between runs, and the
// zoom the whole UI is drawn at. These settings belong to the device, so they live under desktop/ in QSettings
// and backups leave them out. On phones (DeviceInsets.mobile) none of this applies and the zoom is 1.
class DesktopWindow : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // The chosen zoom, 0.8 to 1.5; 0 is Auto (the default), which follows the screen's height.
    Q_PROPERTY(double zoomSetting READ zoomSetting WRITE setZoomSetting NOTIFY zoomChanged)
    // What Auto means on the window's current screen.
    Q_PROPERTY(double autoZoom READ autoZoom NOTIFY zoomChanged)
    // The zoom in use: 1 on phones, otherwise the setting (or Auto) kept within what the screen can show.
    Q_PROPERTY(double zoom READ zoom NOTIFY zoomChanged)
    // Show the on-screen keypads on desktop too, for touchscreens (off by default).
    Q_PROPERTY(bool keypad READ keypad WRITE setKeypad NOTIFY keypadChanged)

public:
    static DesktopWindow* instance();
    static DesktopWindow* create(QQmlEngine*, QJSEngine*);

    double zoomSetting() const { return zoomSetting_; }
    void setZoomSetting(double zoom);
    double autoZoom() const;
    double zoom() const;
    bool keypad() const { return keypad_; }
    void setKeypad(bool on);

    // Puts the window where it was last time (or a sensible first-run size), shows it, and from then on
    // remembers its geometry. Desktop only.
    Q_INVOKABLE void restore(QWindow* window);
    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void resetZoom();

signals:
    void zoomChanged();
    void keypadChanged();

private:
    explicit DesktopWindow(QObject* parent = nullptr);

    QScreen* screen() const;
    int availableHeight() const;
    void watchScreen(QScreen* screen);
    void saveGeometry();

    QPointer<QWindow> window_;
    QMetaObject::Connection screenGeometry_;
    QTimer saveTimer_;
    double zoomSetting_ = 0.0;
    bool keypad_ = false;
};
