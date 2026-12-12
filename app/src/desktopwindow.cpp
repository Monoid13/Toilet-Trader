#include "desktopwindow.h"

#include "deviceinsets.h"

#include "quantcore/window_layout.hpp"

#include <QGuiApplication>
#include <QQmlEngine>
#include <QRect>
#include <QScreen>
#include <QSettings>

#include <algorithm>
#include <cmath>
#include <vector>

namespace {
// Device-local keys: Backup leaves everything under desktop/ out of backups and keeps it across a restore.
const QString kZoomKey = QStringLiteral("desktop/zoom");
const QString kKeypadKey = QStringLiteral("desktop/keypad");
const QString kGeometryKey = QStringLiteral("desktop/geometry");
const QString kMaximizedKey = QStringLiteral("desktop/maximized");

qp::WindowRect toRect(const QRect& r)
{
    qp::WindowRect w;
    w.x = r.x();
    w.y = r.y();
    w.width = r.width();
    w.height = r.height();
    return w;
}
} // namespace

DesktopWindow* DesktopWindow::instance()
{
    static DesktopWindow* window = new DesktopWindow;
    return window;
}

DesktopWindow* DesktopWindow::create(QQmlEngine*, QJSEngine*)
{
    DesktopWindow* window = instance();
    QQmlEngine::setObjectOwnership(window, QQmlEngine::CppOwnership);
    return window;
}

DesktopWindow::DesktopWindow(QObject* parent)
    : QObject(parent)
{
    const QSettings s;
    const double z = s.value(kZoomKey, 0.0).toDouble();
    zoomSetting_ = z > 0 ? std::clamp(z, 0.8, 1.5) : 0.0;
    keypad_ = s.value(kKeypadKey, false).toBool();

    saveTimer_.setSingleShot(true);
    saveTimer_.setInterval(400);
    connect(&saveTimer_, &QTimer::timeout, this, &DesktopWindow::saveGeometry);
    connect(qApp, &QGuiApplication::aboutToQuit, this, &DesktopWindow::saveGeometry);
    watchScreen(QGuiApplication::primaryScreen());
}

QScreen* DesktopWindow::screen() const
{
    if (window_ && window_->screen())
        return window_->screen();
    return QGuiApplication::primaryScreen();
}

int DesktopWindow::availableHeight() const
{
    const QScreen* s = screen();
    return s ? s->availableGeometry().height() : 860;
}

double DesktopWindow::autoZoom() const
{
    return qp::autoZoom(availableHeight());
}

double DesktopWindow::zoom() const
{
    if (DeviceInsets::mobile())
        return 1.0;
    return qp::clampZoom(zoomSetting_ > 0 ? zoomSetting_ : autoZoom(), availableHeight());
}

void DesktopWindow::setZoomSetting(double zoom)
{
    // Whole percent steps; anything at or below zero means Auto.
    const double z = zoom > 0 ? std::clamp(std::round(zoom * 100.0) / 100.0, 0.8, 1.5) : 0.0;
    if (z == zoomSetting_)
        return;
    zoomSetting_ = z;
    QSettings().setValue(kZoomKey, z);
    emit zoomChanged();
}

void DesktopWindow::setKeypad(bool on)
{
    if (on == keypad_)
        return;
    keypad_ = on;
    QSettings().setValue(kKeypadKey, on);
    emit keypadChanged();
}

void DesktopWindow::zoomIn()
{
    setZoomSetting(qp::clampZoom(qp::stepZoom(zoom(), 1), availableHeight()));
}

void DesktopWindow::zoomOut()
{
    setZoomSetting(qp::stepZoom(zoom(), -1));
}

void DesktopWindow::resetZoom()
{
    setZoomSetting(0.0);
}

void DesktopWindow::watchScreen(QScreen* screen)
{
    disconnect(screenGeometry_);
    if (screen)
        screenGeometry_ = connect(screen, &QScreen::availableGeometryChanged, this, &DesktopWindow::zoomChanged);
}

void DesktopWindow::restore(QWindow* window)
{
    if (!window || DeviceInsets::mobile() || window_)
        return;
    window_ = window;

    const QSettings s;
    const QRect saved = s.value(kGeometryKey).toRect();
    const bool maximized = s.value(kMaximizedKey, false).toBool();

    std::vector<qp::WindowRect> screens;
    for (const QScreen* sc : QGuiApplication::screens())
        screens.push_back(toRect(sc->availableGeometry()));

    QRect r;
    if (saved.isValid() && qp::titleBarVisible(toRect(saved), screens)) {
        r = saved;
        // Keep it no bigger than the screen it is on (the screens may have changed since).
        QScreen* on = QGuiApplication::screenAt(saved.center());
        const QRect avail = (on ? on : QGuiApplication::primaryScreen())->availableGeometry();
        r.setWidth(std::min(r.width(), avail.width()));
        r.setHeight(std::min(r.height(), avail.height()));
    } else {
        const QScreen* primary = QGuiApplication::primaryScreen();
        const QRect avail = primary ? primary->availableGeometry() : QRect(0, 0, 1280, 800);
        const qp::WindowRect d = qp::defaultWindowRect(toRect(avail));
        r = QRect(d.x, d.y, d.width, d.height);
    }

    window->setGeometry(r);
    if (maximized)
        window->showMaximized();
    else
        window->show();

    auto later = [this] { saveTimer_.start(); };
    connect(window, &QWindow::xChanged, this, later);
    connect(window, &QWindow::yChanged, this, later);
    connect(window, &QWindow::widthChanged, this, later);
    connect(window, &QWindow::heightChanged, this, later);
    connect(window, &QWindow::windowStateChanged, this, later);
    connect(window, &QWindow::screenChanged, this, [this](QScreen* screen) {
        watchScreen(screen);
        emit zoomChanged();
    });
    watchScreen(window->screen());
    emit zoomChanged();
}

void DesktopWindow::saveGeometry()
{
    if (!window_ || DeviceInsets::mobile())
        return;
    const Qt::WindowStates state = window_->windowStates();
    if (state & Qt::WindowMinimized)
        return;
    QSettings s;
    s.setValue(kMaximizedKey, bool(state & Qt::WindowMaximized));
    // Only the normal (not maximised or full-screen) geometry, so un-maximising goes back to it.
    if (window_->windowState() == Qt::WindowNoState)
        s.setValue(kGeometryKey, window_->geometry());
}
