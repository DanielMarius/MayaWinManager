#include "maya_mobile_approval.h"
#include <cassert>
#include <cstdio>

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(lib, "comctl32.lib")

namespace {
maya_mobile::ApprovalTicket ticket;
bool tested = false, current = true, allow = false;
LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_TIMER && ticket.dialog)
    {
        KillTimer(hwnd, w);
        assert(ticket.Review("other").contains("error"));
        assert(ticket.Review("chat").at("arguments") == ticket.arguments);
        assert(!ticket.Decide(Json{{"id", "chat"}, {"nonce", "wrong"}, {"allow", true}}));
        current = false;
        assert(!ticket.Decide(Json{{"id", "chat"}, {"nonce", "ticket"}, {"allow", true}}));
        current = true;
        assert(ticket.Decide(Json{{"id", "chat"}, {"nonce", "ticket"}, {"allow", allow}}));
        assert(!ticket.Decide(Json{{"id", "chat"}, {"nonce", "ticket"}, {"allow", true}}));
        tested = true;
        return 0;
    }
    return DefWindowProcW(hwnd, message, w, l);
}
}

int wmain()
{
    WNDCLASSW cls{};
    cls.lpfnWndProc = WindowProc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = L"MayaApprovalTestOwner";
    if (!RegisterClassW(&cls)) return 2;
    HWND owner = CreateWindowW(cls.lpszClassName, L"", WS_OVERLAPPED, 0, 0, 100, 100,
                               nullptr, nullptr, cls.hInstance, nullptr);
    if (!owner) return 3;
    for (bool choice : {false, true})
    {
        ticket = {};
        ticket.chat = "chat"; ticket.nonce = "ticket"; ticket.tool = "workspace_run";
        ticket.arguments = "{\"program\":\"test\"}";
        ticket.current = [] { return current; };
        allow = choice; tested = false;
        if (!SetTimer(owner, 1, 100, nullptr)) return 4;
        const bool result = ticket.Ask(owner, L"Fixture", L"Review", L"Complete arguments");
        KillTimer(owner, 1);
        if (!tested || result != choice || ticket.dialog) return 5;
    }
    DestroyWindow(owner);
    std::puts("Private mobile approval dialog passed allow, deny, stale and single-use checks.");
    return 0;
}
