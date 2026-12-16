#pragma once
#include "Input.h"
#include "GuestStyle.h"
#include <atomic>
#include <string>

namespace tv {
// One window on its own message thread per WebRTC session. No IPC or web
// command can grant access. Closing the window revokes both permissions.
inline bool runGuestControls(Input& input, std::atomic_bool& closed,
                             const std::wstring& peer, bool smoke = false,
                             std::atomic_bool* endedByHost = nullptr) {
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
        HWND h = CreateWindowW(button ? L"BUTTON" : L"STATIC", title, WS_CHILD | WS_VISIBLE | flags,
                               0, 0, 0, 0, win, reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, nullptr);
        if (button && h) SetWindowSubclass(h, city::paintButton, id, 0);
        return h;
    };
    HWND label = item(city::Identity, (L"Gast    " + peer).c_str(), SS_NOPREFIX | SS_PATHELLIPSIS);
    HWND mouse = item(city::Mouse, L"Muis", BS_CHECKBOX);
    HWND keys = item(city::Keyboard, L"Toetsenbord", BS_CHECKBOX);
    HWND off = item(city::Revoke, L"Alleen kijken", BS_PUSHBUTTON);
    HWND stop = item(city::Stop, L"Stop sessie", BS_PUSHBUTTON);
    HWND info = item(city::Hint, L"Na sluiten blijft je scherm zichtbaar.", 0);
    if (!label || !mouse || !keys || !off || !stop || !info || !SetTimer(win, 1, 150, nullptr) ||
        (smoke && city::banner().pixels.empty())) {
        DestroyWindow(win);
        return false;
    }
    visual.layout(win, GetDpiForWindow(win));
    bool m = false, k = false;
    auto apply = [&] {
        input.setAccess(m, k);
        SendMessageW(mouse, BM_SETCHECK, m, 0);
        SendMessageW(keys, BM_SETCHECK, k, 0);
        SetWindowTextW(off, (m || k) ? L"Bediening uitzetten" : L"Alleen kijken");
        for (auto h : {mouse, keys, off}) InvalidateRect(h, nullptr, FALSE);
    };
    apply();
    if (smoke) {
        for (int mask : {1, 2, 3, 0}) {
            m = (mask & 1) != 0;
            k = (mask & 2) != 0;
            apply();
            if (SendMessageW(mouse, BM_GETCHECK, 0, 0) != m ||
                SendMessageW(keys, BM_GETCHECK, 0, 0) != k) {
                DestroyWindow(win);
                return false;
            }
        }
    }
    if (!smoke) ShowWindow(win, SW_SHOWNOACTIVATE);
    else {
        PostMessageW(mouse, WM_LBUTTONDOWN, MK_LBUTTON, 0);
        PostMessageW(keys, WM_LBUTTONDOWN, MK_LBUTTON, 0);
        PostMessageW(stop, WM_LBUTTONDOWN, MK_LBUTTON, 0);
    }
    MSG msg{};
    while (!closed.load() && IsWindow(win) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_LBUTTONDOWN) {
            INPUT_MESSAGE_SOURCE source{};
            if (msg.hwnd == stop) {
                input.disconnect();
                if (endedByHost) endedByHost->store(true);
                closed.store(true);
                break;
            } else if (msg.hwnd == off) {
                m = k = false;
                apply();
            } else if ((msg.hwnd == mouse || msg.hwnd == keys) &&
                       GetCurrentInputMessageSource(&source) && source.originId == IMO_HARDWARE) {
                if (msg.hwnd == mouse) m = !m;
                else k = !k;
                apply();
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    input.setAccess(false, false);
    if (IsWindow(win)) DestroyWindow(win);
    return !smoke || (closed.load() && !m && !k);
}
}
