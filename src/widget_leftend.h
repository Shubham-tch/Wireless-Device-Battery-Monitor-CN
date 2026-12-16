#pragma once
// Where the strip goes when it is anchored to the left end of the taskbar instead of the clock side.
// Kept apart from widget.cpp (no window handles, no drawing) so tests can drive the decision.
//
// A centred Windows 11 taskbar puts Start, search, Task View and the task buttons in the middle and grows them
// towards both edges as windows open. Its left corner is either empty (when Widgets is off) or holds the Widgets
// button with empty space to its right. This mode uses that left-side space; when the middle group reaches it,
// the strip steps aside (hides) rather than cover Start or the task buttons, and comes back once room opens up.
#include <windows.h>

namespace widget_leftend {

// HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced\TaskbarAl:
// 0 = left-aligned, 1 = centred (Windows 11 default when the registry value is absent).
bool IsCenteredTaskbar(bool valuePresent, DWORD taskbarAl);

// What UI Automation measured on the taskbar. `measured` is false while the lookup thread has no answer yet.
struct Span {
    bool measured = false;
    bool hasContent = false;  // something in the taskbar's middle/right areas is drawn (Start, Search, tasks, tray)
    int contentLeft = 0;      // screen x of the leftmost such item (excluding a left-corner Widgets button)
    bool hasWidgets = false;  // Widgets (weather) button occupies the left corner
    int widgetsRight = 0;     // screen x of the Widgets button's right edge
};

struct Placement {
    int left = -1;  // client x inside an LTR horizontal taskbar, or -1 when there is no room (the strip is hidden)
};

// Decides where the strip goes on an LTR horizontal taskbar whose rectangle is `bar` and where the strip is
// `width` wide with `pad` px of breathing room on each side. `bar` is the taskbar in screen coordinates.
Placement LeftEndPlacement(const RECT& bar, const Span& span, int width, int pad);

}  // namespace widget_leftend
