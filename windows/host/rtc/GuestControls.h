#pragma once
#include "Input.h"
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
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName = cls;
    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM w, LPARAM l) -> LRESULT {
        if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN || msg == WM_ERASEBKGND) {
            HIGHCONTRASTW hc{sizeof hc};
            SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0);
            if (!(hc.dwFlags & HCF_HIGHCONTRASTON)) {
                auto dc = reinterpret_cast<HDC>(w);
                auto brush = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
                constexpr COLORREF bg = RGB(14, 21, 40);
                SetDCBrushColor(dc, bg);
                if (msg == WM_ERASEBKGND) {
                    RECT rect{};
                    GetClientRect(hwnd, &rect);
                    FillRect(dc, &rect, brush);
                    return 1;
                }
                SetBkColor(dc, bg);
                SetTextColor(dc, RGB(204, 232, 255));
                return reinterpret_cast<LRESULT>(brush);
            }
        }
        return DefWindowProcW(hwnd, msg, w, l);
    };
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    const DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rect{0,0,420,220};
    AdjustWindowRect(&rect, style, FALSE);
    HWND win = CreateWindowExW(WS_EX_TOPMOST, cls, L"TailScale RDP Shimano", style,
        CW_USEDEFAULT, CW_USEDEFAULT, rect.right-rect.left, rect.bottom-rect.top,
        nullptr, nullptr, wc.hInstance, nullptr);
    if (!win) return false;
    HFONT font = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH, L"Segoe UI");
    auto item = [&](const wchar_t* type, const wchar_t* title, int y, DWORD flags,
                    int x = 20, int width = 380, int height = 28) {
        HWND h = CreateWindowW(type, title, WS_CHILD | WS_VISIBLE | flags, x, y, width, height,
                               win, nullptr, wc.hInstance, nullptr);
        SendMessageW(h, WM_SETFONT, (WPARAM)(font ? font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        return h;
    };
    HWND label = item(L"STATIC", (L"Meekijker     " + peer).c_str(), 18, SS_NOPREFIX | SS_PATHELLIPSIS);
    HWND mouse = item(L"BUTTON", L"Muis toestaan", 55, BS_CHECKBOX);
    HWND keys = item(L"BUTTON", L"Toetsenbord toestaan", 89, BS_CHECKBOX);
    HWND off = item(L"BUTTON", L"Alleen kijken", 158, BS_PUSHBUTTON, 20, 184, 40);
    HWND stop = item(L"BUTTON", L"Stop sessie", 158, BS_PUSHBUTTON, 216, 184, 40);
    HWND info = item(L"STATIC", L"Na sluiten blijft je scherm zichtbaar.", 122, 0);
    if (!label || !mouse || !keys || !off || !stop || !info || !SetTimer(win, 1, 150, nullptr)) {
        DestroyWindow(win);
        if (font) DeleteObject(font);
        return false;
    }
    bool m = false, k = false;
    auto apply = [&] {
        input.setAccess(m, k);
        SendMessageW(mouse, BM_SETCHECK, m, 0);
        SendMessageW(keys, BM_SETCHECK, k, 0);
        SetWindowTextW(off, (m || k) ? L"Bediening uitzetten" : L"Alleen kijken");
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
                if (font) DeleteObject(font);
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
    if (font) DeleteObject(font);
    return !smoke || (closed.load() && !m && !k);
}
}
