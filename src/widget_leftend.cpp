// Where the strip goes when it is anchored to the left end of the taskbar (see widget_leftend.h).
#include "widget_leftend.h"

namespace widget_leftend {

bool IsCenteredTaskbar(bool valuePresent, DWORD taskbarAl) {
    return !valuePresent || taskbarAl != 0;
}

Placement LeftEndPlacement(const RECT& bar, const Span& span, int width, int pad) {
    Placement p;
    const int barW = bar.right - bar.left;
    if (width <= 0 || pad < 0 || barW < width + 2 * pad) return p;
    int startX = bar.left + pad;
    // When the Widgets (weather) button sits in the left corner, step just past it instead of covering it.
    if (span.hasWidgets && span.widgetsRight > bar.left) {
        if (span.widgetsRight >= bar.right) return p;
        const int afterWidgets = span.widgetsRight + pad;
        if (afterWidgets > startX) startX = afterWidgets;
    }
    if (startX > bar.right - width - pad) return p;
    const int rightEdge = startX + width + pad;
    // Without a measurement (the first pass after startup or toggle) the space right of startX is taken to be
    // free so the strip moves right away; any wrong guess lasts only until the UI Automation pass completes.
    if (span.measured && span.hasContent && span.contentLeft < rightEdge) return p;
    p.left = startX - bar.left;  // client x inside an LTR horizontal taskbar
    return p;
}

}  // namespace widget_leftend
