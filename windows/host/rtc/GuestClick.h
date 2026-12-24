#pragma once
#include <windows.h>

namespace tv {
// Which control in the local guest window received a message.
enum class GuestTarget { Other, Mouse, Keyboard, Off };
enum class GuestClick { Ignored, Changed, Refused };
struct GuestAccess {
    bool mouse = false;
    bool keyboard = false;
};

// One press is a left click, the second click of a double click, or Space
// released on the focused control.
inline bool guestPress(UINT message, WPARAM key) {
    return message == WM_LBUTTONDOWN || message == WM_LBUTTONDBLCLK ||
           (message == WM_KEYUP && key == VK_SPACE);
}

// Only a physical mouse click on this PC may grant access. Windows also reports
// keys from UIAccess tools, such as the on-screen keyboard a guest can open with
// the mouse, as hardware input. So a key press may only take access away.
// Any source may take access away.
inline GuestClick guestClick(GuestAccess& access, GuestTarget target, UINT message,
                             WPARAM key, bool hardware) {
    if (target == GuestTarget::Other || !guestPress(message, key)) return GuestClick::Ignored;
    if (target == GuestTarget::Off) {
        access = {};
        return GuestClick::Changed;
    }
    bool& allowed = target == GuestTarget::Mouse ? access.mouse : access.keyboard;
    const bool physicalClick = hardware && message != WM_KEYUP;
    if (!allowed && !physicalClick) return GuestClick::Refused;
    allowed = !allowed;
    return GuestClick::Changed;
}
}
