#include "maya_companion_window.h"
#include <cassert>
#include <cstdio>

namespace {
constexpr UINT Open = WM_APP + 1;
bool opened = false, hidden = false, sent = false, mic = false;
std::wstring activity = L"Ready";
maya_companion::Status State() { return {L"Fixture", activity, L"Maya\r\nHello"}; }
LRESULT CALLBACK Owner(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == Open) { opened = true; return 0; }
    if (m == Open + 1) { hidden = true; return 0; }
    if (m == Open + 2) { sent = maya_companion::Draft() == L"Hello there"; return sent ? 1 : 0; }
    if (m == Open + 3) { mic = true; return 0; }
    return DefWindowProcW(h, m, w, l);
}
void DispatchPending()
{
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
}
}
int wmain()
{
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token{};
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) return 1;
    maya_companion::instance = GetModuleHandleW(nullptr);
    WNDCLASSW cls{}; cls.hInstance = GetModuleHandleW(nullptr); cls.lpfnWndProc = Owner;
    cls.lpszClassName = L"MayaCompanionFixtureOwner";
    if (!RegisterClassW(&cls)) return 2;
    HWND owner = CreateWindowW(cls.lpszClassName, L"Fixture owner", WS_OVERLAPPED,
                               0, 0, 100, 100, nullptr, nullptr, cls.hInstance, nullptr);
    if (!owner) return 3;
    if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State)) return 4;
    HWND window = maya_companion::window;
    if (!window || !IsWindow(window) || !(GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_NOACTIVATE)) return 5;
    for (int i = 0; i < 10; ++i)
    {
        if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State, i) ||
            maya_companion::personaIndex != i || !maya_companion::portrait ||
            !maya_companion::avatar || !IsWindowVisible(maya_companion::avatar)) return 16 + i;
        const auto style = GetWindowLongPtrW(maya_companion::avatar, GWL_EXSTYLE);
        if (!(style & WS_EX_LAYERED) || !(style & WS_EX_TOPMOST)) return 26;
    }
    maya_companion::OpenAvatarChat(true);
    DispatchPending(); if (!mic || !maya_companion::expanded) return 27;
    activity = L"Working"; maya_companion::Refresh();
    if (maya_companion::last.activity != activity) return 6;
    if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State) ||
        maya_companion::window != window) return 7;
    SendMessageW(maya_companion::closeButton, BM_CLICK, 0, 0);
    DispatchPending(); if (IsWindowVisible(window)) return 28;
    RECT screenWork{}, chatBounds{};
    MONITORINFO monitor{sizeof(monitor)};
    if (!GetMonitorInfoW(MonitorFromWindow(maya_companion::avatar, MONITOR_DEFAULTTONEAREST), &monitor)) return 29;
    SetWindowPos(maya_companion::avatar, nullptr, monitor.rcWork.left, monitor.rcWork.bottom - maya_companion::AvatarH,
                 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    maya_companion::OpenAvatarChat(false);
    if (!GetWindowRect(window, &chatBounds) || !IsWindowVisible(window) ||
        chatBounds.left < monitor.rcWork.left || chatBounds.top < monitor.rcWork.top ||
        chatBounds.right > monitor.rcWork.right || chatBounds.bottom > monitor.rcWork.bottom) return 30;
    maya_companion::Recording(true); maya_companion::VoiceLevel(73);
    if (!maya_companion::voiceRecording || maya_companion::voiceLevel != 73) return 31;
    maya_companion::Recording(false);
    SendMessageW(maya_companion::closeButton, BM_CLICK, 0, 0);
    DispatchPending(); if (IsWindowVisible(window)) return 32;
    SendMessageW(maya_companion::avatar, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(30, 250));
    SendMessageW(maya_companion::avatar, WM_LBUTTONUP, 0, MAKELPARAM(30, 250));
    DispatchPending(); if (!maya_companion::expanded || !maya_companion::input || !maya_companion::transcript) return 8;
    SetWindowTextW(maya_companion::input, L"Hello there");
    SendMessageW(maya_companion::mic, BM_CLICK, 0, 0);
    DispatchPending(); if (!mic) return 12;
    SendMessageW(maya_companion::send, BM_CLICK, 0, 0);
    if (!sent || !maya_companion::Draft().empty()) return 13;
    SendMessageW(maya_companion::full, BM_CLICK, 0, 0);
    DispatchPending(); if (!opened) return 14;
    SetWindowTextW(maya_companion::input, L"Keep draft");
    SendMessageW(maya_companion::closeButton, BM_CLICK, 0, 0);
    DispatchPending(); if (!maya_companion::window || IsWindowVisible(window)) return 9;
    maya_companion::Hide();
    if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State)) return 10;
    maya_companion::Expand();
    if (maya_companion::Draft() != L"Keep draft") return 15;
    window = maya_companion::window; hidden = false;
    SendMessageW(window, WM_CLOSE, 0, 0);
    DispatchPending(); if (!maya_companion::window || IsWindowVisible(window)) return 9;
    if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State)) return 10;
    maya_companion::Hide(); if (maya_companion::window) return 11;
    DestroyWindow(owner);
    Gdiplus::GdiplusShutdown(token);
    CoUninitialize();
    std::puts("Private companion window passed status, reuse, open and hide checks.");
    return 0;
}
