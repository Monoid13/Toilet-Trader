#pragma once

#include <vector>

namespace qp {

// Desktop window sizing, kept free of Qt so it can be tested. Rectangles are in logical (device-independent)
// pixels, as the platform reports a screen's available geometry.
struct WindowRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// The first-run window: a phone-like portrait shape about 88% of the screen's available height, centred.
WindowRect defaultWindowRect(const WindowRect& available);

// The zoom that makes the app's 860-pixel phone layout fill that 88% of the screen: 1.0 to 1.5 in steps of 0.05.
double autoZoom(int availableHeight);

// A zoom between 0.8 and 1.5, lowered on short screens so a 560-pixel logical window still fits.
double clampZoom(double zoom, int availableHeight);

// The next zoom step up (direction > 0) or down (direction < 0) from `zoom`: 0.8, 0.9, ... 1.5.
double stepZoom(double zoom, int direction);

// Whether the window's title bar (its top 32 pixels) is on some screen by at least 120 × 32 pixels, so it
// can still be grabbed and moved.
bool titleBarVisible(const WindowRect& rect, const std::vector<WindowRect>& screens);

} // namespace qp
