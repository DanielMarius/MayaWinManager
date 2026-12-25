// Render the real Manager pages on the private test desktop. No engine is started.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

namespace {
HDC fixturePaintDc{};
HDC FixtureBeginPaint(HWND window, PAINTSTRUCT *paint)
{
    if (!fixturePaintDc) return BeginPaint(window, paint);
    *paint = {};
    GetClientRect(window, &paint->rcPaint);
    return fixturePaintDc;
}
BOOL FixtureEndPaint(HWND window, const PAINTSTRUCT *paint)
{
    return fixturePaintDc ? TRUE : EndPaint(window, paint);
}
}

#define BeginPaint FixtureBeginPaint
#define EndPaint FixtureEndPaint
#define wWinMain MayaUnusedEntry
#include "MayaNative.cpp"
#undef wWinMain
#undef EndPaint
#undef BeginPaint

namespace {
bool fixtureReady = false;
LRESULT CALLBACK VisualFixtureProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_CREATE) return 0; // Do not run Manager startup, polling or migrations.
    if (m == WM_TIMER && (w == 5 || w == 6)) return 0; // No engine polling in the fixture.
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return fixtureReady ? Proc(h, m, w, l) : DefWindowProcW(h, m, w, l);
}

bool Capture(HWND h, const fs::path &path, bool pairing = false)
{
    if (fs::exists(path)) return false; // Never replace an earlier fixture output.
    RECT r{};
    GetClientRect(h, &r);
    HDC screen = GetDC(h);
    HDC dc = CreateCompatibleDC(screen);
    HBITMAP image = CreateCompatibleBitmap(screen, r.right, r.bottom);
    if (!screen || !dc || !image) return false;
    HGDIOBJ previous = SelectObject(dc, image);
    fixturePaintDc = dc;
    if (pairing) maya_pair_qr::Proc(h, WM_PAINT, 0, 0);
    else Proc(h, WM_PAINT, 0, 0);
    fixturePaintDc = nullptr;

    // Print visible children in back-to-front order onto the same client bitmap.
    std::vector<HWND> children;
    for (HWND child = GetWindow(h, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT))
        if (IsWindowVisible(child)) children.push_back(child);
    for (auto it = children.rbegin(); it != children.rend(); ++it)
    {
        RECT bounds{};
        GetWindowRect(*it, &bounds);
        MapWindowPoints(nullptr, h, reinterpret_cast<POINT *>(&bounds), 2);
        if (bounds.right <= bounds.left || bounds.bottom <= bounds.top) continue;
        const int saved = SaveDC(dc);
        IntersectClipRect(dc, bounds.left, bounds.top, bounds.right, bounds.bottom);
        SetViewportOrgEx(dc, bounds.left, bounds.top, nullptr);
        DWORD_PTR subclassData = 0;
        if (GetWindowSubclass(*it, NativeTogglePaintProc, 3, &subclassData))
        {
            fixturePaintDc = dc;
            SendMessageW(*it, WM_PAINT, 0, 0);
            fixturePaintDc = nullptr;
        }
        else SendMessageW(*it, WM_PRINT, reinterpret_cast<WPARAM>(dc),
                          PRF_CLIENT | PRF_CHILDREN | PRF_ERASEBKGND | PRF_NONCLIENT);
        if (*it == g_transcript && g_page == CHAT) maya_personalization::DrawCards(*it, dc);
        RestoreDC(dc, saved);
    }
    SelectObject(dc, previous);
    const bool saved = MayaEnsureGdiplus(g_gdiplusToken) && MayaSaveClipboardPng(image, path);
    DeleteObject(image); DeleteDC(dc); ReleaseDC(h, screen);
    return saved;
}

bool ClickTranscriptLink(LONG first, LONG last)
{
    if (!g_transcript || last <= first + 2) return false;
    const LONG character = first + 2;
    CHARRANGE selection{character, character};
    SendMessageW(g_transcript, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&selection));
    SendMessageW(g_transcript, EM_SCROLLCARET, 0, 0);
    POINTL point{};
    SendMessageW(g_transcript, EM_POSFROMCHAR, reinterpret_cast<WPARAM>(&point), character);
    RECT client{}; GetClientRect(g_transcript, &client);
    if (point.x < 0 || point.y < 0 || point.x + 1 >= client.right || point.y + 2 >= client.bottom) return false;
    const LPARAM position = MAKELPARAM(point.x + 1, point.y + 2);
    SendMessageW(g_transcript, WM_LBUTTONDOWN, MK_LBUTTON, position);
    SendMessageW(g_transcript, WM_LBUTTONUP, 0, position);
    return true;
}

// A loopback-only model substitute exercises SendChat, its worker, tool dispatch,
// SSE parsing, and the real transcript controls without using the running engine.
class AgentFixtureServer
{
    SOCKET listener = INVALID_SOCKET;
    std::thread worker;
    std::exception_ptr failure;

    static void Check(bool ok, const char *why)
    {
        if (!ok) throw std::runtime_error(why);
    }
    static void Send(SOCKET socket, const std::string &bytes)
    {
        for (size_t offset = 0; offset < bytes.size();)
        {
            const int n = send(socket, bytes.data() + offset, static_cast<int>(bytes.size() - offset), 0);
            Check(n > 0, "Fixture response failed.");
            offset += static_cast<size_t>(n);
        }
    }
    static std::string Event(const Json &delta)
    {
        return "data: " + Json{{"choices", Json::array({Json{{"delta", delta}}})}}.dump() + "\n\n";
    }
    static Json ReadRequest(SOCKET socket)
    {
        DWORD timeout = 10000;
        setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout), sizeof(timeout));
        std::string request;
        char buffer[2048];
        size_t end;
        while ((end = request.find("\r\n\r\n")) == std::string::npos)
        {
            const int n = recv(socket, buffer, sizeof(buffer), 0);
            Check(n > 0 && request.size() < 65536, "Invalid fixture headers.");
            request.append(buffer, n);
        }
        Check(request.rfind("POST /v1/chat/completions ", 0) == 0, "Unexpected fixture path.");
        const auto lengthAt = request.find("Content-Length:");
        Check(lengthAt != std::string::npos && lengthAt < end, "Missing fixture body length.");
        const auto length = std::stoul(request.substr(lengthAt + 15));
        Check(length > 0 && length < 4 * 1024 * 1024, "Invalid fixture body length.");
        while (request.size() < end + 4 + length)
        {
            const int n = recv(socket, buffer, sizeof(buffer), 0);
            Check(n > 0, "Incomplete fixture body.");
            request.append(buffer, n);
        }
        return Json::parse(request.substr(end + 4, length));
    }
public:
    unsigned short port{};
    std::atomic<bool> release{false};
    AgentFixtureServer()
    {
        listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        Check(listener != INVALID_SOCKET, "Cannot create fixture socket.");
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        Check(bind(listener, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0 &&
              listen(listener, 2) == 0, "Cannot bind fixture socket.");
        int size = sizeof(address);
        Check(getsockname(listener, reinterpret_cast<sockaddr *>(&address), &size) == 0, "Cannot read fixture port.");
        port = ntohs(address.sin_port);
        worker = std::thread([this] {
            try
            {
                for (int round = 0; round < 2; ++round)
                {
                    fd_set ready;
                    FD_ZERO(&ready); FD_SET(listener, &ready);
                    timeval timeout{12, 0};
                    Check(select(0, &ready, nullptr, nullptr, &timeout) > 0, "Fixture accept timed out.");
                    const SOCKET client = accept(listener, nullptr, nullptr);
                    Check(client != INVALID_SOCKET, "Fixture accept failed.");
                    try
                    {
                        const auto body = ReadRequest(client);
                        Send(client, "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nConnection: close\r\n\r\n");
                        if (!round)
                        {
                            Check(body.contains("tools"), "No tools were offered to the fixture model.");
                            const Json first{{"index", 0}, {"id", "fixture-call"}, {"type", "function"},
                                {"function", {{"name", "workspace_"}, {"arguments", "{\"path\":\""}}}};
                            const Json second{{"index", 0}, {"function", {{"name", "read"}, {"arguments", "note.txt\"}"}}}};
                            Send(client, Event(Json{{"reasoning_content", "Read the requested file."}}) +
                                Event(Json{{"tool_calls", Json::array({first})}}) +
                                Event(Json{{"tool_calls", Json::array({second})}}) + "data: [DONE]\n\n");
                        }
                        else
                        {
                            bool foundCall = false, foundResult = false;
                            for (const auto &message : body.at("messages"))
                            {
                                if (message.value("role", std::string()) == "assistant" && message.contains("tool_calls"))
                                    foundCall = message["tool_calls"][0]["id"] == "fixture-call";
                                if (message.value("role", std::string()) == "tool")
                                    foundResult = message.value("tool_call_id", std::string()) == "fixture-call" &&
                                        message.value("content", std::string()).find("MAYA_FIXTURE_42") != std::string::npos;
                            }
                            Check(foundCall && foundResult, "Tool result was not handed back to the model.");
                            Send(client, Event(Json{{"reasoning_content", "The file contains the marker."}}) +
                                         Event(Json{{"content", "The file contains "}}));
                            const auto until = GetTickCount64() + 10000;
                            while (!release.load() && GetTickCount64() < until) Sleep(20);
                            Check(release.load(), "Live capture timed out.");
                            Send(client, Event(Json{{"content", "MAYA_FIXTURE_42."}}) + "data: [DONE]\n\n");
                        }
                    }
                    catch (...) { closesocket(client); throw; }
                    closesocket(client);
                }
            }
            catch (...) { failure = std::current_exception(); }
        });
    }
    ~AgentFixtureServer()
    {
        release = true;
        if (worker.joinable()) worker.join();
        if (listener != INVALID_SOCKET) closesocket(listener);
    }
    void Finish()
    {
        if (worker.joinable()) worker.join();
        if (failure) std::rethrow_exception(failure);
    }
};

bool RunAgentFixture(HWND h, const fs::path &output)
{
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    try
    {
        // The real chat path reads the Windows override. Never send it to a fixture.
        if (!ReadMayaApiKeyOverride().empty()) throw std::runtime_error("A Maya API credential is configured; fixture refused.");
        const auto isolated = output / L"fixture-data" / L"agent";
        if (!fs::create_directory(isolated)) throw std::runtime_error("Agent fixture directory exists.");
        g_root = isolated;
        g_managerRoot = isolated / L"WinManager";
        fs::create_directory(g_managerRoot);
        const auto workspace = isolated / L"workspace";
        fs::create_directory(workspace);
        std::ofstream(workspace / L"note.txt", std::ios::binary) << "MAYA_FIXTURE_42\n";
        AgentFixtureServer server;
        g_profile = L"maya-fixture.json";
        std::ofstream(g_root / g_profile, std::ios::binary) <<
            Json{{"host", "127.0.0.1"}, {"port", server.port}, {"model_name", "fixture"}}.dump();
        g_harnessPrefs = NormalizeHarnessChatSettings(Json{{"workspace", Utf8(workspace.wstring())},
            {"web_search", false}, {"local_tools", false}, {"desktop", false}, {"outlook", false}});
        g_health = Json{{"model", "fixture"}, {"images", false}, {"max_context", 32768},
                        {"thinking_levels", {"none", "low", "high"}}, {"defaults", Json::object()}};
        g_online = true;
        Chat chat;
        chat.id = L"agent-fixture"; chat.title = L"Agent tool verification";
        chat.titleManual = true; chat.runtime = "maya-agent";
        g_chats = {chat}; g_chat = 0; g_page = CHAT;
        g_expandedTools.clear(); g_expandedThoughts.clear(); g_collapsedThoughts.clear();
        SetPageControls(); Layout(); RenderChat(true);
        SetWindowTextW(g_input, L"Use workspace_read for this workspace.");
        SendChat();
        auto pump = [](const auto &predicate, DWORD milliseconds) {
            const auto deadline = GetTickCount64() + milliseconds;
            while (!predicate() && GetTickCount64() < deadline)
            {
                MSG message{};
                while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
                {
                    TranslateMessage(&message); DispatchMessageW(&message);
                }
                Sleep(10);
            }
            return predicate();
        };
        const bool live = pump([] { return !g_answer.text.empty() && !g_answer.tools.empty(); }, 9000);
        const bool liveCapture = live && Capture(h, output / L"agent-live.png");
        server.release = true;
        const bool done = pump([] { return g_busy == J_NONE; }, 12000);
        server.Finish();
        const auto hookEvents = maya_hooks::Snapshot();
        for (const auto *stage : {"request", "dispatch", "result"})
            if (std::none_of(hookEvents.begin(), hookEvents.end(), [stage](const auto &event) {
                return event.hook == stage && event.tool == "workspace_read";
            })) throw std::runtime_error("A real workspace tool lifecycle hook was not recorded.");
        if (!liveCapture || !done || g_chats[0].messages.size() != 2 || !g_answer.error.empty() ||
            g_answer.text != "The file contains MAYA_FIXTURE_42." || g_toolLinks.empty() ||
            g_answer.tools.empty() || !g_answer.tools[0].value("ok", false))
            throw std::runtime_error("The real chat tool handoff did not complete.");
        const auto thoughtKey = g_thoughtLinks.empty() ? std::string() : g_thoughtLinks.front().key;
        if (thoughtKey.empty() || !ClickTranscriptLink(g_thoughtLinks.front().range.cpMin, g_thoughtLinks.front().range.cpMax) ||
            !g_thoughtLinks.front().expanded || !Capture(h, output / L"agent-thought-expanded.png"))
            throw std::runtime_error("Could not expand the thought through the transcript.");
        if (!ClickTranscriptLink(g_thoughtLinks.front().range.cpMin, g_thoughtLinks.front().range.cpMax) ||
            g_thoughtLinks.front().expanded || !Capture(h, output / L"agent-thought-collapsed.png"))
            throw std::runtime_error("Could not collapse the thought through the transcript.");
        const auto key = g_toolLinks.front().second;
        if (!ClickTranscriptLink(g_toolLinks.front().first.cpMin, g_toolLinks.front().first.cpMax))
            throw std::runtime_error("Could not click the completed tool.");
        if (!g_expandedTools.count(key) || !Capture(h, output / L"agent-tool-expanded.png"))
            throw std::runtime_error("Could not expand the completed tool.");
        if (!ClickTranscriptLink(g_toolLinks.front().first.cpMin, g_toolLinks.front().first.cpMax))
            throw std::runtime_error("Could not click the expanded tool.");
        if (g_expandedTools.count(key) || !Capture(h, output / L"agent-tool-collapsed.png"))
            throw std::runtime_error("Could not collapse the completed tool.");
        // Replay the Daniel Talk question through the actual request builder.
        // Capability status is rendered locally without contacting the model.
        g_harnessPrefs = NormalizeHarnessChatSettings(Json{{"workspace", Utf8(workspace.wstring())},
            {"web_search", false}, {"local_tools", false}, {"desktop", true}, {"outlook", true}});
        Chat auditChat;
        auditChat.id = L"audit-fixture"; auditChat.title = L"Daniel Talk audit";
        auditChat.titleManual = true; auditChat.runtime = "maya-agent";
        g_chats = {auditChat}; g_chat = 0;
        SetPageControls(); Layout(); RenderChat(true);
        SetWindowTextW(g_input, L"Check your tools and see what else you need to work efficiently.");
        SendChat();
        const bool auditDone = pump([] { return g_busy == J_NONE; }, 12000);
        if (!auditDone || !g_answer.error.empty() || !g_answer.tools.empty() ||
            g_answer.text.find("desktop_screenshot") == std::string::npos ||
            g_answer.text.find("workspace_shell") == std::string::npos ||
            g_answer.text.find("The top-level listing has no accessible entries") != std::string::npos ||
            g_answer.text.find("account connectivity has not been verified") == std::string::npos ||
            g_answer.text.find("Persistent preferences: unavailable") == std::string::npos ||
            !Capture(h, output / L"agent-capability-audit.png"))
            throw std::runtime_error("The Daniel Talk capability audit did not complete.");
        KillTimer(h, 3); KillTimer(h, 5); KillTimer(h, 6);
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "Agent fixture: %s\n", error.what());
        WSACleanup();
        return false;
    }
    WSACleanup();
    return true;
}
}

int wmain()
{
    wchar_t exe[32768]{}, root[32768]{};
    if (!GetModuleFileNameW(nullptr, exe, 32768) ||
        !GetEnvironmentVariableW(L"MAYA_VISUAL_REPO", root, 32768)) return 2;
    const fs::path output = fs::path(exe).parent_path();
    const fs::path isolatedData = output / L"fixture-data";
    if (fs::exists(isolatedData)) return 3;
    fs::create_directory(isolatedData);
    SetEnvironmentVariableW(L"LOCALAPPDATA", isolatedData.c_str());
    g_userData = isolatedData.wstring();
    g_chatDir = (isolatedData / L"chats").wstring();
    fs::create_directory(g_chatDir);
    g_managerRoot = fs::path(root);
    g_root = g_managerRoot.parent_path();
    g_inst = GetModuleHandleW(nullptr);
    g_mayaIconLarge = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(101), IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR);
    g_mayaIconSmall = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    g_sidebarIconFont = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe MDL2 Assets");
    g_sidebarIconCompactFont = CreateFontW(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe MDL2 Assets");
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX cc{sizeof(cc), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES |
                                         ICC_LISTVIEW_CLASSES | ICC_PROGRESS_CLASS};
    InitCommonControlsEx(&cc);
    LoadLibraryW(L"Msftedit.dll");
    g_bgBrush = CreateSolidBrush(C_BG); g_sideBrush = CreateSolidBrush(C_SIDE);
    g_cardBrush = CreateSolidBrush(C_CARD); g_fieldBrush = CreateSolidBrush(C_CARD2);
    WNDCLASSEXW cls{sizeof(cls)};
    cls.lpfnWndProc = VisualFixtureProc; cls.hInstance = g_inst;
    cls.lpszClassName = L"MayaSettingsVisualFixture"; cls.hbrBackground = g_bgBrush;
    if (!RegisterClassExW(&cls)) return 4;
    HWND h = CreateWindowExW(0, cls.lpszClassName, L"Maya settings fixture",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 0, 0, 1240, 900, nullptr, nullptr, g_inst, nullptr);
    if (!h) return 5;
    g_hwnd = h;
    CreateUi();
    fixtureReady = true;
    ShowWindow(h, SW_SHOWNOACTIVATE);
    g_health = Json{{"model", "qwen4-35b-a3b"}, {"images", true}, {"max_context", 262144},
        {"thinking_levels", {"none", "low", "high", "max"}},
        {"defaults", {{"temperature", 0.6}, {"top_p", 0.95}, {"top_k", 20}, {"min_p", 0}}}};
    g_page = CHAT_DEFAULTS;
    LoadChatDefaultsControls(); SetPageControls(); Layout();
    if (SendMessageW(g_samplingEffort, CB_GETCOUNT, 0, 0) != 4 ||
        SendMessageW(g_samplingPreset, CB_GETCURSEL, 0, 0) != 1 ||
        !Capture(h, output / L"chat-defaults.png")) return 6;
    // Exercise the real preset command and verify the saved controls in isolated data.
    SendMessageW(h, WM_COMMAND, MAKEWPARAM(NativeSamplingPresetFirstId + 2, BN_CLICKED),
                 reinterpret_cast<LPARAM>(g_samplingPresetSegments[2]));
    const auto creative = ReadChatDefaultsControls();
    if (SendMessageW(g_samplingPreset, CB_GETCURSEL, 0, 0) != 2 || creative["temperature"] != 1.0 ||
        creative["top_k"] != 0 || creative["min_p"] != 0.05 ||
        !fs::exists(fs::path(g_chatDir) / L"preferences.json")) return 11;

    Chat chat;
    chat.id = L"fixture-chat"; chat.title = L"Tool activity";
    Message question; question.role = "user"; question.text = "Inspect the workspace build command.";
    Message answer; answer.role = "assistant"; answer.text = "The check completed.";
    answer.tools = Json::array({Json{{"name", "workspace_shell"}, {"maya_agent_tool", true},
        {"state", "completed"}, {"ok", true}, {"arguments", {{"command", "git status --short"}}},
        {"result", "Working tree checked."}, {"at", 0}}});
    chat.messages = {question, answer};
    g_chats = {chat}; g_chat = 0; g_page = CHAT;
    SetPageControls(); Layout(); RenderChat(true);
    if (g_toolLinks.empty() || !Capture(h, output / L"chat-tool-collapsed.png")) return 12;
    g_expandedTools.insert("fixture-chat:1:0");
    RenderChat(true);
    if (g_toolLinks.empty() || !Capture(h, output / L"chat-tool-expanded.png")) return 13;

    // Test actual rich-edit paragraph alignment and configurable colors in the isolated UI.
    maya_personalization::userColor = RGB(48, 62, 94);
    maya_personalization::agentColor = RGB(35, 68, 78);
    RenderChat(true);
    if (g_userMessageRanges.empty() || g_assistantMessageRanges.empty()) return 20;
    auto alignment = [](LONG at) {
        CHARRANGE range{at, at}; SendMessageW(g_transcript, EM_EXSETSEL, 0, (LPARAM)&range);
        PARAFORMAT2 format{}; format.cbSize = sizeof(format);
        SendMessageW(g_transcript, EM_GETPARAFORMAT, 0, (LPARAM)&format);
        return format.wAlignment;
    };
    if (alignment(g_userMessageRanges.front().start) != PFA_RIGHT ||
        alignment(g_assistantMessageRanges.front().start) != PFA_LEFT ||
        !Capture(h, output / L"chat-custom-colors.png")) return 21;
    {
        Bitmap capture((output / L"chat-custom-colors.png").c_str());
        unsigned userPixels = 0, agentPixels = 0;
        UINT userLeft = capture.GetWidth(), userRight = 0, agentLeft = capture.GetWidth(), agentRight = 0;
        for (UINT y = 0; y < capture.GetHeight(); y += 4)
            for (UINT x = 0; x < capture.GetWidth(); x += 4)
            {
                Color pixel; if (capture.GetPixel(x, y, &pixel) != Ok) continue;
                if (pixel.GetR() == 48 && pixel.GetG() == 62 && pixel.GetB() == 94) { ++userPixels; userLeft = std::min(userLeft, x); userRight = std::max(userRight, x); }
                if (pixel.GetR() == 35 && pixel.GetG() == 68 && pixel.GetB() == 78) { ++agentPixels; agentLeft = std::min(agentLeft, x); agentRight = std::max(agentRight, x); }
            }
        if (userPixels < 100 || agentPixels < 100 || userLeft <= agentLeft + 20 || agentRight + 20 >= userRight) return 29;
        Json prefs = Json::object(); maya_personalization::SaveColors(prefs);
        maya_personalization::LoadColors(prefs);
        if (maya_personalization::userColor != RGB(48, 62, 94) ||
            maya_personalization::agentColor != RGB(35, 68, 78)) return 30;
    }
    const auto testData = isolatedData / L"agent-fixture"; fs::create_directory(testData);
    Json data = maya_agent_local::Load(testData); data["memory"]["city"] = "Oradea";
    maya_agent_local::Save(testData, data);
    data = maya_agent_local::Load(testData); if (data["memory"]["city"] != "Oradea") return 22;
    data["memory"]["city"] = "Timisoara"; maya_agent_local::Save(testData, data);
    data = maya_agent_local::Load(testData); if (data["memory"]["city"] != "Timisoara") return 23;
    data["memory"].erase("city"); maya_agent_local::Save(testData, data);
    if (!maya_agent_local::Load(testData)["memory"].empty()) return 24;
    maya_personalization::SaveSoul(testData, "Name: Ada\nSpeak clearly.\n");
    if (maya_personalization::ReadSoul(testData) != "Name: Ada\nSpeak clearly.\n") return 25;
    maya_personalization::SaveSoul(testData, "Name: Ada\nBe concise.\n");
    if (maya_personalization::ReadSoul(testData) != "Name: Ada\nBe concise.\n") return 26;
    maya_hooks::Record("dispatch", maya_hooks::Owner("workspace_read"), "workspace_read", "running");
    if (maya_hooks::Snapshot().empty() || maya_hooks::Snapshot().back().hook != "dispatch") return 27;
    g_page = DATA; maya_personalization::memories = {{"city", "Oradea"}, {"units", "Celsius"}};
    maya_personalization::PopulateMemoryCards();
    SetPageControls(); Layout();
    if (!Capture(h, output / L"memory-cards.png")) return 28;
    g_page = PLUGINS_SKILLS;
    maya_plugin_ui::Refresh(); SetPageControls(); Layout();
    if (maya_plugin_ui::PageCapacity() != 4 * maya_plugin_ui::catalogColumns ||
        !Capture(h, output / L"plugins-skills.png")) return 7;
    const auto &cards = maya_plugin_ui::cards;
    const auto web = std::find_if(cards.begin(), cards.end(), [](const auto &c) { return c.id == "maya.web-research"; });
    if (web == cards.end()) return 8;
    maya_plugin_ui::selected = static_cast<std::size_t>(web - cards.begin());
    maya_plugin_ui::detailOpen = true;
    maya_plugin_ui::Refresh(); SetPageControls(); Layout();
    if (!Capture(h, output / L"web-plugin.png")) return 9;
    const auto outlook = std::find_if(cards.begin(), cards.end(), [](const auto &c) { return c.id == "maya.outlook"; });
    if (outlook == cards.end() || outlook->enabled) return 15;
    maya_plugin_ui::selected = static_cast<std::size_t>(outlook - cards.begin());
    maya_plugin_ui::page = maya_plugin_ui::selected / maya_plugin_ui::PageSize;
    maya_plugin_ui::detailOpen = true;
    maya_plugin_ui::Refresh(); SetPageControls(); Layout();
    if (!Capture(h, output / L"outlook-plugin.png")) return 16;

    // Match the model-settings payload and opening sequence used by the Manager.
    const Json settings{{"context", 1048576}, {"gpus", {0}}, {"ablate", false}, {"images", true},
        {"parallel", 1}, {"kv", "q8"}, {"draft", "auto"}, {"reserve_gb", nullptr},
        {"prefill_chunk", nullptr}, {"cpu_threads", nullptr},
        {"env", {{"MAYA_Q4_SLOT_KEEP", "1"}, {"MAYA_DS4_SLOT_KEEP", "1"}}}};
    g_page = MODELS; g_modelSettingsOpen = true; g_modelSel = 0;
    g_modelSettingsFile = "maya-qwen4-fitq-4.0bpw.json";
    g_modelSettingsChoices = Json{{"draft", {"auto", "mtp", "none"}}, {"images", true},
        {"kv", {"q8", "f16"}}, {"ablate", {{"available", true}, {"why", ""}}}};
    g_modelSettingsContextRange = Json{{"min", 4096}, {"max", 1048576}, {"tested", 32768}};
    g_modelData = Json{{"models", Json::array({Json{{"file", g_modelSettingsFile}, {"family", "qwen4moe"},
        {"running", true}, {"settings", settings}}})}};
    PopulateModelContextChoices(g_modelSettingsChoices, settings, g_modelSettingsContextRange);
    BuildModelSettingsFields(settings, g_modelSettingsChoices,
        Json::array({Json{{"index", 0}, {"name", "NVIDIA GeForce RTX 4080"}}}));
    SetText(g_modelSettingsEdit, W(settings.dump(2)));
    SelectModelSettingsTab(0); UpdateModelSettingsContextHint(settings);
    EnableWindow(g_modelSettingsPreviewButton, TRUE); EnableWindow(g_modelSettingsSave, FALSE);
    SetPageControls(); Layout();
    Json roundTrip;
    std::array<std::vector<std::wstring>, 4> warnings{};
    const bool fieldsValid = ReadModelSettingsFields(roundTrip, &warnings);
    if (!fieldsValid || roundTrip != settings ||
        std::any_of(warnings.begin(), warnings.end(), [](const auto &w) { return !w.empty(); }) ||
        GetWindowTextLengthW(g_modelSettingsWarning) != 0 || !IsWindowEnabled(g_modelSettingsPreviewButton) ||
        ModelSettingCards(0, 0, 800).empty() || !Capture(h, output / L"engine-settings.png")) return 10;
    if (!maya_pair_qr::Show(h, g_inst, L"192.168.1.222", 8765, std::wstring(64, L'A'), std::wstring(32, L'B')) ||
        !maya_pair_qr::detailBox || !maya_pair_qr::copyButton ||
        !Capture(maya_pair_qr::window, output / L"android-pairing.png", true)) return 14;
    maya_pair_qr::Close();
    if (!RunAgentFixture(h, output)) return 17;
    DestroyWindow(h);
    CoUninitialize();
    std::puts("Private Manager settings captures and control assertions passed.");
    return 0;
}
