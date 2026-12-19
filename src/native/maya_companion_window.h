#pragma once
#include <windows.h>
#include <windowsx.h>
#include <algorithm>
#include <cstdlib>
#include <string>

namespace maya_companion
{
struct Status { std::wstring name, activity; };
using Provider = Status (*)();
inline HWND window{}, owner{};
inline HINSTANCE instance{};
inline HICON icon{};
inline HFONT font{}, bold{};
inline UINT openMessage{};
inline Provider provider{};
inline Status last{};
inline POINT down{}, origin{};
inline bool pressed{}, moved{};
constexpr UINT_PTR RefreshTimer = 1;

inline void Refresh()
{
    if (!window || !provider) return;
    const auto next = provider();
    if (next.name == last.name && next.activity == last.activity) return;
    last = next;
    SetWindowTextW(window, last.name.c_str());
    InvalidateRect(window, nullptr, FALSE);
}
inline LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_TIMER:
        if (w == RefreshTimer) Refresh();
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(h, &ps);
        RECT r{}; GetClientRect(h, &r);
        const auto bg = CreateSolidBrush(RGB(23, 29, 49));
        const auto border = CreatePen(PS_SOLID, 2, RGB(90, 158, 255));
        const auto oldBrush = SelectObject(dc, bg), oldPen = SelectObject(dc, border);
        RoundRect(dc, 1, 1, r.right - 1, r.bottom - 1, 18, 18);
        SelectObject(dc, oldPen); SelectObject(dc, oldBrush);
        DeleteObject(border); DeleteObject(bg);
        if (icon) DrawIconEx(dc, 13, 16, icon, 32, 32, 0, nullptr, DI_NORMAL);
        SetBkMode(dc, TRANSPARENT);
        const auto originalFont = GetCurrentObject(dc, OBJ_FONT);
        RECT title{54, 10, r.right - 12, 31}, status{54, 34, r.right - 12, 56};
        if (bold) SelectObject(dc, bold);
        SetTextColor(dc, RGB(232, 240, 255));
        DrawTextW(dc, last.name.c_str(), -1, &title, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        if (font) SelectObject(dc, font);
        SetTextColor(dc, RGB(131, 201, 255));
        DrawTextW(dc, last.activity.c_str(), -1, &status, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        if (originalFont) SelectObject(dc, originalFont);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        pressed = true; moved = false;
        down = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &down);
        RECT r{}; GetWindowRect(h, &r); origin = {r.left, r.top};
        SetCapture(h); return 0;
    }
    case WM_MOUSEMOVE:
        if (pressed)
        {
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &p);
            const int dx = p.x - down.x, dy = p.y - down.y;
            if (moved || abs(dx) >= 4 || abs(dy) >= 4)
            {
                moved = true;
                SetWindowPos(h, nullptr, origin.x + dx, origin.y + dy, 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
        }
        return 0;
    case WM_LBUTTONUP:
    {
        const bool click = pressed && !moved;
        pressed = false; if (GetCapture() == h) ReleaseCapture();
        if (click && IsWindow(owner)) PostMessageW(owner, openMessage, 0, 0);
        return 0;
    }
    case WM_CAPTURECHANGED: pressed = false; return 0;
    case WM_RBUTTONUP:
    case WM_CLOSE:
        if (IsWindow(owner)) PostMessageW(owner, openMessage + 1, 0, 0);
        DestroyWindow(h); return 0;
    case WM_NCDESTROY:
        KillTimer(h, RefreshTimer);
        if (window == h) window = nullptr;
        pressed = moved = false;
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
inline bool Show(HWND manager, HINSTANCE inst, HICON image, HFONT normal, HFONT strong,
                 UINT message, Provider state)
{
    if (window && IsWindow(window)) { Refresh(); ShowWindow(window, SW_SHOWNOACTIVATE); return true; }
    owner = manager; instance = inst; icon = image; font = normal; bold = strong;
    openMessage = message; provider = state; last = state ? state() : Status{};
    WNDCLASSEXW wc{}; wc.cbSize = sizeof(wc); wc.lpfnWndProc = Proc;
    wc.hInstance = inst; wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"MayaManagerFloatingCompanion";
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    MONITORINFO mi{}; mi.cbSize = sizeof(mi);
    const auto monitor = MonitorFromWindow(manager, MONITOR_DEFAULTTONEAREST);
    if (!GetMonitorInfoW(monitor, &mi)) return false;
    constexpr int width = 228, height = 68;
    const int x = std::max<int>(mi.rcWork.left, mi.rcWork.right - width - 18);
    const int y = std::max<int>(mi.rcWork.top, mi.rcWork.bottom - height - 18);
    window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
                             wc.lpszClassName, last.name.c_str(), WS_POPUP,
                             x, y, width, height, nullptr, nullptr, inst, nullptr);
    if (!window) return false;
    const auto region = CreateRoundRectRgn(0, 0, width + 1, height + 1, 18, 18);
    if (region && !SetWindowRgn(window, region, TRUE)) DeleteObject(region);
    if (!SetTimer(window, RefreshTimer, 1000, nullptr)) { DestroyWindow(window); return false; }
    ShowWindow(window, SW_SHOWNOACTIVATE);
    return true;
}
inline void Hide() { if (window && IsWindow(window)) DestroyWindow(window); window = nullptr; }
}
