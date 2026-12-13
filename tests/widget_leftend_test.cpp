// Checks where the strip goes when it is anchored to the left end of a centred Windows 11 taskbar.
#include <cstdio>

#include "../src/widget_leftend.h"

using widget_leftend::IsCenteredTaskbar;
using widget_leftend::LeftEndPlacement;
using widget_leftend::Span;

static int failures = 0;

// A 2560 px taskbar at 150% scale: 2 px padding, a 236 px strip.
static const RECT kBar{ 0, 1598, 2560, 1682 };
static const int kWidth = 236;
static const int kPad = 2;

static void Expect(const char* what, const Span& span, int wantLeft, const RECT& bar, int width = kWidth, int pad = kPad) {
    int got = LeftEndPlacement(bar, span, width, pad).left;
    if (got != wantLeft) {
        failures++;
        printf("FAIL %s: got %d, want %d\n", what, got, wantLeft);
    }
}

static void Expect(const char* what, const Span& span, int wantLeft) { Expect(what, span, wantLeft, kBar); }

static void ExpectBool(const char* what, bool got, bool want) {
    if (got != want) {
        failures++;
        printf("FAIL %s: got %d, want %d\n", what, (int)got, (int)want);
    }
}

int main() {
    // TaskbarAl registry decoding: absent = Windows 11 default (centred), 0 = left, 1 = centred.
    ExpectBool("TaskbarAl absent defaults to centred", IsCenteredTaskbar(false, 0), true);
    ExpectBool("TaskbarAl = 0 is left-aligned", IsCenteredTaskbar(true, 0), false);
    ExpectBool("TaskbarAl = 1 is centred", IsCenteredTaskbar(true, 1), true);

    Span unknown;  // the lookup thread has not answered yet
    Expect("no measurement yet: the corner is used", unknown, kPad);

    Span empty;
    empty.measured = true;  // a taskbar that draws nothing: the corner is free
    Expect("measured, nothing drawn", empty, kPad);

    Span clear;
    clear.measured = true;
    clear.hasContent = true;
    clear.contentLeft = 700;  // Start / task buttons begin well right of the strip
    Expect("content starts right of the strip", clear, kPad);

    Span clearButTight;
    clearButTight.measured = true;
    clearButTight.hasContent = true;
    clearButTight.contentLeft = kWidth + kPad + kPad - 1;  // exactly one pixel too little
    Expect("no room by one pixel", clearButTight, -1);

    Span exact;
    exact.measured = true;
    exact.hasContent = true;
    exact.contentLeft = kWidth + kPad + kPad;  // just enough
    Expect("exactly enough room", exact, kPad);

    Span busy;
    busy.measured = true;
    busy.hasContent = true;
    busy.contentLeft = 0;  // something sits on the very left (e.g. Start reached the edge)
    Expect("corner already used", busy, -1);

    // Widgets (weather) button in the left corner: step just past it instead of covering it.
    Span withWidgets;
    withWidgets.measured = true;
    withWidgets.hasWidgets = true;
    withWidgets.widgetsRight = 180;
    withWidgets.hasContent = true;
    withWidgets.contentLeft = 700;
    Expect("widgets on left: strip steps right past it", withWidgets, 180 + kPad);

    Span widgetsExact = withWidgets;
    widgetsExact.contentLeft = 180 + kPad + kWidth + kPad;  // 420: fits right between Widgets and Start
    Expect("widgets on left: exact fit", widgetsExact, 180 + kPad);

    Span widgetsTight = withWidgets;
    widgetsTight.contentLeft = 180 + kPad + kWidth + kPad - 1;  // 419: one pixel short
    Expect("widgets on left: one pixel short", widgetsTight, -1);

    Span widgetsBeforeMeasure;
    widgetsBeforeMeasure.hasWidgets = true;  // cached Widgets rect known even before MeasurePrimaryLeft returns
    widgetsBeforeMeasure.widgetsRight = 180;
    Expect("widgets cached before measurement: still steps past it", widgetsBeforeMeasure, 180 + kPad);

    Span widgetsTooWide;
    widgetsTooWide.hasWidgets = true;
    widgetsTooWide.widgetsRight = kBar.right - kWidth;  // not enough room left before the bar's right edge
    Expect("widgets leaves no room before bar right edge", widgetsTooWide, -1);

    // A taskbar that does not start at x = 0 (the primary taskbar usually does, but the maths must not care).
    RECT shifted{ 100, 0, 2660, 84 };
    Span shiftedClear;
    shiftedClear.measured = true;
    shiftedClear.hasContent = true;
    shiftedClear.contentLeft = 900;
    Expect("offset taskbar: room at its own left end", shiftedClear, kPad, shifted);
    Span shiftedBusy;
    shiftedBusy.measured = true;
    shiftedBusy.hasContent = true;
    shiftedBusy.contentLeft = 340;  // 100 (bar) + 236 (strip) + 2 (pad) + 2 (pad) = 340: just fits
    Expect("offset taskbar: exactly enough", shiftedBusy, kPad, shifted);
    shiftedBusy.contentLeft = 339;
    Expect("offset taskbar: one pixel short", shiftedBusy, -1, shifted);

    Span shiftedWidgets;
    shiftedWidgets.measured = true;
    shiftedWidgets.hasWidgets = true;
    shiftedWidgets.widgetsRight = 280;  // 180 px into the shifted bar
    shiftedWidgets.hasContent = true;
    shiftedWidgets.contentLeft = 520;  // 280 + 2 + 236 + 2 = 520: just fits
    Expect("offset taskbar + widgets: exact fit", shiftedWidgets, 180 + kPad, shifted);
    shiftedWidgets.contentLeft = 519;
    Expect("offset taskbar + widgets: one pixel short", shiftedWidgets, -1, shifted);

    // Degenerate / defensive inputs: nothing painted yet, negative padding, or taskbar narrower than the strip.
    Expect("empty strip hides", clear, -1, kBar, 0, kPad);
    Expect("negative width hides", clear, -1, kBar, -10, kPad);
    Expect("negative pad hides", clear, -1, kBar, kWidth, -1);
    RECT narrow{ 0, 0, kWidth + 2 * kPad - 1, 84 };
    Expect("taskbar narrower than strip + padding hides", empty, -1, narrow);

    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("widget_leftend_test: all checks passed\n");
    return 0;
}
