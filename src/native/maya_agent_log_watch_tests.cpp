#include <winsock2.h>
#include "maya_agent_log_watch.h"
#include "maya_agent_catalog.h"
#include <iostream>
#include <thread>

static void Check(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void Reject(F f, const char *why) {
    try { f(); } catch (const std::exception &) { return; }
    throw std::runtime_error(why);
}
static void Append(const std::filesystem::path &path, const std::string &text)
{
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    Check(h != INVALID_HANDLE_VALUE, "open log");
    DWORD written = 0;
    const bool ok = WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) && written == text.size();
    FlushFileBuffers(h); CloseHandle(h); Check(ok, "append log");
}
int wmain(int argc, wchar_t **argv)
{
    try {
        using namespace maya_agent_log_watch;
        Check(argc == 2, "fresh fixture path required");
        const std::filesystem::path root(argv[1]);
        const auto workspace = Utf8(root.wstring());
        const auto path = root / L"watch-test.log";
        HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        Check(h != INVALID_HANDLE_VALUE, "new log"); CloseHandle(h);
        Append(path, "old error already present\n");
        Reject([] { Validate(Json{{"action","start"},{"path","../secret.log"},{"pattern","error"}}); }, "traversal");
        Reject([] { Validate(Json{{"action","start"},{"path","watch-test.log"},{"pattern","a\nb"}}); }, "newline");
        Check(maya_agent_catalog::RequiresApprovalForAccess(maya_agent_catalog::Kind::local, "log_watch", "full"), "approval");
        HWND sink = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
        Check(sink != nullptr, "notification window");
        auto started = Json::parse(Execute(Json{{"action","start"},{"path","watch-test.log"},{"pattern","error"}}, workspace, sink));
        auto id = started.at("id").get<std::string>();
        Check(Json::parse(Execute(Json{{"action","events"},{"id",id}}, workspace)).at("events").empty(), "no historical matches");
        Append(path, "ordinary\nnew ER");
        bool notified = false;
        for (int i = 0; i < 100; ++i) {
            MSG msg{};
            if (PeekMessageW(&msg, sink, ChangedMessage, ChangedMessage, PM_REMOVE)) { notified = true; break; }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        Check(notified, "Windows change notification");
        for (int i = 0; i < 10; ++i) { Poll(workspace); std::this_thread::sleep_for(std::chrono::milliseconds(20)); }
        Append(path, "ROR here\n");
        Json events;
        for (int i = 0; i < 100; ++i) {
            Poll(workspace);
            events = Json::parse(Execute(Json{{"action","events"},{"id",id}}, workspace)).at("events");
            if (!events.empty()) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        Check(events.size() == 1 && events[0].contains("offset") && !events[0].contains("text"), "matching metadata");
        Json messages = Json::array(); AppendEvents(messages, workspace);
        Check(messages.size() == 1, "next chat notification");
        messages = Json::array(); AppendEvents(messages, workspace); Check(messages.empty(), "no duplicate notification");
        Check(Json::parse(Execute(Json{{"action","list"}}, Utf8(root.parent_path().wstring()))).empty(), "workspace isolation");
        Execute(Json{{"action","stop"},{"id",id}}, workspace);
        Check(Json::parse(Execute(Json{{"action","list"}}, workspace)).empty(), "stop");
        Shutdown();
        DestroyWindow(sink);
        std::cout << "Windows log watch, split lines, events, scope and shutdown passed.\n";
        return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << "\n"; return 1; }
}
