#pragma once
#include "../NightCity.h"
#include <commctrl.h>
#include <dwmapi.h>

namespace tv::city {
constexpr COLORREF background = RGB(15, 15, 36);
constexpr COLORREF primary = RGB(85, 228, 255);
constexpr COLORREF white = RGB(241, 239, 255);
constexpr COLORREF muted = RGB(181, 184, 212);
constexpr COLORREF warning = RGB(255, 108, 143);
enum Item { Identity = 1, Mouse, Keyboard, Hint, Revoke, Stop };

inline bool contrast() {
    HIGHCONTRASTW hc{sizeof hc};
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
}

inline void drawBanner(HDC dc, int width, int height) {
    const auto& image = banner();
    if (image.pixels.empty()) return;
    BITMAPINFO info{};
    auto& header = info.bmiHeader;
    header.biSize = sizeof header;
    header.biWidth = LONG(image.width);
    header.biHeight = -LONG(image.height);
    header.biPlanes = 1;
    header.biBitCount = 32;
    header.biCompression = BI_RGB;
    const int saved = SaveDC(dc);
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, nullptr);
    StretchDIBits(dc, 0, 0, width, height, 0, 0, image.width, image.height,
                  image.pixels.data(), &info, DIB_RGB_COLORS, SRCCOPY);
    RestoreDC(dc, saved);
}

// Preserve the native checkbox role and check state. This procedure only
// paints. All access changes are still handled by the local input gate.
inline LRESULT CALLBACK paintButton(HWND button, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(button, paintButton, id);
        return DefSubclassProc(button, msg, w, l);
    }
    // The native control may paint its own focus rectangle: repaint over it.
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS || msg == WM_UPDATEUISTATE) {
        const LRESULT result = DefSubclassProc(button, msg, w, l);
        if (!contrast()) InvalidateRect(button, nullptr, FALSE);
        return result;
    }
    if ((msg != WM_PAINT && msg != WM_PRINTCLIENT) || contrast())
        return DefSubclassProc(button, msg, w, l);
    PAINTSTRUCT ps{};
    auto dc = msg == WM_PAINT ? BeginPaint(button, &ps) : reinterpret_cast<HDC>(w);
    if (!dc) return 0;
    const int saved = SaveDC(dc);
    RECT bounds{};
    GetClientRect(button, &bounds);
    const int width = bounds.right, height = bounds.bottom;
    auto px = [height](int dip) { return MulDiv(dip, height, 40); };
    const int mid = height / 2;
    const bool stop = id == Stop;
    const bool toggle = id == Mouse || id == Keyboard;
    const bool on = toggle && SendMessageW(button, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const bool pressed = (SendMessageW(button, BM_GETSTATE, 0, 0) & BST_PUSHED) != 0;
    auto brush = GetStockObject(DC_BRUSH);
    SelectObject(dc, brush);
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, background);
    FillRect(dc, &bounds, static_cast<HBRUSH>(brush));
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, reinterpret_cast<HFONT>(SendMessageW(button, WM_GETFONT, 0, 0)));
    wchar_t text[80]{};
    GetWindowTextW(button, text, ARRAYSIZE(text));
    if (toggle) {
        const auto fill = on ? primary : RGB(63, 66, 94);
        SetDCBrushColor(dc, fill);
        SetDCPenColor(dc, fill);
        const int right = width - px(8);
        RoundRect(dc, right - px(40), mid - px(11), right, mid + px(11), px(22), px(22));
        const int center = right - px(on ? 11 : 29);
        SetDCBrushColor(dc, on ? background : white);
        SelectObject(dc, GetStockObject(NULL_PEN));
        Ellipse(dc, center - px(8), mid - px(8), center + px(8), mid + px(8));
        bounds.left += px(8);
        bounds.right = right - px(52);
        SetTextColor(dc, white);
        DrawTextW(dc, text, -1, &bounds, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SetTextColor(dc, on ? primary : muted);
        DrawTextW(dc, on ? L"Aan" : L"Uit", -1, &bounds, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    } else {
        SetDCBrushColor(dc, stop ? (pressed ? RGB(96, 38, 71) : RGB(51, 30, 53))
                                 : (pressed ? RGB(34, 55, 85) : RGB(28, 29, 55)));
        SetDCPenColor(dc, stop ? RGB(166, 65, 103) : RGB(68, 73, 111));
        RoundRect(dc, 0, 0, width, height, px(18), px(18));
        SetTextColor(dc, stop ? warning : primary);
        DrawTextW(dc, text, -1, &bounds, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    // Keyboard focus ring, shown once the user navigates with Tab.
    if (GetFocus() == button && !(SendMessageW(button, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
        SelectObject(dc, GetStockObject(NULL_BRUSH));
        SelectObject(dc, GetStockObject(DC_PEN));
        SetDCPenColor(dc, primary);
        RoundRect(dc, 1, 1, width - 1, height - 1, px(18), px(18));
    }
    RestoreDC(dc, saved);
    if (msg == WM_PAINT) EndPaint(button, &ps);
    return 0;
}

struct GuestStyle {
    static constexpr int width = 416, height = 338, bannerHeight = 93;
    HFONT body{}, title{}, caption{};
    int dpi = 96;
    bool refused = false; // the hint shows a refused grant in the warning color
    ~GuestStyle() {
        for (auto font : {body, title, caption}) if (font) DeleteObject(font);
    }
    int px(int dip) const { return MulDiv(dip, dpi, 96); }
    HFONT makeFont(int size, int weight) const {
        return CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    }
    void layout(HWND win, int scale, const RECT* move = nullptr) {
        dpi = scale;
        RECT rect{0, 0, px(width), px(height)};
        AdjustWindowRectExForDpi(&rect, GetWindowLongW(win, GWL_STYLE), FALSE, GetWindowLongW(win, GWL_EXSTYLE), dpi);
        SetWindowPos(win, nullptr, move ? move->left : 0, move ? move->top : 0, rect.right - rect.left,
                     rect.bottom - rect.top, SWP_NOZORDER | SWP_NOACTIVATE | (move ? 0 : SWP_NOMOVE));
        auto normal = makeFont(14, FW_SEMIBOLD);
        auto heading = makeFont(17, FW_SEMIBOLD);
        auto small = makeFont(13, FW_NORMAL);
        auto place = [&](int id, HFONT font, int x, int y, int w, int h) {
            HWND child = GetDlgItem(win, id);
            SetWindowPos(child, nullptr, px(x), px(y), px(w), px(h), SWP_NOZORDER | SWP_NOACTIVATE);
            SendMessageW(child, WM_SETFONT, (WPARAM)(font ? font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        };
        place(Identity, heading, 24, 108, 368, 27);
        place(Mouse, normal, 16, 141, 384, 40);
        place(Keyboard, normal, 16, 184, 384, 40);
        place(Hint, small, 24, 237, 368, 23);
        place(Revoke, normal, 16, 279, 187, 40);
        place(Stop, normal, 213, 279, 187, 40);
        for (auto font : {body, title, caption}) if (font) DeleteObject(font);
        body = normal;
        title = heading;
        caption = small;
        InvalidateRect(win, nullptr, TRUE);
    }
};

inline LRESULT CALLBACK guestWindow(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_NCCREATE) {
        auto cs = reinterpret_cast<CREATESTRUCTW*>(l);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    // A WM_CLOSE sent from another thread destroys the window inside GetMessageW,
    // which then has no timer to wake it. WM_QUIT ends the guest-control loop so
    // access is revoked and the session thread can finish.
    if (msg == WM_DESTROY) PostQuitMessage(0);
    auto style = reinterpret_cast<GuestStyle*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_DPICHANGED && style && GetDlgItem(hwnd, Stop)) {
        style->layout(hwnd, HIWORD(w), reinterpret_cast<RECT*>(l));
        return 0;
    }
    if (msg == WM_SETTINGCHANGE || msg == WM_THEMECHANGED || msg == WM_CREATE) {
        BOOL dark = !contrast();
        DwmSetWindowAttribute(hwnd, 20, &dark, sizeof dark);
        COLORREF color = dark ? background : 0xFFFFFFFF;
        DwmSetWindowAttribute(hwnd, 35, &color, sizeof color);
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE);
    }
    if (style && (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN || msg == WM_ERASEBKGND) && !contrast()) {
        auto dc = reinterpret_cast<HDC>(w);
        auto brush = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc, background);
        if (msg == WM_ERASEBKGND) {
            RECT rect{};
            GetClientRect(hwnd, &rect);
            FillRect(dc, &rect, brush);
            drawBanner(dc, rect.right, style->px(GuestStyle::bannerHeight));
            SetDCBrushColor(dc, RGB(54, 55, 86));
            for (int y : {GuestStyle::bannerHeight, 136, 228}) {
                RECT line{style->px(16), style->px(y), rect.right - style->px(16), style->px(y) + 1};
                FillRect(dc, &line, brush);
            }
            return 1;
        }
        SetBkColor(dc, background);
        const int item = GetDlgCtrlID(reinterpret_cast<HWND>(l));
        SetTextColor(dc, item == Identity ? white : item == Hint && style->refused ? warning : muted);
        return reinterpret_cast<LRESULT>(brush);
    }
    return DefWindowProcW(hwnd, msg, w, l);
}
} // namespace tv::city
