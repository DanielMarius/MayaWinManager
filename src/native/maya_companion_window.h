#pragma once
#include <windows.h>
#include <windowsx.h>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <string>
#include <gdiplus.h>
#include <sapi.h>
#include <shlwapi.h>
#include <shellapi.h>
#include "companion_personas.h"
#include <string>

namespace maya_companion
{
struct Status { std::wstring name, activity, transcript; bool working = false; };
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
inline bool expanded{};
inline HWND transcript{}, input{}, send{}, mic{}, full{}, closeButton{};
inline HBRUSH editBackground{};
inline std::wstring savedDraft;
inline bool voiceRecording{};
inline unsigned voiceLevel{};
constexpr UINT_PTR RefreshTimer = 1;
constexpr int SendId = 1, MicId = 2, FullId = 3, CloseId = 4;
inline void Expand();
#include "companion_avatar.h"

inline std::wstring Text(HWND h)
{
    const int n = h ? GetWindowTextLengthW(h) : 0;
    std::wstring text(n + 1, L'\0');
    if (h) GetWindowTextW(h, text.data(), n + 1);
    text.resize(n);
    return text;
}
inline void AddDraft(const std::wstring &text)
{
    if (!input) { savedDraft += (savedDraft.empty() ? L"" : L" ") + text; return; }
    const auto old = Text(input);
    SetWindowTextW(input, (old + (old.empty() ? L"" : L" ") + text).c_str());
    SendMessageW(input, EM_SETSEL, -1, -1);
    SendMessageW(input, EM_SCROLLCARET, 0, 0);
}
inline std::wstring Draft() { return input ? Text(input) : savedDraft; }
inline void ClearDraft() { savedDraft.clear(); if (input) SetWindowTextW(input, L""); }
inline void VoiceLevel(unsigned level)
{
    voiceLevel=std::min(level,100u);
    if (window && expanded) { RECT r{}; GetClientRect(window,&r); r.top=r.bottom-44; InvalidateRect(window,&r,FALSE); }
}
inline void Recording(bool recording)
{
    voiceRecording=recording; voiceLevel=0;
    if (mic) SetWindowTextW(mic, recording ? L"Stop mic" : L"Mic");
    if (window) InvalidateRect(window,nullptr,FALSE);
}
inline void Expand()
{
    if (!window || expanded) return;
    MONITORINFO mi{sizeof(mi)};
    if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &mi)) return;
    RECT r{}; GetWindowRect(window, &r);
    const int width = std::min<LONG>(420, mi.rcWork.right - mi.rcWork.left);
    const int height = std::min<LONG>(420, mi.rcWork.bottom - mi.rcWork.top);
    if (width < 240 || height < 240) return;
    const int x = std::clamp<int>(r.right - width, mi.rcWork.left, mi.rcWork.right - width);
    const int y = std::clamp<int>(r.bottom - height, mi.rcWork.top, mi.rcWork.bottom - height);
    expanded = true;
    SetWindowLongPtrW(window, GWL_EXSTYLE, GetWindowLongPtrW(window, GWL_EXSTYLE) & ~WS_EX_NOACTIVATE);
    SetWindowPos(window, HWND_TOPMOST, x, y, width, height, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    const auto region = CreateRoundRectRgn(0, 0, width + 1, height + 1, 18, 18);
    if (region && !SetWindowRgn(window, region, TRUE)) DeleteObject(region);
    const auto child = [](const wchar_t *cls, const wchar_t *label, DWORD style, int x, int y, int w, int h, int id) {
        HWND c = CreateWindowExW(0, cls, label, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                                 window, (HMENU)(INT_PTR)id, instance, nullptr);
        if (c && font) SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
        return c;
    };
    closeButton = child(L"BUTTON", L"Close", BS_PUSHBUTTON | WS_TABSTOP, width - 72, 10, 60, 26, CloseId);
    full = child(L"BUTTON", L"Full chat", BS_PUSHBUTTON | WS_TABSTOP, 12, 42, 84, 26, FullId);
    transcript = child(L"EDIT", last.transcript.c_str(), ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                       12, 76, width - 24, height - 177, 0);
    input = child(L"EDIT", savedDraft.c_str(), ES_MULTILINE | ES_AUTOVSCROLL | WS_TABSTOP | WS_BORDER,
                  12, height - 91, width - 24, 48, 0);
    mic = child(L"BUTTON", L"Mic", BS_PUSHBUTTON | WS_TABSTOP, 12, height - 35, 72, 26, MicId);
    send = child(L"BUTTON", L"Send", BS_PUSHBUTTON | WS_TABSTOP, width - 84, height - 35, 72, 26, SendId);
    if (transcript) { SendMessageW(transcript, EM_SETSEL, -1, -1); SendMessageW(transcript, EM_SCROLLCARET, 0, 0); }
    RECT header{0, 0, 0, 0}; GetClientRect(window, &header); header.bottom = 38;
    InvalidateRect(window, &header, FALSE);
    if (input) SetFocus(input);
}

inline void Refresh()
{
    if (!window || !provider) return;
    const auto next = provider();
    if (next.name == last.name && next.activity == last.activity && next.transcript == last.transcript) return;
    const bool transcriptChanged = next.transcript != last.transcript;
    last = next;
    SetWindowTextW(window, last.name.c_str());
    if (expanded && transcript && transcriptChanged)
    {
        SetWindowTextW(transcript, last.transcript.c_str());
        SendMessageW(transcript, EM_SETSEL, -1, -1); SendMessageW(transcript, EM_SCROLLCARET, 0, 0);
    }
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
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)w, RGB(232, 240, 255));
        SetBkColor((HDC)w, RGB(23, 29, 49));
        return (LRESULT)editBackground;
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED && expanded && IsWindow(owner))
        {
            if (LOWORD(w) == CloseId) { SendMessageW(h, WM_CLOSE, 0, 0); return 0; }
            if (LOWORD(w) == FullId) { PostMessageW(owner, openMessage, 0, 0); return 0; }
            if (LOWORD(w) == SendId)
            {
                if (SendMessageW(owner, openMessage + 2, 0, 0)) ClearDraft();
                return 0;
            }
            if (LOWORD(w) == MicId) { PostMessageW(owner, openMessage + 3, 0, 0); return 0; }
        }
        break;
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
        RECT title{54, 10, r.right - (expanded ? 78 : 12), 31}, status{54, 34, r.right - 12, 56};
        if (bold) SelectObject(dc, bold);
        SetTextColor(dc, RGB(232, 240, 255));
        DrawTextW(dc, last.name.c_str(), -1, &title, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        if (font) SelectObject(dc, font);
        SetTextColor(dc, RGB(131, 201, 255));
        DrawTextW(dc, last.activity.c_str(), -1, &status, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        if (expanded)
        {
            RECT meter{12,r.bottom-42,r.right-12,r.bottom-37};
            const auto track=CreateSolidBrush(RGB(42,55,83)); FillRect(dc,&meter,track); DeleteObject(track);
            if (voiceRecording && voiceLevel)
            {
                meter.right=meter.left+(meter.right-meter.left)*voiceLevel/100;
                const auto fill=CreateSolidBrush(RGB(72,196,255)); FillRect(dc,&meter,fill); DeleteObject(fill);
            }
        }
        if (originalFont) SelectObject(dc, originalFont);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        if (expanded) return 0;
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
        if (click && !expanded) Expand();
        return 0;
    }
    case WM_CAPTURECHANGED: pressed = false; return 0;
    case WM_RBUTTONUP:
    case WM_CLOSE:
        if (expanded && avatar)
        {
            savedDraft = Draft(); ShowWindow(h, SW_HIDE); return 0;
        }
        if (input && IsWindow(input)) savedDraft = Text(input);
        if (IsWindow(owner)) PostMessageW(owner, openMessage + 1, 0, 0);
        DestroyWindow(h); return 0;
    case WM_NCDESTROY:
        KillTimer(h, RefreshTimer);
        if (input && IsWindow(input)) savedDraft = Text(input);
        transcript = input = send = mic = full = closeButton = nullptr;
        expanded = false;
        if (editBackground) { DeleteObject(editBackground); editBackground = nullptr; }
        if (window == h) window = nullptr;
        pressed = moved = false;
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
inline bool Show(HWND manager, HINSTANCE inst, HICON image, HFONT normal, HFONT strong,
                 UINT message, Provider state, int selectedPersona = 0)
{
    if (window && IsWindow(window)) { Refresh(); return ShowAvatar(selectedPersona); }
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
                             wc.lpszClassName, last.name.c_str(), WS_POPUP | WS_CLIPCHILDREN,
                             x, y, width, height, nullptr, nullptr, inst, nullptr);
    if (!window) return false;
    editBackground = CreateSolidBrush(RGB(23, 29, 49));
    const auto region = CreateRoundRectRgn(0, 0, width + 1, height + 1, 18, 18);
    if (region && !SetWindowRgn(window, region, TRUE)) DeleteObject(region);
    if (!SetTimer(window, RefreshTimer, 1000, nullptr)) { DestroyWindow(window); return false; }
    return ShowAvatar(selectedPersona);
}
inline void Hide()
{
    if (input) savedDraft = Text(input);
    if (window && IsWindow(window)) DestroyWindow(window);
    window = nullptr;
    DestroyAvatar();
}
}
