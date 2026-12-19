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
    WNDCLASSW cls{}; cls.hInstance = GetModuleHandleW(nullptr); cls.lpfnWndProc = Owner;
    cls.lpszClassName = L"MayaCompanionFixtureOwner";
    if (!RegisterClassW(&cls)) return 2;
    HWND owner = CreateWindowW(cls.lpszClassName, L"Fixture owner", WS_OVERLAPPED,
                               0, 0, 100, 100, nullptr, nullptr, cls.hInstance, nullptr);
    if (!owner) return 3;
    if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State)) return 4;
    HWND window = maya_companion::window;
    if (!window || !IsWindow(window) || !(GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_NOACTIVATE)) return 5;
    activity = L"Working"; maya_companion::Refresh();
    if (maya_companion::last.activity != activity) return 6;
    if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State) ||
        maya_companion::window != window) return 7;
    SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 10));
    SendMessageW(window, WM_LBUTTONUP, 0, MAKELPARAM(10, 10));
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
    DispatchPending(); if (!hidden || maya_companion::window || IsWindow(window)) return 9;
    if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State)) return 10;
    maya_companion::Expand();
    if (maya_companion::Draft() != L"Keep draft") return 15;
    window = maya_companion::window; hidden = false;
    SendMessageW(window, WM_RBUTTONUP, 0, MAKELPARAM(10, 10));
    DispatchPending(); if (!hidden || maya_companion::window || IsWindow(window)) return 9;
    if (!maya_companion::Show(owner, cls.hInstance, nullptr, nullptr, nullptr, Open, State)) return 10;
    maya_companion::Hide(); if (maya_companion::window) return 11;
    DestroyWindow(owner);
    std::puts("Private companion window passed status, reuse, open and hide checks.");
    return 0;
}
