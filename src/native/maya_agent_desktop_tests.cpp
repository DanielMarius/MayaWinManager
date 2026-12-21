// Exercise the native Agent's UI Automation against a window owned by this test.
#include "maya_agent_desktop.h"
#include <iostream>
#include <memory>

namespace {
HWND editField{};
LRESULT CALLBACK FixtureProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE:
        CreateWindowW(L"STATIC", L"Fixture entry", WS_CHILD | WS_VISIBLE, 12, 12, 130, 22, h, nullptr, nullptr, nullptr);
        editField = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                  12, 36, 200, 26, h, reinterpret_cast<HMENU>(101), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Run fixture", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                      12, 72, 140, 30, h, reinterpret_cast<HMENU>(102), nullptr, nullptr);
        return 0;
    case WM_COMMAND:
        if (LOWORD(w) == 102 && HIWORD(w) == BN_CLICKED) SetPropW(h, L"FixtureInvoked", reinterpret_cast<HANDLE>(1));
        return 0;
    case WM_APP + 1: {
        wchar_t value[64]{};
        GetWindowTextW(editField, value, 64);
        return std::wstring(value) == L"test value" && GetPropW(h, L"FixtureInvoked") != nullptr;
    }
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
int Fixture() {
    WNDCLASSW cls{}; cls.lpfnWndProc = FixtureProc; cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = L"MayaAgentAutomationFixture";
    if (!RegisterClassW(&cls)) return 2;
    const auto title = L"Maya Agent UI fixture " + std::to_wstring(GetCurrentProcessId());
    HWND h = CreateWindowExW(0, cls.lpszClassName, title.c_str(), WS_OVERLAPPEDWINDOW,
                             40, 40, 280, 160, nullptr, nullptr, cls.hInstance, nullptr);
    if (!h) return 3;
    ShowWindow(h, SW_SHOWNOACTIVATE);
    SetWindowPos(h, HWND_TOP, 40, 40, 280, 160, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    MSG msg{}; while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
struct Child {
    PROCESS_INFORMATION process{}; HWND window{};
    ~Child() {
        if (window) {
            DWORD pid = 0; GetWindowThreadProcessId(window, &pid);
            if (pid == process.dwProcessId) PostMessageW(window, WM_CLOSE, 0, 0);
        }
        if (process.hProcess) { WaitForSingleObject(process.hProcess, 5000); CloseHandle(process.hProcess); }
        if (process.hThread) CloseHandle(process.hThread);
    }
};
}
int wmain(int argc, wchar_t **argv) {
    if (argc == 2 && std::wstring(argv[1]) == L"--fixture") return Fixture();
    try {
        if (argc == 2 && std::wstring(argv[1]) == L"--catalog")
        {
            // Read-only shell enumeration. Never launch an installed application in this test.
            maya_agent_desktop::Session session;
            const auto apps = session.Execute("desktop_apps", Json{{"query", "Notepad"}});
            if (!apps.contains("applications") || !apps["applications"].is_array())
                throw std::runtime_error("Windows application catalog returned an invalid result.");
            bool rejected = false;
            try { (void)session.Execute("desktop_open_app", Json{{"app", "unlisted token"}}); }
            catch (const std::runtime_error &) { rejected = true; }
            if (!rejected) throw std::runtime_error("An unlisted application token was accepted.");
            std::cout << "Read-only Windows application catalog passed: "
                      << apps["applications"].size() << " Notepad matches; unlisted token rejected.\n";
            return 0;
        }
        wchar_t exe[32768]{}; if (!GetModuleFileNameW(nullptr, exe, 32768)) throw std::runtime_error("No executable path.");
        std::wstring command = L"\"" + std::wstring(exe) + L"\" --fixture";
        STARTUPINFOW startup{}; startup.cb = sizeof(startup); Child child;
        if (!CreateProcessW(exe, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                            nullptr, nullptr, &startup, &child.process)) throw std::runtime_error("Could not start fixture.");
        const auto title = L"Maya Agent UI fixture " + std::to_wstring(child.process.dwProcessId);
        for (int i = 0; i < 50 && !child.window; ++i) { child.window = FindWindowW(nullptr, title.c_str()); if (!child.window) Sleep(100); }
        if (!child.window) throw std::runtime_error("Fixture window did not appear.");
        maya_agent_desktop::Session session;
        auto windows = session.Execute("desktop_windows", Json::object());
        std::string token;
        for (const auto &w : windows.at("windows")) {
            const auto t = w.at("window").get<std::string>();
            if (t.find(Utf8(title)) != std::string::npos) { token = t; break; }
        }
        if (token.empty()) throw std::runtime_error("Fixture missing from window list.");
        const auto inspect = [&] {
            for (int attempt = 0; ; ++attempt) {
                try { return session.Execute("desktop_inspect", Json{{"window", token}}).at("controls"); }
                catch (const std::runtime_error &) { if (attempt >= 19) throw; Sleep(100); }
            }
        };
        const auto find = [](const Json &controls, const char *capability, const char *label) {
            for (const auto &c : controls)
                if (c.value(capability, false) && c.value("enabled", false) &&
                    (!label || c.value("label", std::string()) == label)) return c;
            throw std::runtime_error(std::string("Fixture control missing: ") + capability);
        };
        auto controls = inspect();
        auto field = find(controls, "can_set_text", nullptr);
        session.Execute("desktop_set_text", Json{{"window", token}, {"index", field.at("index")},
                                               {"label", field.at("label")}, {"text", "test value"}});
        controls = inspect(); auto button = find(controls, "can_invoke", "Run fixture");
        session.Execute("desktop_invoke", Json{{"window", token}, {"index", button.at("index")}, {"label", button.at("label")}});
        bool received = false;
        for (int attempt = 0; attempt < 120 && !received; ++attempt) {
            received = SendMessageW(child.window, WM_APP + 1, 0, 0) == 1;
            if (!received) Sleep(25); // UI Automation Invoke may post the click asynchronously.
        }
        if (!received) throw std::runtime_error("Fixture did not receive both actions.");
        std::cout << "Windows UI Automation fixture passed: list, inspect, set text and invoke.\n";
        return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << "\n"; return 1; }
}
