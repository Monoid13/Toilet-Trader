#include "quantcore/window_layout.hpp"

#include <algorithm>
#include <cmath>

namespace qp {

namespace {
constexpr double kMinZoom = 0.8;
constexpr double kMaxZoom = 1.5;
constexpr int kMinLogicalHeight = 560;
constexpr int kTitleBarHeight = 32;
constexpr int kTitleBarGrab = 120;
} // namespace

WindowRect defaultWindowRect(const WindowRect& available)
{
    const int availW = std::max(0, available.width);
    const int availH = std::max(0, available.height);
    int h = static_cast<int>(std::lround(0.88 * availH));
    if (availH < 600)
        h = availH;
    else
        h = std::clamp(h, kMinLogicalHeight, availH - 16);
    int w = static_cast<int>(std::lround(0.64 * h));
    w = std::max(0, std::min(std::max(w, 400), availW - 16));
    if (availW < 416)
        w = availW;
    WindowRect r;
    r.width = w;
    r.height = h;
    r.x = available.x + (availW - w) / 2;
    r.y = available.y + (availH - h) / 2;
    return r;
}

double autoZoom(int availableHeight)
{
    const double raw = 0.88 * availableHeight / 860.0;
    const double stepped = std::round(raw * 20.0) / 20.0;
    return std::clamp(stepped, 1.0, kMaxZoom);
}

double clampZoom(double zoom, int availableHeight)
{
    const double top = std::max(kMinZoom, std::min(kMaxZoom, availableHeight / static_cast<double>(kMinLogicalHeight)));
    return std::clamp(zoom, kMinZoom, top);
}

double stepZoom(double zoom, int direction)
{
    // Steps of 0.1 from 0.8 to 1.5, compared in tenths to stay clear of rounding.
    const double tenths = zoom * 10.0;
    int step = 0;
    if (direction > 0)
        step = static_cast<int>(std::floor(tenths + 1e-6)) + 1;
    else if (direction < 0)
        step = static_cast<int>(std::ceil(tenths - 1e-6)) - 1;
    else
        step = static_cast<int>(std::lround(tenths));
    step = std::clamp(step, 8, 15);
    return step / 10.0;
}

bool titleBarVisible(const WindowRect& rect, const std::vector<WindowRect>& screens)
{
    for (const WindowRect& s : screens) {
        const int left = std::max(rect.x, s.x);
        const int right = std::min(rect.x + rect.width, s.x + s.width);
        const int top = std::max(rect.y, s.y);
        const int bottom = std::min(rect.y + kTitleBarHeight, s.y + s.height);
        if (right - left >= kTitleBarGrab && bottom - top >= kTitleBarHeight)
            return true;
    }
    return false;
}

} // namespace qp
