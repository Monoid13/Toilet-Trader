#include "deviceinsets.h"

#include <QScreen>
#include <QTimer>

#include <algorithm>

DeviceInsets::DeviceInsets(QObject* parent)
    : QObject(parent)
{
}

// The form factor the whole UI follows: full-screen with insets, the on-screen keypads and zoom 1 on phones;
// a sized, zoomable window driven from the keyboard on desktop. Android and iOS are always mobile. Elsewhere
// QUANTPREP_FORM_FACTOR=mobile shows the phone layout on a desktop build (for testing phone layouts).
bool DeviceInsets::mobile()
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    return true;
#else
    static const bool forced = qEnvironmentVariable("QUANTPREP_FORM_FACTOR") == QLatin1String("mobile");
    return forced;
#endif
}

void DeviceInsets::attach(QWindow* window)
{
    if (!window || window == window_)
        return;
    if (window_)
        disconnect(window_, nullptr, this, nullptr);
    window_ = window;

    connect(window, &QWindow::xChanged, this, &DeviceInsets::refresh);
    connect(window, &QWindow::yChanged, this, &DeviceInsets::refresh);
    connect(window, &QWindow::widthChanged, this, &DeviceInsets::refresh);
    connect(window, &QWindow::heightChanged, this, &DeviceInsets::refresh);
    connect(window, &QWindow::screenChanged, this, [this](QScreen* screen) {
        watchScreen(screen);
        refresh();
    });
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    connect(window, &QWindow::safeAreaMarginsChanged, this, &DeviceInsets::refresh);
#endif
    watchScreen(window->screen());

    refresh();
    // Mobile platforms report system bar geometry a little after the window is shown.
    for (int delay : {100, 400, 1200})
        QTimer::singleShot(delay, this, &DeviceInsets::refresh);
}

void DeviceInsets::watchScreen(QScreen* screen)
{
    disconnect(screenGeometry_);
    disconnect(screenOrientation_);
    if (!screen)
        return;
    screenGeometry_ = connect(screen, &QScreen::availableGeometryChanged, this, &DeviceInsets::refresh);
    screenOrientation_ = connect(screen, &QScreen::orientationChanged, this, &DeviceInsets::refresh);
}

void DeviceInsets::refresh()
{
#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
    // Desktop windows (including the forced phone layout) never sit under system bars.
    return;
#else
    if (!window_)
        return;

    QMarginsF m;
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    m = QMarginsF(window_->safeAreaMargins());
#endif

    // Older Qt versions have no safe-area API. When the window extends under the system bars
    // (Android 15 edge-to-edge, iOS), the parts of it outside the screen's available geometry
    // are covered, so keep content out of them.
    if (QScreen* screen = window_->screen()) {
        const QRect available = screen->availableGeometry();
        const QRect win = window_->geometry();
        if (!available.isEmpty() && !win.isEmpty()) {
            m.setTop(std::max<qreal>(m.top(), available.top() - win.top()));
            m.setLeft(std::max<qreal>(m.left(), available.left() - win.left()));
            m.setBottom(std::max<qreal>(m.bottom(), (win.y() + win.height()) - (available.y() + available.height())));
            m.setRight(std::max<qreal>(m.right(), (win.x() + win.width()) - (available.x() + available.width())));
        }
    }

    // Never let bogus values eat the whole window.
    const qreal maxV = window_->height() * 0.25;
    const qreal maxH = window_->width() * 0.25;
    m.setTop(std::clamp<qreal>(m.top(), 0, maxV));
    m.setBottom(std::clamp<qreal>(m.bottom(), 0, maxV));
    m.setLeft(std::clamp<qreal>(m.left(), 0, maxH));
    m.setRight(std::clamp<qreal>(m.right(), 0, maxH));
    setMargins(m);
#endif
}

void DeviceInsets::setMargins(const QMarginsF& margins)
{
    if (margins == margins_)
        return;
    margins_ = margins;
    emit changed();
}
