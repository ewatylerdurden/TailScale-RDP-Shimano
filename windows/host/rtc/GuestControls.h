#pragma once
#include "Input.h"
#include "GuestClick.h"
#include "GuestStyle.h"
#include <atomic>
#include <cwchar>
#include <string>

namespace tv {
namespace city {
constexpr wchar_t hintText[] = L"Na sluiten blijft je scherm zichtbaar.";
constexpr wchar_t refusedText[] = L"Geweigerd: alleen deze computer kan bediening geven.";
}

// One window on its own message thread per WebRTC session. No IPC or web
// command can grant access. Closing the window revokes both permissions.
inline bool runGuestControls(Input& input, std::atomic_bool& closed,
                             const std::wstring& peer, bool smoke = false,
                             std::atomic_bool* endedByHost = nullptr,
                             std::atomic<HWND>* shown = nullptr) {
    constexpr wchar_t cls[] = L"TailRemote.LocalGuestControls";
    WNDCLASSW wc{};
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(101));
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName = cls;
    wc.lpfnWndProc = city::guestWindow;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    const DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    city::GuestStyle visual;
    HWND win = CreateWindowExW(WS_EX_TOPMOST, cls, L"TailScale RDP Shimano", style,
        CW_USEDEFAULT, CW_USEDEFAULT, visual.width, visual.height,
        nullptr, nullptr, wc.hInstance, &visual);
    if (!win) return false;
    auto item = [&](city::Item id, const wchar_t* title, DWORD flags) {
        const bool button = id != city::Identity && id != city::Hint;
        HWND h = CreateWindowW(button ? L"BUTTON" : L"STATIC", title,
                               WS_CHILD | WS_VISIBLE | (button ? WS_TABSTOP : 0) | flags,
                               0, 0, 0, 0, win, reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, nullptr);
        if (button && h) SetWindowSubclass(h, city::paintButton, id, 0);
        return h;
    };
    HWND label = item(city::Identity, (L"Gast    " + peer).c_str(), SS_NOPREFIX | SS_PATHELLIPSIS);
    HWND mouse = item(city::Mouse, L"Muis", BS_CHECKBOX);
    HWND keys = item(city::Keyboard, L"Toetsenbord", BS_CHECKBOX);
    HWND off = item(city::Revoke, L"Alleen kijken", BS_PUSHBUTTON);
    HWND stop = item(city::Stop, L"Stop sessie", BS_PUSHBUTTON);
    HWND info = item(city::Hint, city::hintText, SS_NOPREFIX);
    if (!label || !mouse || !keys || !off || !stop || !info || !SetTimer(win, 1, 150, nullptr) ||
        (smoke && city::banner().pixels.empty())) {
        DestroyWindow(win);
        return false;
    }
    const UINT dpi = GetDpiForWindow(win);
    visual.layout(win, dpi);
    // Hide the focus ring until the user presses Tab, as dialogs do.
    SendMessageW(win, WM_CHANGEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);
    GuestAccess access;
    auto apply = [&] {
        input.setAccess(access.mouse, access.keyboard);
        SendMessageW(mouse, BM_SETCHECK, access.mouse, 0);
        SendMessageW(keys, BM_SETCHECK, access.keyboard, 0);
        SetWindowTextW(off, (access.mouse || access.keyboard) ? L"Bediening uitzetten" : L"Alleen kijken");
        for (auto h : {mouse, keys, off}) InvalidateRect(h, nullptr, FALSE);
    };
    // A refused press says why, so a click from Deskflow or Remote Desktop
    // does not look like a broken switch.
    auto showHint = [&](bool refused) {
        visual.refused = refused;
        SetWindowTextW(info, refused ? city::refusedText : city::hintText);
        InvalidateRect(info, nullptr, TRUE);
    };
    apply();
    if (smoke) {
        for (int mask : {1, 2, 3, 0}) {
            access.mouse = (mask & 1) != 0;
            access.keyboard = (mask & 2) != 0;
            apply();
            if (SendMessageW(mouse, BM_GETCHECK, 0, 0) != access.mouse ||
                SendMessageW(keys, BM_GETCHECK, 0, 0) != access.keyboard) {
                DestroyWindow(win);
                return false;
            }
        }
        // The layout must follow the DPI: at 200% every control is twice as wide.
        visual.layout(win, 192);
        RECT box{};
        GetClientRect(info, &box);
        const bool scaled = box.right == MulDiv(368, 192, 96);
        visual.layout(win, dpi);
        if (!scaled) {
            DestroyWindow(win);
            return false;
        }
        // Posted messages are not from a physical device, so each press that
        // tries to grant access must be refused. Revoke and Stop always work.
        PostMessageW(mouse, WM_LBUTTONDOWN, MK_LBUTTON, 0);
        PostMessageW(mouse, WM_LBUTTONDBLCLK, MK_LBUTTON, 0);
        PostMessageW(keys, WM_LBUTTONDOWN, MK_LBUTTON, 0);
        PostMessageW(keys, WM_KEYUP, VK_SPACE, 0);
        PostMessageW(off, WM_LBUTTONDOWN, MK_LBUTTON, 0);
        PostMessageW(win, WM_APP, 0, 0); // turns both on, so Stop must revoke real access
        PostMessageW(stop, WM_LBUTTONDOWN, MK_LBUTTON, 0);
    } else {
        ShowWindow(win, SW_SHOWNOACTIVATE);
    }
    // The session owner uses this handle to close the window when the session ends.
    if (shown) shown->store(win);
    int refused = 0;
    bool refusalShown = true, hintRestored = true, grantedBeforeStop = false;
    MSG msg{};
    while (!closed.load() && IsWindow(win) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (smoke && msg.message == WM_APP && msg.hwnd == win) {
            access.mouse = access.keyboard = true;
            apply();
            grantedBeforeStop = input.hasAccess();
        }
        if (msg.hwnd == stop && guestPress(msg.message, msg.wParam)) {
            input.disconnect();
            if (endedByHost) endedByHost->store(true);
            closed.store(true);
            break;
        }
        const GuestTarget target = msg.hwnd == mouse ? GuestTarget::Mouse
                                 : msg.hwnd == keys  ? GuestTarget::Keyboard
                                 : msg.hwnd == off   ? GuestTarget::Off
                                                     : GuestTarget::Other;
        if (target != GuestTarget::Other && guestPress(msg.message, msg.wParam)) {
            INPUT_MESSAGE_SOURCE source{};
            const bool hardware = GetCurrentInputMessageSource(&source) && source.originId == IMO_HARDWARE;
            wchar_t text[96]{}; // read back by the smoke test only
            switch (guestClick(access, target, msg.message, msg.wParam, hardware)) {
            case GuestClick::Changed:
                apply();
                showHint(false);
                if (smoke) GetWindowTextW(info, text, 96);
                hintRestored = hintRestored && (!smoke || wcscmp(text, city::hintText) == 0);
                break;
            case GuestClick::Refused:
                ++refused;
                showHint(true);
                if (smoke) GetWindowTextW(info, text, 96);
                refusalShown = refusalShown && (!smoke || wcscmp(text, city::refusedText) == 0);
                break;
            case GuestClick::Ignored:
                break;
            }
        }
        // Tab moves between the controls; Space presses the focused one.
        if (!IsDialogMessageW(win, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    input.setAccess(false, false);
    if (shown) shown->store(nullptr);
    if (IsWindow(win)) DestroyWindow(win);
    // Destroying the window must queue WM_QUIT, so a WM_CLOSE sent from another
    // thread cannot leave the loop waiting forever.
    MSG quit{};
    const bool quitQueued = PeekMessageW(&quit, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE) != FALSE;
    const bool revoked = !input.hasAccess();
    return !smoke || (closed.load() && quitQueued && refused == 4 && refusalShown && hintRestored &&
                      grantedBeforeStop && revoked);
}
}
